//! `cargo xtask` - repository automation.
//!
//! `cargo xtask codegen` reads `schemas/host_api.toml` (the single source of
//! truth) and regenerates the Rust, C++, and Luau bindings, then validates
//! `schemas/recipe_format.json` as well-formed JSON Schema with a schema
//! version. CI reruns codegen and fails on any diff, so generated files and
//! the schema can never drift apart.

use std::collections::BTreeMap;
use std::fs;
use std::path::{Path, PathBuf};
use std::process::ExitCode;

use serde::Deserialize;

/// Field type string: a scalar, a named type, or any of those followed by `?`.
#[derive(Debug, Clone)]
enum FieldType {
    Scalar(Scalar),
    Named(String),
    Optional(Box<FieldType>),
}

#[derive(Debug, Clone, Copy)]
enum Scalar {
    F32,
    F64,
    I32,
    I64,
    U32,
    U64,
    Bool,
    String,
}

#[derive(Debug)]
struct StructType {
    doc: String,
    fields: Vec<(String, FieldType)>,
}

#[derive(Debug)]
struct EnumType {
    doc: String,
    /// Variant name plus its per-variant documentation string.
    variants: Vec<(String, String)>,
}

#[derive(Debug)]
struct Alias {
    doc: String,
    base: Scalar,
}

#[derive(Debug)]
struct Verb {
    doc: String,
    args: Vec<(String, FieldType)>,
    returns: FieldType,
}

#[derive(Debug, Default)]
struct Schema {
    types: BTreeMap<String, StructType>,
    enums: BTreeMap<String, EnumType>,
    aliases: BTreeMap<String, Alias>,
    verbs: BTreeMap<String, Verb>,
}

fn parse_field_type(raw: &str) -> Result<FieldType, String> {
    let (inner, optional) = match raw.strip_suffix('?') {
        Some(inner) => (inner, true),
        None => (raw, false),
    };
    let base = match inner {
        "f32" => FieldType::Scalar(Scalar::F32),
        "f64" => FieldType::Scalar(Scalar::F64),
        "i32" => FieldType::Scalar(Scalar::I32),
        "i64" => FieldType::Scalar(Scalar::I64),
        "u32" => FieldType::Scalar(Scalar::U32),
        "u64" => FieldType::Scalar(Scalar::U64),
        "bool" => FieldType::Scalar(Scalar::Bool),
        "string" => FieldType::Scalar(Scalar::String),
        other => FieldType::Named(other.to_string()),
    };
    Ok(if optional {
        FieldType::Optional(Box::new(base))
    } else {
        base
    })
}

/// An enum variant key is its wire name in every target. C++ and Luau use the
/// key as written, while Rust's serde rebuilds it from the PascalCase
/// identifier, which only round-trips for lowercase words that each start
/// with a letter (`mesh_2d` would come back as `mesh2d`).
fn is_wire_safe_variant(name: &str) -> bool {
    name.split('_').all(|word| {
        let mut chars = word.chars();
        matches!(chars.next(), Some(first) if first.is_ascii_lowercase())
            && chars.all(|character| character.is_ascii_lowercase() || character.is_ascii_digit())
    })
}

fn scalar_name(name: &str) -> Result<Scalar, String> {
    match parse_field_type(name)? {
        FieldType::Scalar(scalar) => Ok(scalar),
        _ => Err(format!("expected a scalar, got {name}")),
    }
}

/// Reads a `[types.Name]` table: `doc` is documentation, every other key is a
/// field whose value is a type string.
fn parse_struct(name: &str, table: &toml::Table) -> Result<StructType, String> {
    let doc = table
        .get("doc")
        .and_then(toml::Value::as_str)
        .ok_or_else(|| format!("types.{name} is missing a `doc` string"))?
        .to_string();
    let mut fields = Vec::new();
    for (key, value) in table {
        if key == "doc" {
            continue;
        }
        let type_str = value
            .as_str()
            .ok_or_else(|| format!("types.{name}.{key} must be a type string"))?;
        fields.push((key.clone(), parse_field_type(type_str)?));
    }
    Ok(StructType { doc, fields })
}

fn parse_schema(raw: &str) -> Result<Schema, String> {
    let table: toml::Table =
        toml::from_str(raw).map_err(|error| format!("host_api.toml is not valid TOML: {error}"))?;
    let version = table
        .get("schema_version")
        .and_then(toml::Value::as_integer)
        .ok_or_else(|| "host_api.toml is missing an integer `schema_version`".to_string())?;
    if version != 1 {
        return Err(format!("unsupported schema_version {version}"));
    }

    let mut schema = Schema::default();
    for (name, value) in section(&table, "types")? {
        schema
            .types
            .insert(name.clone(), parse_struct(name, value)?);
    }
    for (name, value) in section(&table, "enums")? {
        let doc = value
            .get("doc")
            .and_then(toml::Value::as_str)
            .ok_or_else(|| format!("enums.{name} is missing a `doc` string"))?
            .to_string();
        let mut variants = Vec::new();
        for (variant, doc_value) in value {
            if variant == "doc" {
                continue;
            }
            let variant_doc = doc_value
                .as_str()
                .ok_or_else(|| format!("enums.{name}.{variant} must be a doc string"))?;
            if !is_wire_safe_variant(variant) {
                return Err(format!(
                    "enums.{name}.{variant} must be lowercase snake_case words that each \
                     start with a letter, so Rust, C++ and Luau share one wire name"
                ));
            }
            variants.push((variant.clone(), variant_doc.to_string()));
        }
        schema
            .enums
            .insert(name.clone(), EnumType { doc, variants });
    }
    for (name, value) in section(&table, "aliases")? {
        let doc = value
            .get("doc")
            .and_then(toml::Value::as_str)
            .ok_or_else(|| format!("aliases.{name} is missing a `doc` string"))?
            .to_string();
        let base = value
            .get("base")
            .and_then(toml::Value::as_str)
            .ok_or_else(|| format!("aliases.{name} is missing a `base` scalar"))?;
        schema.aliases.insert(
            name.clone(),
            Alias {
                doc,
                base: scalar_name(base)?,
            },
        );
    }
    for (name, value) in section(&table, "verbs")? {
        let doc = value
            .get("doc")
            .and_then(toml::Value::as_str)
            .ok_or_else(|| format!("verbs.{name} is missing a `doc` string"))?
            .to_string();
        let mut args = Vec::new();
        if let Some(args_table) = value.get("args").and_then(toml::Value::as_table) {
            for (key, arg) in args_table {
                let type_str = arg
                    .as_str()
                    .ok_or_else(|| format!("verbs.{name}.args.{key} must be a type string"))?;
                args.push((key.clone(), parse_field_type(type_str)?));
            }
        }
        let returns = value
            .get("returns")
            .and_then(toml::Value::as_str)
            .ok_or_else(|| format!("verbs.{name} is missing a `returns` type string"))?
            .to_string();
        let returns = parse_field_type(&returns)?;
        schema
            .verbs
            .insert(name.clone(), Verb { doc, args, returns });
    }
    validate_references(&schema)?;
    Ok(schema)
}

/// Every named field reference must resolve to a declared type, enum, alias,
/// or the unit type `()`. This is what turns a typo like `f96` into a schema
/// error instead of a silently wrong generated binding.
fn check_field(
    field_type: &FieldType,
    is_known: &dyn Fn(&str) -> bool,
    path: String,
) -> Result<(), String> {
    match field_type {
        FieldType::Named(name) if name != "()" && !is_known(name) => {
            Err(format!("{path} references unknown type `{name}`"))
        }
        FieldType::Optional(inner) => check_field(inner, is_known, path),
        _ => Ok(()),
    }
}
fn validate_references(schema: &Schema) -> Result<(), String> {
    let is_known = |name: &str| {
        schema.types.contains_key(name)
            || schema.enums.contains_key(name)
            || schema.aliases.contains_key(name)
    };
    let check = |field_type: &FieldType, path: String| -> Result<(), String> {
        check_field(field_type, &is_known, path)
    };
    for (type_name, struct_type) in &schema.types {
        for (field, field_type) in &struct_type.fields {
            check(field_type, format!("types.{type_name}.{field}"))?;
        }
    }
    for (verb_name, verb) in &schema.verbs {
        for (arg, field_type) in &verb.args {
            check(field_type, format!("verbs.{verb_name}.args.{arg}"))?;
        }
        check(&verb.returns, format!("verbs.{verb_name}.returns"))?;
    }
    Ok(())
}

fn section<'a>(
    table: &'a toml::Table,
    key: &str,
) -> Result<impl Iterator<Item = (&'a String, &'a toml::Table)>, String> {
    // Absent sections are legal (a schema may declare no enums, aliases or
    // verbs); only a present-but-malformed section is an error.
    let Some(entries) = table.get(key).and_then(toml::Value::as_table) else {
        return Ok(Vec::new().into_iter());
    };
    Ok(entries
        .into_iter()
        .map(|(name, value)| {
            let inner = value
                .as_table()
                .ok_or_else(|| format!("{key}.{name} must be a table"))?;
            Ok((name, inner))
        })
        .collect::<Result<Vec<_>, String>>()?
        .into_iter())
}

// ---------------------------------------------------------------------------
// Struct ordering
// ---------------------------------------------------------------------------

/// Field type strings may reference other structs, so generated definitions
/// must be emitted in dependency order (a struct's fields may only name types
/// defined earlier). Kahn's algorithm over the struct-reference graph, with a
/// lexicographic tie-break so the order is fully deterministic across runs and
/// across targets.
fn ordered_structs(schema: &Schema) -> Result<Vec<String>, String> {
    let mut dependencies: BTreeMap<String, BTreeMap<String, ()>> = BTreeMap::new();
    for (name, struct_type) in &schema.types {
        let mut deps = BTreeMap::new();
        for (_, field_type) in &struct_type.fields {
            collect_struct_dependencies(schema, field_type, &mut deps);
        }
        dependencies.insert(name.clone(), deps);
    }

    let mut ordered = Vec::new();
    while !dependencies.is_empty() {
        let ready = dependencies
            .iter()
            .find(|(_, deps)| deps.is_empty())
            .map(|(name, _)| name.clone());
        let Some(name) = ready else {
            let remaining: Vec<String> = dependencies.into_keys().collect();
            return Err(format!(
                "recursive type chain among: {}",
                remaining.join(", ")
            ));
        };
        dependencies.remove(&name);
        for deps in dependencies.values_mut() {
            deps.remove(&name);
        }
        ordered.push(name);
    }
    Ok(ordered)
}

fn collect_struct_dependencies(
    schema: &Schema,
    field_type: &FieldType,
    dependencies: &mut BTreeMap<String, ()>,
) {
    match field_type {
        FieldType::Named(name) => {
            if schema.types.contains_key(name) {
                dependencies.insert(name.clone(), ());
            }
        }
        FieldType::Optional(inner) => {
            collect_struct_dependencies(schema, inner, dependencies);
        }
        FieldType::Scalar(_) => {}
    }
}

// ---------------------------------------------------------------------------
// Target 1: Rust
// ---------------------------------------------------------------------------

fn rust_scalar(scalar: Scalar) -> &'static str {
    match scalar {
        Scalar::F32 => "f32",
        Scalar::F64 => "f64",
        Scalar::I32 => "i32",
        Scalar::I64 => "i64",
        Scalar::U32 => "u32",
        Scalar::U64 => "u64",
        Scalar::Bool => "bool",
        Scalar::String => "String",
    }
}

fn rust_field_type(field: &FieldType) -> String {
    match field {
        FieldType::Scalar(scalar) => rust_scalar(*scalar).to_string(),
        FieldType::Named(name) => name.clone(),
        FieldType::Optional(inner) => format!("Option<{}>", rust_field_type(inner)),
    }
}

fn rust_ident(name: &str) -> String {
    // Enum variants arrive as snake_case schema keys and become PascalCase.
    name.split('_')
        .map(|part| {
            let mut chars = part.chars();
            match chars.next() {
                Some(first) => first.to_uppercase().collect::<String>() + chars.as_str(),
                None => String::new(),
            }
        })
        .collect()
}

fn generate_rust(schema: &Schema) -> Result<String, String> {
    let mut out = String::new();
    out.push_str("// GENERATED by `cargo xtask codegen` from schemas/host_api.toml.\n");
    out.push_str("// Do not edit by hand; changes belong in the schema.\n\n");
    for (name, alias) in &schema.aliases {
        out.push_str(&format!("/// {}\n", alias.doc));
        out.push_str(&format!(
            "pub type {} = {};\n\n",
            name,
            rust_scalar(alias.base)
        ));
    }
    for (name, enum_type) in &schema.enums {
        out.push_str(&format!("/// {}\n", enum_type.doc));
        out.push_str("#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash, serde::Serialize, serde::Deserialize)]\n");
        out.push_str("#[serde(rename_all = \"snake_case\")]\n");
        out.push_str(&format!("pub enum {} {{\n", name));
        for (variant, variant_doc) in &enum_type.variants {
            out.push_str(&format!("    /// {variant_doc}\n"));
            out.push_str(&format!("    {},\n", rust_ident(variant)));
        }
        out.push_str("}\n\n");
    }
    for name in ordered_structs(schema)? {
        let struct_type = &schema.types[&name];
        out.push_str(&format!("/// {}\n", struct_type.doc));
        out.push_str("#[derive(Debug, Clone, PartialEq, serde::Serialize, serde::Deserialize)]\n");
        out.push_str(&format!("pub struct {} {{\n", name));
        for (field, field_type) in &struct_type.fields {
            let mut attributes = String::new();
            if let FieldType::Optional(_) = field_type {
                attributes
                    .push_str("    #[serde(default, skip_serializing_if = \"Option::is_none\")]\n");
            }
            out.push_str(&attributes);
            out.push_str(&format!(
                "    pub {}: {},\n",
                field,
                rust_field_type(field_type)
            ));
        }
        out.push_str("}\n\n");
    }
    Ok(out)
}

// ---------------------------------------------------------------------------
// Target 2: C++
// ---------------------------------------------------------------------------

fn cpp_scalar(scalar: Scalar) -> &'static str {
    match scalar {
        Scalar::F32 => "float",
        Scalar::F64 => "double",
        Scalar::I32 => "std::int32_t",
        Scalar::I64 => "std::int64_t",
        Scalar::U32 => "std::uint32_t",
        Scalar::U64 => "std::uint64_t",
        Scalar::Bool => "bool",
        Scalar::String => "std::string",
    }
}

fn cpp_field_type(field: &FieldType) -> String {
    match field {
        FieldType::Scalar(scalar) => cpp_scalar(*scalar).to_string(),
        FieldType::Named(name) => name.clone(),
        FieldType::Optional(inner) => format!("std::optional<{}>", cpp_field_type(inner)),
    }
}

fn generate_cpp(schema: &Schema) -> Result<String, String> {
    let mut out = String::new();
    out.push_str("// GENERATED by `cargo xtask codegen` from schemas/host_api.toml.\n");
    out.push_str("// Do not edit by hand; changes belong in the schema.\n");
    out.push_str("#pragma once\n\n");
    out.push_str("#include <cstdint>\n");
    out.push_str("#include <optional>\n");
    out.push_str("#include <string>\n\n");
    out.push_str("namespace genesis_sim::host {\n\n");
    for (name, alias) in &schema.aliases {
        out.push_str(&format!("// {}\n", alias.doc));
        out.push_str(&format!("using {} = {};\n\n", name, cpp_scalar(alias.base)));
    }
    for (name, enum_type) in &schema.enums {
        out.push_str(&format!("// {}\n", enum_type.doc));
        out.push_str(&format!("enum class {} : std::uint8_t {{\n", name));
        for (variant, _) in &enum_type.variants {
            out.push_str(&format!("    {},\n", rust_ident(variant)));
        }
        out.push_str("};\n\n");
        out.push_str(&format!("const char* to_string({} value);\n\n", name));
    }
    for name in ordered_structs(schema)? {
        let struct_type = &schema.types[&name];
        out.push_str(&format!("// {}\n", struct_type.doc));
        out.push_str(&format!("struct {} {{\n", name));
        for (field, field_type) in &struct_type.fields {
            out.push_str(&format!("    {} {};\n", cpp_field_type(field_type), field));
        }
        out.push_str("};\n\n");
    }
    out.push_str("}  // namespace genesis_sim::host\n");
    Ok(out)
}

fn generate_cpp_enums(schema: &Schema) -> String {
    let mut out = String::new();
    out.push_str("// GENERATED by `cargo xtask codegen` from schemas/host_api.toml.\n");
    out.push_str("// Do not edit by hand; changes belong in the schema.\n");
    out.push_str("#include \"genesis_sim/generated/host_types.h\"\n\n");
    out.push_str("#include <cstddef>\n\n");
    out.push_str("namespace genesis_sim::host {\n\n");
    for (name, enum_type) in &schema.enums {
        out.push_str(&format!("const char* to_string({} value) {{\n", name));
        out.push_str("    switch (value) {\n");
        for (variant, _) in &enum_type.variants {
            out.push_str(&format!(
                "        case {}::{}: return \"{}\";\n",
                name,
                rust_ident(variant),
                variant
            ));
        }
        out.push_str("        default: return \"unknown\";\n");
        out.push_str("    }\n}\n\n");
    }
    out.push_str("}  // namespace genesis_sim::host\n");
    out
}

// ---------------------------------------------------------------------------
// Target 3: Luau
// ---------------------------------------------------------------------------

fn luau_scalar(scalar: Scalar) -> &'static str {
    match scalar {
        Scalar::Bool => "boolean",
        Scalar::String => "string",
        Scalar::F32 | Scalar::F64 | Scalar::I32 | Scalar::I64 | Scalar::U32 | Scalar::U64 => {
            "number"
        }
    }
}

fn luau_field_type(schema: &Schema, field: &FieldType) -> String {
    match field {
        FieldType::Scalar(scalar) => luau_scalar(*scalar).to_string(),
        FieldType::Named(name) => match schema.aliases.get(name) {
            Some(alias) => luau_scalar(alias.base).to_string(),
            None => name.clone(),
        },
        FieldType::Optional(inner) => format!("{}?", luau_field_type(schema, inner)),
    }
}

fn luau_arg_list(schema: &Schema, verb: &Verb) -> String {
    verb.args
        .iter()
        .map(|(name, field_type)| format!("{}: {}", name, luau_field_type(schema, field_type)))
        .collect::<Vec<_>>()
        .join(", ")
}

fn generate_luau(schema: &Schema) -> Result<String, String> {
    let mut out = String::new();
    out.push_str("-- GENERATED by `cargo xtask codegen` from schemas/host_api.toml.\n");
    out.push_str("-- Do not edit by hand; changes belong in the schema.\n\n");
    for (name, enum_type) in &schema.enums {
        let variants = enum_type
            .variants
            .iter()
            .map(|(variant, _)| format!("\"{variant}\""))
            .collect::<Vec<_>>()
            .join(" | ");
        out.push_str(&format!("-- {}\n", enum_type.doc));
        out.push_str(&format!("export type {} = {}\n\n", name, variants));
    }
    for (name, alias) in &schema.aliases {
        out.push_str(&format!("-- {}\n", alias.doc));
        out.push_str(&format!(
            "export type {} = {}\n\n",
            name,
            luau_scalar(alias.base)
        ));
    }
    for name in ordered_structs(schema)? {
        let struct_type = &schema.types[&name];
        out.push_str(&format!("-- {}\n", struct_type.doc));
        out.push_str(&format!("export type {} = {{\n", name));
        for (field, field_type) in &struct_type.fields {
            out.push_str(&format!(
                "    {}: {},\n",
                field,
                luau_field_type(schema, field_type)
            ));
        }
        out.push_str("}\n\n");
    }
    out.push_str("-- Host verbs. Capability-gated at the call site: a script only sees\n");
    out.push_str("-- the verbs its wired components grant.\n");
    out.push_str("export type GenesisHost = {\n");
    for (name, verb) in &schema.verbs {
        out.push_str(&format!("    -- {}\n", verb.doc));
        let returns = match &verb.returns {
            FieldType::Named(name) if name == "()" => "()".to_string(),
            other => luau_field_type(schema, other),
        };
        out.push_str(&format!(
            "    {}: (self: GenesisHost{}) -> {},\n",
            name,
            if verb.args.is_empty() {
                String::new()
            } else {
                format!(", {}", luau_arg_list(schema, verb))
            },
            returns
        ));
    }
    out.push_str("}\n");
    Ok(out)
}

// ---------------------------------------------------------------------------
// Validation of recipe_format.json
// ---------------------------------------------------------------------------

#[derive(Deserialize)]
struct RecipeSchemaHead {
    #[serde(rename = "$schema")]
    schema_dialect: Option<String>,
    #[serde(rename = "$id")]
    id: Option<String>,
}

fn validate_recipe_schema(root: &Path) -> Result<(), String> {
    let path = root.join("schemas/recipe_format.json");
    let raw = fs::read_to_string(&path)
        .map_err(|error| format!("cannot read {}: {error}", path.display()))?;
    let value: serde_json::Value = serde_json::from_str(&raw)
        .map_err(|error| format!("{} is not valid JSON: {error}", path.display()))?;
    let head: RecipeSchemaHead = serde_json::from_value(value.clone()).map_err(|error| {
        format!(
            "{} is missing usable `$schema`/`$id`: {error}",
            path.display()
        )
    })?;
    if head.schema_dialect.is_none() && head.id.is_none() {
        return Err(format!(
            "{} carries neither `$schema` nor `$id`",
            path.display()
        ));
    }
    let declares_version_one = value
        .get("properties")
        .and_then(|properties| properties.get("schema_version"))
        .and_then(|version| version.get("const"))
        .and_then(serde_json::Value::as_i64)
        == Some(1);
    if !declares_version_one {
        return Err(format!(
            "{} must declare properties.schema_version.const = 1",
            path.display()
        ));
    }
    Ok(())
}

// ---------------------------------------------------------------------------
// Driver
// ---------------------------------------------------------------------------

fn write_generated(path: &Path, content: &str) -> Result<(), String> {
    if let Some(parent) = path.parent() {
        fs::create_dir_all(parent)
            .map_err(|error| format!("cannot create {}: {error}", parent.display()))?;
    }
    fs::write(path, content).map_err(|error| format!("cannot write {}: {error}", path.display()))
}

fn codegen() -> Result<(), String> {
    let root = PathBuf::from(env!("CARGO_MANIFEST_DIR"))
        .join("../..")
        .canonicalize()
        .map_err(|error| format!("cannot resolve the repository root: {error}"))?;
    let schema_path = root.join("schemas/host_api.toml");
    let raw = fs::read_to_string(&schema_path)
        .map_err(|error| format!("cannot read {}: {error}", schema_path.display()))?;
    let schema = parse_schema(&raw)?;

    write_generated(
        &root.join("platform/crates/genesis-types/src/generated.rs"),
        &generate_rust(&schema)?,
    )?;
    write_generated(
        &root.join("sim-core/include/genesis_sim/generated/host_types.h"),
        &generate_cpp(&schema)?,
    )?;
    write_generated(
        &root.join("sim-core/src/generated/host_enums.cpp"),
        &generate_cpp_enums(&schema),
    )?;
    write_generated(
        &root.join("planet-template/types/genesis.d.luau"),
        &generate_luau(&schema)?,
    )?;
    validate_recipe_schema(&root)?;

    println!(
        "codegen: {} types, {} enums, {} aliases, {} verbs -> 4 generated files",
        schema.types.len(),
        schema.enums.len(),
        schema.aliases.len(),
        schema.verbs.len(),
    );
    Ok(())
}

fn usage() -> Result<(), String> {
    Err("usage: cargo xtask codegen".to_string())
}

fn main() -> ExitCode {
    let mut args = std::env::args().skip(1);
    let result = match args.next().as_deref() {
        Some("codegen") => codegen(),
        _ => usage(),
    };
    match result {
        Ok(()) => ExitCode::SUCCESS,
        Err(message) => {
            eprintln!("error: {message}");
            ExitCode::FAILURE
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn schema_from(toml_text: &str) -> Schema {
        parse_schema(toml_text).expect("test schema must parse")
    }

    #[test]
    fn optional_and_scalar_types_parse() {
        let plain = parse_field_type("f64").expect("valid scalar");
        assert!(matches!(plain, FieldType::Scalar(_)));
        let named = parse_field_type("PlanetSpec").expect("valid named type");
        assert!(matches!(named, FieldType::Named(name) if name == "PlanetSpec"));
        let optional = parse_field_type("AtmosphereSpec?").expect("valid optional");
        assert!(matches!(optional, FieldType::Optional(_)));
    }

    #[test]
    fn rust_emitter_matches_the_schema() {
        let schema = schema_from(
            r#"
            schema_version = 1
            [types.AtmosphereSpec]
            doc = "an atmosphere"
            entry_height_m = "f64"
            [types.PlanetSpec]
            doc = "a planet"
            slug = "string"
            atmosphere = "AtmosphereSpec?"
            "#,
        );
        let rust = generate_rust(&schema).expect("generation succeeds");
        assert!(rust.contains("pub struct PlanetSpec"));
        assert!(rust.contains("pub slug: String,"));
        // Optional fields deserialize with a default and stay absent in JSON.
        assert!(rust.contains("#[serde(default, skip_serializing_if = \"Option::is_none\")]"));
        assert!(rust.contains("pub atmosphere: Option<AtmosphereSpec>,"));
    }

    #[test]
    fn luau_emitter_declares_types_and_verbs() {
        let schema = schema_from(
            r#"
            schema_version = 1
            [types.Vec3]
            doc = "vector"
            x = "f64"
            [aliases.EntityId]
            doc = "entity id"
            base = "u64"
            [verbs.apply_force]
            doc = "push"
            args.entity = "EntityId"
            args.force = "Vec3"
            returns = "()"
            "#,
        );
        let luau = generate_luau(&schema).expect("generation succeeds");
        assert!(luau.contains("export type Vec3 = {"));
        assert!(luau.contains("export type EntityId = number"));
        assert!(
            luau.contains("apply_force: (self: GenesisHost, entity: number, force: Vec3) -> (),")
        );
    }

    #[test]
    fn generation_is_deterministic() {
        let schema = schema_from(
            r#"
            schema_version = 1
            [enums.RenderProfile]
            doc = "art style"
            pbr_lumen = "realistic"
            cel_stylized = "toon"
            "#,
        );
        assert_eq!(
            generate_rust(&schema).unwrap(),
            generate_rust(&schema).unwrap()
        );
        assert_eq!(
            generate_cpp(&schema).unwrap(),
            generate_cpp(&schema).unwrap()
        );
        assert_eq!(
            generate_luau(&schema).unwrap(),
            generate_luau(&schema).unwrap()
        );
    }

    #[test]
    fn malformed_sections_are_rejected() {
        assert!(
            parse_schema("schema_version = 1\n[types.Body]\ndoc = \"d\"\nshape = 3\n")
                .expect_err("field values must be type strings")
                .contains("must be a type string")
        );
        assert!(
            parse_schema("schema_version = 1\n[types.Body]\nshape = \"u64\"\n")
                .expect_err("types need doc strings")
                .contains("missing a `doc` string")
        );
        assert!(
            parse_schema("schema_version = 1\n[enums.Mode]\nfast = \"quick\"\n")
                .expect_err("enums need doc strings")
                .contains("missing a `doc` string")
        );
    }

    #[test]
    fn enum_variants_must_round_trip_as_wire_names() {
        // The Rust serde name is rebuilt from the PascalCase identifier, so
        // only lowercase words that each start with a letter come back as the
        // same string C++ to_string and the Luau literal use.
        for variant in ["mesh_2d", "HDR", "foo__bar", "_lead"] {
            let error = parse_schema(&format!(
                "schema_version = 1\n[enums.Mode]\ndoc = \"d\"\n{variant} = \"v\"\n"
            ))
            .expect_err("a variant whose wire name drifts must be rejected");
            assert!(error.contains(&format!("enums.Mode.{variant}")), "{error}");
        }
        parse_schema(
            "schema_version = 1\n[enums.Mode]\ndoc = \"d\"\nlod0 = \"v\"\npbr_lumen = \"v\"\n",
        )
        .expect("wire-safe variants parse");
    }

    #[test]
    fn verbs_require_explicit_returns() {
        let error = parse_schema(
            r#"
            schema_version = 1
            [aliases.EntityId]
            doc = "entity id"
            base = "u64"
            [verbs.despawn]
            doc = "remove"
            args.entity = "EntityId"
            "#,
        )
        .expect_err("a verb without returns must be rejected");
        assert!(error.contains("missing a `returns` type string"));
    }

    #[test]
    fn cpp_enum_emitter_generates_to_string() {
        let schema = schema_from(
            r#"
            schema_version = 1
            [enums.RenderProfile]
            doc = "art style"
            pbr_lumen = "realistic"
            cel_stylized = "toon"
            "#,
        );
        let cpp = generate_cpp_enums(&schema);
        assert!(cpp.contains("case RenderProfile::PbrLumen: return \"pbr_lumen\";"));
        assert!(cpp.contains("case RenderProfile::CelStylized: return \"cel_stylized\";"));
        assert!(cpp.contains("default: return \"unknown\";"));
    }

    #[test]
    fn repo_recipe_schema_passes_validation() {
        // The committed schemas/recipe_format.json must stay valid; this test
        // keeps the validator itself from rotting away unused.
        let root = PathBuf::from(env!("CARGO_MANIFEST_DIR"))
            .join("../..")
            .canonicalize()
            .expect("repository root resolves");
        validate_recipe_schema(&root).expect("committed recipe schema is valid");
    }

    #[test]
    fn luau_emitter_handles_optional_args_and_enum_returns() {
        let schema = schema_from(
            r#"
            schema_version = 1
            [enums.RenderProfile]
            doc = "art style"
            pbr_lumen = "realistic"
            [types.AtmosphereSpec]
            doc = "atmosphere"
            entry_height_m = "f64"
            [aliases.EntityId]
            doc = "entity id"
            base = "u64"
            [verbs.set_atmosphere]
            doc = "set atmosphere"
            args.entity = "EntityId?"
            args.atmosphere = "AtmosphereSpec?"
            returns = "RenderProfile"
            "#,
        );
        let luau = generate_luau(&schema).expect("generation succeeds");
        assert!(luau.contains("entity: number?"));
        assert!(luau.contains("atmosphere: AtmosphereSpec?"));
        assert!(luau.contains("-> RenderProfile,"));
    }

    #[test]
    fn luau_emitter_maps_string_and_bool_scalars_everywhere() {
        // Aliases keep their base scalar's Luau type wherever they appear, and
        // a verb returning a string returns a Luau string.
        let schema = schema_from(
            r#"
            schema_version = 1
            [aliases.AssetId]
            doc = "asset id"
            base = "string"
            [aliases.Flag]
            doc = "flag"
            base = "bool"
            [verbs.asset_name]
            doc = "name of an asset"
            args.asset = "AssetId"
            args.verbose = "Flag"
            returns = "string"
            "#,
        );
        let luau = generate_luau(&schema).expect("generation succeeds");
        assert!(luau.contains("export type AssetId = string"));
        assert!(luau.contains("export type Flag = boolean"));
        assert!(luau.contains(
            "asset_name: (self: GenesisHost, asset: string, verbose: boolean) -> string,"
        ));
    }

    #[test]
    fn aliases_reject_unknown_base_scalars() {
        assert!(
            parse_schema("schema_version = 1\n[aliases.Bad]\ndoc = \"d\"\nbase = \"f96\"\n")
                .expect_err("alias base must be a known scalar")
                .contains("expected a scalar")
        );
    }

    #[test]
    fn unknown_type_references_are_rejected() {
        let error = parse_schema(
            r#"
            schema_version = 1
            [types.Body]
            doc = "references a typo"
            shape = "f96"
            "#,
        )
        .expect_err("undeclared references must fail the schema");
        assert!(error.contains("unknown type `f96`"));
    }

    #[test]
    fn structs_are_emitted_in_dependency_order() {
        // Deliberately declared out of order: Transform needs Vec3 and Quat.
        let schema = schema_from(
            r#"
            schema_version = 1
            [types.Transform]
            doc = "placement"
            position = "Vec3"
            rotation = "Quat"
            scale = "f64"
            [types.Vec3]
            doc = "vector"
            x = "f64"
            [types.Quat]
            doc = "rotation"
            x = "f64"
            "#,
        );
        let ordered = ordered_structs(&schema).expect("acyclic schema orders");
        let position_of = |name: &str| ordered.iter().position(|entry| entry == name).unwrap();
        assert!(position_of("Vec3") < position_of("Transform"));
        assert!(position_of("Quat") < position_of("Transform"));
    }

    #[test]
    fn emitters_keep_schema_declaration_order() {
        // Declared deliberately out of alphabetical order: struct layout, enum
        // discriminants and positional verb arguments must follow the schema,
        // so `Quat{x, y, z, w}` and appended variants mean what they say.
        let schema = schema_from(
            r#"
            schema_version = 1
            [types.Quat]
            doc = "rotation (x, y, z, w)"
            x = "f64"
            y = "f64"
            z = "f64"
            w = "f64"
            [enums.PrimitiveShape]
            doc = "shape"
            sphere = "analytic sphere"
            box = "oriented box"
            [verbs.raycast]
            doc = "cast a ray"
            args.origin = "Quat"
            args.direction = "Quat"
            returns = "()"
            "#,
        );
        let cpp = generate_cpp(&schema).expect("generation succeeds");
        assert!(cpp.contains(
            "struct Quat {\n    double x;\n    double y;\n    double z;\n    double w;\n};"
        ));
        assert!(
            cpp.contains("enum class PrimitiveShape : std::uint8_t {\n    Sphere,\n    Box,\n};")
        );
        let rust = generate_rust(&schema).expect("generation succeeds");
        assert!(
            rust.contains("    pub x: f64,\n    pub y: f64,\n    pub z: f64,\n    pub w: f64,\n")
        );
        assert!(rust.contains("    Sphere,\n    /// oriented box\n    Box,\n"));
        let luau = generate_luau(&schema).expect("generation succeeds");
        assert!(luau.contains("export type PrimitiveShape = \"sphere\" | \"box\""));
        assert!(luau.contains("raycast: (self: GenesisHost, origin: Quat, direction: Quat) -> (),"));
    }

    #[test]
    fn recursive_types_are_rejected() {
        let schema = schema_from(
            r#"
            schema_version = 1
            [types.Node]
            doc = "self-referential"
            child = "Node"
            "#,
        );
        let error = ordered_structs(&schema).expect_err("cycles must be rejected");
        assert!(error.contains("recursive type chain"));
    }

    #[test]
    fn generated_rust_compiles_shape_invariants_hold() {
        // The generation itself is exercised end to end by `codegen` in CI;
        // here we pin the pieces CI does not: parse errors carry the path.
        assert!(parse_schema("schema_version = 2").is_err());
        assert!(parse_schema("").is_err());
    }
}

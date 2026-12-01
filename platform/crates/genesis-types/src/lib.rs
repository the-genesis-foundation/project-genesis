//! Host API types for Project Genesis.
//!
//! Everything in [`generated`] is produced by `cargo xtask codegen` from
//! `schemas/host_api.toml`. Edit the schema, never the generated file; CI
//! fails when the two drift apart.

// Skipped by rustfmt: the generated file must stay byte-identical to what
// `cargo xtask codegen` emits, or the CI drift check fights the formatter.
#[rustfmt::skip]
pub mod generated;

pub use generated::*;

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn planet_spec_round_trips_through_json() {
        let spec = PlanetSpec {
            slug: "neo-tokyo".to_string(),
            seed: 8849201948271,
            radius_km: 10.0,
            gravity_g: 0.92,
            sea_level_m: 0.0,
            render_profile: RenderProfile::PbrLumen,
            atmosphere: Some(AtmosphereSpec {
                entry_height_m: 3200.0,
                cloud_bottom_m: 650.0,
                cloud_top_m: 1150.0,
                max_low_alt_speed_mps: 180.0,
            }),
        };

        let json = serde_json::to_string(&spec).expect("serialize PlanetSpec");
        let parsed: PlanetSpec = serde_json::from_str(&json).expect("deserialize PlanetSpec");
        assert_eq!(parsed, spec);
    }

    #[test]
    fn optional_fields_default_when_absent() {
        let json = r#"{
            "slug": "kart-moon",
            "seed": 42,
            "radius_km": 8.0,
            "gravity_g": 0.31,
            "sea_level_m": 0.0,
            "render_profile": "cel_stylized"
        }"#;
        let parsed: PlanetSpec =
            serde_json::from_str(json).expect("deserialize without atmosphere");
        assert_eq!(parsed.render_profile, RenderProfile::CelStylized);
        assert!(parsed.atmosphere.is_none());
    }

    #[test]
    fn unknown_render_profile_is_rejected() {
        // A bare JSON string is the enum's wire form; an object would fail
        // for the wrong reason even with a valid variant inside it.
        let known: RenderProfile =
            serde_json::from_str(r#""pbr_lumen""#).expect("declared variant parses");
        assert_eq!(known, RenderProfile::PbrLumen);
        let unknown: Result<RenderProfile, _> = serde_json::from_str(r#""watercolor""#);
        assert!(unknown.is_err(), "only schema-declared variants must parse");
    }

    #[test]
    fn body_spec_deserializes_from_agent_json() {
        // What an MCP or CLI agent sends over the wire for one primitive.
        let json = r#"{
            "name": "hull-plate",
            "shape": "box",
            "transform": {
                "position": { "x": 0.0, "y": 0.0, "z": 0.0 },
                "rotation": { "x": 0.0, "y": 0.0, "z": 0.0, "w": 1.0 },
                "scale": 1.0
            },
            "mass_kg": 1200.0
        }"#;
        let body: BodySpec = serde_json::from_str(json).expect("deserialize BodySpec");
        assert_eq!(body.shape, PrimitiveShape::Box);
        assert_eq!(body.mass_kg, 1200.0);
        assert_eq!(body.friction, None);
    }
}

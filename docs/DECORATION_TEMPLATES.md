# GeoDecor Studio decoration templates

GeoDecor templates use JSON schema version 1. The schema is defined in
[\`decoration-template.schema.json\`](decoration-template.schema.json), and a sample
is available at [\`examples/templates/neon-city.json\`](../examples/templates/neon-city.json).

## What a template stores

- A name and schema version.
- An analyzed theme profile: optional RGB palette, background/ground texture IDs,
  density and atmosphere labels, color-channel usage, and analysis confidence notes.
- Decoration settings: block set, visual style, intensity, and glow toggle.
- A catalog of Geometry Dash object IDs with placement offsets, clearance radius,
  glow requirement, category, and an optional relative PNG reference.

## Safety and portability rules

- JSON imports are limited to 1 MiB.
- A template can contain at most 256 decoration assets.
- Object IDs must be positive and unique within the template.
- Placement offsets and clearance values are range-checked before use.
- PNG references must be relative paths ending in \`.png\`; absolute paths and
  parent-directory traversal are rejected.
- A PNG is a visual/reference asset only. It does not define a Geometry Dash
  object ID and does not itself create an in-game object.

## Runtime integration status

The Geode MATjson adapter parses and serializes the versioned document. File-picker
UI, copying imported PNG files into a managed asset directory, and user-facing
save/load controls are the next integration milestone. Template import does not
apply decorations to a level.

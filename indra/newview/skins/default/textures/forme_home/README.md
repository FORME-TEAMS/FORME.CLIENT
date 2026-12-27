# FORME login artwork provenance archive

The original `source_*.webp` files in this directory are retained only as
provenance/reference material from the supplied HTML documents. They are not
runtime textures and are not processed into client bundles.

The authenticated Home/Dashboard was removed from FORME.CLIENT. Its hero,
card atlas, dashboard texture aliases, and generated display crops have been
deleted. The current login screen uses only these committed images:

- `approved_login_backdrop.png`
- `approved_login_portrait.png`
- `approved_logo.png`

Runtime preparation is intentionally limited to the native Lucide icon atlas
in `forme_ui/ForMe_Lucide_Icons.png`; see
`scripts/forme_prepare_artwork.py`.

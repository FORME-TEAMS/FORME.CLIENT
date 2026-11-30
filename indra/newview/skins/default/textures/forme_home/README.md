# ForMe World — source artwork provenance

The `source_*.webp` files in this directory are the original images extracted
byte-for-byte from the supplied `main(1).html` and `login.html` reference
documents. Their Git blob SHA-1 values are recorded in
`tests/forme/check_html_reference_assets.py`; that test detects accidental
replacement, recompression, or modification of the originals.

## Original image mapping

| HTML source | Repository asset | Intended visual role |
|---|---|---|
| main(1).html image 1 | source_city.webp | Main city panorama |
| main(1).html image 2 | source_portrait.webp | Main character portrait |
| main(1).html image 3 | source_event.webp | Event artwork |
| main(1).html image 4 | source_explore.webp | Explore card |
| main(1).html image 5 | source_social.webp | Social card |
| main(1).html image 6 | source_create.webp | Create card |
| main(1).html image 7 | source_progress.webp | Progress card |
| main(1).html image 8 | source_earn.webp | Earn card |
| main(1).html image 9 | source_news_city.webp | Riverside news thumbnail |
| main(1).html image 10 | source_news_home.webp | Housing news thumbnail |
| login.html image 1 | source_login_backdrop.webp | Login background |
| login.html image 2 | source_login_portrait.webp | Masked foreground login portrait |

All main-page WebP assets are 900×540 except the portrait (824×1188).
The login background is 2576×640 and its portrait is 1215×1270.

## Runtime integration status

The original WebP files remain unchanged. The build preparation script
`scripts/forme_prepare_artwork.py` generates twelve lossless source PNGs and
eleven deterministic CSS-matched display derivatives under
`forme_home/generated/`. It verifies decoded RGBA pixels and dimensions for
the source PNGs, and re-renders each crop/mask/overlay to verify every display
derivative. The generated PNGs are recreated during client configuration and
are not committed.

The display derivatives reproduce the source CSS behavior that XUI image
controls do not provide themselves: city fade mask, character crop and fade,
centered `background-size:cover` crops for feature/event/news images, and the
left-anchored, darkened cover crop for the login background.

The native launcher in `xui/en/panel_forme_login.xml` now uses the generated
city, masked portrait, feature-card, event, and news display crops via distinct
`ForMe_Reference_*` texture names. Its 2048×1148 composition follows the
source JavaScript's uniform `clientWidth / 2048` scale.

The login background uses `ForMe_Reference_Login_Backdrop` and the masked
foreground uses `ForMe_Reference_Login_Portrait`; both are shown only while
the native credential panel is active. The background derivative reproduces
the centered cover crop and dark gradient; the portrait derivative reproduces
the left-anchored full-height image and horizontal fade mask.

The approved native UI keeps controls as XUI widgets; images are textures, not
a flattened page screenshot. Geometry contracts cover the launcher and login
stage, but a full client build, runtime screenshot, and pixel-difference review
are still required before visual acceptance.

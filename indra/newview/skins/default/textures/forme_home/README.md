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
| login.html image 2 | source_login_portrait.webp | Login character portrait |

All main-page WebP assets are 900×540 except the portrait (824×1188).
The login background is 2576×640 and its portrait is 1215×1270.

## Runtime integration status

The originals are preserved unchanged. They are **not yet the active XUI textures**:
the current texture registry still points at the earlier JPEG hero and atlas.
The viewer texture loader in this branch does not currently consume WebP files.
Do not silently substitute those JPEGs/atlas for the reference artwork during
visual acceptance. A lossless conversion to a viewer-supported format (or native
WebP decoder support) and explicit XUI texture remapping remain required.

The approved native UI must keep controls as XUI widgets; images are textures,
not a flattened page screenshot. The reference home composition is a 2048×1148
design canvas and must be reproduced with its five feature cards and three lower
panels. Login must be checked against the separate `login.html` reference.

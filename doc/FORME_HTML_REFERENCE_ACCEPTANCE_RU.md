# ForMe HTML reference — native visual acceptance audit

Status: **not visually accepted**. The supplied HTML is the source of truth. This
file records source measurements and the concrete remaining integration work;
it does not certify the current XUI output.

## Reference files

- Main page: `main(1).html`, fixed design canvas **2048×1148**.
- Login page: `login.html`, viewport-based full-screen layout.
- The 12 embedded WebP payloads are preserved byte-for-byte in
  `indra/newview/skins/default/textures/forme_home/source_*.webp`.
- `tests/forme/check_html_reference_assets.py` checks the Git blob hashes of
  all 12 payloads. A lossy recompression or byte change fails the test.

## Main page source measurements

The main page CSS defines:

- City panorama: `left:1060; top:0; width:988; height:395`.
- Character portrait: `left:0; top:0; width:440; height:1148`.
- Feature cards: `top:508; height:222`, with (left,width):
  `(203,343)`, `(568,339)`, `(929,343)`, `(1294,345)`, `(1661,358)`.
- Lower panels: `top:763; height:380`, with (left,width):
  event `(72,736)`, news `(832,619)`, quick access `(1475,551)`.
- Event artwork: `left:21; top:62; width:693; height:264` inside the event
  panel.
- News thumbnails: `166×124` source CSS pixels.

The source JavaScript uses one uniform scale, `k=clientWidth/2048`, rather
than independent X/Y scaling. At 1672 px wide, `k=0.81640625` and the design
canvas is 937.25 px high; the remaining viewport height is not stretched. Derive
both axes from this same factor and do not independently re-space cards.

## Login page source measurements

- Background artwork is the first WebP payload: **2576×640**.
- Foreground character artwork is the second WebP payload: **1215×1270**.
- The source CSS layers the background and character separately; do not flatten
  them into a single page screenshot.
- The login card is a real translucent form panel. Username, password, remember
  checkbox, password visibility toggle, sign-in and create-account actions must
  remain native controls.

## Verified runtime blocker

The viewer's `indra/llimage/llimage.cpp` currently registers JPEG, PNG and
JPEG2000 codecs, but not WebP. Directly changing XUI texture paths to
`source_*.webp` would therefore not make the images render. The original WebP
files must remain the immutable masters; add a supported lossless conversion
pipeline (prefer PNG) or add and package a WebP decoder before remapping active
texture aliases.

Current `textures.xml` aliases for `ForMe_Home_*` still point at
`cards_atlas.jpg`; `ForMe_Home_Hero` still points at `home_hero.jpg`, and
the login background still uses `forme_azure_coast.jpg`. Those are not the
supplied HTML artwork and must not be used for final visual acceptance.

## Remaining implementation / acceptance checklist

- [ ] Provide lossless, viewer-readable textures derived from the 12 original
      WebP payloads, with a reproducible conversion command and integrity test.
- [ ] Register each image as its own texture; remove atlas aliases from the
      accepted main/login views.
- [ ] Layer the main city and character separately, matching source coordinates,
      crop, opacity, masks and z-order.
- [ ] Match all five feature-card bounds and all three lower-panel bounds to the
      scaled source measurements above.
- [ ] Rebuild the login background and foreground character as separate layers;
      match the source login-card geometry, typography, field spacing, buttons,
      gradients, transparency, borders and shadows.
- [ ] Keep all controls native XUI/C++; no WebView and no flattened screenshot.
- [ ] Build and launch the viewer at the target resolution; capture both screens.
- [ ] Compare captures against browser renders of the two exact HTML files at the
      same viewport and device scale; record overlays/difference images.
- [ ] Verify login, password visibility, remember options and account creation
      remain functional.
- [ ] Keep PR Draft until both screenshots pass visual review and the full viewer
      build/runtime checks succeed.

## Artwork pipeline implementation update

The build now has a lossless conversion path:

- `scripts/forme_prepare_artwork.py` converts all 12 immutable WebP masters to
  individual PNGs under `forme_home/generated/`.
- It compares decoded RGBA pixels and dimensions after each write; `--check`
  verifies the generated outputs without rewriting them.
- `Pillow>=10,<13` is part of the Python build requirements.
- `scripts/forme_client.py configure` prepares and verifies the PNGs before
  CMake configuration. The macOS workflow runs the same preparation check.
- Generated PNGs are ignored by Git and recreated from the tracked WebP masters.

The generated images are registered under separate `ForMe_Reference_*`
texture names. Existing production aliases are deliberately not switched yet:
the XUI geometry and portrait layering still need to be matched to the HTML
reference first. This avoids stretching the source photographs into the current
placeholder rectangles and falsely calling that a completed visual match.

## Native launcher geometry update

The public two-stage startup launcher in `xui/en/panel_forme_login.xml` now
uses the HTML source composition rather than the earlier invented hero/stats
layout. At the 1672 px target width, the source JavaScript's uniform scale is
`k=0.81640625`; XUI integer bounds approximate that same factor:

- City: (865, 0), 807×322; portrait: (0, 0), 359×937.
- Five feature cards: top 415, height 181; X/width pairs
  (166,280), (464,277), (759,280), (1056,282), (1356,292).
- Lower event/news/quick panels: (59,623,601,310),
  (679,623,505,310), (1204,623,450,310).
- Event artwork: (17,51), 566×216; news thumbnails: 136×101.

The launcher now consumes the individually generated reference PNG textures
(city, portrait, five feature artworks, event, and two news images). The
Russian locale overlay has been updated to remove demo-only copy. The native
credential form, login callbacks, and login stage visibility code were not
changed.

A geometry-and-texture contract was added to
`tests/forme/check_login_dashboard.py`. The source CSS additionally defines
feature-card overlays, icon badges, rounded borders and shadows; XUI approximates
the image dimming and rounded native panels, but a launched-client screenshot
and pixel-difference review are still required before visual acceptance.

## Image fitting and launcher content pass

The XUI texture pipeline now also reproduces the source CSS image-fitting rules.
It generates deterministic viewport-sized derivatives for the city fade mask,
the 60%-positioned character crop and right fade, five centered feature-card
cover crops, the event cover crop, two news-thumbnail cover crops, and the
left-anchored darkened login-background cover crop. The source WebP masters and
their exact lossless PNG conversions remain unchanged.

The launcher hero now uses the HTML source positions for the brand, heading,
lead and both primary actions. The second action opens the same native login
stage so the user can choose the server in the existing grid selector. Feature
cards now have icon badges and source-aligned text. Event/news/quick-access
panels have their own native XUI children; quick-access tiles are deliberately
presentational until their destinations can be wired to the authenticated
workspace router. The news copy is neutral rather than showing the old
reference dates as if they were current.

The login stage also exposes the existing `server_combo` inside the credential
card rather than leaving it at the former hidden 1×1 layout. Its existing
`onSelectServer` callback and grid-manager behavior are retained; the
"Выбрать сервер" launcher action opens this stage. In SINGLEGRID builds the
existing C++ policy still disables the selector.

The login card now uses the reference's 570 px desktop width and 38 px
horizontal inset at the 1672 px target viewport. Native server and start-location
controls remain inside that same card; their vertical layout is extended only
where needed to preserve the existing native login options.

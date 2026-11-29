# ForMe World home demo artwork

These are bundled, generated placeholder assets for the in-client home dashboard.

- `home_hero.jpg`: panoramic hero artwork with the ForMe avatar and neon waterfront city.
- `cards_atlas.jpg`: 3 × 3 atlas (402 × 225 px; each cell is 134 × 75 px) for the five feature cards, spring event, and two news thumbnails.

The named atlas clips are registered in `../textures.xml`. Keep the texture names stable when replacing the images so the XUI layout does not need to change.

All copy and dates shown with these images are demo content. Before release, replace the static artwork and demo copy with media and metadata supplied by the configured ForMe content sources. Do not treat these generated images or the displayed event/news details as live world content.

Atlas cell registration in `textures.xml` (134 × 75 px per cell, top-to-bottom rows):

- Top row: Explore, Connect, Create
- Middle row: Progress, Earn, Spring event
- Bottom row: Riverside news, Housing news, reserved

The same atlas is used by the login launcher and embedded workspace feature cards. The coast background remains a separate full-screen texture.

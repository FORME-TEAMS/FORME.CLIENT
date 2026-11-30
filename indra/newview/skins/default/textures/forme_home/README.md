# ForMe World home demo artwork

These are bundled, generated placeholder assets for the in-client home dashboard.

- home_hero.jpg: panoramic hero artwork with the ForMe avatar and neon waterfront city.
- cards_atlas.jpg: 3 x 3 atlas (402 x 225 px; each cell is 134 x 75 px) for the five feature cards, spring event, and two news thumbnails.

The named atlas clips are registered in ../textures.xml. Keep the texture names stable when replacing the images so the XUI layout does not need to change.

The source_*.webp files are retained as reference exports from the supplied HTML. The current viewer image loader does not register WebP as a supported texture format, so the active XUI continues to use the bundled JPEG hero and atlas until these originals are converted to a supported format.

All copy and dates shown with these images are demo content. Do not treat the displayed event/news details as live world content.

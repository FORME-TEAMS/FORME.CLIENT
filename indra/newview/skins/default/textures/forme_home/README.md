# ForMe World home and login artwork

The source_*.webp files are the original image assets embedded in the supplied main(1).html and login.html references. They are bundled locally and loaded through native viewer texture registrations; no remote image requests or HTML runtime are used.

- source_city.webp: launcher city panorama.
- source_portrait.webp: launcher foreground portrait.
- source_event.webp: event artwork.
- source_explore.webp, source_social.webp, source_create.webp, source_progress.webp, source_earn.webp: five feature-card images.
- source_news_city.webp and source_news_home.webp: news thumbnails.
- source_login_backdrop.webp and source_login_portrait.webp: login backdrop and foreground portrait.

The earlier home_hero.jpg and cards_atlas.jpg assets remain in the tree for compatibility with existing surfaces. Named ForMe_Home_* and Forme_Home_* registrations now point to the corresponding original standalone assets.

Static event/news copy is illustrative demo content and is labelled as such in the launcher. Do not treat it as live world content. Live counts remain neutral placeholders until a real provider is connected.

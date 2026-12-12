# ForMe World Launcher and updates

Temporary portal URL for the current grid:

    http://185.173.93.200:8002/web

The native launcher uses the grid's loginpage setting for the portal address. The content API is served separately at:

    http://185.173.93.200:8002/api/web/launcher/content

This is a temporary HTTP endpoint for launcher news and events only. Do not configure it as the binary update feed.

The launcher home page is the native pre-login shell in FSPanelLogin. It remains in the existing viewer process, so the existing credential handling, login protocol, and in-world client are not replaced.

## Home content

On opening the launcher, the client requests:

    GET {origin-of-grid-login-page}/api/web/launcher/content

The response is public JSON with news and events arrays. The server-side schema and example are documented in the server repository's doc/FOR-ME-LAUNCHER.md.

The launcher displays the first published event and up to two news items. When the server has no content or cannot be reached, the UI shows an explicit empty state rather than invented posts. External links are not executed from this data.

## Update checks

The VVM check is started automatically in release builds unless CmdLineSkipUpdater is set or the process is non-interactive. Developer builds can invoke the manual launcher action. The secondary launcher action also allows a manual check. It uses the grid's update_query_url_base setting; no update check occurs when that setting is empty.

Configure the grid entry in app_settings/grids.xml (or the grid definition supplied by deployment) only after an HTTPS update endpoint is available:

    <key>update_query_url_base</key>
    <string>https://YOUR_PUBLIC_HOST/api/web/update</string>

Use HTTPS for the VVM endpoint, the Velopack feed, and every package URL. The matching server configuration is documented in FOR-ME-LAUNCHER.md in the server repository.

## Build with Velopack

The existing C++ Velopack integration is compiled only when USE_VELOPACK is enabled. The project helper now exposes this as an explicit option for Windows and macOS:

    python scripts/forme_client.py configure --velopack --grid-url https://YOUR_PUBLIC_HOST/
    python scripts/forme_client.py build

Without --velopack, the viewer can query VVM and expose the human-facing installer URL, but it will not download/apply Velopack packages itself.

The local helper intentionally configures --no-package. Production releases still need the signed Velopack packaging and feed-publishing stage. Publish the release feed generated from the same signed build before setting its velopack_url in the server VVM configuration.

## What this change does not do

- It does not create a second standalone executable outside the existing native viewer launcher shell.
- It does not invent news, events, release versions, download URLs, or signing credentials.
- It does not publish binaries or a Velopack feed. Those are release-pipeline/deployment responsibilities.

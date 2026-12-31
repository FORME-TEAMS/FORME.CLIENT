# FORME.CLIENT — Native C++ UI Runtime Integration Audit 3.0

**Date:** 2026-12-31  
**Branch:** `fix/forme-ui-visual-acceptance`  
**Scope:** static source audit only; no build or runtime acceptance claimed.

## Executive result

The native `FORMEUI` foundation is compiled into `llui`, but it is not yet a production UI runtime. The current login path still opens `FSPanelLogin`. The renderer and manager are implemented as standalone components, but the audited viewer render/input lifecycle does not instantiate, own, draw, resize, or route input to them.

**Disposition:** C-001 Login/auth/session UI bridge = PARTIAL; C-002 Native C++ UI framework = PARTIAL. Keep the foundation; do not mark it DONE or VERIFIED.

## Source evidence (branch snapshot)

| Area | File / symbol | Evidence |
|---|---|---|
| Build inclusion | `indra/llui/CMakeLists.txt` | `formeui_core.cpp`, `formeui_login.cpp` and headers are listed in `llui`. Blob: `190119eed621812444e561e34d39a6ee76568086`. |
| UI tree and renderer | `indra/llui/formeui_core.h/.cpp` | Element tree, layout, hit testing, focus, text editing and LLRender drawing exist. Blobs: `241d892e855aa8514d11fb7f963074ceb92f6953`, `b75b6bb98e49c4af9cf414040a0cdf66d363014a`. |
| Login presentation | `indra/llui/formeui_login.h/.cpp` | LoginScreen builds controls and exposes character/edit/navigation/pointer handlers; it does not itself own the production viewer lifecycle. Blobs: `a0e7fe1972aa2e4733c18f0ddee705b60e44b760`, `a0d72003e32ae10bc77c34a36568568e74c5bbd2`. |
| Production login route | `indra/newview/llstartup.cpp::login_show` | Calls `FSPanelLogin::show(..., login_callback, NULL)`; no `FORMEUI` invocation in this route. Blob: `3c1bb5b348aa42011fe9fd5fcb2da258db21297e`. |
| Viewer 2D render pass | `indra/newview/llviewerdisplay.cpp::render_ui_2d` | Existing 2D overlay pass calls `gViewerWindow->draw()`; no FORMEUI renderer call in the audited function. Blob: `f1d8dd0ca7e9fd6a9ca36ce2b1063f561d7e2489`. |
| Viewer input/resize | `indra/newview/llviewerwindow.cpp/.h` | Existing mouse, translated-key, Unicode-char and resize handlers route to viewer input; no FORMEUI manager dispatch found in audited handlers. Blobs: `727c1d15606a9755ce4b6dc8312893cab8ba8b9e`, `40a086281a6d928f4c4dc9f8f5a96ff369723a32`. |

## Missing production integration

1. **Ownership/lifetime:** a viewer-owned FORMEUI runtime/controller with explicit initialization, shutdown and login/world mode transitions.
2. **Rendering:** a defined overlay integration point in the 2D pass, with viewport dimensions, UI scale, clipping and graphics-state isolation. Avoid drawing twice when the viewer renders tiled/snapshot output.
3. **Input routing:** pointer coordinates translated to the same scaled coordinate space as layout; mouse capture, focus, keyboard, Unicode text, Tab/Enter/Escape, clipboard and IME behavior; prevent events leaking to world camera/tools while native UI owns them.
4. **Resize/DPI:** update viewport and relayout on window resize, UI scale and display changes.
5. **Login/auth bridge:** adapt existing credential/session and callback lifecycle without changing authentication semantics; preserve remember-password behavior, saved credentials, validation, errors, reconnect and quit.
6. **Accessibility/localization:** translated strings, screen-reader/accessibility hooks, focus order, contrast and keyboard-only operation.
7. **Tests:** unit tests for tree/layout/input/text plus integration tests for login failure/retry, focus, resize/DPI, clipboard, password secrecy and transition to world.
8. **Runtime evidence:** real client screenshot/video and logs from supported platforms; no synthetic image or concept render counts as acceptance.

## Safe implementation order

- **NUI-01 — Lifecycle adapter:** define a single owner and lifecycle contract; do not replace the login window yet.
- **NUI-02 — Render/input bridge:** integrate overlay and input routing behind a disabled-by-default feature gate; prove no regression to world camera, existing UI or snapshots.
- **NUI-03 — Login parity:** connect credentials/auth/session callbacks and preserve all current login behavior; keep a rollback route until parity is proven.
- **NUI-04 — Runtime acceptance:** platform builds and login/reconnect/resize/input/accessibility regression; only then switch production login route.
- **NUI-05 — Approved screen migration:** migrate approved screens in vertical slices; preserve avatar editor, social, inventory, creator tools, resource loading, FORME Shop and all Marketplace infrastructure.

## Explicit non-actions

- No XUI/XML bulk deletion.
- No changes to Marketplace/FORME Shop.
- No changes to avatar editor, social, inventory, creator tools, resource loading or world runtime.
- No production login switch before parity and runtime acceptance.
- No claim of build/test/runtime verification in this audit.

## Definition of done

C-001/C-002 may become DONE only after implementation and review; VERIFIED additionally requires supported-platform build, focused automated regression and actual login-to-world runtime evidence with commit SHA. Update the component register, current status and inventory in the same functional work package.

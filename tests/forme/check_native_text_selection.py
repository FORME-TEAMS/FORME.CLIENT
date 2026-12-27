# Copyright (C) 2026 ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Verify the native text-selection model is wired to login input and rendering."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
CORE_H = (ROOT / "indra/llui/formeui_core.h").read_text()
LOGIN_CPP = (ROOT / "indra/llui/formeui_login.cpp").read_text()
LOGIN_BRIDGE = (ROOT / "indra/newview/fspanellogin.cpp").read_text()
CORE_CPP = (ROOT / "indra/llui/formeui_core.cpp").read_text()
LOGIN_H = (ROOT / "indra/llui/formeui_login.h").read_text()
LOGIN_CPP = (ROOT / "indra/llui/formeui_login.cpp").read_text()
LOGIN_BRIDGE = (ROOT / "indra/newview/fspanellogin.cpp").read_text()
TEXT_TEST = (ROOT / "tests/forme/ui_text_test.cpp").read_text()
TEXT_H = (ROOT / "indra/llui/formeui_text.h").read_text()

for api in ("setSelection(", "selectionStart()", "selectionEnd()",
            "hasSelection()", "eraseSelection()"):
    assert api in CORE_H, api

for behavior in ("bool Element::eraseSelection()", "mValue.erase(start, selectionEnd() - start)",
                 "element.hasSelection()", "drawRoundedRect({visibleSelectionLeft", "visibleSelectionRight - visibleSelectionLeft",
                 "mPressed->setSelection(mPressed->selectionAnchor(), caret)",
                 "value.erase(caret, edited->selectionEnd() - caret)"):
    assert behavior in CORE_CPP, behavior

for method in ("handleArrowLeft(bool extendSelection)",
               "handleArrowRight(bool extendSelection)",
               "handleHome(bool extendSelection)", "handleEnd(bool extendSelection)"):
    assert method in LOGIN_CPP, method
    assert method.replace("(bool extendSelection)", "(bool extendSelection = false)") in LOGIN_H, method

bridge_lines = LOGIN_BRIDGE.splitlines()
for key in ("KEY_LEFT", "KEY_RIGHT", "KEY_HOME", "KEY_END"):
    index = next(i for i, line in enumerate(bridge_lines) if f"case {key}:" in line)
    block = "\\n".join(bridge_lines[index:index + 5])
    assert "MASK_SHIFT" in block, block

for scenario in ("reverseSelection", "forwardSelection", "snappedSelection", "emptySelection"):
    assert scenario in TEXT_TEST, scenario

for api in ("selectAll()", "copyFocusedSelection(", "eraseFocusedSelection()"):
    assert api in CORE_H, api

for behavior in ("bool Manager::selectAll()", "bool Manager::copyFocusedSelection(",
                 "mFocused->secure()", "bool LoginScreen::handleCut()",
                 "bool LoginScreen::handlePaste("):
    assert behavior in CORE_CPP + LOGIN_CPP, behavior

for shortcut in ("case 'A':", "case 'C':", "case 'X':", "case 'V':",
                 "LLClipboard::instance().copyToClipboard",
                 "LLClipboard::instance().pasteFromClipboard",
                 "utf8str_to_wstring", "wstring_to_utf8str"):
    assert shortcut in LOGIN_BRIDGE, shortcut

for scroll_behavior in ("std::size_t displayStart = 0",
                        "const std::string visibleText = shown.substr(displayStart)",
                        "const F32 scrollWidth = std::max(0.f",
                        "mPressed->setSelection(mPressed->selectionAnchor(), caret)"):
    assert scroll_behavior in CORE_CPP, scroll_behavior

for word_navigation in ("previousWordBoundary", "nextWordBoundary",
                        "bool Element::moveCaretByWord",
                        "bool Manager::moveCaretByWord",
                        "case KEY_LEFT:", "case KEY_RIGHT:",
                        "handleWordLeft", "handleWordRight"):
    assert word_navigation in CORE_CPP + CORE_H + LOGIN_CPP + LOGIN_BRIDGE + TEXT_H, word_navigation

for word_editing in ("bool Element::eraseWordBackward()",
                     "bool Element::eraseWordForward()",
                     "bool Manager::deleteWord(int direction)",
                     "handleWordBackspace", "handleWordDelete"):
    assert word_editing in CORE_CPP + CORE_H + LOGIN_CPP + LOGIN_BRIDGE, word_editing

print("PASS native text editing: Unicode selection, clipboard, secure fields, horizontal scroll, pointer selection and word navigation and word deletion")

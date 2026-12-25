#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Verify the three native nested Preferences tab rows without running the viewer."""
from pathlib import Path
import hashlib
import json
import re
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
BASE = ROOT / "indra/newview/skins/default"
XUI = BASE / "xui"
contract = json.loads((ROOT / "tests/forme/ui_functions_contract.json").read_text())
floater = ET.parse(XUI / "en/floater_preferences.xml").getroot()
core = floater.find("./tab_container[@name='pref core']")
widget = ET.parse(XUI / "en/widgets/tab_container.xml").getroot()
textures = {node.get("name"): node.get("file_name")
            for node in ET.parse(BASE / "textures/textures.xml").getroot()}
settings = ET.parse(ROOT / "indra/newview/app_settings/settings.xml").getroot().find("map")
def setting_int(name):
    for index, key in enumerate(settings):
        if key.tag == "key" and key.text == name:
            values = settings[index + 1]
            return next(int(values[i + 1].text) for i, subkey in enumerate(values)
                        if subkey.tag == "key" and subkey.text == "Value")
    raise AssertionError(name)


hpad = setting_int("UITabCntrTabHPad")
border = int(re.search(r"LLPANEL_BORDER_WIDTH\s*=\s*(\d+)",
                       (ROOT / "indra/llui/llpanel.h").read_text())[1])
cpp = (ROOT / "indra/llui/lltabcontainer.cpp").read_text()
assert "button_width >= 88" in cpp
assert "tuple->mButton->setUseEllipses(mUseTabEllipses)" in cpp
assert "tuple->mButton->setToolTip(tuple->mButton->getLabelSelected())" in cpp
for tag in ("first_tab", "middle_tab", "last_tab"):
    for state, image in (("unselected", "Button.png"), ("selected", "Accent.png")):
        alias = widget.find(tag).get("tab_top_image_" + state)
        assert textures[alias] == "forme_round/" + image

groups = {
    "chat": ("chat", ("ChatVisuals", "ChatWindows", "ChatTyping", "ChatNotices",
                      "ChatRadar", "ChatKeywordAlerts", "tab-CmdLine")),
    "UI": ("ui", ("UI Prefs Panel", "ui-2d-overlay", "UI-interface-top-bars",
                  "UI-interface-windows-tab", "UI-toasts-tab", "UI-font-tab")),
    "firestorm": ("firestorm", ("tab-extras", "ProtectionTab", "firestorm_avatar",
                               "BuildTab", "BuildTab2", "BuildTabScriptEditor", "UploadsTab")),
}
for suffix, (category, names) in groups.items():
    filename = f"panel_preferences_{suffix}.xml"
    assert core.find(f"./panel[@name='{category}'][@filename='{filename}']") is not None
    root = ET.parse(XUI / "en" / filename).getroot()
    scroll = root.find("./scroll_container[@name='compact_preferences_scroll']")
    body = scroll.find("./panel[@name='compact_preferences_body']")
    tabs = body.find("./tab_container[@name='tabs']")
    assert tuple(tab.get("name") for tab in tabs) == names
    assert (scroll.get("width"), scroll.get("height"), scroll.get("follows")) == ("620", "432", "all")
    assert (body.get("width"), body.get("height")) == ("540", "487")
    assert tabs.get("tab_min_width") == tabs.get("tab_max_width") == "74"
    assert tabs.get("tab_height") == "28" and tabs.get("tab_position") == "top"
    assert tabs.get("use_ellipses") == "true" and tabs.get("hide_scroll_arrows") == "false"
    assert tabs.get("halign") == "center" and tabs.get("font.size") == "Small"
    assert int(tabs.get("tab_max_width")) < 88  # avoid mixed icon/text tabs in ForMe
    room = int(body.get("width")) + int(tabs.get("right")) - int(tabs.get("left"))
    assert len(names) * int(tabs.get("tab_max_width")) <= room - 2 * (border + hpad)
    # Increase the scroll body by exactly the difference in tab height;
    # all original panel content keeps its vertical budget.
    assert int(body.get("height")) - int(tabs.get("tab_height")) == 480 - int(widget.get("tab_height"))

    # Verify the existing semantic contract for the complete native panel.
    def semantic_nodes(node):
        if node.get("name", "").startswith("workspace_"):
            return []
        children = [row for child in node for row in semantic_nodes(child)]
        if node.get("name") == "item_scroll_container" or node.get("name", "").startswith("forme_layout_"):
            return children
        if node.get("name", "").startswith("forme_"):
            return []
        own = (node.tag, {key: value for key, value in node.attrib.items()
                          if key in contract["attributes"]})
        return [own] + children

    rows = semantic_nodes(root)
    rows.sort(key=lambda row: json.dumps(row, sort_keys=True, ensure_ascii=False))
    actual = hashlib.sha256(json.dumps(rows, sort_keys=True, ensure_ascii=False).encode()).hexdigest()
    assert actual == contract["resources"][filename], filename

    locale = ET.parse(XUI / "ru" / filename).getroot()
    localized_tabs = locale.find(".//tab_container[@name='tabs']")
    assert tuple(tab.get("name") for tab in localized_tabs) == names
    assert all(tab.get("label") for tab in localized_tabs)
    if suffix == "firestorm":
        assert localized_tabs.find("./panel[@name='BuildTabScriptEditor']").get("label") == "Скрипты"

print("PASS nested native Preferences: 20 tabs, 3 control contracts, 3 locale rows, width and vertical budgets")

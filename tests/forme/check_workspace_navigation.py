#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Validate the embedded ForMe workspace shell and its native route contract."""
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
XUI = ROOT / "indra/newview/skins/default/xui/en"

main = ET.parse(XUI / "main_view.xml").getroot()
host = main.find("./panel[@name='workspace_content_host']")
assert host is not None, "workspace content host is missing"
assert host.get("visible") == "false", "workspace must not cover startup/login"
home = host.find("./panel[@name='workspace_home_page']")
assert home is not None and home.get("filename") == "panel_forme_home_page.xml"
topbar = main.find("./panel[@name='forme_workspace_topbar']")
sidebar = main.find("./panel[@name='forme_workspace_sidebar']")
assert topbar is not None and topbar.get("visible") == "false"
assert sidebar is not None and sidebar.get("visible") == "false"
assert main.find(".//*[@name='world_view_rect']") is not None
hud = main.find("./panel[@name='forme_inworld_hud']")
assert hud is not None and hud.get("filename") == "panel_forme_inworld_hud.xml"
hud_xml = ET.parse(XUI / "panel_forme_inworld_hud.xml").getroot()
assert hud_xml.get("name") == "forme_inworld_hud"
assert hud_xml.find(".//*[@name='forme_hud_chat_history']") is not None
assert hud_xml.find(".//*[@name='forme_hud_action_dock']") is not None
map_action = hud_xml.find(".//*[@name='forme_hud_map']/button.commit_callback")
people_action = hud_xml.find(".//*[@name='forme_hud_people']/button.commit_callback")
assert map_action is not None and map_action.get("parameter") == "worldmap"
assert people_action is not None and people_action.get("parameter") == "floater_people"
action_dock = hud_xml.find(".//*[@name='forme_hud_action_dock']")
assert action_dock is not None and action_dock.get("left") == "232"
assert action_dock.get("right") == "-232" and action_dock.get("follows") == "left|right|bottom"
assert all(node.get("enabled") == "false" for node in action_dock.findall("./button"))

home_page = ET.parse(XUI / "panel_forme_home_page.xml").getroot()
assert home_page.tag == "panel" and home_page.get("name") == "workspace_home_page"
assert home_page.find(".//*[@name='workspace_home_enter_world']/button.commit_callback[@function='ForMe.Navigate'][@parameter='world']") is not None

sidebar_xml = ET.parse(XUI / "panel_forme_sidebar.xml").getroot()
sidebar_callbacks = sidebar_xml.findall(".//button.commit_callback")
assert sidebar_callbacks, "sidebar has no navigation callbacks"
assert all(node.get("function") == "ForMe.Navigate" for node in sidebar_callbacks), \
    "primary sidebar actions must stay in the workspace"
assert not any(node.get("function") == "Floater.Toggle" for node in sidebar_callbacks)

viewer = (ROOT / "indra/newview/llviewerwindow.cpp").read_text()
header = (ROOT / "indra/newview/llviewerwindow.h").read_text()
assert "void navigateTo(const std::string& route);" in header
assert "void MainPanel::navigateTo(const std::string& route)" in viewer
assert '"ForMe.Navigate"' in viewer
assert "ctrl->getParentByType<MainPanel>()" in viewer
assert viewer.index('"ForMe.Navigate"') < viewer.index('buildFromFile("main_view.xml")'), \
    "route callback must be registered before XUI callback resolution"
assert 'mMainView->navigateTo("home");' in viewer
assert 'mWorldViewPlaceholder = main_view->getChildView("world_view_rect")->getHandle();' in viewer
assert 'new_world_rect = mWorldViewPlaceholder.get()->calcScreenRect();' in viewer
assert 'const bool show_world = route == "world";' in viewer
assert 'content_host->setVisible(!show_world);' in viewer
assert 'if (top_bar) top_bar->setVisible(!show_world);' in viewer
assert 'if (sidebar) sidebar->setVisible(!show_world);' in viewer
assert 'if (inworld_hud) inworld_hud->setVisible(show_world);' in viewer

print("PASS native ForMe workspace shell, embedded Home, route callbacks and world placeholder contract")

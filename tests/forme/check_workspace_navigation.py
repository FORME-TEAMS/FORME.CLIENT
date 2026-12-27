#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Validate the direct-to-world flow and only the retained in-world workspace surfaces."""
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
XUI = ROOT / "indra/newview/skins/default/xui/en"
main = ET.parse(XUI / "main_view.xml").getroot()

host = main.find("./panel[@name='workspace_content_host']")
assert host is not None and host.get("visible") == "false"
assert main.find(".//*[@name='workspace_home_page']") is None
assert not (XUI / "panel_forme_home_page.xml").exists()

for name, filename in (
    ("forme_workspace_topbar", None),
    ("forme_workspace_sidebar", "panel_forme_sidebar.xml"),
    ("forme_inworld_hud", "panel_forme_inworld_hud.xml"),
):
    node = main.find("./panel[@name='%s']" % name)
    assert node is not None and node.get("visible") == "false"
    if filename:
        assert node.get("filename") == filename

assert main.find(".//*[@name='world_view_rect']") is not None
people = ET.parse(XUI / "panel_forme_workspace_people.xml").getroot()
inventory = ET.parse(XUI / "panel_forme_workspace_inventory.xml").getroot()
assert people.get("name") == "workspace_people_page"
assert people.find("./panel[@name='workspace_people_content'][@class='panel_people'][@filename='panel_people.xml']") is not None
assert inventory.get("name") == "workspace_inventory_page"
assert inventory.find("./panel[@name='workspace_inventory_content'][@class='sidepanel_inventory'][@filename='sidepanel_inventory.xml']") is not None

hud_path = XUI / "panel_forme_inworld_hud.xml"
hud = ET.parse(hud_path).getroot()
assert hud.get("name") == "forme_inworld_hud"
assert hud.find(".//*[@name='forme_hud_chat_history']") is not None
assert hud.find(".//*[@name='forme_hud_action_dock']") is not None
assert hud.find(".//*[@name='forme_hud_region_name']").text == "МИР FORME"
assert hud.find(".//*[@name='forme_hud_chat_title']").text == "ЛОКАЛЬНЫЙ ЧАТ"
assert hud.find(".//*[@name='forme_hud_home']") is None
assert hud.find(".//*[@name='forme_hud_photo_lighting']") is None

sidebar = ET.parse(XUI / "panel_forme_sidebar.xml").getroot()
for name in ("forme_sidebar_world", "forme_sidebar_people", "forme_sidebar_inventory",
             "forme_sidebar_fitting_room", "forme_sidebar_community", "forme_sidebar_market",
             "forme_sidebar_preferences"):
    assert sidebar.find(".//*[@name='%s']" % name) is not None
assert sidebar.find(".//*[@name='forme_sidebar_home']") is None
assert sidebar.find(".//*[@name='forme_sidebar_home_label']") is None

viewer = (ROOT / "indra/newview/llviewerwindow.cpp").read_text()
assert 'mMainView->navigateTo("world");' in viewer
assert 'void MainPanel::navigateTo(const std::string& route)' in viewer
assert 'route == "home"' not in viewer
assert 'ForMe.HomePlaces' not in viewer
assert 'ForMe.EnterWorld' not in viewer
assert 'ForMeHUD::workspaceViewport(width, height)' in viewer
assert 'ForMeHUD::homeViewport' not in viewer
assert 'ForMeHUD::homeSections' not in viewer
assert 'workspace_home_page' not in viewer

registry = (ROOT / "indra/newview/llviewerfloaterreg.cpp").read_text()
assert 'LLFloaterReg::add("forme_home"' not in registry

menu = (XUI / "menu_viewer.xml").read_text()
assert 'label="Environment"' not in menu
assert 'function="World.EnvSettings"' not in menu

textures = ET.parse(ROOT / "indra/newview/skins/default/textures/textures.xml").getroot()
for name in ("Forme_Approved_Login_Backdrop", "Forme_Approved_Login_Portrait", "Forme_Approved_Logo"):
    assert textures.find("./texture[@name='%s']" % name) is not None

print("PASS direct login-to-world, retained HUD/workspace routes, no authenticated Home, no manual Environment menu")

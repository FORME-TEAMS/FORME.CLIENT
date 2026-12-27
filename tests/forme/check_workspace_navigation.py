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

# Manual time-of-day, sky, cloud and environment editor routes are removed in every locale.
locale_root = ROOT / "indra/newview/skins/default/xui"
for menu_path in locale_root.glob("*/menu_viewer.xml"):
    menu_xml = ET.parse(menu_path).getroot()
    forbidden = {"Environment", "Environment Settings", "Environment Editor", "Sunrise",
                 "Noon", "legacy noon", "Sunset", "Midnight", "Use Shared Environment",
                 "my_environs", "adjustment_tool", "pause_clouds"}
    assert not any(node.get("name") in forbidden for node in menu_xml.iter()), menu_path

for obsolete in (
    "floater_adjust_environment.xml", "floater_edit_ext_day_cycle.xml",
    "floater_fixedenvironment.xml", "floater_fs_fixedenvironment.xml",
    "floater_my_environments.xml", "panel_region_environment.xml",
    "panel_settings_sky_atmos.xml", "panel_settings_sky_clouds.xml",
    "panel_settings_sky_density.xml", "panel_settings_sky_sunmoon.xml",
    "panel_settings_water.xml", "panel_fs_settings_sky_atmos.xml",
    "panel_fs_settings_sky_clouds.xml", "panel_fs_settings_sky_sunmoon.xml",
    "panel_fs_settings_water.xml",
):
    assert not list(locale_root.glob("*/" + obsolete)), obsolete

registry = (ROOT / "indra/newview/llviewerfloaterreg.cpp").read_text()
assert "env_adjust_snapshot" not in registry
assert "env_edit_extdaycycle" not in registry
assert "my_environments" not in registry
assert "env_fixed_environmentent" not in registry
assert "LLPanelRegionEnvironment" not in (ROOT / "indra/newview/llfloaterregioninfo.cpp").read_text()
cmake = (ROOT / "indra/newview/CMakeLists.txt").read_text()
for obsolete_source in ("llfloatereditenvironmentbase.cpp", "llfloatereditextdaycycle.cpp",
                        "llfloaterenvironmentadjust.cpp", "llfloaterfixedenvironment.cpp",
                        "llfloatermyenvironment.cpp", "llpanelenvironment.cpp"):
    assert obsolete_source not in cmake
# Keep the server environment receiver and renderer; remove only local editing.
assert (ROOT / "indra/newview/llenvironment.cpp").is_file()
assert (ROOT / "indra/newview/llenvironment.h").is_file()
environment_cpp = (ROOT / "indra/newview/llenvironment.cpp").read_text()
environment_h = (ROOT / "indra/newview/llenvironment.h").read_text()
assert "PushExpEnvironment" in environment_cpp
assert "requestRegion(" in environment_cpp
assert "requestParcel(" in environment_cpp
assert not (XUI / "panel_forme_chat_header.xml").exists()
for obsolete_api in ("setManualEnvironment", "saveToSettings()", "loadFromSettings()", "loadSkyWaterFromSettings",
                     "updateRegion(", "updateParcel(", "resetRegion(", "resetParcel(",
                     "coroUpdateEnvironment", "coroResetEnvironment", "setSharedEnvironment",
                     "createWaterFromLegacyPreset", "createSkyFromLegacyPreset",
                     "createDayCycleFromLegacyPreset"):
    assert obsolete_api not in environment_cpp
    assert obsolete_api not in environment_h
settings = (ROOT / "indra/newview/app_settings/settings.xml").read_text()
for obsolete_setting in ("EnvironmentPersistAcrossLogin", "FSEnvironmentManualTransitionTime",
                         "FSRepeatedEnvTogglesShared", "FSUseCompactEnvironmentFloaters",
                         "WaterPresetName", "SkyPresetName", "DayCycleName"):
    assert obsolete_setting not in settings
startup = (ROOT / "indra/newview/llstartup.cpp").read_text()
shutdown = (ROOT / "indra/newview/llappviewer.cpp").read_text()
assert "loadFromSettings()" not in startup
assert "saveToSettings()" not in shutdown
world_menu = (ROOT / "indra/newview/llviewermenu.cpp").read_text()
assert '#include "llenvironment.h"' not in world_menu
for obsolete_callback in ("World.EnvSettings", "World.EnableEnvSettings",
                          "World.EnvPreset", "World.EnableEnvPreset", "env_adjust_snapshot"):
    assert obsolete_callback not in world_menu

textures = ET.parse(ROOT / "indra/newview/skins/default/textures/textures.xml").getroot()
for name in ("Forme_Approved_Login_Backdrop", "Forme_Approved_Login_Portrait", "Forme_Approved_Logo"):
    assert textures.find("./texture[@name='%s']" % name) is not None

# Legacy parcel auction flow is not part of FORME; keep parcel selection, not land auctions.
for locale_menu in locale_root.glob("*/floater_about_land.xml"):
    land_panel = ET.parse(locale_menu).getroot()
    assert not any(node.get("name") == "Linden Sale..." for node in land_panel.iter()), locale_menu
    assert not any(node.get("name") == "auction_id_text" for node in land_panel.iter()), locale_menu
    assert not (locale_menu.parent / "floater_auction.xml").exists(), locale_menu
auction_source = ROOT / "indra/newview/llfloaterauction.cpp"
auction_header = ROOT / "indra/newview/llfloaterauction.h"
assert not auction_source.exists()
assert not auction_header.exists()
assert "llfloaterauction.cpp" not in cmake
assert "llfloaterauction.h" not in cmake
assert "LLFloaterAuction" not in (ROOT / "indra/newview/llfloaterland.cpp").read_text()
assert "LLFloaterAuction" not in (ROOT / "indra/newview/llviewerfloaterreg.cpp").read_text()

print("PASS direct login-to-world, retained HUD/workspace routes, no authenticated Home, no manual Environment menu")

#!/usr/bin/env python3
"""Validate the ForMe login welcome hub geometry and locale overlay."""
from pathlib import Path
import xml.etree.ElementTree as ET
import re

ROOT = Path(__file__).resolve().parents[2]
XUI = ROOT / "indra/newview/skins/default/xui"

en = ET.parse(XUI / "en/panel_forme_login.xml").getroot()
ru = ET.parse(XUI / "ru/panel_forme_login.xml").getroot()

def child(root, name):
    node = root.find(".//*[@name='%s']" % name)
    assert node is not None, name
    return node

# Direct authentication is the only pre-login surface, in both locales.
for root in (en, ru):
    for name in ("forme_launcher", "forme_login_back", "forme_welcome_hub"):
        assert root.find(".//*[@name='%s']" % name) is None, name
    for name in ("forme_login_brand", "forme_login_title", "forme_login_settings",
                 "forme_login_forgot", "create_new_account_text", "forme_login_support"):
        child(root, name)
for name in ("username_combo", "password_edit", "start_location_combo",
             "connect_btn", "remember_username_check", "remember_check",
             "remove_user_btn", "password_show_btn", "password_hide_btn"):
    child(en, name)
assert child(en, "login_widgets").get("visible") == "true"
assert child(en, "forme_login_lead").get("wrap") == "true"
assert "Имя.Фамилия" in child(en, "forme_login_support").text
assert "Имя.Фамилия" in child(ru, "forme_login_support").text
# The workspace rail is a new native XUI surface, not a recolored legacy toolbar.
sidebar_en = ET.parse(XUI / "en/panel_forme_sidebar.xml").getroot()
sidebar_ru = ET.parse(XUI / "ru/panel_forme_sidebar.xml").getroot()
main_view = ET.parse(XUI / "en/main_view.xml").getroot()
mounted = child(main_view, "forme_workspace_sidebar")
assert mounted.get("filename") == "panel_forme_sidebar.xml"
for name in ("forme_sidebar_world", "forme_sidebar_people", "forme_sidebar_inventory",
             "forme_sidebar_community", "forme_sidebar_market", "forme_sidebar_preferences"):
    child(sidebar_en, name)
    child(sidebar_ru, name)
for name in ("forme_sidebar_world_label", "forme_sidebar_people_label",
             "forme_sidebar_inventory_label", "forme_sidebar_community_label",
             "forme_sidebar_market_label"):
    child(sidebar_en, name)
    child(sidebar_ru, name)

# The Home side tray is now a native ForMe dashboard, not an embedded web page.
home_en = ET.parse(XUI / "en/panel_sidetray_home_tab.xml").getroot()
home_ru = ET.parse(XUI / "ru/panel_sidetray_home_tab.xml").getroot()
assert home_en.find(".//web_browser") is None
assert home_ru.find(".//web_browser") is None
for name in ("forme_home_title", "forme_home_section_world",
             "forme_home_section_social", "forme_home_section_tools",
             "forme_home_open_map", "forme_home_open_destinations",
             "forme_home_open_people", "forme_home_open_groups",
             "forme_home_open_inventory", "forme_home_open_market",
             "forme_home_open_preferences"):
    child(home_en, name)
    child(home_ru, name)
# Keep the dashboard honest: no fabricated wallet, visitor, friend or event totals.
for node in home_en.iter():
    if node.tag == "text":
        label = (node.text or "").lower()
        assert not any(token in label for token in ("visitors:", "friends online:", "balance:"))

# Keep the in-world navigation surfaces on the same ForMe theme.
nav = ET.parse(XUI / "en/panel_navigation_bar.xml").getroot()
assert nav.get("background_visible") == "true"
assert nav.get("bg_opaque_color") == "MenuBarBgColor"
nav_main = child(nav, "navigation_bar_visibility_panel")
assert nav_main.get("background_visible") == "true"
favorites = child(nav, "favorites_bar_visibility_panel")
assert favorites.get("background_visible") == "true"

topinfo = ET.parse(XUI / "en/panel_topinfo_bar.xml").getroot()
assert topinfo.get("background_opaque") == "true"
assert topinfo.get("bg_opaque_color") == "floater_bg_color"

toolbar_ru = ET.parse(XUI / "ru/panel_status_bar.xml").getroot()
for name in ("forme_tools_map", "forme_tools_people", "forme_tools_inventory",
             "forme_tools_market", "forme_tools_build", "forme_tools_move",
             "forme_tools_rotate", "forme_tools_settings"):
    child(toolbar_ru, name)

# Only the fixed-grid authentication form and native settings are accessible.
login_en, login_ru = en, ru
login_card = child(login_en, "login_widgets")
assert login_card.get("follows") == "all"
assert child(login_en, "start_location_combo").find("./combo_box.item[@name='MyLastLocation']") is not None
assert child(login_en, "server_combo").get("visible") == "true"
assert child(login_en, "server_combo").get("enabled") == "false"
assert child(login_en, "forme_hidden_grid").get("visible") == "true"
login_source = (ROOT / "indra/newview/fspanellogin.cpp").read_text()
assert 'getChildView("login_widgets")->setVisible(true)' in login_source
assert 'getChild<LLButton>("forme_login_settings")->setClickedCallback' in login_source
assert 'LLFloaterReg::showInstance("preferences");' in login_source
assert 'getChild<LLTextBox>("forme_login_forgot")->setClickedCallback(onClickForgotPassword' in login_source
assert 'ForMeGrid::allowedServiceURI(grid_info[GRID_FORGOT_PASSWORD].asString())' in login_source
assert '/api/web/launcher/content' not in login_source
assert 'forme_launcher' not in login_source and 'forme_login_back' not in login_source
assert 'void FSPanelLogin::showLauncher() { showLoginWidgets(); }' in login_source
assert 'initVVMUpdateCheck();' in login_source
assert 'velopack_set_progress_callback' in login_source
assert 'choice->add(ForMeGrid::Label, LLSD(ForMeGrid::GridID), ADD_TOP);' in login_source
assert 'choice->setEnabled(false);' in login_source
assert 'sPendingNewGridURI' not in login_source and 'onClickGridBuilder' not in login_source
startup = (ROOT / "indra/newview/llstartup.cpp").read_text()
assert not re.search(r'gLoginMenuBarView->set(?:Visible|Enabled)\(\s*true\s*\)', startup)
window_source = (ROOT / "indra/newview/llviewerwindow.cpp").read_text()
assert 'if (LLStartUp::getStartupState() < STATE_WORLD_INIT) return;' in window_source
assert 'mMainView->navigateTo("world");' in window_source
for name in ("forme_workspace_topbar", "forme_workspace_sidebar", "forme_inworld_hud", "workspace_content_host"):
    assert child(main_view, name).get("visible") == "false"
# Full ForMe home dashboard mirrors the supplied 1192x650 desktop composition.
home_dashboard_en = ET.parse(XUI / "en/floater_forme_home.xml").getroot()
home_dashboard_ru = ET.parse(XUI / "ru/floater_forme_home.xml").getroot()
for root in (home_dashboard_en, home_dashboard_ru):
    assert root.get("width") == "1220" and root.get("height") == "720"
    assert root.get("min_width") == "580" and root.get("min_height") == "420"
    viewport = root.find("./scroll_container[@name='workspace_viewport']")
    assert viewport.get("follows") == "all"
    desktop = viewport.find("./panel[@name='workspace_desktop']")
    assert desktop.get("width") == "1192" and desktop.get("height") == "650"
# Russian locale is a complete native dashboard, not a text-only placeholder.
for name in ("home_topbar", "home_sidebar", "home_main_content", "home_hero",
             "home_hero_art", "home_world_stats", "home_online_stat",
             "home_server_stat", "home_world_stat", "home_season_stat",
             "home_feature_explore", "home_feature_connect", "home_feature_create",
             "home_feature_progress", "home_feature_earn", "home_event_panel",
             "home_event_art", "home_news_panel", "home_news_riverside_art",
             "home_news_housing_art", "home_quick_panel", "home_quick_access",
             "home_profile_card", "home_community_card", "home_footer_card"):
    child(home_dashboard_ru, name)
for name in ("home_nav_play", "home_nav_world", "home_nav_map",
             "home_nav_inventory", "home_nav_people", "home_nav_groups",
             "home_nav_events", "home_nav_market", "home_profile_button",
             "home_side_home", "home_side_avatar", "home_side_inventory",
             "home_side_map", "home_side_community", "home_side_events",
             "home_side_market", "home_side_settings", "home_side_style",
             "home_start_game", "home_choose_server", "home_event_open_map",
             "home_news_open", "home_quick_play", "home_quick_friends",
             "home_quick_chat", "home_quick_tasks", "home_quick_style",
             "home_quick_collection", "home_quick_achievements", "home_quick_clans"):
    en_button, ru_button = child(home_dashboard_en, name), child(home_dashboard_ru, name)
    en_callback = en_button.find("button.commit_callback")
    ru_callback = ru_button.find("button.commit_callback")
    assert (en_callback is None) == (ru_callback is None), name
    if en_callback is not None:
        assert en_callback.attrib == ru_callback.attrib, name
main = child(home_dashboard_en, "home_main_content")
main_width, main_height = int(main.get("width")), int(main.get("height"))
feature_names = ("explore", "connect", "create", "progress", "earn")
feature_bottom = 0
for feature in feature_names:
    card = child(home_dashboard_en, "home_feature_" + feature)
    x, y = int(card.get("left")), int(card.get("top"))
    w, h = int(card.get("width")), int(card.get("height"))
    art = child(card, "feature_" + feature + "_art")
    title = child(card, "feature_" + feature + "_title")
    copy = child(card, "feature_" + feature + "_copy")
    assert x >= 0 and y >= 0 and x + w <= main_width
    assert int(art.get("top")) + int(art.get("height")) <= int(title.get("top"))
    assert int(title.get("top")) + int(title.get("height")) <= int(copy.get("top"))
    assert int(copy.get("top")) + int(copy.get("height")) <= h
    feature_bottom = max(feature_bottom, y + h)
for name in ("home_event_panel", "home_news_panel"):
    panel = child(home_dashboard_en, name)
    assert int(panel.get("top")) >= feature_bottom
    assert int(panel.get("top")) + int(panel.get("height")) <= main_height
assert child(home_dashboard_en, "home_quick_tasks").find("button.commit_callback") is not None
assert child(home_dashboard_en, "home_quick_achievements").find("button.commit_callback") is not None
for name in ("home_footer_card", "home_quick_tasks", "home_quick_achievements"):
    child(home_dashboard_en, name)
assert "Демо-контент" in child(home_dashboard_ru, "home_event_note").text

for name in ("home_topbar", "home_sidebar", "home_main_content",
             "home_hero", "home_world_stats", "home_feature_explore",
             "home_feature_connect", "home_feature_create",
             "home_feature_progress", "home_feature_earn",
             "home_event_panel", "home_news_panel", "home_quick_panel",
             "home_quick_access", "home_profile_card", "home_community_card"):
    child(home_dashboard_en, name)
for name in ("home_nav_play", "home_nav_world", "home_nav_map",
             "home_nav_inventory", "home_nav_people", "home_nav_groups",
             "home_nav_events", "home_nav_market", "home_side_inventory",
             "home_side_map", "home_side_community", "home_side_settings",
             "home_start_game", "home_choose_server", "home_event_open_map",
             "home_news_open", "home_quick_collection", "home_profile_inventory"):
    child(home_dashboard_en, name)
assert child(home_dashboard_en, "home_quick_chat").find("button.commit_callback").get("parameter") == "fs_nearby_chat"
registry_source = (ROOT / "indra/newview/llviewerfloaterreg.cpp").read_text()
registered_floaters = set(re.findall(r'LLFloaterReg::add[(]"([^"]+)"', registry_source))
for locale_root in (home_dashboard_en, home_dashboard_ru):
    for callback in locale_root.findall(".//button.commit_callback"):
        if callback.get("function") == "Floater.Toggle":
            assert callback.get("parameter") in registered_floaters, callback.get("parameter")
assert child(home_dashboard_en, "home_nav_groups").find("button.commit_callback").get("parameter") == "forme_groups"
assert child(home_dashboard_en, "home_side_community").find("button.commit_callback").get("parameter") == "forme_groups"
assert child(home_dashboard_en, "home_news_open").find("button.commit_callback").get("parameter") == "forme_groups"
for name in ("home_hero_title", "home_features_title", "home_event_heading",
             "home_news_heading", "home_quick_heading", "home_profile_heading"):
    child(home_dashboard_ru, name)
# Match the full-width desktop reference: one hero, five feature tiles and a three-panel footer.
home_main = child(home_dashboard_en, "home_main_content")
assert home_main.get("width") == "1000"
assert child(home_dashboard_en, "home_hero").get("width") == "1000"
assert child(home_dashboard_en, "home_world_stats").get("left") == "0"
feature_positions = {"explore": 0, "connect": 202, "create": 404, "progress": 606, "earn": 808}
for feature, x in feature_positions.items():
    card = child(home_dashboard_en, "home_feature_" + feature)
    assert int(card.get("left")) == x and card.get("width") == "192"
    assert int(card.get("top")) == 240 and card.get("height") == "132"
    art = child(card, "feature_" + feature + "_art")
    title = child(card, "feature_" + feature + "_title")
    copy = child(card, "feature_" + feature + "_copy")
    assert int(art.get("top")) + int(art.get("height")) <= int(title.get("top"))
    assert int(title.get("top")) + int(title.get("height")) <= int(copy.get("top"))
for name, x, y in (("home_event_panel", 0, 380), ("home_news_panel", 330, 380), ("home_quick_panel", 852, 440)):
    panel = child(home_dashboard_en, name)
    assert int(panel.get("left")) == x and int(panel.get("top")) == y
assert child(home_dashboard_en, "home_quick_access").get("width") == "330"
for name in ("home_profile_card", "home_community_card", "home_footer_card"):
    assert child(home_dashboard_en, name).get("visible") == "false"

# Dashboard counters are deliberately placeholders until backed by live server/account APIs.
assert child(home_dashboard_en, "home_server_stat").text == "Мир: ForMe.World"
for name in ("home_online_stat", "home_world_stat",
             "home_season_stat", "home_currency_label"):
    assert "—" in child(home_dashboard_en, name).text

# Generated demo artwork is bundled locally in the viewer texture tree.
texture_root = ROOT / "indra/newview/skins/default/textures"
textures = ET.parse(texture_root / "textures.xml").getroot()
texture_names = {node.get("name"): node for node in textures.findall("texture")}
for name in ("ForMe_Icon_Home", "ForMe_Icon_Users", "ForMe_Icon_MessageCircle",
             "ForMe_Icon_Backpack", "ForMe_Icon_Shirt", "ForMe_Icon_Store",
             "ForMe_Icon_UsersRound", "Forme_UI_Star", "Forme_UI_Cube",
             "Forme_UI_Graphics", "ForMe_Icon_Globe"):
    assert name in texture_names, name
icon_atlas = texture_root / "forme_ui/ForMe_Lucide_Icons.png"
assert icon_atlas.is_file()
for name in ("ForMe_Home_Hero", "Forme_Home_Explore", "Forme_Home_Connect",
             "Forme_Home_Create", "Forme_Home_Progress", "Forme_Home_Earn",
             "Forme_Home_Event", "Forme_Home_News_Riverside",
             "Forme_Home_News_Housing"):
    assert name in texture_names, name
assert texture_names["ForMe_Home_Hero"].get("file_name") == "forme_home/home_hero.jpg"
assert texture_names["Forme_Home_Explore"].get("file_name") == "forme_home/cards_atlas.jpg"
assert (texture_root / "forme_home/home_hero.jpg").is_file()
assert (texture_root / "forme_home/cards_atlas.jpg").is_file()
for name in ("home_hero_art", "feature_explore_art", "feature_connect_art",
             "feature_create_art", "feature_progress_art", "feature_earn_art",
             "home_event_art", "home_news_riverside_art", "home_news_housing_art"):
    child(home_dashboard_en, name)
assert child(home_dashboard_en, "home_hero_art").get("image_name") == "ForMe_Home_Hero"
assert child(home_dashboard_en, "home_event_art").get("image_name") == "Forme_Home_Event"
for name in ("home_news_riverside_title", "home_news_riverside_copy",
             "home_news_housing_title", "home_news_housing_copy"):
    child(home_dashboard_en, name)
    child(home_dashboard_ru, name)


# New clean artwork is used by actual native controls; the six concepts are not HUD textures.
import struct
for name, alias, filename, dimensions in (
    ("forme_coast_background", "Forme_Approved_Login_Backdrop", "approved_login_backdrop.png", (1672, 941)),
    ("forme_login_portrait", "Forme_Approved_Login_Portrait", "approved_login_portrait.png", (900, 941)),
    ("forme_login_logo", "Forme_Approved_Logo", "approved_logo.png", (780, 520)),
):
    node = child(login_en, name)
    assert node.get("image_name") == alias
    assert node.get("mouse_opaque") == "false"
    assert node.get("visible") == "false"
    path = texture_root / "forme_home" / filename
    assert texture_names[alias].get("file_name") == "forme_home/" + filename
    data = path.read_bytes()
    if dimensions:
        assert data[:8] == b"\x89PNG\r\n\x1a\n"
        assert struct.unpack(">II", data[16:24]) == dimensions
        assert data[25] == (2 if name == "forme_coast_background" else 6), "lossless RGB backdrop or RGBA foreground expected"
    else:
        assert data[:2] == b"\xff\xd8"
    assert path.stat().st_size > 2000
reshape = login_source[login_source.index("void FSPanelLogin::reshape("):
                       login_source.index("void FSPanelLogin::reshapePanel()")]
assert "ForMeHUD::loginArtwork(width, height, card_left," in reshape
assert "login_widgets && login_widgets->getVisible(), true);" in reshape
assert 'server_stack->setVisible(false);' in reshape
assert login_card.get("bg_opaque_image") == "Forme_Polish_Surface"
assert child(login_en, "connect_btn").get("image_unselected") == "Forme_Polish_Primary"
assert child(login_en, "connect_btn").get("image_disabled") == "Forme_Polish_Disabled"
settings = ET.parse(ROOT / "indra/newview/app_settings/settings.xml").getroot().find("map")
setting_map = {key.text: settings[i+1] for i,key in enumerate(settings) if key.tag == "key"}
retina = setting_map["RenderHiDPI"]
assert retina[list(retina).index(next(k for k in retina if k.text == "Value"))+1].text == "1"
app = (ROOT / "indra/newview/llappviewer.cpp").read_text()
assert 'if (!gSavedSettings.getBOOL("ForMeRetinaDefaultApplied"))' in app
assert 'gSavedSettings.setBOOL("RenderHiDPI", true);' in app
assert 'gSavedSettings.setBOOL("ForMeRetinaDefaultApplied", true);' in app

assert "backdrop->setVisible(artwork.backdropVisible);" in reshape
assert 'place(this, "forme_coast_background", height, (width - art_width) / 2,' in reshape
assert '(height - art_height) / 2, art_width, art_height);' in reshape
assert 'const bool show_location = start_panel && start_panel->getVisible();' in reshape
assert 'location_top + (show_location ? location_height : 0)' in reshape
assert "portrait->setVisible(show_portrait);" in reshape
assert 'place(this, "forme_login_logo"' in reshape
assert 'place(login, "forme_login_settings"' in reshape
assert 'place(login_widgets, "forme_login_forgot"' in reshape
# Desktop HUD navigation is data-backed and remains hidden before world entry.
hud = ET.parse(XUI / "en/panel_forme_inworld_hud.xml").getroot()
nav = child(hud, "forme_hud_navigation")
assert nav.get("visible") == "false"
for key, function, param in (
    ("world", "ForMe.Navigate", "locations"), ("inventory", "ForMe.Navigate", "inventory"),
    ("style", "ForMe.Navigate", "style"), ("messages", "ForMe.Navigate", "messages"),
    ("people", "ForMe.Navigate", "friends"), ("settings", "ForMe.Navigate", "settings"),
):
    callback = child(nav, "forme_hud_nav_" + key).find("button.commit_callback")
    assert callback.get("function") == function and callback.get("parameter") == param
    child(nav, "forme_hud_nav_" + key + "_label")
assert child(hud, "forme_hud_minimap_panel").get("visible") == "false"
assert 'LLFloaterReg::showInstance("fs_im_container")' in window_source
assert 'forme_hud_minimap_live' in window_source
assert '(!drawer || !drawer->getVisible())' in window_source
assert 'RlvActions::canShowLocation()' in window_source
print("PASS FORME direct login, native settings, artwork, in-world navigation and native controls")

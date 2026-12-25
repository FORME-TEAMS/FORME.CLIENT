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

hub = child(en, "forme_welcome_hub")
assert hub.get("follows") == "right|top"
width, height = int(hub.get("width")), int(hub.get("height"))
cards = [child(hub, name) for name in (
    "forme_hub_explore_card", "forme_hub_connect_card", "forme_hub_create_card")]
rects = []
for card in cards:
    x, y = int(card.get("left")), int(card.get("top"))
    w, h = int(card.get("width")), int(card.get("height"))
    assert x >= 0 and y >= 0 and x + w <= width and y + h <= height
    rects.append((x, y, x + w, y + h))
for i, a in enumerate(rects):
    for b in rects[i + 1:]:
        assert a[2] <= b[0] or b[2] <= a[0] or a[3] <= b[1] or b[3] <= a[1]

for name in ("forme_hub_eyebrow", "forme_hub_title", "forme_hub_intro",
             "forme_hub_explore_title", "forme_hub_explore_copy",
             "forme_hub_connect_title", "forme_hub_connect_copy",
             "forme_hub_create_title", "forme_hub_create_copy", "forme_hub_footer"):
    child(hub, name)
    child(ru, name)

# The welcome area is informational; native credential and login controls remain intact.
for name in ("forme_login_brand", "forme_login_title", "forme_login_lead",
             "create_new_account_text", "forme_login_support"):
    child(en, name)
    child(ru, name)
for name in ("username_combo", "password_edit", "start_location_combo", "connect_btn"):
    child(en, name)
assert child(en, "forme_login_lead").get("wrap") == "true"
assert "Имя.Фамилия" in child(en, "forme_login_support").text
assert "Имя.Фамилия" in child(ru, "forme_login_support").text
assert int(child(en, "forme_login_lead").get("top")) < int(child(en, "username_text").get("top"))
assert int(child(en, "password_edit").get("top")) > int(child(en, "password_text").get("top"))
assert int(child(en, "forme_login_support").get("top")) > int(child(en, "create_new_account_text").get("top"))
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

# Startup is a two-stage flow: the world launcher first, native credentials after Play.
login_en = ET.parse(XUI / "en/panel_forme_login.xml").getroot()
login_ru = ET.parse(XUI / "ru/panel_forme_login.xml").getroot()
launcher = child(login_en, "forme_launcher")
login_card = child(login_en, "login_widgets")
assert login_card.get("visible") == "false"
assert login_card.get("follows") == "all"
assert child(login_en, "forme_login_back").get("visible") == "false"
assert child(launcher, "forme_launch_play") is not None
assert child(login_en, "start_location_combo").find("./combo_box.item[@name='MyLastLocation']") is not None
server_combo = child(login_en, "server_combo")
assert server_combo.get("visible") == "true"
assert server_combo is not None
assert child(login_en, "forme_login_server_label").text == "Сервер"
assert child(login_ru, "forme_login_server_label").text == "Сервер"
assert child(login_en, "forme_hidden_grid").get("visible") == "true"
assert child(login_en, "connect_btn") is not None
assert child(login_en, "create_new_account_text") is not None
assert child(login_en, "forme_login_support") is not None
assert child(login_en, "forme_login_back").get("follows") == "all"
assert child(launcher, "forme_launch_server") is not None
for name in ("forme_launcher_title", "forme_launcher_copy", "forme_launch_play", "forme_launch_server",
             "forme_launcher_explore_title", "forme_launcher_connect_title",
             "forme_launcher_create_title", "forme_launcher_progress_title",
             "forme_launcher_earn_title", "forme_login_back"):
    child(login_en, name)
    child(login_ru, name)
# The launcher is a native responsive panel. Its runtime geometry is computed
# from the live viewport by FSPanelLogin::reshape, not a fixed design canvas.
launcher = child(login_en, "forme_launcher")
assert launcher.get("follows") == "all"
city = child(launcher, "forme_launcher_city")
portrait = child(launcher, "forme_launcher_portrait")
assert city.get("image_name") == "ForMe_Reference_City"
assert child(launcher, "forme_launcher_brand") is not None
assert child(launcher, "forme_launcher_copy") is not None
assert child(launcher, "forme_launch_play") is not None
assert child(launcher, "forme_launch_server") is not None
assert portrait.get("image_name") == "ForMe_Reference_Portrait"
launcher_features = child(launcher, "forme_launcher_features")
assert launcher_features is not None
feature_specs = {
    "explore": (143, 242, "ForMe_Reference_Explore"),
    "connect": (400, 239, "ForMe_Reference_Social"),
    "create": (655, 242, "ForMe_Reference_Create"),
    "progress": (911, 243, "ForMe_Reference_Progress"),
    "earn": (1170, 252, "ForMe_Reference_Earn"),
}
for feature, (x, width, texture) in feature_specs.items():
    card = child(launcher_features, "forme_launcher_" + feature)
    assert card is not None
    art = child(card, "forme_launcher_" + feature + "_art")
    assert art.get("image_name") == texture
for name in ("forme_launcher_event", "forme_launcher_news", "forme_launcher_quick"):
    assert child(launcher, name) is not None
event_art = child(launcher, "forme_launcher_event_art")
assert event_art.get("image_name") == "ForMe_Reference_Event"
assert event_art.get("image_name") == "ForMe_Reference_Event"
for name, texture in (("forme_launcher_news_art_riverside", "ForMe_Reference_News_City"),
                      ("forme_launcher_news_art_housing", "ForMe_Reference_News_Home")):
    art = child(launcher, name)
    assert art.get("image_name") == texture
    assert (art.get("width"), art.get("height")) == ("117", "87")
    expected_top = "49" if name.endswith("riverside") else "155"
    assert art.get("top") == expected_top
assert child(launcher, "forme_launcher_event_tag").text == "СОБЫТИЕ"
assert child(launcher, "forme_launcher_event_heading").text == "Актуальное событие"
assert child(launcher, "forme_launcher_news_tag").text == "Новости мира"
assert child(launcher, "forme_launcher_quick_tag").text == "Быстрый доступ"
for name, x, y, icon_name in (
    ("forme_launcher_quick_play", 15, 48, "ForMe_Icon_Home"),
    ("forme_launcher_quick_friends", 108, 48, "ForMe_Icon_Users"),
    ("forme_launcher_quick_chat", 201, 48, "ForMe_Icon_MessageCircle"),
    ("forme_launcher_quick_tasks", 293, 48, "ForMe_Icon_Backpack"),
    ("forme_launcher_quick_style", 15, 145, "ForMe_Icon_Shirt"),
    ("forme_launcher_quick_collection", 108, 145, "ForMe_Icon_Store"),
    ("forme_launcher_quick_achievements", 201, 145, "Forme_UI_Star"),
    ("forme_launcher_quick_clans", 293, 145, "ForMe_Icon_UsersRound"),
):
    tile = child(launcher, name)
    assert (tile.get("left"), tile.get("top"), tile.get("width"), tile.get("height")) == (str(x), str(y), "80", "85")
    assert child(tile, name + "_icon").get("image_name") == icon_name
    child(tile, name + "_label")
# Locale overlay preserves the public launcher text and native login actions.
for name in ("forme_launcher_title", "forme_launcher_copy", "forme_launch_play",
             "forme_launcher_explore_title", "forme_launcher_connect_title",
             "forme_launcher_create_title", "forme_launcher_progress_title",
             "forme_launcher_earn_title", "forme_launcher_event_tag",
             "forme_launcher_news_tag", "forme_launcher_quick_tag", "forme_launcher_update_status", "forme_login_back"):
    child(login_en, name)
    child(login_ru, name)
assert "ДЕМО" not in child(login_ru, "forme_launcher_event_tag").text
assert "ДЕМО" not in child(login_ru, "forme_launcher_news_tag").text

login_source = (ROOT / "indra/newview/fspanellogin.cpp").read_text()
assert 'getChildView("login_widgets")->setVisible(false)' in login_source
assert 'getChildView("forme_launcher")->setVisible(true)' in login_source
assert 'setClickedCallback(onClickLaunch, this)' in login_source
assert 'getChild<LLButton>("forme_launch_server")->setClickedCallback(onClickCheckUpdates, this);' in login_source
assert 'void FSPanelLogin::onClickCheckUpdates(void*)' in login_source
assert 'void FSPanelLogin::refreshLauncherContent()' in login_source
assert '/api/web/launcher/content' in login_source
assert 'initVVMUpdateCheck();' in login_source
assert 'velopack_set_progress_callback' in login_source
assert 'Загрузка обновления: ' in login_source
assert 'choice->add(ForMeGrid::Label, LLSD(ForMeGrid::GridID), ADD_TOP);' in login_source
assert 'choice->setEnabled(false);' in login_source
assert 'sPendingNewGridURI' not in login_source and 'onClickGridBuilder' not in login_source
assert 'setClickedCallback(onClickLoginBack, this)' in login_source
assert 'void FSPanelLogin::showLauncher()' in login_source
assert 'void FSPanelLogin::onClickLaunch(void*)' in login_source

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


# The separate login reference uses its own panoramic backdrop, shown only while
# native login widgets are active; returning to the launcher hides that layer.
login_backdrop = child(login_en, "forme_coast_background")
assert login_backdrop.get("image_name") == "ForMe_Reference_Login_Backdrop"
assert login_backdrop.get("visible") == "false"
login_portrait = child(login_en, "forme_login_portrait")
assert login_portrait.get("image_name") == "ForMe_Reference_Login_Portrait"
assert login_portrait.get("visible") == "false"
assert login_portrait.get("follows") == "left|top|bottom"
login_widgets = child(login_en, "login_widgets")
assert login_widgets.get("follows") == "all"
login_panel = child(login_widgets, "login")
assert login_panel is not None
login_cpp = (ROOT / "indra/newview/fspanellogin.cpp").read_text()
assert "void FSPanelLogin::reshape(S32 width, S32 height, bool called_from_parent)" in login_cpp
assert "const S32 feature_columns = width >= 1280 ? 5 : (width >= 440 ? 2 : 1);" in login_cpp
assert "const S32 card_width = std::min<S32>(444" in login_cpp
assert 'login_widgets->setShape(LLRect(card_left' in login_cpp
assert "portrait_height * 310 / 808" in login_cpp
assert "const bool show_features = feature_height >= (compact ? 56 : 80);" in login_cpp

# Authorization artwork is derived from the current stage and viewport in
# reshape; its numerical geometry is exercised by hud_layout_test.cpp.
reshape = login_cpp[login_cpp.index("void FSPanelLogin::reshape("):
                    login_cpp.index("void FSPanelLogin::reshapePanel()")]
assert "ForMeHUD::loginArtwork(width, height, card_left," in reshape
assert "login_widgets && login_widgets->getVisible()," in reshape
assert "launcher && !launcher->getVisible()" in reshape
assert "backdrop->setVisible(artwork.backdropVisible);" in reshape
assert 'place(this, "forme_coast_background", height, 0, 0, width, height);' in reshape
assert "const bool show_portrait = artwork.portraitWidth > 0 && artwork.portraitHeight > 0;" in reshape
assert "portrait->setVisible(show_portrait);" in reshape
assert "height - artwork.portraitHeight," in reshape
assert "artwork.portraitWidth, artwork.portraitHeight);" in reshape

show_login = login_cpp[login_cpp.index("void FSPanelLogin::showLoginWidgets()"):
                       login_cpp.index("void FSPanelLogin::showLauncher()")]
show_launcher = login_cpp[login_cpp.index("void FSPanelLogin::showLauncher()"):
                          login_cpp.index("void FSPanelLogin::onClickLaunch(")]
resize_call = 'sInstance->reshape(rect.getWidth(), rect.getHeight());'
for section, stage_changes in (
    (show_login, ('getChildView("forme_launcher")->setVisible(false);',
                  'getChildView("login_widgets")->setVisible(true);')),
    (show_launcher, ('getChildView("login_widgets")->setVisible(false);',
                     'getChildView("forme_launcher")->setVisible(true);',
                     'getChildView("forme_coast_background")->setVisible(false);',
                     'getChildView("forme_login_portrait")->setVisible(false);')),
):
    for change in stage_changes:
        assert section.index(change) < section.index(resize_call)
for layer in ("forme_coast_background", "forme_login_portrait"):
    assert f'getChildView("{layer}")->setVisible(true);' not in show_login
    assert f'getChildView("{layer}")->setVisible(false);' in login_cpp

print("PASS ForMe ForMe login hub and in-world navigation: layout, locale, theme surfaces and native controls")

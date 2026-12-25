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
# Heavy People/Inventory panels are created on demand, after login and gMenuHolder initialization.
assert host.find("./panel[@name='workspace_people_page']") is None
assert host.find("./panel[@name='workspace_inventory_page']") is None
people_wrapper = ET.parse(XUI / "panel_forme_workspace_people.xml").getroot()
inventory_wrapper = ET.parse(XUI / "panel_forme_workspace_inventory.xml").getroot()
people_content = people_wrapper.find("./panel[@name='workspace_people_content']")
inventory_content = inventory_wrapper.find("./panel[@name='workspace_inventory_content']")
assert people_wrapper.get("name") == "workspace_people_page"
assert people_content is not None and people_content.get("class") == "panel_people"
assert people_content.get("filename") == "panel_people.xml"
assert inventory_wrapper.get("name") == "workspace_inventory_page"
assert inventory_content is not None and inventory_content.get("class") == "sidepanel_inventory"
assert inventory_content.get("filename") == "sidepanel_inventory.xml"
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

assert hud_xml.find(".//*[@name='forme_hud_region_name']").text == "МИР FORME"
assert hud_xml.find(".//*[@name='forme_hud_chat_title']").text == "ЛОКАЛЬНЫЙ ЧАТ"
sidebar_labels = ET.parse(XUI / "panel_forme_sidebar.xml").getroot()
for name, label in {
    "forme_sidebar_home_label": "Главная",
    "forme_sidebar_world_label": "Мир",
    "forme_sidebar_people_label": "Люди",
    "forme_sidebar_inventory_label": "Инвентарь",
    "forme_sidebar_fitting_room_label": "Стиль",
    "forme_sidebar_community_label": "Сообщества",
    "forme_sidebar_market_label": "Магазин",
}.items():
    assert sidebar_labels.find(f".//*[@name='{name}']").text == label

# All ForMe surfaces use the new 64px-cell icon atlas, not legacy 22px sprite crops.
TEXTURES = ROOT / "indra/newview/skins/default/textures"
textures = ET.parse(TEXTURES / "textures.xml").getroot()
# Screenshot-derived home/login artwork is bundled and referenced by native XUI.
artwork = {
    "ForMe_Azure_Coast": "forme_azure_coast.jpg",
    "ForMe_Home_Hero": "forme_home/home_hero.jpg",
    "ForMe_Home_Explore": "forme_home/cards_atlas.jpg",
    "ForMe_Home_Connect": "forme_home/cards_atlas.jpg",
    "ForMe_Home_Create": "forme_home/cards_atlas.jpg",
    "ForMe_Home_Progress": "forme_home/cards_atlas.jpg",
    "ForMe_Home_Earn": "forme_home/cards_atlas.jpg",
    "ForMe_Home_Event": "forme_home/cards_atlas.jpg",
    "ForMe_Home_News_Riverside": "forme_home/cards_atlas.jpg",
    "ForMe_Home_News_Housing": "forme_home/cards_atlas.jpg",
}
for texture_name, image_path in artwork.items():
    texture = textures.find(f"./texture[@name='{texture_name}']")
    assert texture is not None, f"missing ForMe artwork texture: {texture_name}"
    assert texture.get("file_name") == image_path
    assert (TEXTURES / image_path).is_file(), f"missing ForMe artwork file: {image_path}"
home_art = ET.parse(XUI / "panel_forme_home_page.xml").getroot()
for panel_name, texture_name in {
    "workspace_home_feature_explore": "ForMe_Home_Explore",
    "workspace_home_feature_social": "ForMe_Home_Connect",
    "workspace_home_feature_create": "ForMe_Home_Create",
    "workspace_home_feature_style": "ForMe_Home_Progress",
    "workspace_home_feature_market": "ForMe_Home_Earn",
}.items():
    art = home_art.find(f"./panel[@name='{panel_name}']/icon[@image_name='{texture_name}']")
    assert art is not None
    assert art.get("width") == "164" and art.get("height") == "92", f"{panel_name}: artwork must preserve atlas aspect ratio"
login_art = ET.parse(XUI / "panel_forme_login.xml").getroot()
assert login_art.find(".//icon[@name='forme_coast_background'][@image_name='ForMe_Reference_Login_Backdrop']") is not None
assert login_art.find(".//icon[@name='forme_login_portrait'][@image_name='ForMe_Reference_Login_Portrait']") is not None
assert login_art.find(".//icon[@name='forme_launcher_city'][@image_name='ForMe_Reference_City']") is not None
assert login_art.find(".//icon[@name='forme_launcher_portrait'][@image_name='ForMe_Reference_Portrait']") is not None
assert login_art.find(".//panel[@name='forme_launcher'][@follows='all']") is not None
assert login_art.find(".//icon[@name='forme_launcher_event_art'][@image_name='ForMe_Reference_Event'][@width='488'][@height='186']") is not None
assert login_art.find(".//icon[@name='forme_launcher_news_art_riverside'][@image_name='ForMe_Reference_News_City'][@width='117'][@height='87']") is not None
assert login_art.find(".//icon[@name='forme_launcher_news_art_housing'][@image_name='ForMe_Reference_News_Home'][@width='117'][@height='87']") is not None
assert login_art.find(".//panel[@name='forme_launcher_features']") is not None
assert login_art.find(".//panel[@name='forme_launcher_event']") is not None
assert login_art.find(".//panel[@name='forme_launcher_news']") is not None
assert login_art.find(".//panel[@name='forme_launcher_quick']") is not None
login_cpp = (ROOT / "indra/newview/fspanellogin.cpp").read_text()
assert "void FSPanelLogin::reshape(S32 width, S32 height, bool called_from_parent)" in login_cpp
assert "const S32 feature_columns = width >= 1280 ? 5 : (width >= 440 ? 2 : 1);" in login_cpp
assert "const S32 card_height = std::min<S32>(584" in login_cpp
assert "ForMeHUD::loginArtwork(width, height, card_left," in login_cpp
assert "login_widgets && login_widgets->getVisible()" in login_cpp
assert "launcher && !launcher->getVisible()" in login_cpp
assert 'place(this, "forme_coast_background", height, 0, 0, width, height);' in login_cpp
assert 'portrait->setVisible(show_portrait);' in login_cpp
assert "height - artwork.portraitHeight" in login_cpp
for name in ("forme_coast_background", "forme_login_portrait"):
    assert login_art.find(f"./icon[@name='{name}'][@visible='false'][@mouse_opaque='false']") is not None
assert "removeChild( FSPanelLogin::sInstance )" in login_cpp
assert "delete sInstance;" in login_cpp
assert "fitted_art_height = art_width * 156 / 242" in login_cpp
assert "ДЕМО" not in login_art.find(".//*[@name='forme_launcher_event_tag']").text
assert "ДЕМО" not in login_art.find(".//*[@name='forme_launcher_news_tag']").text

icon_names = [
    "Home", "Globe", "Users", "Backpack", "Shirt", "UsersRound", "Store", "Settings",
    "MessageCircle", "Smile", "PersonStanding", "Camera", "Music", "Maximize", "Eye", "Map",
]
for icon_name in icon_names:
    texture = textures.find(f"./texture[@name='ForMe_Icon_{icon_name}']")
    assert texture is not None, f"missing ForMe icon texture: {icon_name}"
    assert texture.get("file_name") == "forme_ui/ForMe_Lucide_Icons.png"
    assert texture.get("clip.right") and texture.get("clip.bottom") is not None

hud_icons = hud_xml.findall(".//button[@image_overlay]")
assert hud_icons and all(node.get("image_overlay", "").startswith("ForMe_Icon_") for node in hud_icons)
assert (TEXTURES / "forme_ui" / "ForMe_Lucide_Icons.png").is_file()
assert (TEXTURES / "forme_ui" / "ICON_ATTRIBUTION.txt").is_file()
hud_text = (XUI / "panel_forme_inworld_hud.xml").read_text()
map_action = hud_xml.find(".//*[@name='forme_hud_map']/button.commit_callback")
people_action = hud_xml.find(".//*[@name='forme_hud_people']/button.commit_callback")
assert map_action is not None and map_action.get("function") == "ForMe.HudAction" and map_action.get("parameter") == "map"
assert hud_xml.find(".//*[@name='forme_hud_page_map']") is not None
assert 'Floater.Toggle" parameter="worldmap' not in hud_text
assert people_action is not None and people_action.get("function") == "ForMe.Navigate"
assert people_action.get("parameter") == "people"
assert 'parameter="floater_people"' not in hud_text
action_dock = hud_xml.find(".//*[@name='forme_hud_action_dock']")
assert action_dock is not None and action_dock.get("left") == "232"
assert action_dock.get("right") == "-232" and action_dock.get("follows") == "left|right|bottom"
viewer = (ROOT / "indra/newview/llviewerwindow.cpp").read_text()
hud_text = (XUI / "panel_forme_inworld_hud.xml").read_text()
expected_hud_actions = {
    "forme_hud_emotes": "emotes",
    "forme_hud_actions": "actions",
    "forme_hud_poses": "poses",
    "forme_hud_dances": "dances",
    "forme_hud_photo": "photo",
}
drawer = hud_xml.find("./panel[@name='forme_hud_action_panel']")
assert drawer is not None and drawer.get("visible") == "false"
for button_name, action_name in expected_hud_actions.items():
    button = action_dock.find(f"./button[@name='{button_name}']")
    assert button is not None and button.get("enabled") != "false"
    callback = button.find("./button.commit_callback")
    assert callback is not None
    assert callback.get("function") == "ForMe.HudAction"
    assert callback.get("parameter") == action_name
    page = drawer.find(f"./panel[@name='forme_hud_page_{action_name}']")
    assert page is not None and page.get("visible") == "false"
close_action = drawer.find("./button[@name='forme_hud_action_close']/button.commit_callback")
assert close_action is not None and close_action.get("function") == "ForMe.HudAction"
assert close_action.get("parameter") == "close"
assert "ForMe.HudAction" in viewer
assert 'drawer->setVisible(true);' in viewer
assert "ForMe.GestureAction" in viewer
assert "LLGestureMgr::instance().getActiveGestures()" in viewer
assert "LLGestureMgr::instance().playGesture(item_id)" in viewer
assert "LLGestureMgr::instance().stopGesture(item_id)" in viewer
assert 'getChild<LLScrollListCtrl>("forme_hud_gesture_list", false)' in viewer
gesture_list = drawer.find(".//scroll_list[@name='forme_hud_gesture_list']")
assert gesture_list is not None
assert drawer.find(".//button[@name='forme_hud_gesture_play']/button.commit_callback[@function='ForMe.GestureAction'][@parameter='toggle']") is not None
assert drawer.find(".//button[@name='forme_hud_gesture_refresh']/button.commit_callback[@function='ForMe.GestureAction'][@parameter='refresh']") is not None

assert 'drawer->setVisible(false);' in viewer
assert 'Floater.Toggle" parameter="gestures' not in hud_text
assert 'Floater.Show" parameter="snapshot' not in hud_text

world_map_xml = ET.parse(XUI / "floater_world_map.xml").getroot()
assert world_map_xml.get("title") == "Карта мира"
assert world_map_xml.find(".//*[@name='forme_map_title']").text == "Карта мира"
assert world_map_xml.find(".//*[@name='forme_region_query']").get("label") == "Найти регион"
assert world_map_xml.find(".//*[@name='forme_region_map']").get("label") == "Карта"
assert world_map_xml.find(".//*[@name='forme_region_cards']").get("label") == "Карточки"
assert world_map_xml.find(".//*[@name='forme_region_detail_tp']").get("label") == "Телепорт"
assert world_map_xml.find(".//*[@name='forme_region_detail_copy']").get("label") == "Копировать ссылку"
assert world_map_xml.find(".//*[@name='forme_region_close']").get("image_unselected") == "Forme_WMap_Clear"
assert world_map_xml.find(".//*[@name='forme_region_map']").get("image_overlay") == "Forme_WMap_Map"
assert world_map_xml.find(".//*[@name='Clear']/button.commit_callback").get("function") == "WMap.Clear"

login_xml = ET.parse(XUI / "panel_forme_login.xml").getroot()
assert login_xml.find(".//*[@name='forme_login_title']") is not None
assert login_xml.find(".//*[@name='forme_login_title']").text == "Авторизация"
assert login_xml.find(".//*[@name='username_text']").text == "Имя и фамилия аватара"
assert login_xml.find(".//*[@name='password_text']").text == "Пароль"
assert login_xml.find(".//*[@name='start_location_combo']/combo_box.item[@value='last']") is not None
assert login_xml.find(".//*[@name='start_location_combo']/combo_box.item[@value='last']").get("label") == "Последнее место"
assert login_xml.find(".//*[@name='connect_btn']") is not None

home_page = ET.parse(XUI / "panel_forme_home_page.xml").getroot()
assert home_page.tag == "panel" and home_page.get("name") == "workspace_home_page"
assert home_page.find(".//*[@name='workspace_home_enter_world']/button.commit_callback[@function='ForMe.Navigate'][@parameter='world']") is not None

# Embedded Home follows the approved ForMe launcher composition and uses only real-data placeholders.
assert home_page.find("./panel[@name='workspace_home_hero']") is not None
assert home_page.find(".//*[@name='workspace_home_hero_art'][@image_name='ForMe_Home_Hero']") is not None
for name, route in {
    "workspace_home_explore_open": "world",
    "workspace_home_social_open": "people",
    "workspace_home_create_open": "inventory",
    "workspace_home_style_open": "style",
    "workspace_home_market_open": "market",
    "workspace_home_shortcut_community": "community",
    "workspace_home_shortcut_settings": "settings",
}.items():
    assert home_page.find(f".//button[@name='{name}']/button.commit_callback[@function='ForMe.Navigate'][@parameter='{route}']") is not None
assert home_page.find(".//*[@name='workspace_home_online']") is not None
assert home_page.find(".//*[@name='workspace_home_regions']") is not None
assert "47 392" not in (XUI / "panel_forme_home_page.xml").read_text()
assert "12 641 208" not in (XUI / "panel_forme_home_page.xml").read_text()


sidebar_xml = ET.parse(XUI / "panel_forme_sidebar.xml").getroot()
sidebar_icons = sidebar_xml.findall(".//button[@image_overlay]")
assert sidebar_icons and all(node.get("image_overlay", "").startswith("ForMe_Icon_") for node in sidebar_icons)
sidebar_callbacks = sidebar_xml.findall(".//button.commit_callback")
assert sidebar_callbacks, "sidebar has no navigation callbacks"
assert all(node.get("function") == "ForMe.Navigate" for node in sidebar_callbacks), \
    "primary sidebar actions must stay in the workspace"
# Sidebar destinations have unique semantic glyphs and native toggle states.
expected_sidebar_icons = {
    "forme_sidebar_home": "ForMe_Icon_Home",
    "forme_sidebar_world": "ForMe_Icon_Globe",
    "forme_sidebar_people": "ForMe_Icon_Users",
    "forme_sidebar_inventory": "ForMe_Icon_Backpack",
    "forme_sidebar_fitting_room": "ForMe_Icon_Shirt",
    "forme_sidebar_community": "ForMe_Icon_UsersRound",
    "forme_sidebar_market": "ForMe_Icon_Store",
    "forme_sidebar_preferences": "ForMe_Icon_Settings",
}
for button_name, icon_name in expected_sidebar_icons.items():
    button = sidebar_xml.find(f".//button[@name='{button_name}']")
    assert button is not None and button.get("image_overlay") == icon_name
    assert button.get("is_toggle") == "true"
    assert button.get("image_overlay_selected_color") == "0.98 0.88 1 1"

assert not any(node.get("function") == "Floater.Toggle" for node in sidebar_callbacks)

viewer = (ROOT / "indra/newview/llviewerwindow.cpp").read_text()
hud_text = (XUI / "panel_forme_inworld_hud.xml").read_text()
header = (ROOT / "indra/newview/llviewerwindow.h").read_text()
assert "void navigateTo(const std::string& route);" in header
assert "void MainPanel::navigateTo(const std::string& route)" in viewer
assert "button->setToggleState(selected);" in viewer
assert 'forme_sidebar_community", route == "community"' in viewer
assert 'forme_workspace_home", show_home' in viewer
assert 'forme_workspace_world", show_world' in viewer

assert '"ForMe.Navigate"' in viewer
assert "ctrl->getParentByType<MainPanel>()" in viewer
assert viewer.index('"ForMe.Navigate"') < viewer.index('buildFromFile("main_view.xml")'), \
    "route callback must be registered before XUI callback resolution"
assert 'mMainView->navigateTo("home");' in viewer
assert 'mWorldViewPlaceholder = main_view->getChildView("world_view_rect")->getHandle();' in viewer
assert 'new_world_rect = mWorldViewPlaceholder.get()->calcScreenRect();' in viewer
assert 'const bool show_world = route == "world";' in viewer
assert 'const bool show_people = route == "people";' in viewer
assert 'const bool show_inventory = route == "inventory";' in viewer
assert 'createFromFile<LLPanel>(' in viewer
assert '"panel_forme_workspace_people.xml"' in viewer
assert '"panel_forme_workspace_inventory.xml"' in viewer
assert 'people_page->setVisible(show_people);' in viewer
assert 'inventory_page->setVisible(show_inventory);' in viewer
assert 'people_content->onOpen(LLSD());' in viewer
assert 'inventory_content->onOpen(LLSD());' in viewer
assert 'main_view.xml is built before gMenuHolder exists' in viewer
people_source = (ROOT / "indra/newview/llpanelpeople.cpp").read_text()
assert 'onOpen(key); });' in people_source
assert 'LLFloaterReg::showInstance("forme_groups", key)' not in people_source
assert 'content_host->setVisible(!show_world);' in viewer
assert 'if (top_bar) top_bar->setVisible(!show_world);' in viewer
assert 'if (sidebar) sidebar->setVisible(!show_world);' in viewer
assert 'if (inworld_hud) inworld_hud->setVisible(show_world);' in viewer

print("PASS native ForMe workspace shell, embedded Home, route callbacks and world placeholder contract")


# Social and inventory surfaces retain their native controls while presenting Russian UI labels.
people_xml = ET.parse(XUI / "panel_people.xml").getroot()
for name, label in {
    "forme_people_tab_0": "Рядом",
    "forme_people_tab_1": "Друзья",
    "forme_people_tab_2": "Группы",
    "forme_people_tab_3": "Недавние",
    "forme_people_tab_4": "Заблокированные",
    "forme_people_tab_5": "Списки контактов",
    "forme_people_find": "Поиск",
    "forme_people_groups_window": "Группы",
}.items():
    assert people_xml.find(f".//button[@name='{name}']").get("label") == label
inventory_xml = ET.parse(XUI / "panel_main_inventory.xml").getroot()
assert inventory_xml.find(".//filter_editor[@name='inventory search editor']").get("label") == "Поиск в инвентаре"
assert inventory_xml.find(".//combo_box[@name='forme_inventory_view']/combo_box.item[@value='All Items']").get("label") == "Всё"
for name, label in {
    "forme_category_all": "Все типы",
    "forme_category_clothing": "Одежда",
    "forme_category_objects": "Объекты",
    "forme_category_textures": "Текстуры",
    "forme_category_materials": "Материалы",
    "forme_category_scripts": "Скрипты",
    "forme_category_sounds": "Звуки",
    "forme_category_animations": "Анимации",
    "forme_category_gestures": "Жесты",
    "forme_category_landmarks": "Места",
    "forme_category_notecards": "Заметки",
    "forme_category_snapshots": "Снимки",
    "forme_category_settings": "Настройки",
    "forme_category_folders": "Папки",
}.items():
    assert inventory_xml.find(f".//button[@name='{name}']").get("label") == label

# MainPanel owns responsive geometry and resizes pages created before or after navigation.
viewer_cpp = (ROOT / "indra/newview/llviewerwindow.cpp").read_text()
viewer_header = (ROOT / "indra/newview/llviewerwindow.h").read_text()
reshape = viewer_cpp[viewer_cpp.index("void MainPanel::reshape("):
                     viewer_cpp.index("void MainPanel::navigateTo(")]
assert "void reshape(S32 width, S32 height, bool called_from_parent = true) override;" in viewer_header
assert "void MainPanel::reshape(S32 width, S32 height, bool called_from_parent)" in viewer_cpp
assert 'home_page->setShape(page_rect)' in reshape
assert 'people_page->setShape(page_rect)' in reshape
assert 'inventory_page->setShape(page_rect)' in reshape
assert "const S32 columns = sections.columns;" in reshape
assert "const bool compact_nav = width < 600;" in reshape
assert "ForMeHUD::homeViewport(width, height)" in reshape
assert "content_host->setShape(LLRect(viewport.left, viewport.top, viewport.right, viewport.bottom));" in reshape
assert "const S32 art_height = art_width * 92 / 164;" in reshape
assert "ForMeHUD::homeSections(page_width, page_height)" in reshape
assert "hero->setVisible(sections.heroVisible);" in reshape
assert "if (hero && sections.heroVisible)" in reshape
assert 'place(hero, "workspace_home_hero_art", hero_height, 0, 0, hero_width, hero_height);' in reshape
assert "status->setVisible(sections.statusVisible);" in reshape
assert "if (status && sections.statusVisible)" in reshape
assert "const bool show_features = sections.featuresVisible;" in reshape
assert reshape.index("if (!show_features) continue;") < reshape.index("place_home(card_names[i],")
assert "ForMeHUD::homeLowerRow(usable_width, available_lower_height," in reshape
assert "const bool show_lower = lower.visible;" in reshape
assert "const S32 lower_height = lower.height;" in reshape
assert 'world_card->setVisible(show_lower)' in reshape
assert 'shortcuts->setVisible(show_lower)' in reshape
assert 'const S32 button_width = lower.shortcutWidth;' in reshape

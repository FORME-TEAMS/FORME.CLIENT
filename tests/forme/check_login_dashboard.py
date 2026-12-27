#!/usr/bin/env python3
"""Verify the direct-login flow; an authenticated Home/Dashboard is not part of FORME.CLIENT."""
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
XUI = ROOT / "indra/newview/skins/default/xui"
login_en = ET.parse(XUI / "en/panel_forme_login.xml").getroot()
login_ru = ET.parse(XUI / "ru/panel_forme_login.xml").getroot()

def child(root, name):
    node = root.find(".//*[@name='%s']" % name)
    assert node is not None, name
    return node

for root in (login_en, login_ru):
    for name in ("forme_launcher", "forme_login_back", "forme_welcome_hub"):
        assert root.find(".//*[@name='%s']" % name) is None, name
    for name in ("forme_login_brand", "forme_login_title", "forme_login_settings",
                 "forme_login_forgot", "create_new_account_text", "forme_login_support"):
        child(root, name)
assert child(login_en, "login_widgets").get("visible") == "true"
for name in ("username_combo", "password_edit", "start_location_combo",
             "connect_btn", "remember_username_check", "remember_check",
             "remove_user_btn", "password_show_btn", "password_hide_btn"):
    child(login_en, name)

main_view = ET.parse(XUI / "en/main_view.xml").getroot()
assert main_view.find(".//*[@name='workspace_home_page']") is None
assert not (XUI / "en/panel_forme_home_page.xml").exists()
assert not (XUI / "en/floater_forme_home.xml").exists()
assert not (XUI / "ru/floater_forme_home.xml").exists()

viewer = (ROOT / "indra/newview/llviewerwindow.cpp").read_text()
registry = (ROOT / "indra/newview/llviewerfloaterreg.cpp").read_text()
assert 'mMainView->navigateTo("world");' in viewer
assert '"ForMe.EnterWorld"' not in viewer
assert '"ForMe.HomePlaces"' not in viewer
assert 'hideInstance("forme_home")' not in viewer
assert 'LLFloaterReg::add("forme_home"' not in registry

for name in ("forme_workspace_topbar", "forme_workspace_sidebar",
             "forme_inworld_hud", "workspace_content_host"):
    assert child(main_view, name).get("visible") == "false"
assert main_view.find(".//*[@name='world_view_rect']") is not None

login_cpp = (ROOT / "indra/newview/fspanellogin.cpp").read_text()
assert 'getChildView("login_widgets")->setVisible(true)' in login_cpp
assert 'getChild<LLButton>("forme_login_settings")->setClickedCallback' in login_cpp
assert 'LLFloaterReg::showInstance("preferences");' in login_cpp
assert 'getChild<LLTextBox>("forme_login_forgot")->setClickedCallback(onClickForgotPassword' in login_cpp
assert "ForMeHUD::loginArtwork(width, height, card_left," in login_cpp
print("PASS direct login -> authenticated world; no Home/Dashboard implementation remains")

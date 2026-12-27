#!/usr/bin/env python3
#  * @file
#  * @brief
#  *
#  * $LicenseInfo:firstyear=2026&license=viewerlgpl$
#  * Phoenix Firestorm Viewer Source Code
#  * Copyright (C) 2026, ForMe.World contributors.
#  *
#  * This library is free software; you can redistribute it and/or
#  * modify it under the terms of the GNU Lesser General Public
#  * License as published by the Free Software Foundation;
#  * version 2.1 of the License only.
#  *
#  * This library is distributed in the hope that it will be useful,
#  * but WITHOUT ANY WARRANTY; without even the implied warranty of
#  * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
#  * Lesser General Public License for more details.
#  *
#  * You should have received a copy of the GNU Lesser General Public
#  * License along with this library; if not, write to the Free Software
#  * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
#  *
#  * The Phoenix Firestorm Project, Inc., 1831 Oakwood Drive, Fairmont, Minnesota 56031-3225 USA
#  * http://www.firestormviewer.org
#  * $/LicenseInfo$
#
"""Validate all native chat lookups, dock commands and packaged HUD assets."""
from pathlib import Path
import re
import struct
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
BASE = ROOT / 'indra/newview/skins/default'
textures = {el.get('name'): el.get('file_name') for el in ET.parse(BASE/'textures/textures.xml').getroot()}
source = (ROOT/'indra/newview/fsfloaternearbychat.cpp').read_text()
source = re.sub(r'/\*[\s\S]*?\*/|//[^\n]*', '', source)
for skin in ('default', 'starlight', 'starlightcui', 'vintage'):
    root = ET.parse(ROOT/f'indra/newview/skins/{skin}/xui/en/floater_fs_nearby_chat.xml').getroot()
    names = [el.get('name') for el in root.iter() if el.tag not in ('floater.string', 'panel.string') and el.get('name')]
    assert len(names) == len(set(names)), (skin, 'duplicate native chat control')
    for name in re.findall(r'getChild(?:View|<[^>]+>)\("([^"\n]+)"\)', source):
        assert name in names, (skin, 'missing native chat control', name)
    assert root.get('width') == '380' and root.get('height') == '204'
    assert root.get('save_rect') == 'false' and root.get('can_close') == 'false'
    assert root.find(".//*[@name='forme_chat_legacy']").get('visible') == 'false'
    assert root.find(".//*[@name='chat_history']").get('message_header') == 'panel_forme_chat_header.xml'
    assert root.find(".//*[@name='chat_box']").tag == 'chat_editor'
    assert root.find(".//*[@name='send_chat']").get('image_overlay') == 'Forme_HUD_Send'
    for el in root.iter():
        for key in ('image_name', 'image_overlay', 'bg_opaque_image', 'image_unselected'):
            name = el.get(key, '')
            if name.startswith('Forme_'):
                assert name in textures and (BASE/'textures'/textures[name]).is_file(), (skin, name)
commands = {node.get('name'): node for node in ET.parse(ROOT/'indra/newview/app_settings/commands.xml').getroot()}
dock_defaults = ET.parse(BASE/'toolbars.xml').getroot().find('bottom_toolbar')
assert [node.get('name') for node in dock_defaults] == ['map', 'people', 'inventory', 'view', 'move']
for command, action, parameter in (
    ('view', 'View.ToggleCameraFloater', None),
    ('move', 'Floater.Toggle', 'moveview'),
):
    node = commands[command]
    assert node.get('available_in_toybox') == 'true'
    assert node.get('execute_function') == action and node.get('execute_parameters') == parameter
    assert node.get('icon') in textures
assert commands['marketplace'].get('available_in_toybox') == 'false'
ru = ET.parse(BASE/'xui/ru/strings.xml').getroot()
assert ru.find("string[@name='Command_View_Label']").text.strip() == 'Камера'
assert ru.find("string[@name='Command_Move_Label']").text.strip() == 'Движение'
for skin in ('default', 'starlight', 'starlightcui'):
    root = ET.parse(ROOT/f'indra/newview/skins/{skin}/xui/en/panel_toolbar_view.xml').getroot()
    assert root.find(".//*[@name='forme_compact_dock']") is None
    dock = root.find(".//toolbar[@name='toolbar_bottom']")
    assert dock.get('button_panel.bg_opaque_image') == 'Forme_HUD_Dock'
    assert dock.get('read_only') != 'true' and dock.get('visible') != 'false'
    assert dock.find('button_icon_and_text').get('image_selected') == 'Forme_HUD_Active'
    assert root.find(".//*[@name='forme_dock_margin']").get('height') == '24'
for path in (ROOT/'indra/newview/skins').glob('*/xui/*/floater_fs_nearby_chat.xml'):
    if path.parent.name == 'en': continue
    locale = ET.parse(path).getroot()
    assert locale.find(".//*[@name='ls_chat']") is None, (path, 'stale translated layout would restore old chat')
for name in ('Surface','Dock','Active','Input'):
    path = BASE/'textures'/textures['Forme_HUD_'+name]
    assert struct.unpack('>II', path.read_bytes()[16:24]) == (64,64)
header = ET.parse(BASE/'xui/en/panel_forme_chat_header.xml').getroot()
assert {'avatar_icon','user_name','time_box','header_ls'} <= {el.get('name') for el in header.iter()}
# Explicit display-only timestamp preferences; RU contributes labels by native XUI names.
expected_time = {'forme_time_nearby': ('FSShowTimestampsNearbyChat', 'Nearby chat', 'Чат рядом'), 'forme_time_im': ('FSShowTimestampsIM', 'Private and group chats', 'Личные и групповые чаты')}
for locale, submenu_label in (('en','Timestamps'),('ru','Время сообщений')):
    menu = ET.parse(BASE/f'xui/{locale}/menu_forme_chat_actions.xml').getroot()
    sub = menu.findall("context_menu[@name='forme_timestamps']")
    assert len(sub) == 1 and sub[0].attrib == {'label':submenu_label,'name':'forme_timestamps'}
    assert len(list(sub[0])) == 2
    for node, (name, (setting, en_label, ru_label)) in zip(sub[0], expected_time.items()):
        assert node.tag == 'menu_item_check'
        assert node.attrib == {'name':name,'label':(en_label if locale=='en' else ru_label)}
        assert len(menu.findall(f".//*[@name='{name}']")) == 1
        if locale == 'en':
            assert [child.tag for child in node] == ['menu_item_check.on_check','menu_item_check.on_click']
            assert [child.attrib for child in node] == [{'function':'CheckControl','parameter':setting},{'function':'ToggleControl','parameter':setting}]
        else:
            assert len(node) == 0
settings = ET.parse(ROOT/'indra/newview/app_settings/settings.xml').getroot()
settings_map = list(settings.find('map'))
for setting, _, _ in expected_time.values():
    positions = [i for i, n in enumerate(settings_map) if n.tag == 'key' and n.text == setting]
    assert len(positions) == 1
    props = list(settings_map[positions[0]+1]); fields = {props[i].text:(props[i+1].tag,props[i+1].text) for i in range(0,len(props),2)}
    assert fields['Type'] == ('string','Boolean') and fields['Persist'] == ('integer','1') and fields['Value'] == ('integer','1')
menu_cpp = (ROOT/'indra/newview/llviewermenu.cpp').read_text(encoding='utf-8')
assert 'view_listener_t::addMenu(new LLToggleControl(), "ToggleControl");' in menu_cpp
assert 'view_listener_t::addMenu(new LLCheckControl(), "CheckControl");' in menu_cpp
toggle = menu_cpp.split('class LLToggleControl : public view_listener_t',1)[1].split('class LLCheckControl : public view_listener_t',1)[0]
check = menu_cpp.split('class LLCheckControl : public view_listener_t',1)[1].split('class LLTogglePerAccountControl',1)[0]
assert 'gSavedSettings.getBOOL( control_name )' in toggle and 'gSavedSettings.setBOOL( control_name, !checked )' in toggle
assert 'gSavedSettings.getBOOL(callback_data)' in check and 'setBOOL' not in check
assert 'bool show_timestamps_nearby_chat = gSavedSettings.getBOOL("FSShowTimestampsNearbyChat");' in source
assert 'chat_args["show_time"] = show_timestamps_nearby_chat;' in source
im_source = (ROOT/'indra/newview/fsfloaterim.cpp').read_text(encoding='utf-8')
assert 'chat_args["show_time"] = gSavedSettings.getBOOL("FSShowTimestampsIM");' in im_source
print('PASS native timestamp preferences, chat controls, real history/editor, all skins, editable dock and default camera/movement actions and packaged line icons')

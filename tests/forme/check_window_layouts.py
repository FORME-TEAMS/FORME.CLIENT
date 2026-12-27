#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Check real window navigation, retained native controls and line-icon geometry."""
from pathlib import Path
import json
import re
import struct
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
BASE = ROOT / 'indra/newview/skins/default'
XUI = BASE / 'xui/en'

def resource(name):
    return ET.parse(XUI / name).getroot()

def child(root, name):
    result = root.find(".//*[@name='%s']" % name)
    assert result is not None, name
    return result

textures = {x.get('name'): x for x in ET.parse(BASE / 'textures/textures.xml').getroot()}
aliases = json.loads((BASE / 'textures/forme_ui/aliases.json').read_text())
for name, (filename, role, width, height, clip) in aliases.items():
    assert textures[name].get('file_name') == filename, name
    image = (BASE / 'textures' / filename).read_bytes()
    assert image[:8] == b'\x89PNG\r\n\x1a\n'
    assert struct.unpack('>II', image[16:24]) == (1024, 1024), name
    assert clip['right'] - clip['left'] == width and clip['top'] - clip['bottom'] == height
    for key, value in clip.items():
        assert int(textures[name].get('clip.' + key)) == value
        assert 0 <= value <= 1024
# Preserve the information carried by native item/permission states.
for first, second in [('Inv_Object', 'Inv_Object_Multi'),
                      ('Inv_CallingCard', 'Inv_CallingCardOffline'),
                      ('Inv_Favorite_Star_Content', 'Inv_Favorite_Star_Full'),
                      ('Profile_Perm_Online_Enabled', 'Profile_Perm_Online_Disabled'),
                      ('Profile_Perm_Find_Enabled', 'Profile_Perm_Find_Disabled'),
                      ('Profile_Perm_Objects_Enabled', 'Profile_Perm_Objects_Disabled')]:
    assert aliases[first][1:] != aliases[second][1:]
# Shipped skins and themes must not restore old filled icons or square controls.
for path in (ROOT / 'indra/newview/skins').glob('**/textures/textures.xml'):
    if path == BASE / 'textures/textures.xml':
        continue
    for node in ET.parse(path).getroot():
        name = node.get('name')
        if name in aliases:
            assert node.attrib == textures[name].attrib, (path, name)

registered = re.findall(r'LLFloaterReg::add\(\s*"([^"]+)"\s*,\s*"([^"]+)"',
                        (ROOT / 'indra/newview/llviewerfloaterreg.cpp').read_text())
registered_ids = {identifier for identifier, _ in registered}
assert not ({'buy_land', 'sell_land'} & registered_ids)
assert not (XUI / 'floater_buy_land.xml').exists()
assert not (XUI / 'floater_sell_land.xml').exists()
custom = {'add_payment_method', 'bulk_upload', 'fs_camera_small', 'fs_nearby_chat',
          'emoji_complete', 'mini_map', 'new_feature_notification', 'world_map', 'avatar_align_mini'}
framed = 0
for identifier, filename in registered:
    root = resource(filename)
    if identifier in custom:
        continue
    assert int(root.get('header_height', '0')) == (28 if filename in {'floater_moveview.xml', 'floater_camera.xml'} else 36 if filename in {'floater_forme_world_physics.xml', 'floater_market_catalog.xml', 'floater_tools.xml', 'floater_people.xml', 'floater_profile.xml', 'floater_preferences.xml', 'floater_fs_im_container.xml', 'floater_notifications_tabbed.xml'} else 44), filename
    assert root.get('header_icon') in textures, filename
    framed += 1

inventory = resource('panel_main_inventory.xml')
filters = {node.get('value') for node in child(inventory, 'filter_combo_box')}
buttons = child(inventory, 'forme_inventory_categories_body').findall('button')
assert len(buttons) == 15
for button in buttons:
    cb = button.find('button.commit_callback')
    assert cb.get('function') == 'ForMeInventory.Category'
    assert cb.get('parameter') in filters
    assert button.find('button.is_toggled_callback').get('function') == 'ForMeInventory.CategorySelected'
people = resource('panel_people.xml')
native_tabs = {x.get('name') for x in child(people, 'tabs').findall('panel')}
nav = [x for x in child(people, 'forme_people_navigation').findall('button') if x.get('name', '').startswith('forme_people_tab_')]
assert len(nav) == 6
assert {x.find('button.commit_callback').get('parameter') for x in nav} == native_tabs
assert child(people, 'tabs').get('hide_tabs') == 'true'
# The default grid fits before resize, then the People panel balances all three columns.
for first in nav:
    x, y = int(first.get('left')), int(first.get('top'))
    w, h = int(first.get('width')), int(first.get('height'))
    assert 0 <= x and x + w <= 442 and 0 <= y and y + h <= 64
    for second in nav:
        if first is second:
            continue
        sx, sy = int(second.get('left')), int(second.get('top'))
        sw, sh = int(second.get('width')), int(second.get('height'))
        assert x + w <= sx or sx + sw <= x or y + h <= sy or sy + sh <= y

# ForMe social and commerce windows keep their expanded, balanced geometry.
people_floater = resource('floater_people.xml')
assert int(people_floater.get('height')) == 500
assert int(child(people_floater, 'main_panel').get('height')) == 440
assert int(people.get('height')) == 420
market_listings = resource('floater_marketplace_listings.xml')
assert int(market_listings.get('width')) == 440
assert int(market_listings.get('height')) == 560
marketplace_shell = child(market_listings, 'marketplace_listings_panel')
assert marketplace_shell.get('width') is None and marketplace_shell.get('height') is None
assert marketplace_shell.get('right') == '-1' and marketplace_shell.get('bottom') == '-1'
group_picker = resource('floater_choose_group.xml')
assert int(group_picker.get('width')) == 360
assert int(child(group_picker, 'group list').get('width')) == 328
profile_permissions = resource('floater_profile_permissions.xml')
assert profile_permissions.get('bg_opaque_image') == 'Forme_Round_Window'
assert all(int(child(profile_permissions, name).get('width')) == 340
           for name in ('online_check', 'map_check', 'objects_check'))
experience_picker = resource('floater_experience_search.xml')
assert int(experience_picker.get('width')) >= int(experience_picker.get('min_width'))
group_titles = resource('floater_fs_group_titles.xml')
assert int(group_titles.get('width')) == 600
assert int(group_titles.get('height')) == 420
assert child(group_titles, 'title_list').get('height') is None
# Dialog controls use explicit anchors and balanced action rows, not only larger shells.
assert child(group_titles, 'filter_input').get('left') == '16'
assert child(group_titles, 'filter_input').get('right') == '-16'
assert child(group_titles, 'title_list').get('top') == '52'
assert child(group_titles, 'title_list').get('bottom') == '-88'
for name in ('btnSetRegion', 'btnInfo', 'btnActivate', 'btnRefresh'):
    assert child(group_titles, name).get('bottom') == '-52', name
for name in ('btnSetRegionManual', 'btnClearRegion'):
    assert child(group_titles, name).get('follows') == 'left|bottom', name
assert child(group_titles, 'use_default_title').get('bottom') == '-20'
assert child(group_titles, 'btnSetDefault').get('bottom') == '-18'
contact_add = resource('floater_fs_contact_add.xml')
assert int(contact_add.get('width')) == 380 and int(contact_add.get('height')) == 190
assert child(contact_add, 'textfield').get('right') == '-20'
assert int(child(contact_add, 'contact_sets').get('width')) == 300
display_name = resource('floater_display_name.xml')
assert int(display_name.get('width')) == 500
assert int(child(display_name, 'display_name_editor').get('width')) == 460
assert int(child(display_name, 'display_name_confirm').get('width')) == 330
assert int(child(display_name, 'reset_btn').get('height')) == 28
assert all(int(child(display_name, name).get('height')) == 23
           for name in ('save_btn', 'cancel_btn'))
resident_picker = resource('floater_avatar_picker.xml')
assert int(resident_picker.get('width')) == 560
assert int(resident_picker.get('height')) == 460
resident_tabs = child(resident_picker, 'ResidentChooserTabs')
assert resident_tabs.get('left') == '16' and resident_tabs.get('right') == '-16'
for name in ('SearchPanel', 'FriendsPanel', 'NearMePanel', 'SearchPanelUUID', 'ContactSetsPanel'):
    panel = child(resident_tabs, name)
    assert panel.get('follows') == 'all' and panel.get('right') == '-4', name
for name in ('SearchResults', 'Friends', 'NearMe', 'SearchResultsUUID'):
    listing = child(resident_tabs, name)
    assert listing.get('right') == '-4' and int(listing.get('height')) >= 250, name
assert child(resident_tabs, 'Find').get('width') == '64'
assert child(resident_tabs, 'FindUUID').get('width') == '64'
for name in ('ok_btn', 'cancel_btn'):
    assert child(resident_picker, name).get('bottom') == '-42'
delete_preset = resource('floater_delete_pref_preset.xml')
assert int(delete_preset.get('width')) == 360 and int(delete_preset.get('height')) == 190
for name in ('delete', 'cancel'):
    assert child(delete_preset, name).get('follows') == 'right|bottom'
    assert child(delete_preset, name).get('bottom') == '-18'
search_replace = resource('floater_search_replace.xml')
assert int(search_replace.get('width')) == 500 and int(search_replace.get('height')) == 190
for name in ('search_btn', 'replace_btn', 'replace_all_btn'):
    assert child(search_replace, name).get('bottom') == '-18'
assert child(search_replace, 'search_text').get('follows') == 'left|top|right'
assert child(search_replace, 'replace_text').get('follows') == 'left|top|right'
teleport_history = resource('floater_fs_teleporthistory.xml')
assert int(teleport_history.get('width')) == 480
assert int(teleport_history.get('min_width')) == 460
history_placeholder = child(teleport_history, 'history_placeholder')
assert history_placeholder.get('left') == '16'
assert history_placeholder.get('right') == '-16'
assert history_placeholder.get('bottom') == '-48'
history_actions = child(teleport_history, 'button_panel')
assert history_actions.get('bottom') == '-12'
history_stack = child(history_actions, 'bottom_bar_ls0')
assert int(history_stack.get('width')) == 448
inner_history_stack = child(history_stack, 'show_lm_panel')
assert int(child(inner_history_stack, 'bottom_bar_ls1').get('width')) == 448
history_button_stack = child(inner_history_stack, 'bottom_bar_ls1')
for name, width in (('teleport_btn_lp', 132), ('chat_btn_lp', 112), ('profile_btn_lp', 172)):
    assert int(child(history_button_stack, name).get('width')) == width, name
first_life_profile = resource('panel_profile_firstlife.xml')
first_life_photo = child(first_life_profile, 'real_world_pic')
assert int(first_life_photo.get('width')) == 220
assert int(first_life_photo.get('height')) == 220
for name in ('fl_upload_image', 'fl_change_image', 'fl_remove_image', 'btn_preview'):
    control = child(first_life_profile, name)
    assert control.get('left') == '250' or control.get('left_delta') == '0'
    assert int(control.get('height')) == 28
first_life_description = child(first_life_profile, 'fl_description_edit')
assert first_life_description.get('top') == '242'
assert first_life_description.get('bottom') == '-54'
for name in ('fl_save_changes', 'fl_discard_changes'):
    action = child(first_life_profile, name)
    assert action.get('bottom') == '-14' and int(action.get('height')) == 28
profile_notes = resource('panel_profile_notes.xml')
assert child(profile_notes, 'status_message').get('top') == '10'
assert child(profile_notes, 'notes_edit').get('bottom') == '-54'
for name in ('notes_save_changes', 'notes_discard_changes'):
    action = child(profile_notes, name)
    assert action.get('bottom') == '-14' and int(action.get('height')) == 28
second_life_profile = resource('panel_profile_secondlife.xml')
assert int(child(second_life_profile, 'name_holder').get('width')) == 430
assert int(child(second_life_profile, 'set_name').get('left')) == 520
assert int(child(second_life_profile, 'forme_profile_about_card').get('width')) == 482
assert int(child(second_life_profile, 'sl_description_edit').get('width')) == 328
assert int(child(second_life_profile, 'buttonstack').get('width')) == 202
picks_profile = resource('panel_profile_picks.xml')
picks_header = child(picks_profile, 'buttons_header')
assert int(child(picks_header, 'new_btn').get('height')) == 24
assert int(child(picks_header, 'delete_btn').get('height')) == 24
assert int(child(picks_profile, 'tab_picks').get('left')) == 8
assert int(child(picks_profile, 'picks_panel_text').get('left')) == 24
classified_profile = resource('panel_profile_classifieds.xml')
classified_header = child(classified_profile, 'buttons_header')
for name in ('new_btn', 'delete_btn'):
    assert int(child(classified_header, name).get('height')) == 28
    assert int(child(classified_header, name).get('width')) == 96
assert int(child(classified_profile, 'tab_classifieds').get('left')) == 8
assert int(child(classified_profile, 'classifieds_panel_text').get('left')) == 24
# Contacts use a stable list column and one consistently anchored action rail.
friends_panel = resource('panel_fs_contacts_friends.xml')
for name in ('im_btn', 'profile_btn', 'offer_teleport_btn', 'map_btn',
             'pay_btn', 'remove_btn', 'add_btn'):
    action = child(friends_panel, name)
    assert action.get('right') == '-1', name
    assert action.get('follows') == 'top|right', name
assert child(friends_panel, 'friend_count').get('bottom') == '-4'
groups_panel = resource('panel_fs_contacts_groups.xml')
groups_list = child(groups_panel, 'group_list')
assert groups_list.get('left') == '7' and groups_list.get('right') == '-92'
assert groups_list.get('top') == '30' and groups_list.get('bottom') == '-29'
assert child(groups_panel, 'info_border').get('right') == '-92'
for name in ('chat_btn', 'info_btn', 'titles_btn', 'activate_btn',
             'favorite_btn', 'leave_btn', 'create_btn', 'search_btn', 'invite_btn'):
    assert child(groups_panel, name).get('right') == '-1', name
assert child(groups_panel, 'groupcount').get('bottom') == '-5'
contact_sets = resource('panel_fs_contacts_sets.xml')
contact_list = child(contact_sets, 'contact_list')
assert contact_list.get('left') == '6' and contact_list.get('right') == '-92'
assert contact_list.get('top') == '53' and contact_list.get('bottom') == '-29'
for name in ('add_btn', 'move_btn', 'remove_btn', 'profile_btn', 'start_im_btn',
             'offer_teleport_btn', 'set_pseudonym_btn', 'remove_pseudonym_btn',
             'remove_displayname_btn'):
    action = child(contact_sets, name)
    assert action.get('right') == '-6' and action.get('height') == '22', name
assert child(contact_sets, 'member_count').get('right') == '-92'
# Marketplace uses the full content width, with a distinct toolbar, tabs and drop zone.
marketplace = resource('panel_marketplace_listings.xml')
assert marketplace.get('width') is None and marketplace.get('height') is None
assert marketplace.get('right') == '-1' and marketplace.get('bottom') == '-1'
market_toolbar = child(marketplace, 'tool_panel')
assert market_toolbar.get('width') is None and market_toolbar.get('right') == '-1'
assert child(market_toolbar, 'audit_btn').get('right') == '-2'
market_tabs_panel = child(marketplace, 'tab_container_panel')
assert market_tabs_panel.get('top') == '30' and market_tabs_panel.get('bottom') == '-45'
assert market_tabs_panel.get('height') is None
market_filter = child(market_tabs_panel, 'filter_editor')
assert market_filter.get('width') is None and market_filter.get('right') == '-1'
market_tabs = child(market_tabs_panel, 'marketplace_filter_tabs')
assert market_tabs.get('height') is None and market_tabs.get('width') is None
assert market_tabs.get('right') == '-1' and market_tabs.get('bottom') == '-1'
market_drop = child(marketplace, 'marketplace_drop_zone')
assert market_drop.get('bottom') == '-4' and market_drop.get('width') is None
assert market_drop.get('right') == '-2'
for name in ('inventory', 'listed', 'unassociated', 'unlisted'):
    page = resource('panel_marketplace_listings_' + name + '.xml')
    assert page.get('width') is None and page.get('height') is None, name
    assert page.get('right') == '-1' and page.get('bottom') == '-1', name
# Search details flex with the window; the action groups share a clean footer row.
search_window = resource('floater_fs_search.xml')
search_tabs = child(search_window, 'ls_tabs')
assert search_tabs.get('right') == '-1' and search_tabs.get('bottom') == '-4'
search_details = child(search_window, 'panel_ls_details')
assert search_details.get('left') == '412'
assert search_details.get('right') == '-2' and search_details.get('bottom') == '-2'
search_description = child(search_details, 'desc')
assert search_description.get('bottom') == '-44'
assert search_description.get('follows') == 'left|top|right|bottom'
for name in ('people_profile_btn', 'people_message_btn', 'people_friend_btn',
             'group_profile_btn', 'group_message_btn', 'group_join_btn',
             'teleport_btn', 'map_btn', 'event_reminder_btn'):
    action = child(search_details, name)
    assert int(action.get('height')) == 28 and int(action.get('width')) == 112, name
search_browser = resource('floater_search.xml')
assert int(child(search_browser, 'external_controls').get('width')) == 770
assert int(child(search_browser, 'statusbartext').get('width')) == 680
assert child(search_browser, 'reload').get('left') == '75'
assert child(search_browser, 'address').get('right') == '-26'
market_browser = resource('floater_marketplace.xml')
assert child(market_browser, 'reload').get('left') == '75'
assert child(market_browser, 'address').get('right') == '-26'
profile_texture = resource('floater_profile_texture.xml')
assert profile_texture.get('bg_opaque_image') == 'Forme_Round_Window'

item = resource('sidepanel_item_info.xml')
assert child(item, 'CheckOwnerModify').get('left') != child(item, 'CheckNextOwnerModify').get('left')
assert child(item, 'item_scroll_container').find("./layout_stack[@name='main_stack']") is not None
move = resource('floater_moveview.xml')
for name in ['forward btn', 'backward btn', 'move left btn', 'move right btn']:
    assert child(move, name).tag in ['joystick_turn', 'joystick_slide'], name
# All eight directions and all three modes must fit the compact movement window,
# including for users whose previous version saved a much larger rectangle.
def fits(widget, parent):
    left, top, width, height = (int(widget.get(k)) for k in ('left', 'top', 'width', 'height'))
    assert 0 <= left < left + width <= int(parent.get('width')), widget.attrib
    assert 0 <= top < top + height <= int(parent.get('height')), widget.attrib

assert move.get('can_resize') == 'false' and int(move.get('width')) <= 280
assert int(move.get('min_height')) == int(move.get('height')) + int(move.get('header_height'))
directions = child(move, 'forme_layout_move_directions')
mode_stack = child(move, 'forme_layout_move_modes')
assert len(directions) == 8 and len(child(move, 'panel_modes')) == 3
for block in (directions, mode_stack):
    fits(block, move)
assert int(directions.get('left')) + int(directions.get('width')) < int(mode_stack.get('left'))
for button in directions:
    fits(button, directions)
for button in child(move, 'panel_modes'):
    fits(button, child(move, 'panel_modes'))
# Leave enough room for Stop Flying and Flycam to appear together.
assert int(child(move, 'modes_container').get('width')) >= 160
for skin in ('default', 'starlightcui'):
    themed = ET.parse(ROOT / f'indra/newview/skins/{skin}/xui/en/floater_moveview.xml').getroot()
    assert themed.attrib == move.attrib
movement_ru = ET.parse(BASE / 'xui/ru/floater_moveview.xml').getroot()
assert len(child(movement_ru, 'panel_modes').findall('button')) == 3
# The stock inventory starts in a narrow right-side window. Its four built-in tabs
# fit at minimum width, and custom tabs can still use native tab scrolling.
inv_floater = resource('floater_my_inventory.xml')
inv_tabs = child(inventory, 'inventory filter tabs')
inv_tree = child(inventory, 'default_inventory_panel')
assert int(inv_floater.get('width')) <= 400 and inv_floater.get('right') == '-16'
assert inv_floater.get('can_resize') == 'true' and inv_floater.get('save_rect') == 'true'
tab_room = (int(inv_floater.get('min_width')) - int(inv_tree.get('left')) + int(inv_tree.get('right'))
            - int(inv_tabs.get('left')) + int(inv_tabs.get('right')))
assert len(inv_tabs) * int(inv_tabs.get('tab_max_width')) + 16 <= tab_room
assert inv_tabs.get('right') == inv_tabs.get('bottom') == '-4'
category_scroll = child(inventory, 'forme_inventory_categories')
assert category_scroll.get('visible') == 'false'
assert int(category_scroll.get('width')) - int(child(inventory, 'forme_inventory_categories_body').get('width')) >= 20
assert child(inventory, 'filter_combo_box').find("./combo_box.item[@value='filter_type_custom']") is not None
assert child(inventory, 'forme_inventory_item_actions').get('enabled') == 'false'
assert child(inventory, 'forme_inventory_item_actions').get('right') == '-33'
assert child(people, 'panel_radar').get('right') == child(people, 'panel_radar').get('bottom') == '-1'
camera = resource('floater_camera.xml')
assert int(camera.get('min_height')) == int(camera.get('height')) + int(camera.get('header_height'))
assert camera.get('can_resize') == 'false' and int(camera.get('width')) == 340
for block in ('buttons_panel', 'zoom', 'preset_buttons_panel'):
    fits(child(camera, block), camera)
for item in child(camera, 'buttons_panel'):
    if item.get('visible') != 'false':
        fits(item, child(camera, 'buttons_panel'))
assert child(camera, 'cam_rotate_stick').tag == 'joystick_rotate'
assert child(camera, 'cam_track_stick').tag == 'joystick_track'
assert int(child(camera, 'zoom').get('top')) + int(child(camera, 'zoom').get('height')) <= int(child(camera, 'preset_buttons_panel').get('top'))
# Fail if a new icon binding is missing in any modified native resource.
for path in XUI.rglob('*.xml'):
    root = ET.parse(path).getroot()
    for node in root.iter():
        for key, value in node.attrib.items():
            if value.startswith('Forme_UI_'):
                assert value in textures, (path.name, node.get('name'), key, value)
# Group Profile accordion and footer stay inside the actual side-tray width.
group_profile = resource('panel_group_info_sidetray.xml')
group_content = child(group_profile, 'group_info_content')
group_layout = child(group_content, 'layout')
assert group_layout.get('right') == '-8' and group_layout.get('width') is None
group_accordions = child(group_layout, 'group_accordions')
assert group_accordions.get('right') == '-1'
assert group_accordions.get('width') is None and group_accordions.get('height') == '506'
group_tabs = child(group_accordions, 'groups_accordion')
assert group_tabs.get('right') == '-1'
assert group_tabs.get('width') is None and group_tabs.get('height') == '506'
group_footer = child(group_profile, 'button_row_ls')
assert group_footer.get('right') == '-6' and group_footer.get('width') is None
# Group Experiences uses the full accordion width and height instead of a 200x300 box.
group_experiences = resource('panel_experiences.xml')
assert group_experiences.get('right') == '-3' and group_experiences.get('bottom') == '-3'
assert group_experiences.get('width') is None and group_experiences.get('height') is None
experiences_stack = group_experiences.find('layout_stack')
assert experiences_stack is not None
assert experiences_stack.get('right') == '-1' and experiences_stack.get('bottom') == '-4'
# Classified detail view can resize without covering its persistent action footer.
classified_window = resource('floater_classified.xml')
assert classified_window.get('can_resize') == 'true'
assert classified_window.get('width') == '420' and classified_window.get('height') == '680'
assert classified_window.get('min_width') == '380' and classified_window.get('min_height') == '520'
classified = resource('panel_classified_info.xml')
classified_scroll = child(classified, 'profile_scroll')
assert classified_scroll.get('follows') == 'all'
assert classified_scroll.get('right') == '-10' and classified_scroll.get('bottom') == '-48'
assert classified_scroll.get('width') is None and classified_scroll.get('height') is None
classified_content = child(classified_scroll, 'scroll_content_panel')
assert classified_content.get('right') == '-27' and classified_content.get('width') is None
classified_footer = child(classified, 'buttons')
assert classified_footer.get('bottom') == '-5' and classified_footer.get('right') == '-9'
classified_actions = child(classified_footer, 'layout_stack1')
assert classified_actions.get('right') == '-1' and classified_actions.get('width') is None
# Marketplace Listings content follows its resizable shell instead of retaining 420px widths.
marketplace_window = resource('floater_marketplace_listings.xml')
assert int(marketplace_window.get('min_width')) == 380
marketplace_shell = child(marketplace_window, 'marketplace_listings_panel')
assert marketplace_shell.get('width') is None and marketplace_shell.get('height') is None
assert marketplace_shell.get('right') == '-1'
market_background = child(marketplace_shell, 'background_panel')
assert market_background.get('width') is None and market_background.get('height') is None
assert market_background.get('right') == '-10' and market_background.get('bottom') == '-1'
market_placeholder = child(market_background, 'marketplace_listings_inventory_placeholder_panel')
assert market_placeholder.get('width') is None and market_placeholder.get('height') is None
assert child(market_background, 'panel_marketplace_listing').get('right') == '-1'
market_progress = child(marketplace_shell, 'initialization_progress_indicator')
assert market_progress.get('width') is None and market_progress.get('height') is None
market_progress_row = market_progress.find("./layout_panel[@height='24']/layout_stack[@orientation='horizontal']")
assert market_progress_row is not None and market_progress_row.get('width') is None
market_panel = resource('panel_marketplace_listings.xml')
assert market_panel.get('width') is None and market_panel.get('height') is None
assert market_panel.get('right') == '-1' and market_panel.get('bottom') == '-1'
market_tabs_panel = child(market_panel, 'tab_container_panel')
assert market_tabs_panel.get('width') is None and market_tabs_panel.get('right') == '-1'
market_filter = child(market_tabs_panel, 'filter_editor')
assert market_filter.get('width') is None and market_filter.get('right') == '-1'
market_tabs = child(market_tabs_panel, 'marketplace_filter_tabs')
assert market_tabs.get('width') is None and market_tabs.get('height') is None
assert market_tabs.get('right') == '-1' and market_tabs.get('bottom') == '-1'
assert child(market_panel, 'marketplace_drop_zone').get('width') is None
# Contacts tabs follow the resizable shell down to the declared minimum width.
contacts = resource('floater_fs_contacts.xml')
assert int(contacts.get('min_width')) == 420
contacts_tabs = child(contacts, 'friends_and_groups')
assert contacts_tabs.get('width') is None and contacts_tabs.get('height') is None
assert contacts_tabs.get('follows') == 'all'
assert contacts_tabs.get('left') == '16' and contacts_tabs.get('right') == '-16'
assert contacts_tabs.get('top') == '12' and contacts_tabs.get('bottom') == '-16'
# IM session cannot shrink below the combined speakers and conversation columns.
im_session = resource('floater_im_session.xml')
assert int(im_session.get('min_width')) == 480
im_panels = child(im_session, 'main_stack').find("./layout_panel[@name='body_panel']/layout_stack[@name='im_panels']")
assert im_panels is not None
assert int(child(im_panels, 'speakers_list_panel').get('width')) == 170
assert int(child(im_panels, 'right_part_holder').get('min_width')) == 300
# Notification Center's tab list and footer flex inside the resizable shell.
notifications = resource('floater_notifications_tabbed.xml')
assert int(notifications.get('min_width')) == 460
notification_stack = child(notifications, 'TabButtonsStack')
assert notification_stack.get('width') is None and notification_stack.get('height') is None
assert notification_stack.get('right') == '-16' and notification_stack.get('bottom') == '-16'
notification_content = child(notification_stack, 'TabButtonsLayoutPanel')
assert notification_content.get('auto_resize') == 'true'
assert notification_content.get('height') is None and notification_content.get('follows') == 'all'
notification_tabs = child(notification_content, 'notifications_tab_container')
assert notification_tabs.get('height') is None and notification_tabs.get('bottom') == '-42'
assert int(notification_tabs.get('tab_min_width')) == 132
notification_actions = child(notification_content, 'ButtonsStack')
assert notification_actions.get('bottom') == '-1'
assert notification_actions.get('follows') == 'left|right|bottom'
# Group Profile tabs fit the 313px content column without fixed-width overflow.
group_general = resource('panel_group_general.xml')
assert int(group_general.get('width')) == 313
general_content = child(group_general, 'group_general_panel')
assert general_content.get('right') == '-3' and general_content.get('width') is None
for name in ('info_border', 'group_key', 'founder_name'):
    control = child(general_content, name)
    assert control.get('right') == '-75' and control.get('width') is None, name
assert child(general_content, 'join_cost_text').get('right') == '-70'
general_preferences = child(general_content, 'group_preferences_layout')
assert general_preferences.get('right') == '-1'
assert int(child(general_preferences, 'user_preferences_container').get('width')) == 150
assert int(child(general_preferences, 'group_preferences_container').get('width')) == 150
for name in ('list_groups_in_profile', 'receive_notices', 'receive_chat'):
    assert int(child(general_content, name).get('width')) == 140, name
group_roles = resource('panel_group_roles.xml')
assert int(group_roles.get('width')) == 313
roles_tabs = child(group_roles, 'roles_tab_container')
members_tab = child(roles_tabs, 'members_sub_tab')
roles_tab = child(roles_tabs, 'roles_sub_tab')
for name, width in (('member_invite', 70), ('member_eject', 60),
                    ('member_ban', 90), ('export_list', 70)):
    assert int(child(members_tab, name).get('width')) == width, name
for name in ('role_create', 'role_copy', 'role_delete'):
    assert int(child(roles_tab, name).get('width')) == 88, name
assert child(group_roles, 'banlist_sub_tab').get('width') is None
assert child(child(group_roles, 'roles_footer'), 'role_description').get('width') is None
group_notices = resource('panel_group_notices.xml')
assert int(group_notices.get('width')) == 313
notice_composer = child(group_notices, 'panel_create_new_notice')
assert notice_composer.get('right') == '-1' and notice_composer.get('width') is None
for name in ('create_subject', 'create_message', 'create_inventory_name', 'drop_target'):
    control = child(notice_composer, name)
    assert control.get('right') == '-4' and control.get('width') is None, name
notice_history = child(group_notices, 'panel_view_past_notice')
assert notice_history.get('right') == '-1' and notice_history.get('width') is None
for name in ('lbl7', 'view_subject', 'view_message', 'view_inventory_name'):
    assert child(notice_history, name).get('right') == '-10', name
group_land = resource('panel_group_land_money.xml')
assert int(group_land.get('width')) == 313
print(f'PASS {framed} registered frames, {len(aliases)} line-icon aliases, native category/tab navigation and retained joystick classes')

# A negative-zero anchor becomes integer zero in LLView::applyXUILayout,
# collapsing the content to its parent's near edge. Check every commerce layer.
for path in XUI.glob('*marketplace_listings*.xml'):
    for node in ET.parse(path).iter():
        assert node.get('right') != '-0' and node.get('bottom') != '-0', (path, node.get('name'))
        if node.get('left') is not None and node.get('right') is not None:
            left, right = int(node.get('left')), int(node.get('right'))
            # Parent-relative right edges must produce positive widths at minimum size.
            if left >= 0 and right < 0:
                assert 380 + right > left, (path, node.get('name'))
status = resource('panel_status_bar.xml')
for name in ('forme_hud_brand', 'forme_hud_location'):
    assert len(status.findall(".//*[@name='%s']" % name)) == 1, name
    assert status.find("./*[@name='%s']" % name) is not None, name
assert child(resource('panel_toolbar_view.xml'), 'toolbar_bottom').find('button_icon_and_text').get('image_overlay_max_size') == '26'
appearance = resource('floater_my_appearance.xml')
assert int(appearance.get('width')) <= 480
assert appearance.get('rect_control_suffix') == '_forme_compact_v2'
for item in resource('floater_camera.xml').findall('.//panel_camera_item'):
    assert item.find('panel_camera_item.text').get('visible') == ('true' if item.get('name') in {'front_view','group_view','rear_view'} else 'false')
print('PASS commerce anchors, unique top-level HUD labels, compact dock icons and outfit geometry')

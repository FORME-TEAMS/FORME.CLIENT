#!/usr/bin/env python3
"""Fast source checks; these do not replace a complete viewer build.

$LicenseInfo:firstyear=2026&license=viewerlgpl$
Copyright (C) 2026 ForMe.World contributors.

This library is free software; you can redistribute it and/or
modify it under the terms of the GNU Lesser General Public
License as published by the Free Software Foundation;
version 2.1 of the License only.

This library is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public
License along with this library; if not, write to the Free Software
Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA.
$/LicenseInfo$
"""
import pathlib
import re
import subprocess
import sys
import tempfile
import xml.etree.ElementTree as ET

ROOT = pathlib.Path(__file__).resolve().parents[1]


def main():
    errors = []
    tracked = set(subprocess.check_output(
        ['git', 'ls-files'], cwd=ROOT, text=True).splitlines())
    # Character definitions are runtime-critical viewer assets referenced by CMake.
    # Keep them in Git so a source-only checkout can configure and package the viewer.
    character_assets = (
        'indra/newview/character/attentions.xml',
        'indra/newview/character/attentionsN.xml',
        'indra/newview/character/avatar_lad.xml',
        'indra/newview/character/avatar_skeleton.xml',
        'indra/newview/character/genepool.xml',
    )
    for rel in character_assets:
        if rel not in tracked:
            errors.append(f'missing required character asset {rel}')
        else:
            try:
                ET.parse(ROOT / rel)
            except (ET.ParseError, OSError) as error:
                errors.append(f'invalid character asset {rel}: {error}')

    # Validate actual avatar-definition references, not just the XML container.
    # Packaging globs alone cannot detect a partially missing asset set.
    definition = ROOT / 'indra/newview/character/avatar_lad.xml'
    try:
        for node in ET.parse(definition).getroot().iter():
            for value in node.attrib.values():
                if value.lower().endswith(('.llm', '.tga')):
                    rel = 'indra/newview/character/' + value
                    if rel not in tracked or not (ROOT / rel).is_file():
                        errors.append(f'missing referenced avatar asset {rel}')
    except (ET.ParseError, OSError):
        pass  # Reported by the definition check above.

    # Every default settings file loaded at startup must define a non-empty
    # Comment for each LLControlVariable. Validate the full default settings set.
    settings_paths = (
        'indra/newview/app_settings/settings.xml',
        'indra/newview/app_settings/settings_per_account.xml',
        'indra/newview/app_settings/settings_crash_behavior.xml',
        'indra/newview/app_settings/ignorable_dialogs.xml',
    )
    for rel in settings_paths:
        settings_path = ROOT / rel
        try:
            settings_root = ET.parse(settings_path).getroot()
            settings_map = settings_root.find('map')
            if settings_map is None:
                errors.append(f'{rel}: root LLSD map is missing')
                continue
            entries = list(settings_map)
            for index in range(0, len(entries) - 1, 2):
                key_node, control_map = entries[index:index + 2]
                if key_node.tag != 'key' or control_map.tag != 'map':
                    continue
                fields = list(control_map)
                field_names = {
                    fields[i].text for i in range(0, len(fields) - 1, 2)
                    if fields[i].tag == 'key'
                }
                if not {'Type', 'Persist', 'Value'}.issubset(field_names):
                    continue
                comment = next((
                    fields[i + 1] for i in range(0, len(fields) - 1, 2)
                    if fields[i].tag == 'key' and fields[i].text == 'Comment'
                ), None)
                if comment is None or comment.tag != 'string' or not (comment.text or '').strip():
                    errors.append(
                        f'{rel}: control {key_node.text or "<unnamed>"} '
                        'must have a non-empty Comment'
                    )
        except (ET.ParseError, OSError) as error:
            errors.append(f'invalid {rel}: {error}')

    # Check literal entries in source/header lists against the complete Git tree,
    # including in sparse working copies. Generated variable paths are skipped.
    for rel in ('indra/cmake/CMakeLists.txt', 'indra/newview/CMakeLists.txt'):
        path = ROOT / rel
        for block in re.finditer(
                r'(?:set|list)\s*\((?:APPEND\s+)?\w*(?:SOURCE_FILES|HEADER_FILES)\b([^)]*)\)',
                path.read_text(), re.S):
            body = re.sub(r'#[^\n]*', '', block.group(1))
            for token in body.split():
                token = token.strip('"')
                if '$' in token or not re.search(r'\.(?:cpp|h|cmake)$', token):
                    continue
                target = (path.parent.relative_to(ROOT) / token).as_posix()
                if target not in tracked:
                    errors.append(f'{rel}: missing source {token}')

    literal = re.compile(
        r'getChild\s*<\s*(LLTextBox|LLLineEditor)\s*>\s*\([^;]*?\)\s*->\s*setText\s*\(\s*"', re.S)
    for path in (ROOT / 'indra/newview').glob('*.cpp'):
        source = path.read_text()
        for match in literal.finditer(source):
            line = source.count('\n', 0, match.start()) + 1
            errors.append(f'{path.name}:{line}: use std::string or LLStringExplicit for {match.group(1)}::setText')

    # Do not reintroduce Chromium to repair compilation after browser removal.
    # CMake/package checks alone miss leftover includes and version macros in
    # C++ files, which otherwise fail only during the full viewer compilation.
    browser_header = re.compile(
        r'^\s*#\s*include\s*[<"](?:cef/|(?:include/)?cef_|dullahan)', re.M)
    browser_version = re.compile(
        r'\b(?:DULLAHAN_VERSION_\w+|CEF_VERSION(?:_\w+)?|CHROME_VERSION_\w+)\b')
    for rel in sorted(tracked):
        if not rel.startswith('indra/') or pathlib.Path(rel).suffix not in ('.cpp', '.h'):
            continue
        path = ROOT / rel
        if not path.is_file():
            continue  # Not materialized in a sparse working copy.
        source = re.sub(r'/\*[\s\S]*?\*/|//[^\n]*', '',
                        path.read_text(errors='replace'))
        if browser_header.search(source) or browser_version.search(source):
            errors.append(f'{rel}: deleted browser header or version dependency')
    for rel in ('indra/CMakeLists.txt', 'indra/media_plugins/CMakeLists.txt',
                'indra/cmake/CMakeLists.txt', 'indra/newview/CMakeLists.txt'):
        source = re.sub(r'#[^\n]*', '', (ROOT / rel).read_text())
        if re.search(r'CEFPlugin|media_plugins/cef|add_subdirectory\s*\(\s*cef\b', source, re.I):
            errors.append(f'{rel}: deleted CEF build dependency')
    packages = ET.parse(ROOT / 'autobuild.xml')
    if any((key.text or '').lower() in ('dullahan', 'cef', 'cefplugin')
           for key in packages.iter('key')):
        errors.append('autobuild.xml: browser package dependency')
    manifest = (ROOT / 'indra/newview/viewer_manifest.py').read_text()
    compile(manifest, 'viewer_manifest.py', 'exec')
    active_manifest = '\n'.join(line for line in manifest.splitlines()
                                if not line.lstrip().startswith('#'))
    if re.search(r'media_plugin_cef|Chromium Embedded Framework|dullahan_host', active_manifest, re.I):
        errors.append('viewer_manifest.py: browser runtime packaging')
    if 'LLViewerMedia::' in (ROOT / 'indra/newview/llweb.cpp').read_text():
        errors.append('llweb.cpp: obsolete embedded-browser media callback')

    # Compile a regression probe using the actual string class and actual
    # widget declarations. Verify the bad call fails and the replacements work.
    header = (ROOT / 'indra/llcommon/llstring.h').read_text()
    string_type = re.search(r'class LLStringExplicit\s*:[\s\S]*?\n};', header).group()
    with tempfile.TemporaryDirectory() as temp:
        for widget, filename in [('LLTextBox', 'lltextbox.h'), ('LLLineEditor', 'lllineeditor.h')]:
            declaration = re.search(r'\bvoid\s+setText\([^;]+;',
                                    (ROOT / 'indra/llui' / filename).read_text()).group()
            declaration = declaration.replace(' override;', ';')
            prefix = '#include <string>\n' + string_type + '\n'
            prefix += 'struct LLStyle { struct Params {}; };\n'
            prefix += 'struct ' + widget + ' { ' + declaration + ' };\n'
            probe = pathlib.Path(temp) / (widget + '.cpp')
            for argument, expected in [('""', False), ('std::string()', True), ('LLStringExplicit("")', True)]:
                probe.write_text(prefix + '\nvoid probe(' + widget + '& box) { box.setText(' + argument + '); }\n')
                result = subprocess.run(['c++', '-std=c++17', '-fsyntax-only', str(probe)],
                                        capture_output=True, text=True)
                if (result.returncode == 0) != expected:
                    errors.append(widget + ' type regression probe failed: ' + result.stderr)

    # Run the standalone recovery/URL policy probe without building the viewer.
    with tempfile.TemporaryDirectory() as temp:
        binary = pathlib.Path(temp) / 'market_policy'
        subprocess.run(['c++', '-std=c++20', '-Wall', '-Wextra', '-Werror',
                        '-I', str(ROOT / 'indra/newview'),
                        str(ROOT / 'tests/forme/market_policy_test.cpp'), '-o', str(binary)], check=True)
        subprocess.run([str(binary)], check=True)

    with tempfile.TemporaryDirectory() as temp:
        binary = pathlib.Path(temp) / 'group_paging'
        subprocess.run(['c++', '-std=c++20', '-Wall', '-Wextra', '-Werror',
                        '-I', str(ROOT / 'indra/newview'),
                        str(ROOT / 'tests/forme/group_paging_test.cpp'), '-o', str(binary)], check=True)
        subprocess.run([str(binary)], check=True)

    with tempfile.TemporaryDirectory() as temp:
        binary = pathlib.Path(temp) / 'stream_url'
        subprocess.run(['c++', '-std=c++20', '-Wall', '-Wextra', '-Werror',
                        '-I', str(ROOT / 'indra/llcommon'),
                        str(ROOT / 'tests/forme/stream_url_test.cpp'), '-o', str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    with tempfile.TemporaryDirectory() as temp:
        binary = pathlib.Path(temp) / 'hud_layout'
        subprocess.run(['c++', '-std=c++20', '-Wall', '-Wextra', '-Werror',
                        '-I', str(ROOT / 'indra/llcommon'),
                        str(ROOT / 'tests/forme/hud_layout_test.cpp'), '-o', str(binary)], check=True)
        subprocess.run([str(binary)], check=True)
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_html_reference_assets.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_no_voice.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/test_mac_manifest.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/test_universal_bundle.py')])

    if errors:
        print('\n'.join(errors), file=sys.stderr)
        return 1
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_button_callbacks.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_map.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_map_preview_zoom.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_chat_hud.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_chat_unread.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_rws006.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_ui_theme.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_nested_preferences.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_texture_budget.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_graphics_availability.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_workspace_navigation.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_action_tools.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_photo_tools.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_gesture_manager.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_animation_inventory.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_local_fps.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_hud_resize.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_camera_control_map.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_game_camera_look.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_nearby_action_target.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_social_windows.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_preferences_navigation.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_conversation_unread_filter.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_login_dashboard.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_inventory_workspace.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_inventory_card_actions.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_inventory_sort.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_inventory_folder.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_coordinates.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_package_index.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_tile_plan.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_origin.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_frame.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_terrain.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_terrain_lod.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_terrain_lod_attributes.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_terrain_projection.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_road_projection.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_asphalt_mips.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_city_projection.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_gl_context_generation.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_jpeg_tls.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_licensed_lamp.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_road_json_model.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_boost_json_linkage.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_world_terrain_attributes.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_local_snapshot_presets.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_inventory_detail_reset.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_inventory_animation_preview.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_fitting_room_pointer_input.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_lookbook_compare_slots.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_window_layouts.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/test_approved_concepts.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_chat_names.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_login_startup_ui.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_appearance_startup.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_system_folders.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_inventory_audit.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_inventory_transport.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_profile_callbacks.py')])
    subprocess.check_call([sys.executable, str(ROOT / 'tests/forme/check_market_catalog_context.py')])
    print('ForMe preflight passed: source lists, text types, browser dependencies and packaging')
    return 0


if __name__ == '__main__':
    sys.exit(main())

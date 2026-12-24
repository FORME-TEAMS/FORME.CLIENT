# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Static compatibility checks. Pass a FORME.SERVER checkout for a cross-repository check."""
from pathlib import Path
from urllib.parse import unquote
import re
import sys
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
VIEW = ROOT / 'indra/newview'
for locale in ('en', 'ru'):
    home = ET.parse(VIEW / f'skins/default/xui/{locale}/floater_forme_home.xml')
    for name in ('home_nav_play', 'home_nav_world', 'home_start_game', 'home_quick_play'):
        assert home.find(f".//button[@name='{name}']/button.commit_callback").get('function') == 'ForMe.EnterWorld'
    assert home.find(".//button[@name='home_nav_map']/button.commit_callback").get('parameter') == 'world_map'
for plugin in ('libvlc', 'gstreamer10'):
    source = ROOT / f'indra/media_plugins/{plugin}/media_plugin_{plugin}.cpp'
    assert 'ForMeStream::allowedURL(' in source.read_text()
origin = 'http://185.173.93.200:8002'
policy = (ROOT / 'indra/llcommon/formegridpolicy.h').read_text()
assert f'LoginURI = "{origin}/"' in policy
assert f'GridID = "{origin.split("//")[1]}"' in policy
grid = ET.parse(VIEW / 'app_settings/grids.xml')
assert grid.find('.//array/string').text == origin + '/'
region = (VIEW / 'llviewerregion.cpp').read_text()
for capability in ('ForMeWorld', 'ForMeFurnitureSupport', 'ForMeAvatarBadge',
                   'ForMeState', 'ForMeMarketplace', 'ForMePremium', 'ForMeWeather', 'ForMeChanges'):
    assert f'capabilityNames.append("{capability}")' in region, capability
messages = (ROOT / 'scripts/messages/message_template.msg').read_text()
packets = set(re.findall(r'^\s*(\w+)\s+(?:Low|Medium|High|Fixed)\s+', messages, re.M))
appearance = messages.split('AgentSetAppearance Low', 1)[1].split('// AgentAnimation', 1)[0]
for field, kind in [('Size','LLVector3'), ('CacheID','LLUUID'), ('TextureIndex','U8'),
                    ('TextureEntry','Variable'), ('ParamValue','U8')]:
    assert re.search(r'\{\s*' + field + r'\s+' + kind + r'\b', appearance), field
agent = (VIEW / 'llagent.cpp').read_text().split('void LLAgent::sendAgentSetAppearance()',1)[1].split('\n}',1)[0]
assert agent.count('addVector3Fast(_PREHASH_Size,') == 1
assert 'addVector3Fast(_PREHASH_Size, gAgentAvatarp->mBodySize)' in agent
print('PASS RWS-006 login, capabilities and full avatar size')
if len(sys.argv) > 1:
    server = Path(sys.argv[1])
    profile = (server / 'bin/ForMe.World.local.ini.example').read_text(encoding='utf-8-sig')
    assert re.search(r'^PublicURL\s*=\s*' + re.escape(origin) + r'/?\s*$', profile, re.M)
    assert re.search(r'^RegionPort\s*=\s*9000\s*$', profile, re.M)
    udp = (server / 'OpenSim/Region/ClientStack/Linden/UDP/LLClientView.cs').read_text(encoding='utf-8-sig')
    handlers = set(re.findall(r'\{\s*PacketType\.(\w+),\s*new\(', udp))
    assert {'AgentSetAppearance','ChatFromViewer','AgentSit','FetchInventory','AgentUpdate'} <= handlers
    assert not handlers - packets, sorted(handlers - packets)
    assert 'Vector3 avSize = appear.AgentData.Size;' in udp
    assert re.search(r'OnSetAppearance\?\.Invoke\([^;]*\bavSize\b', udp)
    print(f'PASS {len(handlers)} registered server packet names in client template')

# Check localized resources too. XML namespace identifiers are not navigation targets.
count = 0
for resource in (VIEW / 'skins').glob('*/xui/*/**/*.xml'):
    content = re.sub(r'<!--.*?-->', '', resource.read_text(encoding='utf-8'), flags=re.S)
    content = unquote(content).replace('http://www.w3.org/2001/XMLSchema-instance', '')
    assert not re.search(r'https?://(?!185\.173\.93\.200:8002/|["\s<])', content, re.I), resource
    count += 1
assert count > 0
print(f'PASS {count} localized resources checked for external HTTP destinations')

# Reject untrusted service destinations before the transport acquires a handle.
transport = (ROOT / 'indra/llcorehttp/_httpoprequest.cpp').read_text()
dispatch = transport.split('void HttpOpRequest::stageFromRequest(', 1)[1].split('void HttpOpRequest::stageFromReady(', 1)[0]
assert dispatch.index('!ForMeGrid::allowedServiceURI(mReqURL)') < dispatch.index('addAsReply();') < dispatch.index('addOp(self)')
assert 'CURLOPT_FOLLOWLOCATION, 0L' in transport
assert 'VIEWERASSET' not in transport + region
for function in ('setCapability', 'setCapabilityDebug'):
    method = region.split('void LLViewerRegion::' + function + '(', 1)[1].split('\n}', 1)[0]
    assert '!ForMeGrid::allowedServiceURI(url)' in method
print('PASS fixed service origin and asset source checks')


def bounds(node):
    x, y, w, h = (int(node.get(key, '0')) for key in ('left','top','width','height'))
    return x, y, x + w, y + h


def check_bounds(panel):
    for control in panel:
        if 'width' not in control.attrib or control.get('visible') == 'false':
            continue
        x, y, right, bottom = bounds(control)
        if panel.tag != 'scroll_container':
            assert 0 <= x < right <= int(panel.get('width')), control.get('name')
            assert 0 <= y < bottom <= int(panel.get('height')), control.get('name')
        check_bounds(control)


for locale in ('en','ru'):
    for screen in ('home','inventory'):
        root = ET.parse(VIEW / 'skins/default/xui' / locale / f'floater_forme_{screen}.xml')
        viewport = root.find('.//scroll_container[@name="workspace_viewport"]')
        desktop = viewport.find('./panel[@name="workspace_desktop"]')
        check_bounds(viewport)
        for dimension in ('width', 'height'):
            assert int(desktop.get(dimension)) <= int(viewport.get(dimension))
        if screen == 'home':
            main = bounds(desktop.find('./panel[@name="home_main_content"]'))
            news = bounds(desktop.find('.//panel[@name="home_news_panel"]'))
            quick = bounds(desktop.find('./panel[@name="home_quick_panel"]'))
            assert main[0] + news[2] < quick[0] and main[1] + news[1] == quick[1]
        else:
            canvas = bounds(desktop.find('.//*[@name="avatar_preview_canvas"]'))
            camera = bounds(desktop.find('.//*[@name="avatar_camera_controls"]'))
            assert canvas[3] <= camera[1]
            assert len(desktop.findall('.//panel[@name="items_grid"]/panel')) == 20
print('PASS home and inventory geometry in both locales')

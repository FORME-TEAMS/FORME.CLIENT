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

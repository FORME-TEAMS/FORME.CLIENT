#!/usr/bin/env python3
"""Check deleted floater references and exercise PlacesReply routing with stubs."""
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[2]
newview = root / 'indra/newview'
retired = ('llfloaterbuycurrency', 'llfloaterbuyland', 'llfloaterdirectory',
           'llfloaterlandholdings', 'llfloatersellland', 'llfloatersearch', 'llbuycurrencyhtml')
for path in newview.glob('*'):
    if path.suffix not in ('.h', '.cpp'):
        continue
    text = path.read_text(encoding='utf-8', errors='replace')
    for name in retired:
        assert not re.search(r'(?im)^\s*#\s*include\s*"' + re.escape(name) + r'\.h"', text), path
message = (newview / 'llviewermessage.cpp').read_text(encoding='utf-8')
assert 'LLFloaterBuyLand::' not in message
for call in ('LLPanelEstateCovenant::updateCovenant', 'LLPanelLandCovenant::updateCovenant',
             'LLPanelGroupLandMoney::processPlacesReply'):
    assert call in message
startup = (newview / 'llstartup.cpp').read_text(encoding='utf-8')
assert 'build<LLFloaterSearch>' not in startup
assert 'build<FSFloaterSearch>' in startup
assert 'setHandlerFunc("PlacesReply", process_places_reply)' in startup
places = (newview / 'llpanelplaces.cpp').read_text(encoding='utf-8')
assert 'getParentByType<LLFloaterDirectory>' not in places
assert 'FSCommon::isFilterEditorKeyCombo(key, mask)' in places
upload = (newview / 'llviewermenufile.cpp').read_text(encoding='utf-8')
importer = (newview / 'fsfloaterimport.cpp').read_text(encoding='utf-8')
profile = (newview / 'llpanelplaceprofile.cpp').read_text(encoding='utf-8')
assert upload.count('LLNotificationsUtil::add("ErrorCannotAffordUpload", args)') == 2
assert 'args["COST"] = expected_upload_cost;' in upload
assert 'args["COST"] = uploadInfo->getExpectedUploadCost();' in upload
assert 'LLNotificationsUtil::add("ErrorCannotAffordUpload", args)' in importer
assert 'args["COST"] = static_cast<S32>(expected_upload_cost);' in importer
assert 'LLBuyCurrencyHTML::' not in upload + importer + profile
assert 'startBuyLand(' not in profile
assert 'ErrorCannotAffordUpload' in (newview / 'skins/default/xui/en/notifications.xml').read_text(encoding='utf-8')
start = message.index('void process_places_reply(')
end = message.index('\nvoid send_sound_trigger(', start)
fixture = r'''
#include <cassert>
#include <iostream>
#define LL_DEBUGS(x) std::cerr
#define LL_WARNS(x) std::cerr
#define LL_ENDL std::endl
struct LLUUID { int value=0; bool isNull() const { return value==0; } };
struct LLMessageSystem { LLUUID id; void getUUID(const char*,const char*,LLUUID& out) { out=id; } };
struct Agent { bool isInGroup(LLUUID id) { return id.value==1; } } gAgent;
int group_replies=0;
struct LLPanelGroupLandMoney { static void processPlacesReply(LLMessageSystem*,void**) { ++group_replies; } };
''' + message[start:end] + r'''
int main() {
 LLMessageSystem msg; void** data=nullptr;
 msg.id.value=0; process_places_reply(&msg,data); assert(group_replies==0);
 msg.id.value=1; process_places_reply(&msg,data); assert(group_replies==1);
 msg.id.value=2; process_places_reply(&msg,data); assert(group_replies==1);
}
'''
with tempfile.TemporaryDirectory() as tmp:
    cpp = Path(tmp) / 'routes.cpp'
    cpp.write_text(fixture)
    exe = Path(tmp) / 'routes'
    subprocess.run(['c++', '-std=c++17', '-Wall', '-Wextra', str(cpp), '-o', str(exe)], check=True)
    subprocess.run([str(exe)], check=True)
print('PASS: retired includes, upload funds checks, search, covenant and PlacesReply routing')

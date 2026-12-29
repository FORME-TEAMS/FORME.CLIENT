#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Exercise the actual ForMe chat badge logic with synthetic chat records."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
NEWVIEW = ROOT / "indra/newview"
cpp = (NEWVIEW / "fsfloaternearbychat.cpp").read_text()
registry = (NEWVIEW / "llviewerfloaterreg.cpp").read_text()
assert 'LLFloaterReg::add("fs_nearby_chat", "floater_fs_nearby_chat.xml"' in registry
xui = ET.parse(NEWVIEW / "skins/default/xui/en/floater_fs_nearby_chat.xml")
assert xui.find(".//text[@name='forme_chat_unread']") is not None
assert xui.find(".//button[@name='forme_chat_toggle']") is not None
assert 'mForMeChat = findChild<LLButton>("forme_chat_toggle") != nullptr;' in cpp
# Unread visibility is now part of the shared HUD layout model, not a
# direct widget visibility toggle. Keep the badge bound to that layout and
# verify the unread count is supplied to the layout calculation.
assert 'mForMeChatUnread > 0, dock.mLeft, dock.mTop' in cpp
assert 'apply(unread, layout.unread);' in cpp
assert 'unread->setText(mForMeChatUnread >= 999 ? "999+" : std::to_string(mForMeChatUnread));' in cpp
load = cpp[cpp.index("void FSFloaterNearbyChat::loadHistory()"):cpp.index("FSFloaterNearbyChat* FSFloaterNearbyChat::findInstance()")]
assert "chat.mChatStyle = CHAT_STYLE_HISTORY;" in load
assert "addMessage(chat, true, do_not_log);" in load
assert 'if (clean_messages)' in cpp and 'loadHistory();' in cpp
cmdline = (NEWVIEW / "chatbar_as_cmdline.cpp").read_text()
assert "chat->clearChatHistory();" in cmdline
history = (NEWVIEW / "fschathistory.cpp").read_text()
assert "bool message_from_log = (chat.mChatStyle == CHAT_STYLE_HISTORY || chat.mChatStyle == CHAT_STYLE_SERVER_HISTORY);" in history
assert "mChatHistoryMuted->appendMessage(chat, chat_args, input_append_params);" in cpp
assert "mChatHistory->appendMessage(chat, chat_args, input_append_params);" in cpp

# Extract the actual unread/archiving statements and the actual display
# clear/replay/collapse methods. No actual chat/log files or sending code.
start = cpp.index("    if (mForMeChat && mForMeChatCollapsed && archive")
end = cpp.index('    if (args["do_not_log"].asBoolean()', start)
count = cpp[start:end]
collapse = cpp[cpp.index("void FSFloaterNearbyChat::setForMeChatCollapsed("):
               cpp.index("bool FSFloaterNearbyChat::canFocusForMeChatInput()")]
clear = cpp[cpp.index("void FSFloaterNearbyChat::clearChatHistory()"):
            cpp.index("//static\nvoid FSFloaterNearbyChat::handleChatHistoryStyleChanged")]
source = r"""
#include <algorithm>
#include <cassert>
#include <iostream>
#include <map>
#include <string>
#include <vector>
enum EChatStyle { CHAT_STYLE_NORMAL,CHAT_STYLE_IRC,CHAT_STYLE_HISTORY,
                  CHAT_STYLE_TELEPORT_SEP,CHAT_STYLE_MODERATOR,CHAT_STYLE_SERVER_HISTORY };
const int gAgentID=1;
template<class T>T llmin(T a,T b){return std::min(a,b);}
struct LLChat {
    int mFromID=2;
    bool mMuted=false;
    EChatStyle mChatStyle=CHAT_STYLE_NORMAL;
    bool operator==(const LLChat&) const=default;
};
using LLSD=std::map<std::string,bool>;
struct Pane {
    std::vector<LLChat> visible;
    int scrolls=0;
    void clear(){visible.clear();}
    void setCursorAndScrollToEnd(){++scrolls;}
};
struct FSFloaterNearbyChat {
    bool mForMeChat=true,mForMeChatCollapsed=true;
    int mForMeChatUnread=0;
    std::vector<LLChat> mMessageArchive;
    Pane normal,muted;
    Pane* mChatHistory=&normal;
    Pane* mChatHistoryMuted=&muted;
    void addMessage(const LLChat& chat,bool archive,const LLSD&) {
        muted.visible.push_back(chat); // mirror native display append, without real UI
        if(!chat.mMuted)normal.visible.push_back(chat);
""" + count + r"""
    }
    void setForMeChatCollapsed(bool);
    void clearChatHistory();
    void updateChatHistoryStyle();
    void layoutForMeChat(){}
};
""" + collapse + clear + r"""
int main() {
    unsigned cases=0;
    for(bool forme : {false,true})
        for(bool collapsed : {false,true})
            for(bool archive : {false,true})
                for(bool muted : {false,true})
                    for(int sender : {0,1,2})
                        for(EChatStyle style : {CHAT_STYLE_NORMAL,CHAT_STYLE_IRC,CHAT_STYLE_HISTORY,
                                                CHAT_STYLE_TELEPORT_SEP,CHAT_STYLE_MODERATOR,CHAT_STYLE_SERVER_HISTORY}) {
                            FSFloaterNearbyChat f;f.mForMeChat=forme;f.mForMeChatCollapsed=collapsed;
                            f.mForMeChatUnread=7;
                            LLChat message{sender,muted,style};
                            f.addMessage(message,archive,{});
                            const bool live=style!=CHAT_STYLE_HISTORY&&style!=CHAT_STYLE_SERVER_HISTORY;
                            assert(f.mForMeChatUnread==7+(forme&&collapsed&&archive&&!muted&&sender!=gAgentID&&live));
                            assert(f.muted.visible.size()==1&&f.normal.visible.size()==static_cast<size_t>(!muted));
                            assert(f.mMessageArchive.size()==static_cast<size_t>(archive));
                            ++cases;
                        }
    FSFloaterNearbyChat f;
    f.addMessage({2,false,CHAT_STYLE_NORMAL},true,{});
    f.addMessage({2,false,CHAT_STYLE_HISTORY},true,{{"do_not_log",true}});
    f.addMessage({2,false,CHAT_STYLE_SERVER_HISTORY},true,{{"do_not_log",true}});
    assert(f.mForMeChatUnread==1&&f.mMessageArchive.size()==3);
    auto archive=f.mMessageArchive;
    f.updateChatHistoryStyle();
    assert(f.mForMeChatUnread==1&&f.mMessageArchive==archive);
    assert(f.normal.visible==archive&&f.muted.visible==archive);
    f.clearChatHistory();
    assert(f.mForMeChatUnread==0&&f.normal.visible.empty()&&f.muted.visible.empty()&&f.mMessageArchive==archive);
    f.addMessage({2,false,CHAT_STYLE_NORMAL},true,{});
    assert(f.mForMeChatUnread==1);
    f.setForMeChatCollapsed(false);
    assert(f.mForMeChatUnread==0&&f.normal.scrolls==1&&f.muted.scrolls==1);
    f.addMessage({2,false,CHAT_STYLE_NORMAL},true,{});
    assert(f.mForMeChatUnread==0);
    f.setForMeChatCollapsed(true);
    f.mForMeChatUnread=9999;
    f.addMessage({2,false,CHAT_STYLE_NORMAL},true,{});
    assert(f.mForMeChatUnread==9999);
    std::cout << "ForMe chat unread: " << cases << " badge cases and replay/clear/collapse transitions passed\n";
}
"""
with tempfile.TemporaryDirectory() as temp:
    file = Path(temp) / "chat_unread.cpp"
    binary = Path(temp) / "chat_unread"
    file.write_text(source)
    subprocess.run(["c++", "-std=c++20", "-Wall", "-Wextra", "-Werror",
                    str(file), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True)

#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Actual Nearby Chat geometry and layout body with non-rendering UI stand-ins."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[2]; VIEW=ROOT/'indra/newview'
src=(VIEW/'fsfloaternearbychat.cpp').read_text()
xui=ET.parse(VIEW/'skins/default/xui/en/floater_fs_nearby_chat.xml').getroot()
assert xui.get('min_width')=='240' and xui.get('min_height')=='112'
assert xui.find(".//button[@name='forme_chat_dialogs']").get('width')=='112'
assert xui.find(".//menu_button[@name='forme_chat_options']").get('width')=='28'
assert xui.find(".//chat_editor[@name='chat_box']").get('height')=='30'
assert xui.find(".//layout_panel[@name='chat_layout_panel']").get('height')=='44'
assert 'mForMeDialogsLabel = getChild<LLButton>("forme_chat_dialogs")->getLabelUnselected();' in src
begin=src.index('bool FSFloaterNearbyChat::canFocusForMeChatInput()')
actual=src[begin:src.index('void FSFloaterNearbyChat::draw()',begin)]
assert 'mInputEditor->setText(' not in actual and 'sendChat(' not in actual
assert 'mInputEditor->setFocus(false);' in actual and 'setFocus(true)' not in actual
focus=src[src.index('bool FSFloaterNearbyChat::focusFirstItem('):src.index('void FSFloaterNearbyChat::onHistoryButtonClicked(')]
# Native parameter is unused; retain the exact function body in the recorder.
focus=focus.replace('bool prefer_text_fields','[[maybe_unused]] bool prefer_text_fields')
key=src[src.index('bool FSFloaterNearbyChat::handleKeyHere('):src.index('void FSFloaterNearbyChat::onChatBoxKeystroke()')]
focus_received=src[src.index('void FSFloaterNearbyChat::onChatBoxFocusReceived()'):src.index('void FSFloaterNearbyChat::reshapeChatLayoutPanel()')]
focus_lost=src[src.index('void FSFloaterNearbyChat::onChatBoxFocusLost()'):src.index('void FSFloaterNearbyChat::onChatBoxFocusReceived()')]
assert 'gAgent.stopTyping();' in focus_lost and 'setText(' not in focus_lost and 'clear(' not in focus_lost
commit=src[src.index('void FSFloaterNearbyChat::onChatBoxCommit()'):src.index('void FSFloaterNearbyChat::onChatTypeChanged()')]
# Only the real guard prefixes of send/keystroke are executed in the recorder;
# the native network/gesture/typing implementations are not simulated.
send_start=src.index('void FSFloaterNearbyChat::sendChat( EChatType type )')
send=src[send_start:src.index('    if (mInputEditor)',send_start)]+'    (void)type; ++sends; mInputEditor->draft.clear();\n}\n'
keys_start=src.index('void FSFloaterNearbyChat::onChatBoxKeystroke()')
keys=src[keys_start:src.index('    S32 channel = 0;',keys_start)]+'    ++keystrokes;\n}\n'
for signature in ('onRecentEmojiPicked(const LLSD& value)','onEmojiRecentPanelToggleBtnClicked()','onEmojiPickerToggleBtnClicked()','onEmojiPickerToggleBtnDown()'):
    assert 'void FSFloaterNearbyChat::'+signature+'\n{\n    if (!canUseForMeChatInput()) return;' in src
assert 'LLFloater::setVisible(visible);\n        if (!visible) releaseForMeChatInputFocus();' in src
fixture=r'''
#include <algorithm>
#include <cassert>
#include <climits>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "formehudlayout.h"
using S32=int;using KEY=int;using MASK=int;using llwchar=wchar_t;using LLWString=std::wstring;
enum{KEY_RETURN=13,MASK_CONTROL=1,MASK_SHIFT=2,MASK_ALT=4};enum EChatType{CHAT_TYPE_NORMAL,CHAT_TYPE_WHISPER,CHAT_TYPE_SHOUT,CHAT_TYPE_OOC};
size_t wstring_utf8_length(const LLWString& s){return s.size();}size_t wchar_utf8_length(llwchar){return 1;}
struct LLUI{static LLUI* getInstance(){static LLUI o;return &o;}void reportBadKeystroke(){}};
struct LLRect{int mLeft=0,mTop=0,mRight=0,mBottom=0;int getWidth()const{return mRight-mLeft;}int getHeight()const{return mTop-mBottom;}};
struct LLView{
 virtual ~LLView()=default;
 LLRect rect;LLView* parent=nullptr;bool visible=true,enabled=true;
 std::map<std::string,std::unique_ptr<LLView>> children;
 void setShape(LLRect p){assert(p.getWidth()>=0&&p.getHeight()>=0);rect=p;}
 void reshape(int w,int h,bool){assert(w>=0&&h>=0);rect.mRight=rect.mLeft+w;rect.mTop=rect.mBottom+h;}
 void setOrigin(int x,int y){rect={x,y+rect.getHeight(),x+rect.getWidth(),y};}
 LLRect getRect()const{return rect;}LLView* getParent(){return parent;}
 void setVisible(bool b){visible=b;}void setEnabled(bool b){enabled=b;}
 bool isInVisibleChain()const{return visible&&(!parent||parent->isInVisibleChain());}
 bool isInEnabledChain()const{return enabled&&(!parent||parent->isInEnabledChain());}
 std::string getValue()const{return "say";}
 LLView* findChildView(const std::string& n)const{auto p=children.find(n);return p==children.end()?nullptr:p->second.get();}
 LLView* getChildView(const std::string& n){auto* p=findChildView(n);assert(p);return p;}
 template<class T>T* getChild(const std::string& n){auto* p=dynamic_cast<T*>(getChildView(n));assert(p);return p;}
 template<class T>T* add(const std::string& n){auto p=std::make_unique<T>();auto* v=p.get();v->parent=this;children[n]=std::move(p);return v;}
};
struct LLFloater:LLView{};
struct LLButton:LLView{std::string label,icon,tip;std::string getLabelUnselected()const{return label;}void setLabel(const std::string& s){label=s;}void setImageOverlay(const std::string& s){icon=s;}void setToolTip(const std::string& s){tip=s;}};
struct LLTextBox:LLView{std::string value;void setText(const std::string& s){value=s;}};
struct Focus{
 LLView* keyboard=nullptr;bool locked=false;int releases=0,flashes=0;
 bool childHasKeyboardFocus(LLView* view)const{for(auto* p=keyboard;p;p=p->parent)if(p==view)return true;return false;}
 void setKeyboardFocus(LLView* view){if(!view&&locked)return;if(!view&&keyboard)++releases;keyboard=view;}
 void triggerFocusFlash(){++flashes;}
}gFocusMgr;
struct Input:LLView{
 std::string draft="draft";bool readOnly=false,refuseRelease=false;int histories=0,mutations=0;
 bool getReadOnly()const{return readOnly;}void setEnabled(bool b){readOnly=!b;}
 void setFocus(bool b){if(b)gFocusMgr.setKeyboardFocus(this);else if(!refuseRelease)gFocusMgr.setKeyboardFocus(nullptr);}
 std::string getText()const{return draft;}LLWString getWText()const{return {draft.begin(),draft.end()};}
 size_t getMaxTextLength()const{return 3070;}void updateHistory(){++histories;}
 void insertLinefeed(){++mutations;draft+='\n';}
 void insertText(const LLWString&){++mutations;draft+='!';}
};
struct Agent{int stops=0;void stopTyping(){++stops;}}gAgent;
struct Settings{std::map<std::string,bool> values;bool getBOOL(const std::string& k){return values[k];}}gSavedSettings;
struct Toolbar{LLRect dock;LLRect getBottomDockRect(LLView*)const{return dock;}}toolbar,*gToolBarView=&toolbar;
bool gDisconnected=false;
struct FSFloaterNearbyChat:LLFloater{
 bool mForMeChat=true,mForMeChatCollapsed=false;int mForMeInputHeight=30,mForMeChatUnread=0;
 std::string mForMeDialogsLabel="Полный чат";
 LLView *mChatHistory=nullptr,*mChatHistoryMuted=nullptr,*mChatLayoutPanel=nullptr,*mChatTypeCombo=nullptr,*mUnreadMessagesNotificationPanel=nullptr;
 LLButton* mSendChatButton=nullptr;Input* mInputEditor=nullptr;
 std::string getString(const std::string& s){return s;}
 void layoutForMeChat();bool canFocusForMeChatInput();bool canUseForMeChatInput();void releaseForMeChatInputFocus();
 bool focusFirstItem(bool=false,bool=true);bool handleKeyHere(KEY,MASK);
 void onChatBoxFocusReceived();void onChatBoxKeystroke();void onChatBoxFocusLost();void onChatBoxCommit();void sendChat(EChatType);
 int sends=0,keystrokes=0,tabs=0;void onTabInto(){++tabs;}
};
'''
scenarios=r'''
using Rect=ForMeHUD::WorkspaceChromeRect;
static void checkRect(Rect r,int w,int h){assert(r.left>=0&&r.bottom>=0&&r.right>=r.left&&r.top>=r.bottom&&r.right<=w&&r.top<=h);if(r.visible)assert(r.right>r.left&&r.top>r.bottom);}
static bool overlap(Rect a,Rect b){return a.visible&&b.visible&&std::max(a.left,b.left)<std::min(a.right,b.right)&&std::max(a.bottom,b.bottom)<std::min(a.top,b.top);}
int main(){
 int count=0,supported=0;
 for(int w:{0,100,239,240,263,264,320,363,364,404,800,1024,INT_MAX})
 for(int h:{0,100,111,112,123,136,143,144,148,160,204,256,300,768,INT_MAX})
 for(int input:{30,31,80,110,INT_MAX})
 for(bool collapsed:{false,true})for(bool chatbar:{false,true})
 for(bool channel:{false,true})for(bool type:{false,true})for(bool unread:{false,true})
 for(int dock:{0,60,100,INT_MAX}){
   auto l=ForMeHUD::nearbyChatChrome(w,h,collapsed,input,chatbar,channel,type,unread,0,dock);++count;
   assert(l.left>=0&&l.bottom>=0&&l.width>=0&&l.height>=0&&l.left+l.width<=w&&l.bottom+l.height<=h);
   std::vector<Rect> body{l.icon,l.title,l.dialogs,l.options,l.toggle,l.divider,l.unread,l.inputStack,l.tools,l.history};
   for(size_t i=0;i<body.size();++i){checkRect(body[i],l.width,l.height);for(size_t j=0;j<i;++j)assert(!overlap(body[i],body[j]));}
   checkRect(l.input,l.inputStack.right-l.inputStack.left,l.inputStack.top-l.inputStack.bottom);
   checkRect(l.send,l.inputStack.right-l.inputStack.left,l.inputStack.top-l.inputStack.bottom);
   checkRect(l.type,l.tools.right-l.tools.left,l.tools.top-l.tools.bottom);
   checkRect(l.channel,l.tools.right-l.tools.left,l.tools.top-l.tools.bottom);
   assert(!overlap(l.input,l.send)&&!overlap(l.type,l.channel));
   if(l.supported){++supported;assert(l.title.visible&&l.toggle.visible&&l.dialogs.visible);
      assert(l.input.visible==chatbar&&l.send.visible==chatbar&&l.tools.visible==(chatbar&&(channel||type)));
      assert(l.channel.visible==(chatbar&&channel)&&l.type.visible==(chatbar&&type));}
   else{assert(!l.input.visible&&!l.send.visible&&!l.history.visible);}
 }
 LLView parent;FSFloaterNearbyChat f;f.parent=&parent;
 for(const char* n:{"forme_chat_input_stack","forme_chat_options","forme_chat_channel_tools","ChatChannel","forme_chat_icon","forme_chat_title","forme_chat_divider"})f.add<LLView>(n);
 auto* dialogs=f.add<LLButton>("forme_chat_dialogs");dialogs->label=f.mForMeDialogsLabel;
 f.add<LLButton>("forme_chat_toggle");f.add<LLTextBox>("forme_chat_unread");
 f.mChatLayoutPanel=f.add<LLView>("panel");f.mChatTypeCombo=f.add<LLView>("type");
 f.mChatHistory=f.add<LLView>("history");f.mChatHistoryMuted=f.add<LLView>("muted");f.mUnreadMessagesNotificationPanel=f.add<LLView>("notification");
 f.mSendChatButton=f.add<LLButton>("send");f.mInputEditor=f.add<Input>("editor");
 gSavedSettings.values["FSNearbyChatbar"]=true;
 parent.rect={0,768,1024,0};f.layoutForMeChat();
 assert(dialogs->label=="Полный чат"&&f.mInputEditor->visible&&f.mSendChatButton->enabled&&f.mChatHistory->visible);
 assert(f.focusFirstItem()&&gFocusMgr.keyboard==f.mInputEditor&&f.canUseForMeChatInput());
 auto blocked=[&]{int h=f.mInputEditor->histories,m=f.mInputEditor->mutations,n=f.sends,k=f.keystrokes;
   for(int mask:std::array<int,5>{0,MASK_CONTROL,MASK_SHIFT,MASK_ALT,MASK_SHIFT|MASK_CONTROL})assert(f.handleKeyHere(KEY_RETURN,mask));
   f.onChatBoxCommit();f.sendChat(CHAT_TYPE_NORMAL);f.onChatBoxKeystroke();
   assert(f.mInputEditor->draft=="draft"&&f.mInputEditor->histories==h&&f.mInputEditor->mutations==m&&f.sends==n&&f.keystrokes==k);
 };
 gSavedSettings.values["FSUseCtrlShout"]=true;gSavedSettings.values["FSUseShiftWhisper"]=true;gSavedSettings.values["FSUseAltOOC"]=true;
 f.mForMeInputHeight=110;f.mForMeChatCollapsed=true;f.mForMeChatUnread=8;
 // Individual setting flips before draw must not use a hidden selector.
 assert(!f.getChildView("ChatChannel")->visible&&!f.mChatTypeCombo->visible);
 gSavedSettings.values["FSShowChatChannel"]=true;
 assert(f.canFocusForMeChatInput()&&!f.canUseForMeChatInput());blocked();
 f.layoutForMeChat();assert(f.getChildView("ChatChannel")->visible&&f.canUseForMeChatInput());
 gSavedSettings.values["FSShowChatType"]=true;
 assert(f.canFocusForMeChatInput()&&!f.canUseForMeChatInput());blocked();
 f.layoutForMeChat();assert(f.mChatTypeCombo->visible&&f.canUseForMeChatInput());
 // Missing selectors are also fail-closed without disturbing input focus.
 auto channel_node=f.children.extract("ChatChannel");
 assert(!f.canUseForMeChatInput());blocked();f.children.insert(std::move(channel_node));
 auto* type=f.mChatTypeCombo;f.mChatTypeCombo=nullptr;
 assert(!f.canUseForMeChatInput());blocked();f.mChatTypeCombo=type;
 assert(f.canUseForMeChatInput()&&gFocusMgr.keyboard==f.mInputEditor);
 // OFF must also wait for draw: visible stale channel/type must not silently
 // change the selected chat target when settings have already changed.
 gSavedSettings.values["FSShowChatChannel"]=false;
 assert(f.getChildView("ChatChannel")->visible&&!f.canUseForMeChatInput());blocked();
 f.layoutForMeChat();assert(!f.getChildView("ChatChannel")->visible&&f.canUseForMeChatInput());
 gSavedSettings.values["FSShowChatType"]=false;
 assert(f.mChatTypeCombo->visible&&!f.canUseForMeChatInput());blocked();
 f.layoutForMeChat();assert(!f.mChatTypeCombo->visible&&f.canUseForMeChatInput());
 gSavedSettings.values["FSShowChatChannel"]=true;gSavedSettings.values["FSShowChatType"]=true;
 blocked();f.layoutForMeChat();assert(f.canUseForMeChatInput());
 parent.rect={0,148,320,0};f.layoutForMeChat();
 assert(dialogs->label.empty()&&f.mInputEditor->visible&&f.mSendChatButton->enabled&&f.mChatTypeCombo->visible&&f.getChildView("ChatChannel")->visible);
 assert(f.mInputEditor->draft=="draft"&&gFocusMgr.keyboard==f.mInputEditor&&f.mForMeInputHeight==110&&f.mForMeChatUnread==8);
 // Parent resize BEFORE draw: all Return variants and direct commit/send
 // reject without changing the existing draft or history, even while stale UI is visible.
 parent.rect={0,100,220,0};
 assert(f.mInputEditor->visible&&!f.canUseForMeChatInput());
 blocked();
 // Native editor can refuse release; only its own focus is eligible for fallback.
 f.mInputEditor->refuseRelease=true;f.layoutForMeChat();
 assert(!f.mInputEditor->visible&&!f.mSendChatButton->enabled&&f.mInputEditor->draft=="draft"&&gFocusMgr.keyboard==nullptr);
 f.mInputEditor->refuseRelease=false;
 assert(!f.focusFirstItem());gFocusMgr.setKeyboardFocus(f.mInputEditor);f.onChatBoxFocusReceived();
 assert(gFocusMgr.keyboard==nullptr&&f.mInputEditor->getReadOnly());blocked();
 // If an existing modal lock refuses focus release, guards still protect draft.
 gFocusMgr.locked=true;gFocusMgr.setKeyboardFocus(f.mInputEditor);f.onChatBoxFocusReceived();blocked();
 gFocusMgr.locked=false;gFocusMgr.setKeyboardFocus(nullptr);
 // Do not clear another editor's focus during unsupported layout.
 LLView other;gFocusMgr.setKeyboardFocus(&other);f.layoutForMeChat();assert(gFocusMgr.keyboard==&other);
 parent.rect={0,768,1024,0};f.layoutForMeChat();assert(dialogs->label=="Полный чат"&&f.mInputEditor->visible&&f.mInputEditor->rect.getHeight()==110&&f.mForMeChatUnread==8);
 f.mForMeChatCollapsed=false;gSavedSettings.values["FSShowMutedChatHistory"]=true;f.layoutForMeChat();
 assert(!f.mChatHistory->visible&&f.mChatHistoryMuted->visible);
 // Growth restores the same draft and permits a supported focus callback to
 // re-enable a read-only editor without requiring existing writable state.
 assert(gFocusMgr.keyboard==&other&&f.canFocusForMeChatInput());
 f.mInputEditor->setEnabled(false);assert(!f.canUseForMeChatInput()&&f.canFocusForMeChatInput());
 gFocusMgr.setKeyboardFocus(f.mInputEditor);f.onChatBoxFocusReceived();assert(f.canUseForMeChatInput());
 assert(f.handleKeyHere(KEY_RETURN,MASK_SHIFT|MASK_CONTROL));assert(f.mInputEditor->mutations==1);
 f.mInputEditor->draft="draft";assert(f.handleKeyHere(KEY_RETURN,MASK_CONTROL));assert(f.sends==1&&f.mInputEditor->histories==1&&f.mInputEditor->draft.empty());
 f.mInputEditor->draft="draft";f.onChatBoxCommit();assert(f.sends==2&&f.mInputEditor->draft.empty());
 f.mInputEditor->draft="draft";gDisconnected=true;f.layoutForMeChat();assert(!f.mSendChatButton->enabled&&f.mInputEditor->getReadOnly());blocked();
 // Non-ForMe native legacy paths short-circuit before new geometry/visibility guard.
 f.mForMeChat=false;assert(f.canFocusForMeChatInput()&&f.canUseForMeChatInput());f.sendChat(CHAT_TYPE_NORMAL);assert(f.sends==3);
 std::cout<<"Nearby chat geometry "<<count<<" cases, "<<supported<<" usable; actual layout fixture PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/'chat.cpp';exe=Path(d)/'chat'
    cpp.write_text(fixture+actual+focus+key+focus_received+focus_lost+commit+send+keys+scenarios)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror','-I',str(ROOT/'indra/llcommon'),str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)

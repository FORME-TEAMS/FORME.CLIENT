#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Actual conversation filter and privacy gates with synthetic tabs only."""
from pathlib import Path
import subprocess
import tempfile
import xml.etree.ElementTree as ET

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/'indra/newview'
src=(VIEW/'fsfloaterimcontainer.cpp').read_text()
assert src.count('mForMeTabVisibility.erase(floaterp->getHandle());')==2
assert src.count('refreshForMeConversationFilter(allowed_sessions);')==1
bind_start=src.index('    mForMeFilterAvailable = false;')
bind=src[bind_start:src.index('    mNewMessageConnection =',bind_start)]
filter_method=src[src.index('void FSFloaterIMContainer::refreshForMeConversationFilter('):src.index('// virtual\nvoid FSFloaterIMContainer::draw()',src.index('void FSFloaterIMContainer::refreshForMeConversationFilter('))]
privacy=src[src.index('        const bool show_identity =',src.index('void FSFloaterIMContainer::draw()')):src.index('        if (auto* avatar',src.index('void FSFloaterIMContainer::draw()'))]
for bad in ('selectTab','selectFloater','closeFloater','sendIM','mMsgs','getNumUnread','setUnread','markRead','LLIMModel'):
    assert bad not in filter_method+bind+privacy
native=(ROOT/'indra/llui/lltabcontainer.cpp').read_text()
tab_visibility=native[native.index('void LLTabContainer::setTabButtonVisible('):native.index('// </FS:PP>',native.index('void LLTabContainer::setTabButtonVisible('))]
assert 'mButton->setVisible(visible)' in tab_visibility and 'selectTab(' not in tab_visibility

ru=ET.parse(VIEW/'skins/default/xui/ru/floater_fs_im_container.xml').getroot()
assert ru.find("./check_box[@name='forme_conversation_unread']").get('label')=='Непроч.'
for skin in ('default','vintage'):
    en=ET.parse(VIEW/f'skins/{skin}/xui/en/floater_fs_im_container.xml').getroot()
    unread=en.find("./check_box[@name='forme_conversation_unread']")
    assert unread is not None and 'control_name' not in unread.attrib
    for w in range(int(en.get('min_width')),int(en.get('width'))+1):
        for name in ('forme_conversation_search','forme_nearby_chat','forme_new_dialog'):
            n=en.find(f"./*[@name='{name}']")
            x=int(n.get('left'))+(w-int(en.get('width')) if 'right' in n.get('follows') else 0)
            right=x+int(n.get('width'))
            assert int(unread.get('left'))+int(unread.get('width'))<=x or int(unread.get('left'))>=right
        assert int(unread.get('top'))+int(unread.get('height'))<=int(en.find('./tab_container').get('top'))

fixture=r"""
#include <cassert>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>
using S32=int;
std::string utf8str_tolower(std::string s){for(char& c:s)if(c>='A'&&c<='Z')c=static_cast<char>(c-'A'+'a');return s;}
struct LLUUID{int id=0;bool operator<(const LLUUID& b)const{return id<b.id;}};
struct LLSD{std::string text;LLUUID id;std::string asString()const{return text;}LLUUID asUUID()const{return id;}};
template<class T>struct LLHandle{
 std::weak_ptr<T*> token;
 bool operator<(const LLHandle& b)const{return token.owner_before(b.token);}
};
struct LLView{
 std::shared_ptr<LLView*> token=std::make_shared<LLView*>(this);
 LLHandle<LLView> getHandle(){return {token};}
 virtual ~LLView()=default;
};
struct LLPanel:LLView{};
struct FSFloaterIM:LLPanel{
 LLSD key;std::string title;int titleReads=0;
 FSFloaterIM(int id,std::string t):key{"",{id}},title(t){}
 const LLSD& getKey(){return key;}
 const std::string& getTitle(){++titleReads;return title;}
};
struct LLUICtrl{
 bool visible=true,enabled=true;LLSD value;
 std::function<void(LLUICtrl*,const LLSD&)> callback;
 bool isInVisibleChain(){return visible;}bool isInEnabledChain(){return enabled;}
 LLSD getValue(){return value;}
 template<class F>void setCommitCallback(F f){callback=f;}
};
struct LLSearchEditor:LLUICtrl{};
struct LLCheckBoxCtrl:LLUICtrl{bool checked=false;bool get(){return checked;}};
struct LLTabContainer{
 std::vector<LLPanel*> tabs;LLPanel* active=nullptr;std::map<LLPanel*,bool> visibility;int writes=0,selection=0;
 LLPanel* getCurrentPanel(){return active;}
 int getTabCount(){return static_cast<int>(tabs.size());}
 LLPanel* getPanelByIndex(int i){return tabs.at(i);}
 void setTabButtonVisible(LLPanel* p,bool v){visibility[p]=v;++writes;}
};
enum{IM_NOTHING_SPECIAL=1};
struct RlvActions{enum{SNC_DEFAULT=0};static inline bool allowed=true;static bool canShowName(int,LLUUID){return allowed;}};
struct Count{int n=0;mutable int reads=0;bool operator>(int x)const{++reads;return n>x;}};
struct Session{int mType=IM_NOTHING_SPECIAL;LLUUID mOtherParticipantID;Count mNumUnread;};
struct FSFloaterIMContainer{
 LLTabContainer* mTabContainer;
 LLSearchEditor search;LLCheckBoxCtrl unread;
 std::string mForMeConversationQuery;bool mForMeUnreadOnly=false,mForMeFilterAvailable=false;
 bool hasSearch=true,hasUnread=true;
 std::map<LLHandle<LLView>,bool> mForMeTabVisibility;
 using ForMeAllowedSessions=std::map<LLUUID,std::pair<const LLPanel*,bool>>;
 explicit FSFloaterIMContainer(LLTabContainer* p):mTabContainer(p){}
 template<class T>T* findChild(const char*);
 void bind();
 void refreshForMeConversationFilter(const ForMeAllowedSessions&);
 void classify(ForMeAllowedSessions& allowed_sessions,const std::pair<LLUUID,LLPanel*>& entry,const Session* session){
   const bool filtering=mForMeFilterAvailable&&(mForMeUnreadOnly||!mForMeConversationQuery.empty());
CLASSIFY
 }
};
template<> LLSearchEditor* FSFloaterIMContainer::findChild(const char*){return hasSearch?&search:nullptr;}
template<> LLCheckBoxCtrl* FSFloaterIMContainer::findChild(const char*){return hasUnread?&unread:nullptr;}
"""
scenario=r"""
int main(){
 LLPanel utility;FSFloaterIM active(1,"active"),first(2,"Alpha"),second(3,"Beta"),restricted(4,"private"),missing(5,"missing"),detached(6,"detached");
 LLTabContainer tabs;tabs.tabs={&utility,&active,&first,&second,&restricted,&missing};tabs.active=&active;
 FSFloaterIMContainer b(&tabs);b.bind();
 using Map=FSFloaterIMContainer::ForMeAllowedSessions;
 Session a{IM_NOTHING_SPECIAL,{1},{0}},f{IM_NOTHING_SPECIAL,{2},{3}},s{IM_NOTHING_SPECIAL,{3},{0}},r{IM_NOTHING_SPECIAL,{4},{9}};
 auto update=[&](){Map allowed;
   RlvActions::allowed=true;b.classify(allowed,{{1},&active},&a);b.classify(allowed,{{2},&first},&f);b.classify(allowed,{{3},&second},&s);
   RlvActions::allowed=false;b.classify(allowed,{{4},&restricted},&r);RlvActions::allowed=true;
   // Detached session with a stale mismatched pointer must not grant access.
   b.classify(allowed,{{5},&detached},&f);
   b.refreshForMeConversationFilter(allowed);
 };
 auto visible=[&](LLPanel& p){return tabs.visibility.at(&p);};
 update();for(auto* p:tabs.tabs)assert(visible(*p));assert(r.mNumUnread.reads==0);
 auto writes=tabs.writes;update();assert(tabs.writes==writes);
 b.unread.checked=true;b.unread.callback(&b.unread,LLSD{});update();
 assert(visible(active)&&visible(utility)&&visible(first)&&!visible(second)&&!visible(restricted)&&!visible(missing));
 assert(r.mNumUnread.reads==0&&restricted.titleReads==0&&missing.titleReads==0);
 s.mNumUnread.n=4;update();assert(visible(second));
 b.search.value={"ALPHA",{}};b.search.callback(&b.search,LLSD{});update();
 assert(visible(first)&&!visible(second)&&visible(active)&&visible(utility)&&restricted.titleReads==0);
 assert(b.mForMeConversationQuery=="alpha"&&restricted.titleReads==0);
 tabs.active=&second;update();assert(visible(second)&&!visible(active)&&visible(utility));
 f.mNumUnread.n=0;update();assert(!visible(first));
 b.unread.checked=false;b.unread.visible=false;b.unread.callback(&b.unread,LLSD{});assert(b.mForMeUnreadOnly);
 b.unread.visible=true;b.unread.callback(&b.unread,LLSD{});update();assert(visible(first)&&visible(second));
 b.search.value={"",{}};b.search.callback(&b.search,LLSD{});update();for(auto* p:tabs.tabs)assert(visible(*p));
 assert(tabs.selection==0&&tabs.active==&second);
 // New, removed and rehosted tabs; no stale hidden-state cache.
 tabs.tabs.erase(tabs.tabs.begin()+2);b.mForMeTabVisibility.erase(first.getHandle());update();
 tabs.tabs.push_back(&first);tabs.visibility[&first]=false;update();assert(visible(first));
 tabs.tabs.push_back(&detached);update();assert(visible(detached));
 b.unread.checked=true;b.unread.callback(&b.unread,LLSD{});update();assert(!visible(detached));
 b.search.enabled=false;b.search.value={"secret",{}};b.search.callback(&b.search,LLSD{});assert(b.mForMeConversationQuery.empty());
 assert(restricted.titleReads==0&&r.mNumUnread.reads==0&&tabs.selection==0);
 // Custom skin without either filter must not override its native tab visibility.
 LLTabContainer custom;custom.tabs={&utility,&active};custom.active=&active;custom.visibility[&utility]=false;
 FSFloaterIMContainer fallback(&custom);fallback.hasSearch=fallback.hasUnread=false;fallback.bind();
 fallback.refreshForMeConversationFilter({});assert(custom.writes==0&&!custom.visibility.at(&utility));
 // Search-only skin still supports its existing search without unread filtering.
 fallback.hasSearch=true;fallback.bind();assert(fallback.mForMeFilterAvailable&&!fallback.mForMeUnreadOnly);
 std::cout<<"Conversation filter: current/utility tabs, unread+search, RLV, missing/detached/rehost and unchanged writes passed\n";
}
"""
with tempfile.TemporaryDirectory() as d:
    p=Path(d)/'conversation.cpp';exe=Path(d)/'conversation'
    p.write_text(fixture.replace('CLASSIFY',privacy)+'\nvoid FSFloaterIMContainer::bind(){'+bind+'}\n'+filter_method+scenario)
    subprocess.run(['c++','-std=c++20','-Wall','-Wextra','-Werror',str(p),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)

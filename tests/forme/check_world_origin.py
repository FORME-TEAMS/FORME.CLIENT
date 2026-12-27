#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Pure transactional render-origin service; no viewer or simulation."""
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/"indra/newview"
assert "formeworldorigin.h" in (VIEW/"CMakeLists.txt").read_text()
fixture=r'''
#include "formeworldorigin.h"
#include <cassert>
#include <iostream>
using namespace ForMeWorldOrigin;
int main()
{
    const GlobalPosition zero{0,0,0};
    const double inf=std::numeric_limits<double>::infinity(), nan=std::numeric_limits<double>::quiet_NaN(), max=std::numeric_limits<double>::max();
    const std::array<ProxyInput,2> proxies{{{"entity-A",{10005,2,3}},{"entity-B",{1,4,5}}}};
    Service service;
    assert(!service.snapshot() && !service.update({"world",1},1,zero,proxies));
    assert(!service.attach("") && !service.attach("bad context") && !service.attach(std::string(129,'x')));
    const auto session=service.attach("world"); assert(session && session->incarnation==1);
    Service other; const auto other_session=other.attach("world");
    assert(other_session && !other.update(*session,1,zero,proxies) && !service.update(*other_session,2,zero,proxies));
    assert(!service.attach("other") && !service.detach({"other",1}));
    assert(!service.update(*session,0,zero,proxies));
    assert(!service.update(*session,1,{nan,0,0},proxies) && !service.snapshot());
    assert(service.update(*session,1,zero,proxies));
    const auto first=service.snapshot();
    assert(first && !first->runtimeReady() && first->origin_generation==1 && first->frame_sequence==1);
    assert((first->render_origin==zero && first->camera_local==RenderPosition{0,0,0}));
    assert((first->proxies[0].id=="entity-A" && first->proxies[0].local==RenderPosition{10005,2,3}));
    assert(!service.update(*session,1,{10001,0,0},proxies));
    assert(service.update(*session,2,{10000,0,0},proxies));
    auto frame=service.snapshot();
    assert((frame && frame->origin_generation==1 && frame->render_origin==zero && frame->camera_local==RenderPosition{10000,0,0}));
    const double edge=std::nextafter(10000.0,inf);
    assert(service.update(*session,3,{edge,0,0},proxies));
    frame=service.snapshot();
    assert((frame && frame->origin_generation==2 && frame->render_origin==GlobalPosition{edge,0,0} && frame->camera_local==RenderPosition{0,0,0}));
    assert(service.update(*session,4,{10001,0,0},proxies));
    assert(service.snapshot()->origin_generation==2);
    assert(service.update(*session,5,{-1000,0,0},proxies));
    frame=service.snapshot();
    assert((frame && frame->origin_generation==3 && frame->render_origin==GlobalPosition{-1000,0,0} && frame->camera_local==RenderPosition{0,0,0}));
    assert((frame->proxies[0].local==RenderPosition{11005,2,3} && frame->proxies[1].local==RenderPosition{1001,4,5}));
    assert((proxies[0].id=="entity-A" && proxies[0].global==GlobalPosition{10005,2,3}));
    assert((first->frame_sequence==1 && first->proxies[0].local==RenderPosition{10005,2,3}));

    auto bad=proxies; bad[1].global[0]=1e100;
    assert(!service.update(*session,6,{20000,0,0},bad)); // would rebase, second proxy invalid
    const auto unchanged=service.snapshot();
    assert((unchanged && unchanged->frame_sequence==5 && unchanged->origin_generation==3 && unchanged->render_origin==GlobalPosition{-1000,0,0}));
    assert((unchanged->proxies[0].local==RenderPosition{11005,2,3} && unchanged->proxies[1].id=="entity-B"));
    bad=proxies; bad[1].id=bad[0].id; assert(!service.update(*session,6,{20000,0,0},bad));
    bad=proxies; bad[1].id=""; assert(!service.update(*session,6,zero,bad));
    bad=proxies; bad[1].global[2]=nan; assert(!service.update(*session,6,zero,bad));
    assert(!service.update({"wrong",session->incarnation},6,zero,proxies));
    assert(!service.update(*session,6,{0,inf,0},proxies));
    assert(service.snapshot()->frame_sequence==5);
    assert(service.update(*session,6,{20000,0,0},proxies));
    frame=service.snapshot();
    assert((frame->origin_generation==4 && frame->proxies[1].local==RenderPosition{-19999,4,5}));
    assert(service.update(*session,8,{20001,0,0},std::span{proxies}.first(1)));
    assert(service.snapshot()->proxies.size()==1 && service.snapshot()->origin_generation==4);
    assert(service.detach(*session) && !service.snapshot() && !service.detach(*session));
    const auto next=service.attach("world"); assert(next && next->incarnation==2);
    assert(!service.update(*session,100,zero,proxies) && !service.detach(*session));
    assert(!service.update(*other_session,100,zero,proxies));
    const GlobalPosition large{1073741824.125,-1073741824.25,0};
    const std::array<ProxyInput,1> precise{{{"stable",{1073741824.25,-1073741824.5,1}}}};
    assert(service.update(*next,1,large,precise));
    frame=service.snapshot();
    assert((frame->origin_generation==1 && frame->render_origin==large && frame->proxies[0].local==RenderPosition{.125f,-.25f,1}));
    assert(service.detach(*next));
    const auto extreme=service.attach("extreme"); assert(extreme);
    assert(service.update(*extreme,1,{max,0,0},{}));
    assert(!service.update(*extreme,2,{-max,0,0},{})); // overflow relative to previous origin
    assert(service.snapshot()->frame_sequence==1 && service.detach(*extreme));

    const auto bounded=service.attach("bounded"); assert(bounded);
    std::vector<std::string> names; names.reserve(MAX_PROXIES);
    for (std::size_t n=0;n<MAX_PROXIES;++n) names.push_back("proxy-"+std::to_string(n));
    std::vector<ProxyInput> many; many.reserve(MAX_PROXIES+1);
    for (const auto& name:names) many.push_back({name,zero});
    assert(service.update(*bounded,1,zero,many) && service.snapshot()->proxies.size()==MAX_PROXIES);
    many.push_back({"extra",zero}); assert(!service.update(*bounded,2,zero,many));
    assert(service.snapshot()->frame_sequence==1);
    std::cout << "World origin: transactional generations, rollback, context isolation and 65536-proxy boundary PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/"origin.cpp"; binary=Path(d)/"origin"
    cpp.write_text(fixture)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),"-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True)

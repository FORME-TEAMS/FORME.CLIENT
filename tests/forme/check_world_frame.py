#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Connected metadata/coordinate frame controller; no live viewer or assets."""
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/"indra/newview"
assert "formeworldframe.h" in (VIEW/"CMakeLists.txt").read_text()
fixture=r'''
#include "formeworldframe.h"
#include <cassert>
#include <iostream>
using namespace ForMeWorldFrame;
using namespace ForMeWorldPackageIndex;
using ForMeWorldTilePlan::Reason;
using ForMeWorldCoordinates::RenderPosition;
Index grid(const std::string& version="0.1.0")
{
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN",version,"source-bootstrap",
        "metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,0},{16384,1024,1200},{16384,1024,1200},{},{}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    for (int x:{0,1,12,13})
    {
        std::string id="T0000";
        id[3]=static_cast<char>('0'+x/10); id[4]=static_cast<char>('0'+x%10);
        const double left=1024.0*x;
        m.tiles.push_back({id,x,0,{left,0},{1024,1024},"planned",std::nullopt});
        s.tiles.push_back({id,x,0,{left,0,left+1024,1024},"planned",std::nullopt});
    }
    auto index=Index::build(m,s); assert(index); return *index;
}
std::vector<std::string> ids(const Snapshot& snapshot)
{
    std::vector<std::string> result;
    for (const auto& candidate:snapshot.plan.selected) result.push_back(candidate.tile.id);
    return result;
}
int main()
{
    auto index=grid();
    const IndexIdentity identity{"FORME-WORLD-MAIN","forme.world.base","0.1.0","source-bootstrap"};
    assert(index.identity()==identity);
    Controller controller;
    assert(!controller.snapshot());
    auto wrong=identity; wrong.version="0.2.0";
    assert(!controller.attach("context",wrong,index));
    wrong=identity; wrong.world_id="FORME-WORLD-OTHER"; assert(!controller.attach("context",wrong,index));
    wrong=identity; wrong.package_id="forme.world.other"; assert(!controller.attach("context",wrong,index));
    wrong=identity; wrong.scope="runtime-world"; assert(!controller.attach("context",wrong,index));
    assert(!controller.attach("",identity,index));
    const auto session=controller.attach("context",identity,index); assert(session && !controller.attach("context",identity,index));
    index=grid("0.2.0"); // controller owns the accepted value snapshot
    const std::array<ProxyInput,1> near{{{"entity",{520,520,105}}}};
    Inputs input{{512,512,100},{0,0},0,512,1000,4,near};
    assert(controller.update(*session,1,input));
    const auto first=controller.snapshot();
    assert(first && !first->runtimeReady() && first->identity==identity && first->origin.frame_sequence==1);
    assert((first->origin.origin_generation==1 && first->origin.render_origin==GlobalPosition{512,512,100} && first->origin.proxies[0].local==RenderPosition{8,8,5}));
    assert((ids(*first)==std::vector<std::string>{"T0000","T0001"}));
    input.camera={100,512,100}; input.enter_radius=0;
    assert(controller.update(*session,2,input));
    auto current=controller.snapshot();
    assert(current && current->origin.frame_sequence==2 && current->origin.origin_generation==1);
    assert((ids(*current)==std::vector<std::string>{"T0000","T0001"} && current->plan.selected[1].reason==Reason::Retained));
    const std::array<ProxyInput,1> far{{{"entity",{13005,512,105}}}};
    input={{13000,512,100},{1024,0},1,0,1000,4,far};
    assert(controller.update(*session,3,input));
    current=controller.snapshot();
    assert(current && current->origin.frame_sequence==3 && current->origin.origin_generation==2);
    assert((current->origin.render_origin==GlobalPosition{13000,512,100} && current->origin.proxies[0].local==RenderPosition{5,0,5}));
    assert((current->plan.predicted==Pair{14024,512} && ids(*current)==std::vector<std::string>{"T0012","T0013"}));
    assert(current->plan.selected[0].reason==Reason::Current && current->plan.selected[1].reason==Reason::PredictedCorridor);
    assert((first->origin.frame_sequence==1 && first->origin.proxies[0].local==RenderPosition{8,8,5}));

    auto bad=input; bad.camera={512,512,100}; bad.max_tiles=0;
    assert(!controller.update(*session,4,bad)); // invalid planner, origin would rebase
    assert(controller.snapshot()->origin.frame_sequence==3 && ids(*controller.snapshot())==ids(*current));
    const std::array<ProxyInput,2> bad_proxies{{{"valid",{520,520,105}},{"invalid",{1e100,0,0}}}};
    bad=input; bad.camera={512,512,100}; bad.velocity={0,0}; bad.proxies=bad_proxies;
    assert(!controller.update(*session,4,bad)); // valid planner, second origin proxy fails
    auto retained=controller.snapshot();
    assert(retained && retained->origin.frame_sequence==3 && retained->origin.origin_generation==2);
    assert((retained->origin.render_origin==GlobalPosition{13000,512,100} && retained->origin.proxies[0].local==RenderPosition{5,0,5} && ids(*retained)==ids(*current)));
    assert(!controller.update(*session,3,input));
    Controller other; const auto other_session=other.attach("context",identity,grid());
    assert(other_session && !controller.update(*other_session,4,input) && !controller.detach(*other_session));
    std::vector<ProxyInput> oversized(ForMeWorldOrigin::MAX_PROXIES+1);
    bad=input; bad.proxies=oversized; assert(!controller.update(*session,4,bad));
    assert(controller.snapshot()->origin.frame_sequence==3);
    input={{512,512,100},{0,0},0,0,1000,4,near};
    assert(controller.update(*session,4,input)); // failed sequence may be retried
    current=controller.snapshot();
    assert(current && current->origin.origin_generation==3 && (ids(*current)==std::vector<std::string>{"T0000"}));
    assert(controller.detach(*session) && !controller.snapshot());
    const auto next_identity=index.identity();
    assert(!controller.attach("context",identity,index));
    const auto next=controller.attach("context",next_identity,index);
    assert(next && !controller.update(*session,100,input));
    input={{100,512,100},{0,0},0,0,1000,4,near};
    assert(controller.update(*next,1,input));
    current=controller.snapshot();
    assert(current && current->identity.version=="0.2.0" && current->origin.origin_generation==1);
    assert((ids(*current)==std::vector<std::string>{"T0000"}));
    assert(controller.detach(*next) && !controller.snapshot());
    std::cout << "Connected world frame: identity, coherent generations, hysteresis, both-stage rollback and detach PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/"frame.cpp"; binary=Path(d)/"frame"
    cpp.write_text(fixture)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),"-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True)

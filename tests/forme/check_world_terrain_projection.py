#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""CPU source terrain projection into F32 positions/U16 chunk indices."""
from pathlib import Path
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/"indra/newview"
assert "formeworldterrainprojection.h" in (VIEW/"CMakeLists.txt").read_text()
fixture=r'''
#include "formeworldterrainprojection.h"
#include <cassert>
#include <iostream>
using namespace ForMeWorldTerrainProjection;
using namespace ForMeWorldPackageIndex;
using ForMeWorldTerrain::Heightfield;
using ForMeWorldFrame::Controller;
using ForMeWorldFrame::Inputs;
Index indexFor()
{
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap",
        "metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,0},{16384,1024,1200},{16384,1024,1200},{},
        {{"T0000",0,0,{0,0},{1024,1024},"blockout",std::nullopt},
         {"T0012",12,0,{12288,0},{1024,1024},"blockout",std::nullopt}}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,
        {{"T0000",0,0,{0,0,1024,1024},"blockout",std::nullopt},
         {"T0012",12,0,{12288,0,13312,1024},"blockout",std::nullopt}}};
    auto index=Index::build(m,s); assert(index);return *index;
}
std::vector<std::byte> terrain(std::size_t n)
{
    std::vector<std::byte> bytes(n*n*4);
    for (std::size_t row=0;row<n;++row)
        for (std::size_t col=0;col<n;++col)
        {
            const float height=static_cast<float>((row+col)%1000);
            const auto bits=std::bit_cast<std::uint32_t>(height);
            for (unsigned k=0;k<4;++k) bytes[4*(row*n+col)+k]=static_cast<std::byte>((bits>>(8*k))&255u);
        }
    return bytes;
}
void checkCoverage(const Mesh& mesh,const Packet& packet,const Snapshot& frame)
{
    const std::size_t side=mesh.source_axis.size();
    std::vector<bool> cells((side-1)*(side-1));
    std::size_t count=0,positions=0;
    for (const auto& batch:packet.batches)
    {
        assert(batch.rows>=2 && batch.columns>=2 && batch.rows<=255 && batch.columns<=255);
        assert(batch.positions.size()==batch.rows*batch.columns && batch.indices.size()==6*(batch.rows-1)*(batch.columns-1));
        positions+=batch.positions.size();
        for (std::size_t y=0;y<batch.rows;++y)
            for (std::size_t x=0;x<batch.columns;++x)
            {
                const auto global=mesh.vertices[(batch.row_begin+y)*side+batch.column_begin+x];
                assert(ForMeWorldCoordinates::toRenderLocal(global,frame.origin.render_origin)==batch.positions[y*batch.columns+x]);
            }
        std::size_t cursor=0;
        for (std::size_t y=0;y+1<batch.rows;++y)
            for (std::size_t x=0;x+1<batch.columns;++x)
            {
                const auto cell=(batch.row_begin+y)*(side-1)+batch.column_begin+x;
                assert(cell<cells.size() && !cells[cell]); cells[cell]=true;
                const auto a=static_cast<std::uint16_t>(y*batch.columns+x);
                const auto b=static_cast<std::uint16_t>(a+1),d=static_cast<std::uint16_t>(a+batch.columns),e=static_cast<std::uint16_t>(d+1);
                for (auto index:std::array<std::uint16_t,6>{a,b,d,b,e,d})
                    assert(batch.indices[cursor++]==index && index<batch.positions.size());
            }
        count+=batch.indices.size();
    }
    assert(std::all_of(cells.begin(),cells.end(),[](bool value){return value;}));
    assert(count==mesh.indices.size() && positions<=MAX_PROJECTED_VERTICES);
}
int main()
{
    const auto index=indexFor();
    const auto field=Heightfield::decode(index,"T0000",256,terrain(256)); assert(field);
    const auto small=field->mesh(128), full=field->mesh(1); assert(small && full);
    Controller owner;
    const auto session=owner.attach("terrain",index.identity(),index); assert(session);
    Inputs input{{100,200,50},{0,0},0,0,0,2,{}};
    assert(owner.update(*session,1,input));
    const auto first=owner.snapshot(); assert(first);
    const auto projected=project(*small,*first);
    assert(projected && !projected->runtimeReady() && matchesFrame(*projected,*first));
    assert(projected->batches.size()==1 && (projected->batches[0].positions.front()==RenderPosition{-100,-200,-50}));
    assert((projected->batches[0].positions.back()==RenderPosition{924,824,460}));
    checkCoverage(*small,*projected,*first);
    const auto split=project(*full,*first); assert(split && split->batches.size()==4);
    checkCoverage(*full,*split,*first);
    // Same exact projected vertices across the shared chunk border.
    const auto& left=split->batches[0]; const auto& right=split->batches[1];
    for (std::size_t row=0;row<left.rows;++row)
        assert(left.positions[row*left.columns+left.columns-1]==right.positions[row*right.columns]);

    auto bad=*small; bad.indices[0]=1; assert(!project(bad,*first));
    bad=*small; bad.indices.pop_back(); assert(!project(bad,*first));
    bad=*small; bad.source_axis[1]=0; assert(!project(bad,*first));
    bad=*small; bad.stride=0; assert(!project(bad,*first));
    bad=*small; bad.vertices[1][0]+=1; assert(!project(bad,*first));
    bad=*small; bad.vertices[0][2]=std::numeric_limits<double>::quiet_NaN(); assert(!project(bad,*first));
    bad=*small; bad.vertices[0][2]=1e100; assert(!project(bad,*first));
    bad=*small; bad.vertices.push_back({}); assert(!project(bad,*first));
    bad=*small; bad.tile_id="T0012"; assert(!project(bad,*first));
    auto forged=*first; forged.plan.selected.push_back(forged.plan.selected[0]); assert(!project(*small,forged));
    forged=*first; forged.plan.selected[0].tile.bounds[2]=1023; assert(!project(*small,forged));
    forged=*first; forged.origin.attachment.owner.reset(); assert(!project(*small,forged));
    forged=*first; forged.identity.scope="runtime-world"; assert(!project(*small,forged));
    forged=*first; forged.origin.frame_sequence=0; assert(!project(*small,forged));
    forged=*first; forged.origin.origin_generation=0; assert(!project(*small,forged));

    input.camera={13000,200,50}; input.enter_radius=20000; input.exit_radius=20000;
    assert(owner.update(*session,2,input));
    const auto rebased=owner.snapshot(); assert(rebased && rebased->origin.origin_generation==2);
    assert(!matchesFrame(*projected,*rebased));
    const auto far=project(*small,*rebased); assert(far && matchesFrame(*far,*rebased));
    assert((far->batches[0].positions.front()==RenderPosition{-13000,-200,-50}));
    checkCoverage(*small,*far,*rebased);
    input.camera[0]=13001; assert(owner.update(*session,3,input));
    assert(owner.snapshot()->origin.origin_generation==2 && !matchesFrame(*far,*owner.snapshot()));
    input.enter_radius=0; input.exit_radius=0; assert(owner.update(*session,4,input));
    assert(!project(*small,*owner.snapshot()));
    Controller too_far;
    const auto other=too_far.attach("terrain",index.identity(),index); assert(other);
    input={{1e12,200,50},{0,0},0,2e12,2e12,2,{}};
    assert(too_far.update(*other,1,input));
    assert(!project(*small,*too_far.snapshot())); // F32 coordinates collapse across tile
    assert(!matchesFrame(*projected,*too_far.snapshot()));

    const auto max_field=Heightfield::decode(index,"T0000",1024,terrain(1024)); assert(max_field);
    const auto max_mesh=max_field->mesh(1); assert(max_mesh);
    const auto max_packet=project(*max_mesh,*first); assert(max_packet && max_packet->batches.size()==25);
    checkCoverage(*max_mesh,*max_packet,*first);
    std::size_t total=0; for (const auto& batch:max_packet->batches) total+=batch.positions.size();
    assert(total==MAX_PROJECTED_VERTICES);
    std::cout << "Terrain CPU projection: F32/U16 coverage, overlap, rebase/stale, malformed and maximum grid PASS\n";
}
'''
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/"projection.cpp"; binary=Path(d)/"projection"
    cpp.write_text(fixture)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),"-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True,timeout=60)

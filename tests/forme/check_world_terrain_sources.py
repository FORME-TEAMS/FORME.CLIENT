#!/usr/bin/env python3
# Copyright (C) 2026, ForMe.World contributors.
# SPDX-License-Identifier: LGPL-2.1-only
"""Connected CPU terrain retention with actual OpenSSL; generated fixtures only."""
from pathlib import Path
import hashlib
import struct
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[2]
VIEW=ROOT/"indra/newview"
assert "formeworldterrainsources.h" in (VIEW/"CMakeLists.txt").read_text()
fixture=r'''
#include "formeworldframe.h"
#include "formeworldterrainattributes.h"
#include <cassert>
#include <iostream>
using namespace ForMeWorldFrame;
using namespace ForMeWorldPackageIndex;

Index grid(const std::string& version="0.1.0")
{
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN",version,"source-bootstrap",
        "metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,0},{20480,1024,1200},{20480,1024,1200},{},{}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    for (int x=0;x<20;++x)
    {
        std::string id="T0000";
        id[3]=static_cast<char>('0'+x/10); id[4]=static_cast<char>('0'+x%10);
        const double left=1024.0*x;
        m.tiles.push_back({id,x,0,{left,0},{1024,1024},"planned",std::nullopt});
        s.tiles.push_back({id,x,0,{left,0,left+1024,1024},"planned",std::nullopt});
    }
    auto index=Index::build(m,s); assert(index); return *index;
}
std::vector<std::byte> data(std::size_t n,std::uint32_t value=0)
{
    std::vector<std::byte> out(n*n*4);
    for (std::size_t i=0;i<out.size();i+=4)
        for (unsigned j=0;j<4;++j) out[i+j]=static_cast<std::byte>((value>>(8*j))&255);
    return out;
}
constexpr std::string_view zero_hash="@ZERO@";
constexpr std::string_view one_hash="@ONE@";
constexpr std::string_view nan_hash="@NAN@";
constexpr std::string_view large_hash="@LARGE@";
int main()
{
    auto index=grid(); Controller controller,other;
    const auto session=controller.attach("scene",index.identity(),index);
    const auto wrong=other.attach("scene",index.identity(),index);
    assert(session && wrong);
    const auto zero=data(256), one=data(256,0x3f800000), nan=data(256,0x7fc00000);
    {
        Controller batch;
        const auto token=batch.attach("batch",index.identity(),index);assert(token);
        Inputs first{{512,512,100},{0,0},0,512,512,4,{}};
        const std::array<TerrainInput,2> pair{{{"T0000",256,zero_hash,zero},{"T0001",256,zero_hash,zero}}};
        assert(!batch.retainTerrainSources(*token,1,pair));
        assert(batch.update(*token,1,first));
        assert(!batch.retainTerrainSources(*wrong,1,pair) && !batch.retainTerrainSources(*token,2,pair));
        assert(!batch.retainTerrainSources(*token,1,{}));
        auto bad=pair;bad[1].tile_id="T0002";
        assert(!batch.retainTerrainSources(*token,1,bad));
        bad=pair;bad[1]=bad[0];assert(!batch.retainTerrainSources(*token,1,bad));
        bad=pair;bad[1].expected_digest=one_hash;assert(!batch.retainTerrainSources(*token,1,bad));
        bad=pair;bad[1]={"T0001",256,nan_hash,nan};assert(!batch.retainTerrainSources(*token,1,bad));
        assert(!batch.copyTerrainSource(*token,1,"T0000",256,zero_hash));
        assert(!batch.copyTerrainSource(*token,1,"T0001",256,zero_hash));
        // A failed batch must not have pinned the first tile to zero_hash.
        auto admitted=pair;admitted[0]={"T0000",256,one_hash,one};
        assert(batch.retainTerrainSources(*token,1,admitted));
        assert(batch.retainTerrainSources(*token,1,admitted));
        assert(batch.copyTerrainSource(*token,1,"T0000",256,one_hash)->sample(0,0)==1);
        assert(batch.copyTerrainSource(*token,1,"T0001",256,zero_hash)->sample(0,0)==0);
        assert(!batch.retainTerrainSources(*token,1,pair)); // incompatible resident pin
        bad=admitted;bad[1].bytes=one;assert(!batch.retainTerrainSources(*token,1,bad));
        first.camera={13000,512,100};first.enter_radius=15000;first.exit_radius=15000;first.max_tiles=20;
        assert(batch.update(*token,2,first));
        assert(!batch.retainTerrainSources(*token,1,admitted) && batch.retainTerrainSources(*token,2,admitted));
        first.camera={2560,512,100};first.enter_radius=0;first.exit_radius=0;first.max_tiles=1;
        assert(batch.update(*token,3,first));
        first.camera={512,512,100};first.enter_radius=512;first.exit_radius=512;first.max_tiles=4;
        assert(batch.update(*token,4,first));
        assert(!batch.copyTerrainSource(*token,4,"T0000",256,one_hash));
        assert(!batch.retainTerrainSources(*token,4,pair)); // immutable evicted pin
        assert(batch.retainTerrainSources(*token,4,admitted));
        assert(batch.detach(*token));
    }
    auto retain=[&](std::uint64_t seq,std::string_view tile,std::string_view digest=zero_hash)
    {return controller.retainTerrainSource(*session,seq,tile,256,digest,zero);};
    auto copy=[&](std::uint64_t seq,std::string_view tile,std::string_view digest=zero_hash)
    {return controller.copyTerrainSource(*session,seq,tile,256,digest);};
    assert(!retain(1,"T0000"));
    Inputs input{{512,512,100},{0,0},0,512,512,4,{}};
    assert(controller.update(*session,1,input));
    assert(!retain(1,"T0002") && !retain(2,"T0000"));
    assert(!controller.retainTerrainSource(*wrong,1,"T0000",256,zero_hash,zero));
    assert(!controller.copyTerrainSource(*wrong,1,"T0000",256,zero_hash));
    assert(!retain(1,"T0000",one_hash) && !retain(1,"T0000","SHORT"));
    assert(!controller.retainTerrainSource(*session,1,"T0000",256,nan_hash,nan));
    assert(!controller.retainTerrainSource(*session,1,"T0000",512,zero_hash,zero));
    assert(retain(1,"T0000") && retain(1,"T0001") && retain(1,"T0000"));
    assert(!controller.retainTerrainSource(*session,1,"T0000",256,zero_hash,one));
    assert(!controller.retainTerrainSource(*session,1,"T0000",256,one_hash,one));
    auto preserved=copy(1,"T0000"); assert(preserved && preserved->sample(0,0)==0);
    assert(!copy(1,"T0000",one_hash));

    // Actual existing C4 source pipeline consumes two independently copied
    // selected, digest-matched Heightfields without bypassing frame matching.
    auto adjacent=copy(1,"T0001"); auto frame=controller.snapshot();
    assert(adjacent && frame);
    ForMeWorldTerrainAttributes::RawLodNeighbors neighbors{};
    neighbors[1]=ForMeWorldTerrainAttributes::RawLodNeighbor{&*adjacent,64};
    auto packet=ForMeWorldTerrainAttributes::buildRawLod(*preserved,16,*frame,
        {{0,0},16},neighbors);
    assert(packet && packet->basis_source==ForMeWorldTerrainAttributes::BasisSource::RawSampleSlope);

    using namespace ForMeWorldTerrainAttributes;
    const CachedSource fine{"T0000",zero_hash,256,16},coarse{"T0001",zero_hash,256,64};
    CachedNeighbors cache_neighbors{};
    cache_neighbors[1]=coarse;
    auto cached=buildCachedRawLod(controller,*session,1,fine,{{0,0},16},cache_neighbors);
    assert(cached && cached->basis_source==packet->basis_source &&
        cached->neighbor_used==packet->neighbor_used &&
        ForMeWorldTerrainProjection::matchesFrame(cached->projection,*frame));
    assert(cached->projection.batches.size()==packet->projection.batches.size());
    for (std::size_t n=0;n<cached->projection.batches.size();++n)
    {
        const auto& a=cached->projection.batches[n]; const auto& b=packet->projection.batches[n];
        assert(a.positions==b.positions && a.indices==b.indices);
        assert(cached->attributes[n].normals==packet->attributes[n].normals &&
            cached->attributes[n].tangents==packet->attributes[n].tangents &&
            cached->attributes[n].world_uv==packet->attributes[n].world_uv);
    }
    CachedNeighbors reverse{}; reverse[0]=fine;
    auto right=buildCachedRawLod(controller,*session,1,coarse,{{0,0},16},reverse);
    assert(right && right->neighbor_used[0]);
    const auto& left_batch=cached->projection.batches[0];
    const auto& right_batch=right->projection.batches[0];
    assert(left_batch.rows==17 && right_batch.rows==5);
    for (std::size_t row=0;row<5;++row)
    {
        const auto l=(row*4)*17+16,r=row*5;
        assert(left_batch.positions[l]==right_batch.positions[r] &&
            cached->attributes[0].normals[l]==right->attributes[0].normals[r] &&
            cached->attributes[0].tangents[l]==right->attributes[0].tangents[r] &&
            cached->attributes[0].world_uv[l]==right->attributes[0].world_uv[r]);
    }
    auto omitted=buildCachedRawLod(controller,*session,1,fine,{{0,0},16});
    assert(omitted && !omitted->neighbor_used[1]); // no implicit discovery
    assert(!buildCachedRawLod(controller,*wrong,1,fine,{{0,0},16},cache_neighbors));
    assert(!buildCachedRawLod(controller,*session,2,fine,{{0,0},16},cache_neighbors));
    auto bad_source=fine; bad_source.expected_digest=one_hash;
    assert(!buildCachedRawLod(controller,*session,1,bad_source,{{0,0},16},cache_neighbors));
    bad_source=fine; bad_source.resolution=512;
    assert(!buildCachedRawLod(controller,*session,1,bad_source,{{0,0},16},cache_neighbors));
    auto bad_neighbors=cache_neighbors; bad_neighbors[1]->expected_digest=one_hash;
    assert(!buildCachedRawLod(controller,*session,1,fine,{{0,0},16},bad_neighbors));
    bad_neighbors=cache_neighbors; bad_neighbors[1]->stride=63;
    assert(!buildCachedRawLod(controller,*session,1,fine,{{0,0},16},bad_neighbors));
    bad_neighbors=cache_neighbors; bad_neighbors[0]=coarse;
    assert(!buildCachedRawLod(controller,*session,1,fine,{{0,0},16},bad_neighbors)); // duplicate/wrong edge
    assert(!buildCachedRawLod(controller,*session,1,fine,{{0,0},0},cache_neighbors));

    auto invalid=input; invalid.camera={13000,512,100}; invalid.max_tiles=0;
    assert(!controller.update(*session,2,invalid) && copy(1,"T0000"));
    const std::array<ProxyInput,1> bad_proxies{{{"bad",{1e100,0,0}}}};
    invalid=input; invalid.camera={13000,512,100}; invalid.proxies=bad_proxies;
    assert(!controller.update(*session,2,invalid) && copy(1,"T0001"));
    assert(!controller.detach(*wrong) && copy(1,"T0000"));
    assert(buildCachedRawLod(controller,*session,1,fine,{{0,0},16},cache_neighbors));
    // Rebase but retain a selected field, then evict in a successful update.
    input={{13000,512,100},{0,0},0,15000,15000,20,{}};
    assert(controller.update(*session,2,input));
    assert(controller.snapshot()->origin.origin_generation==2);
    assert(copy(2,"T0000") && !copy(1,"T0000") && !retain(1,"T0000"));
    assert(!ForMeWorldTerrainProjection::matchesFrame(cached->projection,*controller.snapshot()));
    assert(!buildCachedRawLod(controller,*session,1,fine,{{0,0},16},cache_neighbors));
    auto rebased=buildCachedRawLod(controller,*session,2,fine,{{0,0},16},cache_neighbors);
    assert(rebased && ForMeWorldTerrainProjection::matchesFrame(rebased->projection,*controller.snapshot()));
    input.enter_radius=0; input.exit_radius=0; input.max_tiles=1;
    assert(controller.update(*session,3,input));
    assert(!copy(3,"T0000") && preserved->sample(0,0)==0);
    input.camera={512,512,100};
    assert(controller.update(*session,4,input));
    assert(!copy(4,"T0000")); // selected again, but actually evicted
    assert(!buildCachedRawLod(controller,*session,4,fine,{{0,0},16}));
    assert(!controller.retainTerrainSource(*session,4,"T0000",256,one_hash,one));
    assert(retain(4,"T0000") && copy(4,"T0000"));
    assert(buildCachedRawLod(controller,*session,4,fine,{{0,0},16}));
    assert(!buildCachedRawLod(controller,*session,4,fine,{{0,0},16},cache_neighbors));
    assert(controller.detach(*session));

    auto new_version=grid("0.2.0");
    auto next=controller.attach("scene",new_version.identity(),new_version); assert(next);
    input.enter_radius=20000; input.exit_radius=20000; input.max_tiles=20;
    assert(controller.update(*next,1,input));
    assert(!copy(1,"T0000"));
    assert(!controller.copyTerrainSource(*next,1,"T0000",256,zero_hash));
    assert(controller.retainTerrainSource(*next,1,"T0000",256,one_hash,one));
    for (int x=1;x<15;++x)
    {
        std::string id="T0000"; id[3]=static_cast<char>('0'+x/10); id[4]=static_cast<char>('0'+x%10);
        assert(controller.retainTerrainSource(*next,1,id,256,zero_hash,zero));
    }
    const std::array<TerrainInput,2> count_overflow{{{"T0015",256,zero_hash,zero},{"T0016",256,zero_hash,zero}}};
    assert(!controller.retainTerrainSources(*next,1,count_overflow));
    assert(!controller.copyTerrainSource(*next,1,"T0015",256,zero_hash));
    assert(controller.retainTerrainSource(*next,1,"T0015",256,zero_hash,zero));
    assert(!controller.retainTerrainSource(*next,1,"T0016",256,zero_hash,zero));
    const CachedSource mismatched_center{"T0000",one_hash,256,16};
    assert(!buildCachedRawLod(controller,*next,1,mismatched_center,{{0,0},16},cache_neighbors));
    // Both pins are valid, but original shared border differs; no fallback.
    assert(buildCachedRawLod(controller,*next,1,mismatched_center,{{0,0},16}));

    assert(controller.retainTerrainSource(*next,1,"T0001",256,zero_hash,zero));
    assert(controller.copyTerrainSource(*next,1,"T0000",256,one_hash)->sample(0,0)==1);
    input.camera={16800,512,100}; input.enter_radius=0; input.exit_radius=0; input.max_tiles=1;
    assert(controller.update(*next,2,input));
    assert(controller.retainTerrainSource(*next,2,"T0016",256,zero_hash,zero)); // released count
    assert(controller.detach(*next));

    auto sized=controller.attach("scene",index.identity(),index); assert(sized);
    input.camera={512,512,100}; input.enter_radius=20000; input.exit_radius=20000; input.max_tiles=20;
    assert(controller.update(*sized,1,input));
    const auto large=data(2816);
    const std::array<TerrainInput,3> bytes_overflow{{{"T0000",2816,large_hash,large},{"T0001",2816,large_hash,large},{"T0002",2816,large_hash,large}}};
    assert(!controller.retainTerrainSources(*sized,1,bytes_overflow));
    assert(!controller.copyTerrainSource(*sized,1,"T0000",2816,large_hash));
    assert(!controller.copyTerrainSource(*sized,1,"T0001",2816,large_hash));
    assert(controller.retainTerrainSource(*sized,1,"T0000",2816,large_hash,large));
    assert(controller.retainTerrainSource(*sized,1,"T0001",2816,large_hash,large));
    assert(!controller.retainTerrainSource(*sized,1,"T0002",2816,large_hash,large));
    const CachedSource large_center{"T0001",large_hash,2816,256};
    CachedNeighbors large_neighbors{}; large_neighbors[0]=CachedSource{"T0000",large_hash,2816,256};
    assert(buildCachedRawLod(controller,*sized,1,large_center,{{0,0},16},large_neighbors));
    large_neighbors[1]=CachedSource{"T0002",large_hash,2816,256}; // selected but not resident
    assert(!buildCachedRawLod(controller,*sized,1,large_center,{{0,0},16},large_neighbors));
    // With only tile 2 selected, both large copies were released.
    input.camera={2560,512,100}; input.enter_radius=0; input.exit_radius=0; input.max_tiles=1;
    assert(controller.update(*sized,2,input));
    assert(controller.retainTerrainSource(*sized,2,"T0002",2816,large_hash,large));
    assert(controller.detach(*sized));
    std::cout << "Controller generated RAW32: digest, selected/live owner+frame, immutable reload, both rollback paths, rebase/eviction, tile+byte budgets, C4 direct and cache-composed reciprocal attributes PASS\n";
}
'''
for label,n,value in [("ZERO",256,0),("ONE",256,0x3F800000),("NAN",256,0x7FC00000),("LARGE",2816,0)]:
    fixture=fixture.replace("@"+label+"@",hashlib.sha256(struct.pack("<I",value)*(n*n)).hexdigest())
with tempfile.TemporaryDirectory() as d:
    cpp=Path(d)/"terrain_sources.cpp"; binary=Path(d)/"terrain_sources"
    cpp.write_text(fixture)
    subprocess.run(["c++","-std=c++20","-Wall","-Wextra","-Werror","-I",str(VIEW),str(cpp),
                    str(VIEW/"formeworldpackageintegrity.cpp"),"-lcrypto","-o",str(binary)],check=True)
    subprocess.run([str(binary)],check=True)

/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldterrainstream.h"
#include <cassert>
#include <iostream>

using namespace ForMeWorldFrame;
using namespace ForMeWorldPackageIndex;
namespace S=ForMeWorldTerrainStream;
namespace L=ForMeWorldTerrainLod;
constexpr std::array<std::string_view,4> names{"T0000","T0001","T0002","T0003"};
constexpr std::array<std::string_view,4> hashes{
    "a7d43bb4a4c949802ae877cfabefc3b5b5cc9369bcfa9c3c87bb1732825a98be",
    "29489a9e70c3560f5e326d9c4913f189889624597d0c336f2c55e99f4fc539f2",
    "906b6e3c4611dd5f3fdd0d72ffabee5ca159e4c69335f6bd7bd470e13c4d5fb4",
    "eb751d459c9bd43c2bee49db36352c9cb18b6873ffe331415b78052e410d9657"};
constexpr std::string_view mismatch_hash="e09d2ec10ca836b36f1b5a4f2d7cf626b26a20809e3e1b32461b2353b25818db";
constexpr std::string_view zero512_hash="30e14955ebf1352266dc2ff8067e68104607e750abb9d3b36582b8af909fcb58";
Index grid()
{
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap",
        "metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,0},{4096,1024,1200},{4096,1024,1200},{},{}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    for(int x=0;x<4;++x)
    {
        const double left=1024.0*x;
        m.tiles.push_back({std::string(names[x]),x,0,{left,0},{1024,1024},"planned",std::nullopt});
        s.tiles.push_back({std::string(names[x]),x,0,{left,0,left+1024,1024},"planned",std::nullopt});
    }
    auto built=Index::build(m,s);assert(built);return *built;
}
std::vector<std::byte> curved(std::size_t tile,bool mismatch=false)
{
    std::vector<std::byte> data(256*256*4);
    for(std::size_t r=0;r<256;++r)for(std::size_t c=0;c<256;++c)
    {
        const auto x=tile*255+c;
        const float h=static_cast<float>(double(r*r+x*x)/8192+(mismatch&&c==0?1:0));
        const auto bits=std::bit_cast<std::uint32_t>(h);
        for(unsigned b=0;b<4;++b)data[4*(r*256+c)+b]=static_cast<std::byte>((bits>>(8*b))&255);
    }
    return data;
}
int main()
{
    const auto index=grid();Controller c,other;
    const auto session=c.attach("stream",index.identity(),index),foreign=other.attach("stream",index.identity(),index);
    assert(session&&foreign);
    std::array<std::vector<std::byte>,4> raw;std::array<TerrainPin,4> pins{};
    std::array<TerrainInput,4> supplied{};
    for(std::size_t n=0;n<4;++n)
    {
        raw[n]=curved(n);pins[n]={names[n],hashes[n],256};supplied[n]={names[n],256,hashes[n],raw[n]};
    }
    Inputs in{{512,512,100},{0,0},0,4000,4000,4,{}};
    const S::Policy policy{4,32,256,5684,32640};
    assert(!S::Plan::build(c,*session,1,pins,policy));
    assert(c.update(*session,1,in));assert(c.snapshot()->plan.selected.size()==4);
    assert(!S::Plan::build(c,*session,1,pins,policy)); // selected but not resident
    assert(c.retainTerrainSources(*session,1,supplied));
    assert(c.hasTerrainSource(*session,1,pins[0])&&!c.hasTerrainSource(*foreign,1,pins[0]));
    assert(c.terrainSourcesShareBorder(*session,1,pins[0],pins[1],L::Edge::East));
    assert(!c.terrainSourcesShareBorder(*session,1,pins[0],pins[1],L::Edge::West));
    assert(!S::Plan::build(c,*foreign,1,pins,policy)&&!S::Plan::build(c,*session,2,pins,policy));
    assert(!S::Plan::build(c,*session,1,std::span<const TerrainPin>(pins).first(3),policy));
    auto bad=pins;bad[3]=bad[2];assert(!S::Plan::build(c,*session,1,bad,policy));
    bad=pins;bad[3].expected_digest=hashes[2];assert(!S::Plan::build(c,*session,1,bad,policy));
    auto invalid=policy;invalid.near_stride=3;assert(!S::Plan::build(c,*session,1,pins,invalid));
    invalid=policy;invalid.far_stride=256;assert(!S::Plan::build(c,*session,1,pins,invalid));
    invalid=policy;invalid.band_metres=std::numeric_limits<double>::quiet_NaN();assert(!S::Plan::build(c,*session,1,pins,invalid));
    invalid=policy;--invalid.vertex_budget;assert(!S::Plan::build(c,*session,1,pins,invalid));
    invalid=policy;--invalid.index_budget;assert(!S::Plan::build(c,*session,1,pins,invalid));
    invalid=policy;invalid.vertex_budget=std::numeric_limits<std::size_t>::max();assert(!S::Plan::build(c,*session,1,pins,invalid));
    auto plan=S::Plan::build(c,*session,1,pins,policy);assert(plan&&plan->matchesFrame(*c.snapshot()));
    assert(plan->vertices()==5684&&plan->indices()==32640&&!plan->runtimeReady());
    auto moved=std::move(*plan);assert(!plan->matchesFrame(*c.snapshot())&&plan->tiles().empty());
    for(std::size_t n=0;n<4;++n)
    {
        const auto& t=moved.tiles()[n];assert(t.info.id==names[n]&&t.stride==(4u<<n));
        assert(t.neighbors[0]==(n?std::optional<std::size_t>{n-1}:std::nullopt));
        assert(t.neighbors[1]==(n<3?std::optional<std::size_t>{n+1}:std::nullopt));
        assert(!t.neighbors[2]&&!t.neighbors[3]);
    }
    const S::A::UvProfile uv{{0,0},16};
    auto left=moved.mesh(c,"T0000",uv),right=moved.mesh(c,"T0001",uv);
    assert(left&&right&&left->neighbor_used[1]&&right->neighbor_used[0]);
    assert(left->projection.batches.size()==1&&right->projection.batches.size()==1);
    const auto& a=left->projection.batches[0];const auto& b=right->projection.batches[0];
    assert(a.rows==65&&a.columns==65&&b.rows==33&&b.columns==33);
    for(std::size_t row=0;row<33;++row)
    {
        const auto l=(row*2)*65+64,r=row*33;
        assert(a.positions[l]==b.positions[r]);
        assert(left->attributes[0].normals[l]==right->attributes[0].normals[r]);
        assert(left->attributes[0].tangents[l]==right->attributes[0].tangents[r]);
        assert(left->attributes[0].world_uv[l]==right->attributes[0].world_uv[r]);
    }
    // A non-anchor curved fine edge is conformed to its straight coarse
    // segment (source conformance, not a proof of GPU/T-junction topology).
    const auto& mid=a.positions[65+64];const auto& lo=b.positions[0];const auto& hi=b.positions[33];
    const double factor=(double(mid[1])-lo[1])/(double(hi[1])-lo[1]);
    assert(std::abs(double(mid[2])-std::lerp(double(lo[2]),double(hi[2]),factor))<1e-4);
    assert(!moved.mesh(c,"T0009",uv)&&!moved.mesh(other,"T0000",uv));
    // Include duplicated chunk-border vertices in actual packet budget.
    const S::Policy chunkPolicy{1,1,256,264196,1560600};
    auto chunks=S::Plan::build(c,*session,1,pins,chunkPolicy);assert(chunks&&chunks->vertices()==264196);
    auto chunk=chunks->mesh(c,"T0000",uv);assert(chunk&&chunk->projection.batches.size()==4);
    std::size_t count=0;for(const auto& part:chunk->projection.batches)count+=part.positions.size();
    assert(count==66049);
    invalid=chunkPolicy;--invalid.vertex_budget;assert(!S::Plan::build(c,*session,1,pins,invalid));
    in={{13000,512,100},{0,0},0,20000,20000,4,{}};
    assert(c.update(*session,2,in)&&!moved.mesh(c,"T0000",uv));
    auto rebased=S::Plan::build(c,*session,2,pins,policy);assert(rebased&&rebased->matchesFrame(*c.snapshot()));
    for(const auto& tile:rebased->tiles())assert(tile.stride==32);
    in={{1e20,512,100},{0,0},0,1e21,1e21,4,{}};
    assert(c.update(*session,3,in));
    auto huge=S::Plan::build(c,*session,3,pins,policy);
    assert(huge&&!huge->mesh(c,"T0000",uv)); // planning bounded, projected XY collapses
    in={{2560,512,100},{0,0},0,0,0,1,{}};
    assert(c.update(*session,4,in)&&!rebased->mesh(c,"T0000",uv));
    assert(!c.hasTerrainSource(*session,4,pins[0]));
    auto one=S::Plan::build(c,*session,4,std::span<const TerrainPin>(pins).subspan(2,1),policy);
    assert(one&&one->tiles().size()==1&&one->tiles()[0].stride==4&&one->mesh(c,"T0002",uv));
    for(const auto& edge:one->tiles()[0].neighbors)assert(!edge);
    assert(c.detach(*session)&&!one->mesh(c,"T0002",uv));
    // Same selected geometry and valid individual pins, but incompatible
    // complete shared RAW border and mixed neighboring resolution are refused.
    in={{512,512,100},{0,0},0,4000,4000,4,{}};
    auto mismatch=curved(1,true);
    auto wrongPins=pins;auto wrongSupplied=supplied;
    wrongPins[1].expected_digest=mismatch_hash;wrongSupplied[1].expected_digest=mismatch_hash;wrongSupplied[1].bytes=mismatch;
    assert(other.update(*foreign,1,in)&&other.retainTerrainSources(*foreign,1,wrongSupplied));
    assert(!other.terrainSourcesShareBorder(*foreign,1,wrongPins[0],wrongPins[1],L::Edge::East));
    assert(!S::Plan::build(other,*foreign,1,wrongPins,policy));
    assert(other.detach(*foreign));
    auto mixed=other.attach("stream",index.identity(),index);assert(mixed);
    const std::vector<std::byte> zero512(512*512*4);
    wrongPins=pins;wrongSupplied=supplied;
    wrongPins[1]={names[1],zero512_hash,512};wrongSupplied[1]={names[1],512,zero512_hash,zero512};
    assert(other.update(*mixed,1,in)&&other.retainTerrainSources(*mixed,1,wrongSupplied));
    assert(!S::Plan::build(other,*mixed,1,wrongPins,policy));
    assert(other.detach(*mixed));
    std::cout<<"Terrain frame stream: pinned residency, 2:1 relaxation, exact projected counts, reciprocal curved RAW seams, stale/rebase/eviction and border/resolution/budget refusals PASS\n";
}

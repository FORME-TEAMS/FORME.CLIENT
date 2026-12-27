/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "linden_common.h"
#include "../formeworldterrainnative.h"
#include "lltut.h"
#include <cstdint>
#include <type_traits>
#include <utility>

namespace
{
using namespace ForMeWorldPackageIndex;
using ForMeWorldTerrainNative::Stage;
using ForMeWorldTerrainAttributes::UvProfile;
using ForMeWorldTerrain::Heightfield;
using ForMeWorldFrame::Controller;
using ForMeWorldFrame::Inputs;

std::optional<Index> indexForNativeTerrain()
{
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap",
        "metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,0},{8192,8192,1200},{8192,8192,1200},{},{}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    m.tiles.push_back({"T0000",0,0,{0,0},{1024,1024},"blockout",std::nullopt});
    s.tiles.push_back({"T0000",0,0,{0,0,1024,1024},"blockout",std::nullopt});
    return Index::build(m,s);
}

std::vector<std::byte> terrainBytes()
{
    constexpr std::size_t n=256;
    std::vector<std::byte> bytes(n*n*4);
    for (std::size_t row=0;row<n;++row)
        for (std::size_t col=0;col<n;++col)
        {
            const float height=100.f+static_cast<float>(col)*.125f+static_cast<float>(row)*.25f;
            const auto bits=std::bit_cast<std::uint32_t>(height);
            for (unsigned k=0;k<4;++k)
                bytes[4*(row*n+col)+k]=static_cast<std::byte>((bits>>(8*k))&255u);
        }
    return bytes;
}
std::optional<Index> indexForMixedNativeTerrain()
{
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap",
        "metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,0},{8192,8192,1200},{8192,8192,1200},{},{}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    m.tiles.push_back({"T0000",0,0,{0,0},{1024,1024},"blockout",std::nullopt});
    m.tiles.push_back({"T0001",1,0,{1024,0},{1024,1024},"blockout",std::nullopt});
    s.tiles.push_back({"T0000",0,0,{0,0,1024,1024},"blockout",std::nullopt});
    s.tiles.push_back({"T0001",1,0,{1024,0,2048,1024},"blockout",std::nullopt});
    return Index::build(m,s);
}

std::vector<std::byte> mixedTerrainBytes(int tile_x)
{
    constexpr std::size_t n=256;
    std::vector<std::byte> bytes(n*n*4);
    for (std::size_t row=0;row<n;++row)
        for (std::size_t col=0;col<n;++col)
        {
            const double x=tile_x*255.0+col,y=static_cast<double>(row);
            const float height=static_cast<float>(100+x*x/2048+y*y/4096);
            const auto bits=std::bit_cast<std::uint32_t>(height);
            for (unsigned k=0;k<4;++k)
                bytes[4*(row*n+col)+k]=static_cast<std::byte>((bits>>(8*k))&255u);
        }
    return bytes;
}
}

namespace tut
{
struct world_terrain_native_data {};
typedef test_group<world_terrain_native_data> world_terrain_native_t;
typedef world_terrain_native_t::object world_terrain_native_object_t;
world_terrain_native_t world_terrain_native_tests("ForMeWorldTerrainNative");

template<> template<>
void world_terrain_native_object_t::test<1>()
{
    static_assert(!std::is_copy_constructible_v<Stage> && std::is_move_constructible_v<Stage>);
    const auto index=indexForNativeTerrain();
    ensure("index",index.has_value());
    Controller controller;
    const auto session=controller.attach("native-stage",index->identity(),*index);
    ensure("attachment",session.has_value());
    Inputs input{{512,512,50},{0,0},0,8192,8192,1,{}};
    ensure("frame update",controller.update(*session,1,input));
    const auto frame=controller.snapshot();
    ensure("frame",frame.has_value());
    const auto field=Heightfield::decode(*index,"T0000",256,terrainBytes());
    ensure("field",field.has_value());
    const auto mesh=field->mesh(1);
    ensure("mesh",mesh.has_value());
    const UvProfile profile{{17,42},4};
    const auto reference=ForMeWorldTerrainAttributes::build(*mesh,*frame,profile);
    auto stage=Stage::build(*mesh,*frame,profile);
    ensure("source and native stage",reference.has_value() && stage.has_value());
    ensure("not runtime",!stage->runtimeReady() && stage->matchesFrame(*frame));
    ensure("four chunks",stage->batches().size()==4 && stage->batches().size()==reference->projection.batches.size());
    ensure("profile unchanged",stage->uvProfile().origin==profile.origin &&
        stage->uvProfile().metres_per_repeat==profile.metres_per_repeat &&
        stage->neighborUsed()==reference->neighbor_used);
    for (std::size_t b=0;b<stage->batches().size();++b)
    {
        const auto& native=stage->batches()[b];
        const auto& geometry=reference->projection.batches[b];
        const auto& attrs=reference->attributes[b];
        const auto count=geometry.positions.size();
        ensure("chunk shape",native.row_begin==geometry.row_begin && native.column_begin==geometry.column_begin &&
            native.rows==geometry.rows && native.columns==geometry.columns &&
            native.positions.size()==count && native.normals.size()==count &&
            native.tangents.size()==count && native.world_uv.size()==count &&
            native.indices==geometry.indices);
        for (std::size_t i=0;i<count;++i)
        {
            ensure("native object alignment",reinterpret_cast<std::uintptr_t>(&native.positions[i])%alignof(LLVector4a)==0 &&
                reinterpret_cast<std::uintptr_t>(&native.normals[i])%alignof(LLVector4a)==0 &&
                reinterpret_cast<std::uintptr_t>(&native.tangents[i])%alignof(LLVector4a)==0);
            for (S32 a=0;a<3;++a)
                ensure("xyz parity",native.positions[i][a]==geometry.positions[i][a] &&
                    native.normals[i][a]==attrs.normals[i][a] && native.tangents[i][a]==attrs.tangents[i][a]);
            ensure("fourth lanes",native.positions[i][3]==0.f && native.normals[i][3]==0.f &&
                native.tangents[i][3]==attrs.tangents[i][3]);
            ensure("world uv",native.world_uv[i].mV[0]==attrs.world_uv[i][0] &&
                native.world_uv[i].mV[1]==attrs.world_uv[i][1]);
        }
    }
    Stage moved(std::move(*stage));
    ensure("move ownership",stage->batches().empty() && !stage->matchesFrame(*frame) && moved.matchesFrame(*frame));
    auto invalid=*mesh;
    invalid.indices[0]=invalid.indices[1];
    ensure("reject malformed topology",!Stage::build(invalid,*frame,profile));
    ensure("reject invalid profile",!Stage::build(*mesh,*frame,{{0,0},0}));
    Controller unrelated;
    const auto other=unrelated.attach("native-stage",index->identity(),*index);
    ensure("other attachment",other.has_value() && unrelated.update(*other,1,input));
    const auto other_frame=unrelated.snapshot();
    ensure("reject unrelated owner",other_frame.has_value() && !moved.matchesFrame(*other_frame));
    input.camera={13000,512,50}; input.enter_radius=20000; input.exit_radius=20000;
    ensure("rebase update",controller.update(*session,2,input));
    const auto rebased=controller.snapshot();
    ensure("reject old frame",rebased.has_value() && !moved.matchesFrame(*rebased));
    const auto current=Stage::build(*mesh,*rebased,profile);
    ensure("fresh native stage",current.has_value() && current->matchesFrame(*rebased));
    ensure("stable basis after rebase",current->batches()[0].normals[0]==moved.batches()[0].normals[0] &&
        current->batches()[0].tangents[0]==moved.batches()[0].tangents[0] &&
        current->batches()[0].world_uv[0].mV[0]==moved.batches()[0].world_uv[0].mV[0] &&
        current->batches()[0].positions[0][0]!=moved.batches()[0].positions[0][0]);
}

template<> template<>
void world_terrain_native_object_t::test<2>()
{
    using ForMeWorldTerrainAttributes::BasisSource;
    using ForMeWorldTerrainAttributes::RawLodNeighbor;
    using ForMeWorldTerrainAttributes::RawLodNeighbors;
    const auto index=indexForMixedNativeTerrain();
    ensure("mixed source index",index.has_value());
    Controller controller;
    const auto session=controller.attach("native-stage-raw-lod",index->identity(),*index);
    ensure("mixed attachment",session.has_value());
    Inputs input{{512,512,50},{0,0},0,8192,8192,2,{}};
    ensure("mixed frame update",controller.update(*session,1,input));
    const auto frame=controller.snapshot();
    ensure("mixed frame",frame.has_value());
    const auto west=Heightfield::decode(*index,"T0000",256,mixedTerrainBytes(0));
    const auto east=Heightfield::decode(*index,"T0001",256,mixedTerrainBytes(1));
    ensure("mixed fields",west.has_value() && east.has_value());
    const UvProfile profile{{17,42},4};
    RawLodNeighbors left{},right{};
    left[1]=RawLodNeighbor{&*east,64};right[0]=RawLodNeighbor{&*west,16};
    const auto reference=ForMeWorldTerrainAttributes::buildRawLod(*west,16,*frame,profile,left);
    auto fine=Stage::buildRawLod(*west,16,*frame,profile,left);
    const auto coarse=Stage::buildRawLod(*east,64,*frame,profile,right);
    ensure("mixed source and native stages",reference.has_value() && fine.has_value() && coarse.has_value());
    ensure("raw basis metadata",fine->basisSource()==BasisSource::RawSampleSlope &&
        coarse->basisSource()==BasisSource::RawSampleSlope && fine->neighborUsed()==reference->neighbor_used &&
        fine->uvProfile().origin==profile.origin && fine->uvProfile().metres_per_repeat==profile.metres_per_repeat);
    ensure("mixed frame and not runtime",fine->matchesFrame(*frame) && coarse->matchesFrame(*frame) &&
        !fine->runtimeReady() && !coarse->runtimeReady());
    ensure("mixed batch sizes",fine->batches().size()==1 && coarse->batches().size()==1 &&
        reference->projection.batches.size()==1 && reference->attributes.size()==1);
    const auto& f=fine->batches()[0];const auto& c=coarse->batches()[0];
    const auto& geometry=reference->projection.batches[0];const auto& attrs=reference->attributes[0];
    ensure("mixed shape",f.rows==17 && f.columns==17 && c.rows==5 && c.columns==5 &&
        f.row_begin==geometry.row_begin && f.column_begin==geometry.column_begin &&
        f.positions.size()==geometry.positions.size() && f.normals.size()==attrs.normals.size() &&
        f.tangents.size()==attrs.tangents.size() && f.world_uv.size()==attrs.world_uv.size() &&
        f.indices==geometry.indices);
    for (std::size_t i=0;i<f.positions.size();++i)
    {
        ensure("raw native alignment",reinterpret_cast<std::uintptr_t>(&f.positions[i])%alignof(LLVector4a)==0 &&
            reinterpret_cast<std::uintptr_t>(&f.normals[i])%alignof(LLVector4a)==0 &&
            reinterpret_cast<std::uintptr_t>(&f.tangents[i])%alignof(LLVector4a)==0);
        for (S32 a=0;a<3;++a)
            ensure("raw xyz parity",f.positions[i][a]==geometry.positions[i][a] &&
                f.normals[i][a]==attrs.normals[i][a] && f.tangents[i][a]==attrs.tangents[i][a]);
        ensure("raw fourth lanes and uv",f.positions[i][3]==0.f && f.normals[i][3]==0.f &&
            f.tangents[i][3]==attrs.tangents[i][3] &&
            f.world_uv[i].mV[0]==attrs.world_uv[i][0] && f.world_uv[i].mV[1]==attrs.world_uv[i][1]);
    }
    for (std::size_t k=0;k<5;++k)
    {
        const auto i=(k==4 ? 16 : k*4)*17+16,j=k*5;
        ensure("reciprocal mixed native anchor",f.positions[i]==c.positions[j] &&
            f.normals[i]==c.normals[j] && f.tangents[i]==c.tangents[j] &&
            f.world_uv[i].mV[0]==c.world_uv[j].mV[0] && f.world_uv[i].mV[1]==c.world_uv[j].mV[1]);
    }
    const auto mesh=west->mesh(16);
    ensure("default mesh",mesh.has_value());
    const auto default_stage=Stage::build(*mesh,*frame,profile);
    ensure("default stays mesh slope",default_stage.has_value() &&
        default_stage->basisSource()==BasisSource::MeshSlope);
    auto invalid=left;invalid[1]=RawLodNeighbor{&*east,17};
    ensure("reject invalid nested stride",!Stage::buildRawLod(*west,16,*frame,profile,invalid));
    ensure("reject raw invalid profile",!Stage::buildRawLod(*west,16,*frame,{{0,0},0},left));
    Stage moved(std::move(*fine));
    ensure("mixed move ownership",fine->batches().empty() && !fine->matchesFrame(*frame) &&
        moved.matchesFrame(*frame) && moved.basisSource()==BasisSource::RawSampleSlope);
    input.camera={13000,512,50};input.enter_radius=26000;input.exit_radius=26000;
    ensure("mixed rebase",controller.update(*session,2,input));
    const auto rebased=controller.snapshot();
    ensure("mixed stale frame",rebased.has_value() && !moved.matchesFrame(*rebased));
    const auto current=Stage::buildRawLod(*west,16,*rebased,profile,left);
    ensure("mixed rebase basis",current.has_value() && current->matchesFrame(*rebased) &&
        current->basisSource()==BasisSource::RawSampleSlope &&
        current->batches()[0].normals[0]==moved.batches()[0].normals[0] &&
        current->batches()[0].tangents[0]==moved.batches()[0].tangents[0] &&
        current->batches()[0].world_uv[0].mV[0]==moved.batches()[0].world_uv[0].mV[0] &&
        current->batches()[0].positions[0][0]!=moved.batches()[0].positions[0][0]);
}

template<> template<>
void world_terrain_native_object_t::test<3>()
{
    using namespace ForMeWorldTerrainAttributes;
    constexpr std::string_view west_hash="b23318d5e3a1fe95a63f07058573405382c94a620ea6bf809ad66d8c5ff1043d";
    constexpr std::string_view east_hash="e7bc824fdc0bcfa2495881d27021ac656168ee8715b2f8844ef2e96599f8b383";
    const auto index=indexForMixedNativeTerrain();
    ensure("cached native index",index.has_value());
    Controller controller,unrelated;
    const auto session=controller.attach("native-cache",index->identity(),*index);
    const auto other=unrelated.attach("native-cache",index->identity(),*index);
    ensure("cached attachments",session.has_value() && other.has_value());
    Inputs input{{512,512,50},{0,0},0,8192,8192,2,{}};
    ensure("cached frame update",controller.update(*session,1,input));
    const auto frame=controller.snapshot();
    ensure("cached frame",frame.has_value());
    const CachedSource west{"T0000",west_hash,256,16},east{"T0001",east_hash,256,64};
    CachedNeighbors left{},right{};
    left[1]=east; right[0]=west;
    const UvProfile profile{{17,42},4};
    const auto west_bytes=mixedTerrainBytes(0), east_bytes=mixedTerrainBytes(1);
    ensure("retain west",controller.retainTerrainSource(*session,1,west.tile_id,west.resolution,west_hash,west_bytes));
    ensure("selected but missing neighbor",!Stage::buildCachedRawLod(controller,*session,1,west,profile,left));
    ensure("retain east",controller.retainTerrainSource(*session,1,east.tile_id,east.resolution,east_hash,east_bytes));
    const auto reference=ForMeWorldTerrainAttributes::buildCachedRawLod(controller,*session,1,west,profile,left);
    auto fine=Stage::buildCachedRawLod(controller,*session,1,west,profile,left);
    const auto coarse=Stage::buildCachedRawLod(controller,*session,1,east,profile,right);
    ensure("cached native stages",reference.has_value() && fine.has_value() && coarse.has_value());
    ensure("cached native metadata",fine->matchesFrame(*frame) && coarse->matchesFrame(*frame) &&
        fine->basisSource()==BasisSource::RawSampleSlope && coarse->basisSource()==BasisSource::RawSampleSlope &&
        fine->neighborUsed()==reference->neighbor_used && fine->uvProfile().origin==profile.origin &&
        fine->uvProfile().metres_per_repeat==profile.metres_per_repeat && !fine->runtimeReady());
    ensure("cached native batches",fine->batches().size()==1 && coarse->batches().size()==1 &&
        reference->projection.batches.size()==1 && reference->attributes.size()==1);
    const auto& f=fine->batches()[0]; const auto& c=coarse->batches()[0];
    const auto& g=reference->projection.batches[0]; const auto& a=reference->attributes[0];
    ensure("cached native arrays",f.rows==17 && f.columns==17 && c.rows==5 && c.columns==5 &&
        f.row_begin==g.row_begin && f.column_begin==g.column_begin &&
        f.positions.size()==g.positions.size() && f.normals.size()==a.normals.size() &&
        f.tangents.size()==a.tangents.size() && f.world_uv.size()==a.world_uv.size() && f.indices==g.indices);
    for (std::size_t i=0;i<f.positions.size();++i)
    {
        ensure("cache native alignment",reinterpret_cast<std::uintptr_t>(&f.positions[i])%alignof(LLVector4a)==0 &&
            reinterpret_cast<std::uintptr_t>(&f.normals[i])%alignof(LLVector4a)==0 &&
            reinterpret_cast<std::uintptr_t>(&f.tangents[i])%alignof(LLVector4a)==0);
        for (S32 k=0;k<3;++k)
            ensure("cache native xyz parity",f.positions[i][k]==g.positions[i][k] &&
                f.normals[i][k]==a.normals[i][k] && f.tangents[i][k]==a.tangents[i][k]);
        ensure("cache native fourth lanes/UV",f.positions[i][3]==0.f && f.normals[i][3]==0.f &&
            f.tangents[i][3]==a.tangents[i][3] &&
            f.world_uv[i].mV[0]==a.world_uv[i][0] && f.world_uv[i].mV[1]==a.world_uv[i][1]);
    }
    for (std::size_t row=0;row<5;++row)
    {
        const auto i=row*4*17+16,j=row*5;
        ensure("cached reciprocal native anchor",f.positions[i]==c.positions[j] &&
            f.normals[i]==c.normals[j] && f.tangents[i]==c.tangents[j] &&
            f.world_uv[i].mV[0]==c.world_uv[j].mV[0] && f.world_uv[i].mV[1]==c.world_uv[j].mV[1]);
    }
    auto invalid=left;invalid[1]->expected_digest=west_hash;
    ensure("cached reject pin mismatch",!Stage::buildCachedRawLod(controller,*session,1,west,profile,invalid));
    ensure("cached reject owner",!Stage::buildCachedRawLod(controller,*other,1,west,profile,left));
    ensure("cached reject future frame",!Stage::buildCachedRawLod(controller,*session,2,west,profile,left));
    auto bad=input;bad.max_tiles=0;
    ensure("cached planner rollback",!controller.update(*session,2,bad) &&
        Stage::buildCachedRawLod(controller,*session,1,west,profile,left).has_value());
    Stage moved(std::move(*fine));
    ensure("cached move ownership",!fine->matchesFrame(*frame) && fine->batches().empty() &&
        moved.matchesFrame(*frame) && moved.basisSource()==BasisSource::RawSampleSlope);
    input.camera={13000,512,50};input.enter_radius=26000;input.exit_radius=26000;
    ensure("cached retained through rebase",controller.update(*session,2,input));
    const auto rebased=controller.snapshot();
    ensure("cached old frame rejected",rebased.has_value() && !moved.matchesFrame(*rebased) &&
        !Stage::buildCachedRawLod(controller,*session,1,west,profile,left));
    const auto current=Stage::buildCachedRawLod(controller,*session,2,west,profile,left);
    ensure("cached rebase parity",current.has_value() && current->matchesFrame(*rebased) &&
        current->batches()[0].normals[0]==moved.batches()[0].normals[0] &&
        current->batches()[0].positions[0][0]!=moved.batches()[0].positions[0][0]);
    input.camera={512,512,50};input.enter_radius=0;input.exit_radius=0;input.max_tiles=1;
    ensure("cached eviction",controller.update(*session,3,input));
    ensure("cache absent selected edge",!Stage::buildCachedRawLod(controller,*session,3,west,profile,left) &&
        Stage::buildCachedRawLod(controller,*session,3,west,profile).has_value());
    ensure("cache detach",controller.detach(*session) &&
        !Stage::buildCachedRawLod(controller,*session,3,west,profile));
}
}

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
}

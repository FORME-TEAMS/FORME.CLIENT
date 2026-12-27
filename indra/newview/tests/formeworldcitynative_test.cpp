/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "linden_common.h"
#include "../formeworldcitynative.h"
#include "lltut.h"
#include <cstdint>
#include <type_traits>
#include <utility>

namespace
{
namespace Native=ForMeWorldCityNative;
namespace Mesh=ForMeWorldCityMesh;
namespace Mass=ForMeWorldCityProjection;
namespace Details=ForMeWorldCityDetails;
namespace Materials=ForMeWorldCityMaterials;
using ForMeWorldPackageIndex::Manifest;
using ForMeWorldPackageIndex::Spatial;
using ForMeWorldPackageIndex::Index;
using ForMeWorldFrame::Controller;
using ForMeWorldFrame::Inputs;
constexpr auto DIGEST="aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";
std::optional<Index> grid()
{
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap","metre","right-handed",
        {"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,-100},{8192,8192,1200},{8192,8192,1300},{},{}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    m.tiles.push_back({"T0403",3,4,{3072,4096},{1024,1024},"planned",std::nullopt});
    s.tiles.push_back({"T0403",3,4,Mass::BOUNDS,"planned",std::nullopt});
    return Index::build(m,s);
}
std::array<Mass::GlobalPosition,8> vertices(const Details::Box& b)
{
    return {{{b[0],b[1],b[2]},{b[3],b[1],b[2]},{b[3],b[4],b[2]},{b[0],b[4],b[2]},
        {b[0],b[1],b[5]},{b[3],b[1],b[5]},{b[3],b[4],b[5]},{b[0],b[4],b[5]}}};
}
struct Fixture
{
    std::array<std::string,5> keys,assets,instances;
    std::array<std::array<std::string,5>,5> ids;
    std::array<Mass::Building,5> buildings{};
    std::array<std::array<Details::Component,5>,5> components{};
    std::array<Details::Group,5> groups{};
    std::array<Materials::Material,Materials::MATERIAL_COUNT> palette{};
    std::vector<Materials::Solid> assignments;
    Mass::City mass{};
    Details::Source details{};
    Materials::Source materials{};
    Fixture()
    {
        constexpr std::array<std::string_view,5> uses{"residential","commercial","mixed-use","public","leisure"};
        constexpr std::array<std::string_view,5> names{"south-r01-b01","east-r01-b01","north-r01-b01","west-r01-b01","roof-crown"};
        constexpr std::array<std::string_view,5> sides{"south","east","north","west","roof"};
        for (std::size_t g=0;g<5;++g)
        {
            keys[g]="B0"+std::to_string(g+1);assets[g]="FORME-BUILDING-CENTRAL-"+keys[g]+"-BLOCKOUT";
            instances[g]=assets[g]+"@T0403:"+keys[g];
            const double x=3300+static_cast<double>(g)*40,y=4400;
            const Details::Box box{x,y,100,x+20,y+20,122};
            buildings[g]={keys[g],assets[g],instances[g],uses[g],{x,y,x+20,y+20},20,100,102,100,10,100,122,vertices(box),Mass::FACES};
            const std::array<Details::Box,5> boxes{{{x+2,y-.1,104,x+4,y,106},
                {x+20,y+2,104,x+20.1,y+4,106},{x+2,y+20,104,x+4,y+20.1,106},
                {x-.1,y+2,104,x,y+4,106},{x+5,y+5,122,x+15,y+15,124}}};
            addSolid(instances[g],instances[g],"mass",Materials::Detail::wall(uses[g]),buildings[g].vertices);
            for (std::size_t i=0;i<5;++i)
            {
                ids[g][i]=instances[g]+"/"+std::string(names[i]);
                const auto kind=i<4?"facade-panel":"roof-crown";
                const auto accent=i<4?Details::Detail::material(uses[g]):"FORME-MAT-ROOF-CROWN-ACCENT";
                components[g][i]={names[i],ids[g][i],kind,sides[i],accent,boxes[i],vertices(boxes[i]),Mass::FACES};
                addSolid(ids[g][i],instances[g],kind,accent,components[g][i].vertices);
            }
            groups[g]={assets[g],instances[g],keys[g],uses[g],box,{x-.1,y-.1,x+20.1,y+20.1},5,components[g]};
        }
        for (std::size_t i=0;i<palette.size();++i) palette[i]={Materials::IDS[i],{.2,.3,.4},.8,0};
        mass={1,"draft-city-massing-source-geometry",Mass::WORLD,Mass::TILE,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",
            "Original FORME authoring; procedural volume-only study, no external assets.",5,40,60,{DIGEST,DIGEST,DIGEST,DIGEST,DIGEST,DIGEST},DIGEST,DIGEST,1024,8,buildings};
        details={1,"draft-city-decorative-detail-source-geometry",Mass::WORLD,Mass::TILE,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",
            "Original FORME decorative source massing details; no external assets.",5,25,20,5,200,300,DIGEST,DIGEST,DIGEST,DIGEST,groups};
        materials={1,"draft-city-material-uv-source-assignments",Mass::WORLD,Mass::TILE,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",
            "Original FORME untextured matte palette; no external assets.","metres-per-face-local-origin",13,30,180,360,720,
            DIGEST,DIGEST,DIGEST,DIGEST,DIGEST,palette,assignments};
    }
    void addSolid(std::string_view id,std::string_view parent,std::string_view kind,std::string_view mat,
        const std::array<Mass::GlobalPosition,8>& v)
    {
        Materials::Solid s{id,parent,kind,{}};
        for (std::size_t i=0;i<6;++i)
        {
            const auto& spec=Materials::Detail::FACES[i];auto& f=s.faces[i];
            f.face=spec.name;f.material_id=kind=="mass" && i<2?Materials::IDS[i]:mat;
            f.triangle_indices={static_cast<std::uint32_t>(2*i),static_cast<std::uint32_t>(2*i+1)};f.vertex_indices=spec.corners;
            for (std::size_t j=0;j<4;++j)
            {
                const auto& p=v[spec.corners[j]];
                f.uv_m[j]={Materials::Detail::axisUV(p,spec.u,v[0],v[6]),Materials::Detail::axisUV(p,spec.v,v[0],v[6])};
            }
        }
        assignments.push_back(s);
    }
};
}
namespace tut
{
struct world_city_native_data {};
typedef test_group<world_city_native_data> world_city_native_t;
typedef world_city_native_t::object world_city_native_object_t;
world_city_native_t world_city_native_tests("ForMeWorldCityNative");
template<> template<>
void world_city_native_object_t::test<1>()
{
    using Native::Stage;
    static_assert(!std::is_copy_constructible_v<Stage> && std::is_move_constructible_v<Stage>);
    const Fixture source;const auto index=grid();ensure("city index",index.has_value());
    Controller controller;const auto owner=controller.attach("city-native",index->identity(),*index);ensure("owner",owner.has_value());
    Inputs request{{3400,4400,200},{0,0},0,0,0,1,{}};
    ensure("frame",controller.update(*owner,1,request));const auto frame=controller.snapshot();ensure("snapshot",frame.has_value());
    const auto reference=Mesh::build(source.mass,source.details,source.materials,DIGEST,DIGEST,*frame);
    auto stage=Stage::build(source.mass,source.details,source.materials,DIGEST,DIGEST,*frame);
    ensure("portable and native",reference.has_value() && stage.has_value() && stage->matchesFrame(*frame) && !stage->runtimeReady());
    ensure("typed stage has no source byte pins",!stage->sourcePins());
    ensure("5 groups",stage->groups().size()==5 && stage->groups().size()==reference->groups.size());
    std::size_t corners=0,indices=0,faces=0;
    for (std::size_t g=0;g<stage->groups().size();++g)
    {
        const auto& n=stage->groups()[g];const auto& p=reference->groups[g];
        ensure("group metadata",n.parent_instance_id==p.parent_instance_id && n.batches.size()==p.batches.size() && n.solids.size()==6);
        for (S32 a=0;a<3;++a) ensure("group bounds",n.minimum[a]==p.minimum[a] && n.maximum[a]==p.maximum[a]);
        ensure("bounds lanes",n.minimum[3]==0.f && n.maximum[3]==0.f);
        for (std::size_t i=0;i<n.solids.size();++i)
            ensure("solid identity",n.solids[i].source_solid_id==p.solids[i].source_solid_id &&
                n.solids[i].parent_instance_id==p.solids[i].parent_instance_id && n.solids[i].kind==p.solids[i].kind);
        for (std::size_t b=0;b<n.batches.size();++b)
        {
            const auto& x=n.batches[b];const auto& y=p.batches[b];
            ensure("batch parity",x.material_index==y.material_index && x.indices==y.indices && x.positions.size()==y.positions.size() && x.faces.size()==y.faces.size());
            for (std::size_t i=0;i<x.faces.size();++i)
                ensure("face provenance",x.faces[i].solid_index==y.faces[i].solid_index && x.faces[i].face_index==y.faces[i].face_index &&
                    x.faces[i].first_vertex==y.faces[i].first_vertex && x.faces[i].first_index==y.faces[i].first_index);
            for (std::size_t i=0;i<x.positions.size();++i)
            {
                ensure("native alignment",reinterpret_cast<std::uintptr_t>(&x.positions[i])%alignof(LLVector4a)==0 &&
                    reinterpret_cast<std::uintptr_t>(&x.normals[i])%alignof(LLVector4a)==0 && reinterpret_cast<std::uintptr_t>(&x.tangents[i])%alignof(LLVector4a)==0);
                for (S32 k=0;k<3;++k) ensure("XYZ parity",x.positions[i][k]==y.positions[i][k] && x.normals[i][k]==y.normals[i][k] && x.tangents[i][k]==y.tangents[i][k]);
                ensure("lanes and UV",x.positions[i][3]==0.f && x.normals[i][3]==0.f && x.tangents[i][3]==y.tangents[i][3] &&
                    x.uv_m[i].mV[0]==y.uv_m[i][0] && x.uv_m[i].mV[1]==y.uv_m[i][1]);
            }
            corners+=x.positions.size();indices+=x.indices.size();faces+=x.faces.size();
        }
    }
    ensure("city totals",corners==720 && indices==1080 && faces==180);
    for (std::size_t i=0;i<stage->materials().size();++i)
        ensure("palette parity",stage->materials()[i].id==reference->materials[i].id && stage->materials()[i].base_color_linear_rgb==reference->materials[i].base_color_linear_rgb &&
            stage->materials()[i].roughness==reference->materials[i].roughness && stage->materials()[i].metallic==reference->materials[i].metallic);
    Stage moved(std::move(*stage));ensure("move ownership",!stage->matchesFrame(*frame) && stage->groups().empty() && moved.matchesFrame(*frame));
    ensure("wrong pin",!Stage::build(source.mass,source.details,source.materials,DIGEST,"wrong",*frame));
    Controller unrelated;const auto other=unrelated.attach("city-native",index->identity(),*index);
    ensure("other owner",other.has_value() && unrelated.update(*other,1,request));
    ensure("wrong owner",!moved.matchesFrame(*unrelated.snapshot()));
    request.camera={15000,4400,200};request.enter_radius=20000;request.exit_radius=20000;
    ensure("rebase",controller.update(*owner,2,request));const auto next=controller.snapshot();ensure("old frame",next.has_value() && !moved.matchesFrame(*next));
    const auto fresh=Stage::build(source.mass,source.details,source.materials,DIGEST,DIGEST,*next);
    ensure("rebase parity",fresh.has_value() && fresh->matchesFrame(*next) &&
        fresh->groups()[0].batches[0].positions[0][0]!=moved.groups()[0].batches[0].positions[0][0] &&
        fresh->groups()[0].batches[0].uv_m[0].mV[0]==moved.groups()[0].batches[0].uv_m[0].mV[0] &&
        fresh->groups()[0].batches[0].indices==moved.groups()[0].batches[0].indices);
}
}

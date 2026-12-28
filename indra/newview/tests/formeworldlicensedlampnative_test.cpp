/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "linden_common.h"
#include "../formeworldlicensedlampnative.h"
#include "lltut.h"
#include <cstdint>
#include <type_traits>
#include <utility>

namespace
{
namespace Native=ForMeWorldLicensedLampNative;
namespace Lamp=ForMeWorldLicensedLamp;
namespace Mass=ForMeWorldCityProjection;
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
        "camera-relative-render-origin; preserve authoritative global coordinates",{0,0,0},{8192,8192,1200},{8192,8192,1200},{},{}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    m.tiles.push_back({"T0403",3,4,{3072,4096},{1024,1024},"planned",std::nullopt});
    s.tiles.push_back({"T0403",3,4,Mass::BOUNDS,"planned",std::nullopt});
    return Index::build(m,s);
}
struct Fixture
{
    std::array<std::vector<Lamp::RenderPosition>,Lamp::PRIMITIVES> positions,normals;
    std::array<std::vector<Lamp::UV>,Lamp::PRIMITIVES> uv;
    std::array<std::vector<std::uint16_t>,Lamp::PRIMITIVES> indices;
    std::array<Lamp::Primitive,Lamp::PRIMITIVES> primitives{};
    std::array<std::string,Lamp::PLACEMENTS> names,pieces;
    std::array<Lamp::FallbackPlacement,Lamp::PLACEMENTS> placements{};
    std::array<Lamp::Replacement,Lamp::REPLACEMENTS> replacements{};
    Lamp::Geometry geometry{};Lamp::StreetParent parent{};Lamp::Binding binding{};
    Fixture()
    {
        // Synthetic repeated faces with exact expected mesh sizes and bounds;
        // deliberately NOT the licensed geometry byte fixture.
        for (std::size_t i=0;i<Lamp::PRIMITIVES;++i)
        {
            const auto& b=Lamp::BOUNDS[i];
            const std::array<Lamp::GlobalPosition,3> enu{{{b[0],b[1],b[2]},{b[3],b[4],b[2]},{b[3],b[1],b[5]}}};
            constexpr std::array<Lamp::UV,3> coords{{{0,0},{1,0},{0,1}}};
            for (std::size_t j=0;j<Lamp::VCOUNTS[i];++j)
            {
                const auto& v=enu[j%3];positions[i].push_back({static_cast<float>(v[0]),static_cast<float>(v[2]),static_cast<float>(-v[1])});
                normals[i].push_back({0,1,0});uv[i].push_back(coords[j%3]);
            }
            for (std::size_t j=0;j<Lamp::TCOUNTS[i];++j) indices[i].insert(indices[i].end(),{0,1,2});
            primitives[i]={i,i==1?Lamp::AlphaMode::Blend:Lamp::AlphaMode::Opaque,true,positions[i],normals[i],uv[i],indices[i]};
        }
        geometry={Lamp::ASSET,"CC0-1.0",Lamp::MANIFEST_SHA,Lamp::GLTF_SHA,Lamp::BUFFER_SHA,primitives};
        constexpr std::array<std::string_view,12> routes{"H01-01","H01-02","H01-03","H02-01","H02-02","H02-03",
            "V01-01","V01-02","V01-03","V02-01","V02-02","V02-03"};
        constexpr std::array<std::string_view,4> junctions{"H01-V01","H01-V02","H02-V01","H02-V02"};
        std::array<Lamp::Rect,Lamp::PLACEMENTS> expanded{};
        for (std::size_t i=0;i<Lamp::PLACEMENTS;++i)
        {
            const auto kind=i<12?"BENCH":i<24?"LAMP":"PLANTER";
            const auto suffix=i<24?routes[i%12]:junctions[i-24];
            const std::string_view asset=i<12?"FORME-STREET-ASSET-BENCH":i<24?Lamp::FALLBACK:"FORME-STREET-ASSET-PLANTER";
            names[i]=std::string(Lamp::PREFIX)+kind+"-"+std::string(suffix);pieces[i]=std::string(Lamp::PED_PREFIX)+std::string(suffix);
            const double x=3200+20*static_cast<double>(i%7),y=4200+20*static_cast<double>(i/7);
            const int turn=static_cast<int>(i%4);const Lamp::Rect box{x-.5,y-.5,x+.5,y+.5};
            placements[i]={names[i],asset,pieces[i],{x,y,100},turn,box};expanded[i]=box;
            if (i>=12 && i<24)
            {
                const auto r=Lamp::Detail::rotatedBounds(turn);const Lamp::Rect placed{x+r[0],y+r[1],x+r[2],y+r[3]};
                expanded[i]=placed;
                replacements[i-12]={names[i],pieces[i],Lamp::FALLBACK,Lamp::ASSET,turn,{x,y,100},{x,y,100.01},placed,
                    100.01-100,100.01,100.02,4,2,2,2};
            }
        }
        parent={"draft-city-street-furniture-source-geometry",Mass::WORLD,Mass::TILE,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",
            DIGEST,DIGEST,DIGEST,DIGEST,DIGEST,placements};
        double clearance=std::numeric_limits<double>::infinity();
        for (std::size_t i=0;i<expanded.size();++i) for (std::size_t j=0;j<i;++j) clearance=std::min(clearance,Lamp::Detail::clearance(expanded[i],expanded[j]));
        binding={1,"licensed-street-lamp-visual-source-replacements",Mass::WORLD,Mass::TILE,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",
            Lamp::MANIFEST_PATH,Lamp::ASSET,"visual authoring only; original lamp asset and original placements preserved as fallback; no runtime substitution or collision",
            Lamp::MANIFEST_SHA,Lamp::STREET_SHA,DIGEST,DIGEST,DIGEST,DIGEST,DIGEST,Lamp::ENU,1,
            Lamp::VERTICES,Lamp::TRIANGLES,Lamp::REPLACEMENTS,Lamp::PLACEMENTS-Lamp::REPLACEMENTS,
            Lamp::VERTICES*Lamp::REPLACEMENTS,Lamp::TRIANGLES*Lamp::REPLACEMENTS,clearance,replacements};
    }
};
}
namespace tut
{
struct world_lamp_native_data {};
typedef test_group<world_lamp_native_data> world_lamp_native_t;
typedef world_lamp_native_t::object world_lamp_native_object_t;
world_lamp_native_t world_lamp_native_tests("ForMeWorldLicensedLampNative");
template<> template<>
void world_lamp_native_object_t::test<1>()
{
    using Native::Stage;
    static_assert(!std::is_copy_constructible_v<Stage> && std::is_move_constructible_v<Stage>);
    const Fixture source;const auto index=grid();ensure("lamp index",index.has_value());
    Controller controller;const auto owner=controller.attach("lamp-native",index->identity(),*index);ensure("owner",owner.has_value());
    Inputs request{{3400,4400,200},{0,0},0,0,0,1,{}};
    ensure("frame",controller.update(*owner,1,request));const auto frame=controller.snapshot();ensure("snapshot",frame.has_value());
    const auto reference=Lamp::project(source.geometry,source.parent,source.binding,Lamp::MANIFEST_SHA,Lamp::STREET_SHA,*frame);
    auto native=Stage::build(source.geometry,source.parent,source.binding,Lamp::MANIFEST_SHA,Lamp::STREET_SHA,*frame);
    ensure("synthetic typed and native stages",reference.has_value() && native.has_value() && native->matchesFrame(*frame) && !native->runtimeReady());
    ensure("metadata labels",native->sourcePins().asset_id==Lamp::ASSET && native->sourcePins().manifest_sha256==Lamp::MANIFEST_SHA &&
        native->sourcePins().gltf_sha256==Lamp::GLTF_SHA && native->sourcePins().buffer_sha256==Lamp::BUFFER_SHA && native->sourcePins().street_sha256==Lamp::STREET_SHA);
    std::size_t nv=0,nt=0;
    for (std::size_t p=0;p<Lamp::PRIMITIVES;++p)
    {
        const auto& a=reference->meshes[p];const auto& b=native->meshes()[p];
        ensure("native mesh shape",a.material_index==b.material_index && a.alpha==b.alpha && a.double_sided==b.double_sided &&
            a.positions.size()==b.local_positions.size() && a.normals.size()==b.local_normals.size() && a.uv.size()==b.uv.size() && a.indices==b.indices);
        nv+=b.local_positions.size();nt+=b.indices.size()/3;
        for (std::size_t i=0;i<a.positions.size();++i)
        {
            ensure("native position/normal alignment",reinterpret_cast<std::uintptr_t>(&b.local_positions[i])%alignof(LLVector4a)==0 &&
                reinterpret_cast<std::uintptr_t>(&b.local_normals[i])%alignof(LLVector4a)==0);
            for (S32 k=0;k<3;++k) ensure("exact model-local XYZ",b.local_positions[i][k]==a.positions[i][k] && b.local_normals[i][k]==a.normals[i][k]);
            ensure("fourth lanes and UV",b.local_positions[i][3]==0.f && b.local_normals[i][3]==0.f && b.uv[i].mV[0]==a.uv[i][0] && b.uv[i].mV[1]==a.uv[i][1]);
        }
    }
    ensure("reusable mesh counts",nv==Lamp::VERTICES && nt==Lamp::TRIANGLES && native->instances().size()==Lamp::REPLACEMENTS && native->fallbacks().size()==Lamp::PLACEMENTS);
    for (std::size_t i=0;i<native->instances().size();++i)
    {
        const auto& a=reference->instances[i];const auto& b=native->instances()[i];
        ensure("instance metadata",a.id==b.id && a.source_piece_id==b.source_piece_id && a.global_origin==b.global_origin &&
            a.quarter_turns_ccw==b.quarter_turns_ccw && a.global_bounds==b.global_bounds && a.render_bounds==b.render_bounds);
        for (S32 k=0;k<3;++k) ensure("separate translation",b.render_origin[k]==a.render_origin[k]);
        ensure("translation fourth lane",b.render_origin[3]==0.f);
    }
    for (std::size_t i=0;i<native->fallbacks().size();++i)
    {
        const auto& a=reference->fallbacks[i];const auto& b=native->fallbacks()[i];
        ensure("unchanged fallbacks",a.id==b.id && a.asset_id==b.asset_id && a.source_piece_id==b.source_piece_id && a.origin==b.origin && a.quarter_turns_ccw==b.quarter_turns_ccw && a.bounds==b.bounds);
    }
    Stage moved(std::move(*native));ensure("move clears stage",native->instances().empty() && native->fallbacks().empty() && native->meshes()[0].local_positions.empty() &&
        native->sourcePins().asset_id.empty() && !native->matchesFrame(*frame) && moved.matchesFrame(*frame));
    ensure("wrong pin",!Stage::build(source.geometry,source.parent,source.binding,"wrong",Lamp::STREET_SHA,*frame));
    auto missing=*frame;missing.plan.selected.clear();ensure("unselected tile",!Stage::build(source.geometry,source.parent,source.binding,Lamp::MANIFEST_SHA,Lamp::STREET_SHA,missing));
    Controller unrelated;const auto other=unrelated.attach("lamp-native",index->identity(),*index);ensure("unrelated",other.has_value() && unrelated.update(*other,1,request));
    ensure("wrong owner",!moved.matchesFrame(*unrelated.snapshot()));
    request.camera={15000,4400,200};request.enter_radius=20000;request.exit_radius=20000;
    ensure("rebase",controller.update(*owner,2,request));const auto next=controller.snapshot();ensure("stale",next.has_value() && !moved.matchesFrame(*next));
    const auto fresh=Stage::build(source.geometry,source.parent,source.binding,Lamp::MANIFEST_SHA,Lamp::STREET_SHA,*next);
    ensure("fresh native frame",fresh.has_value() && fresh->matchesFrame(*next) && fresh->instances()[0].render_origin[0]!=moved.instances()[0].render_origin[0]);
    for (std::size_t i=0;i<Lamp::PRIMITIVES;++i)
    {
        const auto& a=fresh->meshes()[i];const auto& b=moved.meshes()[i];ensure("immutable native topology",a.indices==b.indices);
        for (std::size_t j=0;j<a.local_positions.size();++j)
        {
            for (S32 k=0;k<4;++k) ensure("no baked rebase",a.local_positions[j][k]==b.local_positions[j][k] && a.local_normals[j][k]==b.local_normals[j][k]);
            ensure("no UV rebase",a.uv[j].mV[0]==b.uv[j].mV[0] && a.uv[j].mV[1]==b.uv[j].mV[1]);
        }
    }
}
}

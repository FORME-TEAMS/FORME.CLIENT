/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "linden_common.h"
#include "../formeworldlicensedlampnative.h"
#include "../formeworldlicensedseatingnative.h"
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

template<> template<>
void world_lamp_native_object_t::test<2>()
{
    namespace SN=ForMeWorldLicensedSeatingNative;
    namespace S=ForMeWorldLicensedSeating;
    namespace F=ForMeWorldLicensedFacade;
    static_assert(!std::is_copy_constructible_v<SN::Stage> && std::is_move_constructible_v<SN::Stage>);
    Fixture source; // synthetic prior lamp source; adapt labels/bench envelope for this fixture only
    source.parent.source_mass_sha256=source.binding.source_mass_sha256=F::MASS_SHA;
    source.parent.source_details_sha256=source.binding.source_details_sha256=F::DETAILS_SHA;
    source.parent.source_promenades_sha256=source.binding.source_promenades_sha256=F::PROMENADE_SHA;
    source.parent.source_inventory_sha256=source.binding.source_inventory_sha256=F::INVENTORY_SHA;
    source.parent.terrain_sha256=source.binding.terrain_sha256=F::TERRAIN_SHA;
    std::array<S::Replacement,S::REPLACEMENTS> replacements{};
    std::array<std::array<Lamp::Rect,2>,Lamp::PLACEMENTS> variants{};
    std::array<std::size_t,Lamp::PLACEMENTS> counts{};
    std::array<Lamp::Rect,Lamp::PLACEMENTS> prior_expanded{};
    for (std::size_t i=0;i<Lamp::PLACEMENTS;++i)
    {
        auto& p=source.placements[i];counts[i]=1;
        if (p.asset_id==S::FALLBACK)
        {
            const auto o=S::Detail::rotated(S::FALLBACK_LOCAL,p.quarter_turns_ccw);
            p.bounds={p.origin[0]+o[0],p.origin[1]+o[1],p.origin[0]+o[2],p.origin[1]+o[3]};
        }
        variants[i][0]=p.bounds;prior_expanded[i]=p.bounds;
        if (i>=12 && i<24)
        {
            variants[i][1]=source.replacements[i-12].replacement_bounds;prior_expanded[i]=variants[i][1];counts[i]=2;
        }
        if (i<12)
        {
            const auto r=S::Detail::rotated(S::LOCAL,p.quarter_turns_ccw);
            const Lamp::Rect box{p.origin[0]+r[0],p.origin[1]+r[1],p.origin[0]+r[2],p.origin[1]+r[3]};
            variants[i][1]=box;counts[i]=2;
            replacements[i]={p.id,p.source_piece_id,S::FALLBACK,S::ASSET,p.quarter_turns_ccw,p.origin,{p.origin[0],p.origin[1],100.01},box,
                100.01-100,100.01,100.02,4,2,2,2};
        }
    }
    double minimum=std::numeric_limits<double>::infinity(),prior_min=minimum;std::size_t comparisons=0;
    for (std::size_t i=0;i<Lamp::PLACEMENTS;++i) for (std::size_t j=0;j<i;++j)
    {
        prior_min=std::min(prior_min,Lamp::Detail::clearance(prior_expanded[i],prior_expanded[j]));
        for (std::size_t a=0;a<counts[i];++a) for (std::size_t b=0;b<counts[j];++b)
        {++comparisons;minimum=std::min(minimum,Lamp::Detail::clearance(variants[i][a],variants[j][b]));}
    }
    source.binding.minimum_all_instance_pair_clearance=prior_min;
    const S::Binding binding{1,"licensed-street-seating-visual-source-replacements",Mass::WORLD,Mass::TILE,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",S::MANIFEST_PATH,S::ASSET,
        "Visual authoring only; original bench assets and IDs retained as fallback, no runtime substitution, collisions, or usable seat interaction; original yaw preserved and source front oriented toward local +Y.",
        S::MANIFEST_SHA,S::LAMP_BINDING_SHA,Lamp::STREET_SHA,F::PROMENADE_SHA,F::DETAILS_SHA,F::MASS_SHA,F::INVENTORY_SHA,F::TERRAIN_SHA,S::ENU_MATRIX,1,{1,1,1},
        S::VERTICES,S::TRIANGLES,S::REPLACEMENTS,Lamp::PLACEMENTS-S::REPLACEMENTS,S::VERTICES*S::REPLACEMENTS,S::TRIANGLES*S::REPLACEMENTS,comparisons,minimum,replacements};
    const S::ExpectedPins pins{S::MANIFEST_SHA,Lamp::STREET_SHA,S::LAMP_BINDING_SHA,Lamp::MANIFEST_SHA};
    std::array<S::Part,S::PARTS> parts{};
    std::array<std::vector<Lamp::RenderPosition>,S::PARTS> positions,normals;
    std::array<std::vector<Lamp::UV>,S::PARTS> uv,uv1;
    std::array<std::vector<std::uint16_t>,S::PARTS> indices;
    for (std::size_t i=0;i<S::PARTS;++i)
    {
        const auto& b=S::BOUNDS[i];
        const Lamp::RenderPosition a{float(b[0]),float(b[2]),-float(b[1])},c{float(b[3]),float(b[2]),-float(b[1])},d{float(b[0]),float(b[5]),-float(b[4])};
        positions[i].resize(S::VCOUNTS[i],a);positions[i][1]=c;positions[i][2]=d;
        normals[i].resize(S::VCOUNTS[i],{0,1,0});uv[i].resize(S::VCOUNTS[i],{0,0});uv[i][1]={1,0};uv[i][2]={0,1};
        if (i==8) uv1[i].resize(S::VCOUNTS[i],{.5f,.5f}); // valid preserved auxiliary degenerate UV1
        for (std::size_t k=0;k<S::TCOUNTS[i];++k) indices[i].insert(indices[i].end(),{0,1,2});
        parts[i]={S::NAMES[i],{S::MATERIAL_ORDER[i],Lamp::AlphaMode::Opaque,true,positions[i],normals[i],uv[i],indices[i]},uv1[i]};
    }
    const S::Geometry asset{S::ASSET,"CC0-1.0",S::MANIFEST_SHA,S::GLTF_SHA,S::BUFFER_SHA,parts};
    const auto index=grid();ensure("seat index",index.has_value());
    Controller controller,other;
    const auto owner=controller.attach("seat-native",index->identity(),*index),foreign=other.attach("seat-native",index->identity(),*index);
    ensure("seat owner",owner.has_value() && foreign.has_value());
    Inputs request{{3400,4400,200},{0,0},0,0,0,1,{}};
    ensure("seat frame",controller.update(*owner,1,request) && other.update(*foreign,1,request));
    const auto frame=controller.snapshot(),foreign_frame=other.snapshot();ensure("seat snapshots",frame.has_value() && foreign_frame.has_value());
    const auto reference=S::project(asset,source.parent,source.geometry,source.binding,binding,pins,*frame);
    auto stage=SN::Stage::build(asset,source.parent,source.geometry,source.binding,binding,pins,*frame);
    ensure("native synthetic seat stage",reference.has_value() && stage.has_value());
    ensure("native seat current frame",stage->matchesFrame(*frame) && !stage->matchesFrame(*foreign_frame) && !stage->runtimeReady() &&
        stage->sourcePins().lamp_binding_sha256==S::LAMP_BINDING_SHA);
    std::size_t nv=0,nt=0,aux=0;
    for (std::size_t i=0;i<S::PARTS;++i)
    {
        const auto& p=reference->parts[i];const auto& a=stage->parts()[i];const auto& m=a.primary;const auto& b=p.primary;
        nv+=m.local_positions.size();nt+=m.indices.size()/3;aux+=a.uv_secondary.size();
        ensure("native part shape",a.name==p.name && m.material_index==b.material_index && m.alpha==b.alpha && m.double_sided==b.double_sided &&
            m.local_positions.size()==b.positions.size() && m.local_normals.size()==b.normals.size() && m.uv.size()==b.uv.size() && m.indices==b.indices && a.uv_secondary.size()==p.uv_secondary.size());
        for (std::size_t j=0;j<b.positions.size();++j)
        {
            ensure("native aligned local part",reinterpret_cast<std::uintptr_t>(&m.local_positions[j])%alignof(LLVector4a)==0 &&
                reinterpret_cast<std::uintptr_t>(&m.local_normals[j])%alignof(LLVector4a)==0);
            for (S32 k=0;k<3;++k) ensure("native local XYZ",m.local_positions[j][k]==b.positions[j][k] && m.local_normals[j][k]==b.normals[j][k]);
            ensure("native W and original UV0",m.local_positions[j][3]==0 && m.local_normals[j][3]==0 && m.uv[j].mV[0]==b.uv[j][0] && m.uv[j].mV[1]==b.uv[j][1]);
        }
        for (std::size_t j=0;j<a.uv_secondary.size();++j)
            ensure("native unused original UV1",a.uv_secondary[j].mV[0]==p.uv_secondary[j][0] && a.uv_secondary[j].mV[1]==p.uv_secondary[j][1]);
    }
    ensure("native seat counts",nv==9929 && nt==12498 && aux==708 && stage->instances().size()==12 && stage->fallbacks().size()==28);
    for (std::size_t i=0;i<stage->instances().size();++i)
    {
        const auto& a=stage->instances()[i];const auto& b=reference->instances[i];
        ensure("native separate translation/cardinal yaw",a.id==b.id && a.source_piece_id==b.source_piece_id && a.global_origin==b.global_origin && a.quarter_turns_ccw==b.quarter_turns_ccw &&
            a.global_bounds==b.global_bounds && a.render_bounds==b.render_bounds && a.render_origin[3]==0);
        for (S32 k=0;k<3;++k) ensure("native translation lanes",a.render_origin[k]==b.render_origin[k]);
    }
    for (std::size_t i=0;i<stage->fallbacks().size();++i)
    {
        const auto& a=stage->fallbacks()[i];const auto& b=reference->fallbacks[i];
        ensure("native original fallback retained",a.id==b.id && a.asset_id==b.asset_id && a.source_piece_id==b.source_piece_id && a.origin==b.origin && a.quarter_turns_ccw==b.quarter_turns_ccw && a.bounds==b.bounds);
    }
    auto bad=source.binding;bad.source_asset_manifest_sha256="bad";
    ensure("native invalid prior lamp",!SN::Stage::build(asset,source.parent,source.geometry,bad,binding,pins,*frame));
    const auto* first=stage->parts()[0].primary.local_positions.data();SN::Stage moved(std::move(*stage));
    ensure("native seat move",stage->instances().empty() && stage->fallbacks().empty() && stage->parts()[0].primary.local_positions.empty() && stage->parts()[8].uv_secondary.empty() &&
        !stage->matchesFrame(*frame) && moved.parts()[0].primary.local_positions.data()==first && moved.matchesFrame(*frame));
    auto rebased=*frame;rebased.origin.frame_sequence++;rebased.origin.origin_generation++;rebased.origin.render_origin={-6000,13000,200};
    const auto next=SN::Stage::build(asset,source.parent,source.geometry,source.binding,binding,pins,rebased);
    ensure("native seat rebase",next.has_value() && next->matchesFrame(rebased) && !moved.matchesFrame(rebased));
    for (std::size_t i=0;i<S::PARTS;++i) for (std::size_t j=0;j<next->parts()[i].primary.local_positions.size();++j)
        for (S32 k=0;k<4;++k) ensure("native no coordinate bake",next->parts()[i].primary.local_positions[j][k]==moved.parts()[i].primary.local_positions[j][k]);
}
}

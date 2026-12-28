/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "linden_common.h"
#include "../formeworldlicensedfacadenative.h"
#include "lltut.h"
#include <cstdint>
#include <type_traits>
#include <utility>

namespace
{
namespace Native=ForMeWorldLicensedFacadeNative;
namespace Fac=ForMeWorldLicensedFacade;
namespace Mass=ForMeWorldCityProjection;
namespace Details=ForMeWorldCityDetails;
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
    std::array<std::string,9> keys,assets,instances;
    std::array<std::vector<std::string>,9> component_keys,component_ids;
    std::array<Mass::Building,9> buildings{};
    std::array<std::vector<Details::Component>,9> components;
    std::array<Details::Group,9> groups{};
    Mass::City mass{};
    Details::Source details{};
    std::array<Fac::Primitive,Fac::PRIMITIVES> primitives{};
    std::array<std::vector<Mass::RenderPosition>,Fac::PRIMITIVES> positions,normals;
    std::array<std::vector<Fac::UV>,Fac::PRIMITIVES> uv;
    std::array<std::vector<std::uint16_t>,Fac::PRIMITIVES> indices;
    Fac::Geometry geometry{};
    std::array<std::string,Fac::BAYS> bay_ids;
    std::array<std::vector<std::string_view>,Fac::BAYS> bay_fallbacks;
    std::array<std::vector<std::string_view>,Fac::SECTIONS> section_bays,section_fallbacks;
    std::array<Fac::Bay,Fac::BAYS> bays{};
    std::array<Fac::Section,Fac::SECTIONS> sections{};
    Fac::Binding binding{};
    Fac::ExpectedPins pins{Fac::MANIFEST_SHA,Fac::MASS_SHA,Fac::DETAILS_SHA,Fac::PROMENADE_SHA,Fac::STREET_SHA};
    Fixture()
    {
        std::size_t count=0;
        for (std::size_t g=0;g<9;++g)
        {
            keys[g]="B0"+std::to_string(g+1);assets[g]="FORME-BUILDING-CENTRAL-"+keys[g]+"-BLOCKOUT";instances[g]=assets[g]+"@T0403:"+keys[g];
            const double x=3300+static_cast<double>(g%3)*50,y=4400+static_cast<double>(g/3)*50;
            const Details::Box box{x,y,100,x+20,y+20,122};
            buildings[g]={keys[g],assets[g],instances[g],"residential",{x,y,x+20,y+20},20,100,102,100,10,100,122,vertices(box),Mass::FACES};
            component_keys[g].reserve(12);component_ids[g].reserve(12);
            auto add=[&](std::string key,std::string_view face,const Details::Box& b)
            {
                component_keys[g].push_back(std::move(key));component_ids[g].push_back(instances[g]+"/"+component_keys[g].back());
                const bool roof=face=="roof";
                components[g].push_back({component_keys[g].back(),component_ids[g].back(),roof?"roof-crown":"facade-panel",face,
                    roof?"FORME-MAT-ROOF-CROWN-ACCENT":"FORME-MAT-RESIDENTIAL-ACCENT",b,vertices(b),Mass::FACES});
            };
            const bool targeted=g==0 || g==2 || g==6;
            for (std::size_t j=0;j<(targeted?7u:1u);++j)
            {
                const double a=x+6.+j*1.1;
                add("south-r01-b0"+std::to_string(j+1),"south",{a,y-.12,104,a+.4,y,104.5});
            }
            add("east-r01-b01","east",{x+20,y+2,104,x+20.1,y+4,106});
            add("north-r01-b01","north",{x+2,y+20,104,x+4,y+20.1,106});
            add("west-r01-b01","west",{x-.1,y+2,104,x,y+4,106});
            add("roof-crown","roof",{x+5,y+5,122,x+15,y+15,124});
            groups[g]={assets[g],instances[g],keys[g],"residential",box,{x-.1,y-.12,x+20.1,y+20.1},components[g].size(),components[g]};
            count+=components[g].size();
        }
        mass={1,"draft-city-massing-source-geometry",Mass::WORLD,Mass::TILE,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",
            "Original FORME authoring; procedural volume-only study, no external assets.",9,72,108,{DIGEST,DIGEST,DIGEST,DIGEST,DIGEST,DIGEST},Fac::INVENTORY_SHA,Fac::TERRAIN_SHA,1024,8,buildings};
        details={1,"draft-city-decorative-detail-source-geometry",Mass::WORLD,Mass::TILE,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",
            "Original FORME decorative source massing details; no external assets.",9,count,count-9,9,8*count,12*count,Fac::MASS_SHA,DIGEST,Fac::TERRAIN_SHA,Fac::INVENTORY_SHA,groups};
        for (std::size_t i=0;i<Fac::PRIMITIVES;++i)
        {
            const auto& b=Fac::BOUNDS[i];
            const Mass::RenderPosition a{float(b[0]),float(b[2]),-float(b[1])},c{float(b[3]),float(b[2]),-float(b[1])},d{float(b[0]),float(b[5]),-float(b[4])};
            positions[i].resize(Fac::VCOUNTS[i],a);positions[i][1]=c;positions[i][2]=d;
            normals[i].resize(Fac::VCOUNTS[i],{0,1,0});uv[i].resize(Fac::VCOUNTS[i],{0,0});uv[i][1]={1,0};uv[i][2]={0,1};
            for (std::size_t k=0;k<Fac::TCOUNTS[i];++k) indices[i].insert(indices[i].end(),{0,1,2});
            const auto m=Fac::MATERIAL_ORDER[i%3];primitives[i]={m,m==1?Fac::AlphaMode::Blend:Fac::AlphaMode::Opaque,true,positions[i],normals[i],uv[i],indices[i]};
        }
        geometry={Fac::ASSET,"CC0-1.0",Fac::MANIFEST_SHA,Fac::GLTF_SHA,Fac::BUFFER_SHA,primitives};
        constexpr std::array<std::size_t,3> targets{0,2,6};
        for (std::size_t g=0;g<targets.size();++g)
        {
            const auto idx=targets[g];const auto& building=buildings[idx];const auto& p=building.bounds_xy_m;
            const double left=(p[0]+p[2]-3*Fac::WIDTH)/2,lower=building.terrain_max_m+1,plane=p[1]-Fac::STANDOFF;
            std::set<std::string_view> all;
            for (std::size_t row=0;row<3;++row) for (std::size_t col=0;col<3;++col)
            {
                const auto n=9*g+3*row+col;const auto module=(row+col)%2;
                bay_ids[n]=std::string(Fac::PREFIX)+keys[idx]+"-SOUTH-R0"+std::to_string(row+1)+"-C0"+std::to_string(col+1);
                const Fac::GlobalPosition origin{left+col*Fac::WIDTH-Fac::LOCAL[0],plane,lower+row*Fac::HEIGHT-Fac::LOCAL[2]};
                Fac::Box box{};for (std::size_t k=0;k<6;++k) box[k]=Fac::LOCAL[k]+origin[k%3];
                std::set<std::string_view> fallback;
                for (const auto& c:components[idx])
                    if (c.kind=="facade-panel" && c.anchor_face=="south" && std::min(box[3],c.bounds[3])>std::max(box[0],c.bounds[0]) &&
                        std::min(box[5],c.bounds[5])>std::max(box[2],c.bounds[2])) fallback.insert(c.id);
                bay_fallbacks[n].assign(fallback.begin(),fallback.end());all.insert(fallback.begin(),fallback.end());section_bays[g].push_back(bay_ids[n]);
                double gap=std::numeric_limits<double>::infinity();
                for (const auto& other:groups) gap=std::min(gap,Fac::Lamp::Detail::clearance(Details::Detail::xy(box),other.expanded_bounds));
                bays[n]={bay_ids[n],instances[idx],Fac::MODULE_IDS[module],"south",row+1,col+1,origin,0,box,bay_fallbacks[n],gap,10,10,10};
            }
            section_fallbacks[g].assign(all.begin(),all.end());
            sections[g]={keys[idx],instances[idx],assets[idx],"south",section_bays[g],section_fallbacks[g]};
        }
        binding={1,"licensed-facade-source-visual-replacement-sections",Mass::WORLD,Mass::TILE,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",Fac::MANIFEST_PATH,
            "source-only visual replacement candidates; do not activate projected old decorative fallback simultaneously; original mass/visual geometry unchanged; no aperture, room or runtime claim",
            Fac::MANIFEST_SHA,Fac::MASS_SHA,Fac::DETAILS_SHA,Fac::PROMENADE_SHA,Fac::STREET_SHA,Fac::INVENTORY_SHA,Fac::TERRAIN_SHA,
            Fac::Lamp::ENU,1,Fac::STANDOFF,Fac::WIDTH,Fac::HEIGHT,3,27,99012,125001,21,sections,bays};
    }
};
}
namespace tut
{
struct world_facade_native_data {};
typedef test_group<world_facade_native_data> world_facade_native_t;
typedef world_facade_native_t::object world_facade_native_object_t;
world_facade_native_t world_facade_native_tests("ForMeWorldLicensedFacadeNative");
template<> template<>
void world_facade_native_object_t::test<1>()
{
    static_assert(!std::is_copy_constructible_v<Native::Stage> && std::is_move_constructible_v<Native::Stage>);
    const auto index=grid();ensure("facade grid",index.has_value());
    Controller controller,other;
    const auto owner=controller.attach("facade-native",index->identity(),*index),foreign=other.attach("facade-native",index->identity(),*index);
    ensure("facade owner",owner.has_value() && foreign.has_value());
    Inputs request{{3400,4400,200},{0,0},0,0,0,1,{}};
    ensure("facade frame",controller.update(*owner,1,request) && other.update(*foreign,1,request));
    const auto frame=controller.snapshot(),foreign_frame=other.snapshot();ensure("facade snapshot",frame.has_value() && foreign_frame.has_value());
    Fixture fixture;
    const auto reference=Fac::project(fixture.geometry,fixture.mass,fixture.details,fixture.binding,fixture.pins,*frame);
    auto stage=Native::Stage::build(fixture.geometry,fixture.mass,fixture.details,fixture.binding,fixture.pins,*frame);
    ensure("native synthetic facade projection",reference.has_value() && stage.has_value());
    ensure("native facade identity",stage->matchesFrame(*frame) && !stage->matchesFrame(*foreign_frame) && !stage->runtimeReady() &&
        stage->sourcePins().manifest_sha256==Fac::MANIFEST_SHA && stage->sourcePins().details_sha256==Fac::DETAILS_SHA);
    std::size_t nv=0,nt=0,fb=0;
    for (std::size_t i=0;i<Fac::PRIMITIVES;++i)
    {
        const auto& m=stage->meshes()[i];const auto& p=reference->meshes[i];nv+=m.local_positions.size();nt+=m.indices.size()/3;
        ensure("native local mesh shape",m.material_index==p.material_index && m.alpha==p.alpha && m.double_sided==p.double_sided &&
            m.local_positions.size()==p.positions.size() && m.local_normals.size()==p.normals.size() && m.uv.size()==p.uv.size() && m.indices==p.indices);
        for (std::size_t j=0;j<p.positions.size();++j)
        {
            ensure("native local aligned arrays",reinterpret_cast<std::uintptr_t>(&m.local_positions[j])%alignof(LLVector4a)==0 &&
                reinterpret_cast<std::uintptr_t>(&m.local_normals[j])%alignof(LLVector4a)==0);
            for (S32 k=0;k<3;++k) ensure("native local xyz parity",m.local_positions[j][k]==p.positions[j][k] && m.local_normals[j][k]==p.normals[j][k]);
            ensure("native W and UV lanes",m.local_positions[j][3]==0 && m.local_normals[j][3]==0 && m.uv[j].mV[0]==p.uv[j][0] && m.uv[j].mV[1]==p.uv[j][1]);
        }
    }
    for (std::size_t i=0;i<stage->instances().size();++i)
    {
        const auto& a=stage->instances()[i];const auto& b=reference->instances[i];
        ensure("native separate bay metadata",a.id==b.id && a.parent_instance_id==b.parent_instance_id && a.module_index==b.module_index &&
            a.row==b.row && a.column==b.column && a.global_origin==b.global_origin && a.global_bounds==b.global_bounds &&
            a.render_bounds==b.render_bounds && a.projected_fallback_ids==b.projected_fallback_ids && a.render_origin[3]==0);
        for (S32 k=0;k<3;++k) ensure("native translation lanes",a.render_origin[k]==b.render_origin[k]);
    }
    for (std::size_t i=0;i<stage->sections().size();++i)
    {
        const auto& a=stage->sections()[i];const auto& b=reference->sections[i];fb+=a.projected_fallback_ids.size();
        ensure("native retained fallback",a.parent_key==b.parent_key && a.parent_instance_id==b.parent_instance_id && a.fallback_mass_asset_id==b.fallback_mass_asset_id &&
            a.replacement_bay_ids==b.replacement_bay_ids && a.projected_fallback_ids==b.projected_fallback_ids);
    }
    ensure("native shared geometry and exact fallback counts",nv==7432 && nt==9261 && fb==21 && stage->instances().size()==27);
    auto bad=fixture.binding;bad.source_mass_sha256=DIGEST;
    ensure("native wrong source pin",!Native::Stage::build(fixture.geometry,fixture.mass,fixture.details,bad,fixture.pins,*frame));
    const auto* local_first=stage->meshes()[0].local_positions.data();Native::Stage moved(std::move(*stage));
    ensure("native move ownership",stage->instances().empty() && stage->sections().empty() && stage->meshes()[0].local_positions.empty() &&
        !stage->matchesFrame(*frame) && moved.meshes()[0].local_positions.data()==local_first && moved.matchesFrame(*frame));
    auto rebased=*frame;rebased.origin.frame_sequence++;rebased.origin.origin_generation++;rebased.origin.render_origin={-6000,13000,200};
    const auto next=Native::Stage::build(fixture.geometry,fixture.mass,fixture.details,fixture.binding,fixture.pins,rebased);
    ensure("native rebase",next.has_value() && next->matchesFrame(rebased) && !moved.matchesFrame(rebased));
    for (std::size_t i=0;i<Fac::PRIMITIVES;++i) for (std::size_t j=0;j<next->meshes()[i].local_positions.size();++j)
        for (S32 k=0;k<4;++k) ensure("local reusable geometry independent of origin",next->meshes()[i].local_positions[j][k]==moved.meshes()[i].local_positions[j][k]);
}
}

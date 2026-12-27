/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "linden_common.h"
#include "../formeworldroadnative.h"
#include "lltut.h"
#include <cstdint>
#include <type_traits>
#include <utility>

namespace
{
using namespace ForMeWorldRoadProjection;
using namespace ForMeWorldPackageIndex;
using ForMeWorldRoadNative::Stage;
using ForMeWorldFrame::Controller;
using ForMeWorldFrame::Inputs;
std::optional<Index> nativeRoadIndex()
{
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap",
        "metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,0},{2048,1024,1200},{2048,1024,1200},{},{}};
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,{}};
    for (int x=0;x<2;++x)
    {
        const auto id=x?"T0001":"T0000";
        const double left=x*1024.0;
        m.tiles.push_back({id,x,0,{left,0},{1024,1024},"planned",std::nullopt});
        s.tiles.push_back({id,x,0,{left,0,left+1024,1024},"planned",std::nullopt});
    }
    return Index::build(m,s);
}
}

namespace tut
{
struct world_road_native_data {};
typedef test_group<world_road_native_data> world_road_native_t;
typedef world_road_native_t::object world_road_native_object_t;
world_road_native_t world_road_native_tests("ForMeWorldRoadNative");

template<> template<>
void world_road_native_object_t::test<1>()
{
    static_assert(!std::is_copy_constructible_v<Stage> && std::is_move_constructible_v<Stage>);
    static_assert(!std::is_copy_constructible_v<ForMeWorldRoadNative::Surface>);
    const auto index=nativeRoadIndex();
    ensure("road index",index.has_value());
    Controller controller,other;
    const auto owner=controller.attach("road-native",index->identity(),*index);
    const auto foreign=other.attach("road-native",index->identity(),*index);
    ensure("road owner",owner.has_value() && foreign.has_value());
    Inputs input{{512,512,50},{0,0},0,8192,8192,2,{}};
    ensure("road frame update",controller.update(*owner,1,input) && other.update(*foreign,1,input));
    const auto frame=controller.snapshot(),foreign_frame=other.snapshot();
    ensure("road frame",frame.has_value() && foreign_frame.has_value());
    // Ribbon wholly in T0000, right shoulder crosses into T0001.
    const std::vector<Vertex> vertices{{{1000,100,10},{0,0}},{{1022,100,10},{1,0}},
        {{1000,110,11},{0,10}},{{1022,110,11},{1,10}},{{1000,120,12},{0,20}},{{1022,120,12},{1,20}}};
    const std::vector<Triangle> triangles{{0,1,2},{1,3,2},{2,3,4},{3,5,4}};
    const Strip source{1,"ROAD-COAST-01","draft-road-ribbon-source-geometry",
        "FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",
        "U 0 left / 1 right; V horizontal chainage metres",vertices,triangles};
    constexpr std::string_view sha="bb181101753bbb3f24f3308098d5759c695035f607649705df58ae87de328d7d";
    std::vector<ShoulderVertex> sl,sr;
    for (std::size_t n=0;n<vertices.size();n+=2)
    {
        const auto& l=vertices[n];const auto& r=vertices[n+1];
        auto lo=l.position,ro=r.position;
        lo[0]-=3;ro[0]+=3;lo[2]+=1;ro[2]+=1;
        sl.push_back({lo,l.uv[1],ShoulderRole::TerrainOuter,std::nullopt,"T0000",-1});
        sl.push_back({l.position,l.uv[1],ShoulderRole::RoadInner,static_cast<std::uint32_t>(n),std::nullopt,std::nullopt});
        sr.push_back({r.position,r.uv[1],ShoulderRole::RoadInner,static_cast<std::uint32_t>(n+1),std::nullopt,std::nullopt});
        sr.push_back({ro,r.uv[1],ShoulderRole::TerrainOuter,std::nullopt,"T0001",-1});
    }
    const Shoulders shoulders{1,"ROAD-COAST-01","draft-road-shoulder-source-geometry",
        "FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",sha,3,20,1,3,{sl,triangles},{sr,triangles}};
    const auto ribbon=project(source,*frame,0,2);
    const auto sides=projectShoulders(source,shoulders,sha,*frame,0,2);
    auto stage=Stage::buildCorridor(source,shoulders,sha,*frame,0,2);
    auto single=Stage::buildRibbon(source,*frame,0,2);
    ensure("road source + native corridor",ribbon.has_value() && sides.has_value() && stage.has_value() && single.has_value());
    ensure("road native frame",stage->matchesFrame(*frame) && single->matchesFrame(*frame) &&
        !stage->matchesFrame(*foreign_frame) && !stage->runtimeReady());
    ensure("road stage counts",stage->surfaces().size()==3 && single->surfaces().size()==1 &&
        single->surfaces()[0].kind()==SurfaceKind::Ribbon);
    const std::array<const Packet*,3> reference{&*ribbon,&sides->left,&sides->right};
    for (std::size_t n=0;n<reference.size();++n)
    {
        const auto& native=stage->surfaces()[n]; const auto& p=*reference[n];
        ensure("road surface identity",native.kind()==p.surface && native.roadId()==p.road_id &&
            native.firstSection()==p.first_section && native.sectionCount()==p.section_count &&
            native.requiredTiles()==p.required_tiles);
        ensure("road surface shape",native.positions().size()==p.positions.size() &&
            native.uv().size()==p.uv.size() && native.indices()==p.indices);
        for (std::size_t i=0;i<p.positions.size();++i)
        {
            ensure("road native alignment",reinterpret_cast<std::uintptr_t>(&native.positions()[i])%alignof(LLVector4a)==0);
            for (S32 k=0;k<3;++k)
                ensure("road XYZ parity",native.positions()[i][k]==p.positions[i][k]);
            ensure("road W and UV",native.positions()[i][3]==0.f &&
                native.uv()[i].mV[0]==p.uv[i][0] && native.uv()[i].mV[1]==p.uv[i][1]);
        }
    }
    const auto shaded_ribbon=projectAttributed(source,*frame,0,2);
    const auto shaded_sides=projectAttributedShoulders(source,shoulders,sha,*frame,0,2);
    auto shaded=Stage::buildAttributedCorridor(source,shoulders,sha,*frame,0,2);
    auto shaded_single=Stage::buildAttributedRibbon(source,*frame,0,2);
    ensure("native attributed source and stages",shaded_ribbon.has_value() && shaded_sides.has_value() &&
        shaded.has_value() && shaded_single.has_value() && shaded->matchesFrame(*frame) &&
        !shaded->matchesFrame(*foreign_frame) && shaded_single->surfaces().size()==1 &&
        shaded->surfaces().size()==3);
    const std::array<const Packet*,3> attributed{&*shaded_ribbon,&shaded_sides->left,&shaded_sides->right};
    for (std::size_t n=0;n<attributed.size();++n)
    {
        const auto& native=shaded->surfaces()[n];const auto& p=*attributed[n];
        ensure("old road builders stay geometry only",stage->surfaces()[n].normals().empty() &&
            stage->surfaces()[n].tangents().empty());
        ensure("native basis counts",native.normals().size()==p.positions.size() &&
            native.tangents().size()==p.positions.size() && native.indices()==p.indices);
        for (std::size_t i=0;i<p.positions.size();++i)
        {
            ensure("native basis alignment",reinterpret_cast<std::uintptr_t>(&native.normals()[i])%alignof(LLVector4a)==0 &&
                reinterpret_cast<std::uintptr_t>(&native.tangents()[i])%alignof(LLVector4a)==0);
            for (S32 k=0;k<3;++k)
                ensure("native basis parity",native.normals()[i][k]==p.normals[i][k] &&
                    native.tangents()[i][k]==p.tangents[i][k]);
            ensure("native basis W lanes",native.normals()[i][3]==0.f && native.tangents()[i][3]==p.tangents[i][3]);
        }
    }
    const auto shaded_part=Stage::buildAttributedCorridor(source,shoulders,sha,*frame,1,1);
    ensure("native subinterval basis",shaded_part.has_value() &&
        shaded_part->surfaces()[1].normals()[0]==shaded->surfaces()[1].normals()[2] &&
        shaded_part->surfaces()[2].tangents()[0]==shaded->surfaces()[2].tangents()[2]);
    ensure("native attributed no invalid corridor",!Stage::buildAttributedCorridor(source,shoulders,"bad",*frame,0,2));
    const ForMeWorldRoadPaint::Profile paint{1,"draft-road-paint-source-geometry",source.road_id,
        source.coordinate_system,sha,triangles.size(),3,{
        ForMeWorldRoadPaint::Band{"left-accent","FORME-ROAD-EDGE-PAINT",{.045,.055},std::nullopt,std::nullopt},
        ForMeWorldRoadPaint::Band{"centre-accent","FORME-ROAD-CENTRE-PAINT",{.495,.505},4,10},
        ForMeWorldRoadPaint::Band{"right-accent","FORME-ROAD-EDGE-PAINT",{.945,.955},std::nullopt,std::nullopt}}};
    const auto expected_paint=ForMeWorldRoadPaint::build(source,paint,sha,*frame,0,2,256,128);
    auto painted=Stage::buildPaintedCorridor(source,shoulders,paint,sha,*frame,0,2,256,128);
    const auto only_painted=Stage::buildPaintedRibbon(source,paint,sha,*frame,0,2,256,128);
    ensure("native painted strict stages",expected_paint.has_value() && painted.has_value() &&
        only_painted.has_value() && painted->matchesFrame(*frame) && !painted->matchesFrame(*foreign_frame) &&
        painted->surfaces().size()==3 && only_painted->surfaces().size()==1 &&
        painted->paintMask().has_value() && only_painted->paintMask().has_value() &&
        !shaded->paintMask() && !stage->paintMask() && !single->paintMask());
    ensure("native paint metadata and coverage",painted->paintMask()->road_id==source.road_id &&
        painted->paintMask()->source_strip_sha256==sha &&
        painted->paintMask()->width==256 && painted->paintMask()->height==128 &&
        painted->paintMask()->rg==expected_paint->mask.rg &&
        only_painted->paintMask()->rg==expected_paint->mask.rg);
    for (std::size_t n=0;n<3;++n)
        ensure("paint retains only original attributed surfaces",painted->surfaces()[n].positions().size()==shaded->surfaces()[n].positions().size() &&
            painted->surfaces()[n].indices()==shaded->surfaces()[n].indices());
    auto wrong_paint=paint;wrong_paint.bands[1].dash_on_m=3;
    ensure("native paint profile or dimension rejected",!Stage::buildPaintedCorridor(source,shoulders,wrong_paint,sha,*frame,0,2,256,128) &&
        !Stage::buildPaintedRibbon(source,paint,sha,*frame,0,2,256,15));
    Stage moved_painted(std::move(*painted));
    ensure("painted move ownership",!painted->paintMask() && painted->surfaces().empty() &&
        moved_painted.paintMask().has_value() && moved_painted.matchesFrame(*frame));
    const auto& a=stage->surfaces()[0];const auto& b=stage->surfaces()[1];const auto& c=stage->surfaces()[2];
    for (std::size_t i=0;i<3;++i)
        ensure("native identical linked edges",a.positions()[2*i]==b.positions()[2*i+1] &&
            a.positions()[2*i+1]==c.positions()[2*i]);
    const auto part=Stage::buildCorridor(source,shoulders,sha,*frame,1,1);
    ensure("native explicit interval",part.has_value() && part->surfaces()[2].firstSection()==1 &&
        part->surfaces()[2].sectionCount()==1 && part->surfaces()[2].positions()[0]==c.positions()[2]);
    ensure("native invalid pin or interval",!Stage::buildCorridor(source,shoulders,"bad",*frame,0,2) &&
        !Stage::buildRibbon(source,*frame,2,1));
    auto bad_side=sl;bad_side.back().road_vertex_index=0;
    auto bad=shoulders;bad.left.vertices=bad_side;
    ensure("native no partial bad shoulder corridor",!Stage::buildCorridor(source,bad,sha,*frame,0,1));
    Stage moved(std::move(*stage));
    ensure("road move ownership",stage->surfaces().empty() && !stage->matchesFrame(*frame) && moved.matchesFrame(*frame));
    Stage moved_shaded(std::move(*shaded));
    ensure("native attributed move ownership",shaded->surfaces().empty() && !shaded->matchesFrame(*frame) &&
        moved_shaded.matchesFrame(*frame));
    input.enter_radius=0;input.exit_radius=0;input.max_tiles=1;
    ensure("road narrowed frame",controller.update(*owner,2,input));
    const auto narrow=controller.snapshot();
    ensure("road shoulder-only tile required",narrow.has_value() &&
        Stage::buildRibbon(source,*narrow,0,2).has_value() &&
        !Stage::buildCorridor(source,shoulders,sha,*narrow,0,2) &&
        !Stage::buildAttributedCorridor(source,shoulders,sha,*narrow,0,2) &&
        !Stage::buildPaintedCorridor(source,shoulders,paint,sha,*narrow,0,2,256,128) && !moved.matchesFrame(*narrow));
    input.camera={13000,512,50};input.enter_radius=26000;input.exit_radius=26000;input.max_tiles=2;
    ensure("road rebase",controller.update(*owner,3,input));
    const auto rebased=controller.snapshot();
    ensure("road rebase frame",rebased.has_value());
    const auto current=Stage::buildCorridor(source,shoulders,sha,*rebased,0,2);
    ensure("road rebase parity",current.has_value() && current->matchesFrame(*rebased) &&
        current->surfaces()[0].positions()[0][0]!=moved.surfaces()[0].positions()[0][0] &&
        current->surfaces()[0].uv()[0].mV[1]==moved.surfaces()[0].uv()[0].mV[1] &&
        current->surfaces()[2].indices()==moved.surfaces()[2].indices());
    const auto current_shaded=Stage::buildAttributedCorridor(source,shoulders,sha,*rebased,0,2);
    ensure("native rebase basis parity",current_shaded.has_value() && current_shaded->matchesFrame(*rebased) &&
        !moved_shaded.matchesFrame(*rebased) &&
        current_shaded->surfaces()[0].normals()[0]==moved_shaded.surfaces()[0].normals()[0] &&
        current_shaded->surfaces()[2].tangents()[0]==moved_shaded.surfaces()[2].tangents()[0]);
    const auto current_painted=Stage::buildPaintedCorridor(source,shoulders,paint,sha,*rebased,0,2,256,128);
    ensure("native rebase paint unchanged",current_painted.has_value() && current_painted->paintMask().has_value() &&
        current_painted->paintMask()->rg==moved_painted.paintMask()->rg &&
        current_painted->matchesFrame(*rebased) && !moved_painted.matchesFrame(*rebased));
}
}

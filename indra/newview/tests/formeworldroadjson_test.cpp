/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "linden_common.h"
#include "../formeworldroadjson.h"
#include "../formeworldroadnative.h"
#include "lltut.h"
#include <limits>
#include <type_traits>
#include <utility>

namespace
{
using namespace ForMeWorldRoadJson;
using namespace ForMeWorldPackageIndex;
constexpr std::string_view fixture=R"JSON({"schema_version":1,"classification":"draft-road-ribbon-source-geometry","coordinate_system":"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP","road_id":"ROAD-COAST-01","corridor_width_m":26,"miter_limit":2,"uv_convention":"U 0 left / 1 right; V horizontal chainage metres","source_vertices":[[100,100,0],[100,110,0]],"stations":[{"x_m":100,"y_m":100,"source_z_m":0,"terrain_z_m":10,"chainage_m":0,"terrain_grade_percent":null,"source_vertex_index":0,"design_z_m":10,"design_grade_percent":null,"design_offset_m":0,"earthwork":"none","terrain_grade_exceeds_design_limit":false,"needs_authored_resolution":false},{"x_m":100,"y_m":110,"source_z_m":0,"terrain_z_m":10.5,"chainage_m":10,"terrain_grade_percent":5,"source_vertex_index":1,"design_z_m":10.5,"design_grade_percent":5,"design_offset_m":0,"earthwork":"none","terrain_grade_exceeds_design_limit":false,"needs_authored_resolution":false}],"source_profile_sha256":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","source_axis_sha256":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","source_sha256":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","terrain_generator_sha256":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","authoring_max_grade_percent":8,"authoring_max_offset_m":20,"vertices":[{"position_m":[87,100,10],"uv":[0,0]},{"position_m":[113,100,10],"uv":[1,0]},{"position_m":[87,110,10.5],"uv":[0,10]},{"position_m":[113,110,10.5],"uv":[1,10]}],"triangles":[[0,1,2],[1,3,2]],"projected_area_m2":260,"horizontal_length_m":10,"section_count":1})JSON";
constexpr std::string_view pin="0575e1b9c8e0e477a924f1c19c824180e766ef63e11ab623b7e2bbe296d5bbc6";
constexpr std::string_view shoulder_fixture=R"SHOULDER({"schema_version":1,"classification":"draft-road-shoulder-source-geometry","coordinate_system":"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP","road_id":"ROAD-COAST-01","nominal_shoulder_width_m":3,"station_count":2,"sides":{"left":{"vertices":[{"position_m":[84,100,9],"role":"terrain-outer","chainage_m":0,"tile_id":"T0000","design_offset_m":1},{"position_m":[87,100,10],"role":"road-inner","chainage_m":0,"road_vertex_index":0},{"position_m":[84,110,9.5],"role":"terrain-outer","chainage_m":10,"tile_id":"T0000","design_offset_m":1},{"position_m":[87,110,10.5],"role":"road-inner","chainage_m":10,"road_vertex_index":2}],"triangles":[[0,1,2],[1,3,2]],"projected_area_m2":30},"right":{"vertices":[{"position_m":[113,100,10],"role":"road-inner","chainage_m":0,"road_vertex_index":1},{"position_m":[116,100,11],"role":"terrain-outer","chainage_m":0,"tile_id":"T0000","design_offset_m":-1},{"position_m":[113,110,10.5],"role":"road-inner","chainage_m":10,"road_vertex_index":3},{"position_m":[116,110,11.5],"role":"terrain-outer","chainage_m":10,"tile_id":"T0000","design_offset_m":-1}],"triangles":[[0,1,2],[1,3,2]],"projected_area_m2":30}},"max_abs_design_offset_m":1,"authoring_max_offset_m":20,"source_inventory_sha256":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","source_strip_sha256":"0575e1b9c8e0e477a924f1c19c824180e766ef63e11ab623b7e2bbe296d5bbc6","verified_consumed_tiles":[{"id":"T0000","sha256":"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"}]})SHOULDER";
constexpr std::string_view SHOULDER_PIN="229e933b625cd2cfcd41779e3d83a3481d745281bde079809cbfb4cb60b6754b";
constexpr std::string_view paint_fixture=R"PAINT({"schema_version":1,"classification":"draft-road-paint-source-geometry","road_id":"ROAD-COAST-01","coordinate_system":"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP","source_face_count":2,"surface_count":3,"vertex_count":30,"triangle_count":10,"surfaces":[{"id":"left-accent","material_id":"FORME-ROAD-EDGE-PAINT","u_bounds":[0.045,0.055],"dash_on_m":null,"dash_period_m":null,"uv_area":0.1,"projected_area_m2":2.600000000000051,"vertices":[{"position_m":[88.17,100.0,10.0],"uv":[0.045,0.0],"source_face_index":0},{"position_m":[88.43,100.0,10.0],"uv":[0.055,0.0],"source_face_index":0},{"position_m":[88.43,109.45,10.4725],"uv":[0.055,9.45],"source_face_index":0},{"position_m":[88.17,100.0,10.0],"uv":[0.045,0.0],"source_face_index":0},{"position_m":[88.43,109.45,10.4725],"uv":[0.055,9.45],"source_face_index":0},{"position_m":[88.17,109.55,10.4775],"uv":[0.045,9.549999999999999],"source_face_index":0},{"position_m":[88.17,109.55,10.4775],"uv":[0.045,9.55],"source_face_index":1},{"position_m":[88.43,109.45,10.4725],"uv":[0.055,9.450000000000001],"source_face_index":1},{"position_m":[88.43,110.0,10.5],"uv":[0.055,10.0],"source_face_index":1},{"position_m":[88.17,109.55,10.4775],"uv":[0.045,9.55],"source_face_index":1},{"position_m":[88.43,110.0,10.5],"uv":[0.055,10.0],"source_face_index":1},{"position_m":[88.17,110.0,10.5],"uv":[0.045,10.0],"source_face_index":1}],"triangles":[[0,1,2],[3,4,5],[6,7,8],[9,10,11]]},{"id":"centre-accent","material_id":"FORME-ROAD-CENTRE-PAINT","u_bounds":[0.495,0.505],"dash_on_m":4,"dash_period_m":10,"uv_area":0.040000000000000036,"projected_area_m2":1.0399999999999636,"vertices":[{"position_m":[99.87,104.0,10.2],"uv":[0.495,4],"source_face_index":0},{"position_m":[99.87,100.0,10.0],"uv":[0.495,0.0],"source_face_index":0},{"position_m":[100.13,100.0,10.0],"uv":[0.505,0.0],"source_face_index":0},{"position_m":[99.87,104.0,10.2],"uv":[0.495,4],"source_face_index":0},{"position_m":[100.13,100.0,10.0],"uv":[0.505,0.0],"source_face_index":0},{"position_m":[100.13,104.0,10.2],"uv":[0.505,4],"source_face_index":0}],"triangles":[[0,1,2],[3,4,5]]},{"id":"right-accent","material_id":"FORME-ROAD-EDGE-PAINT","u_bounds":[0.945,0.955],"dash_on_m":null,"dash_period_m":null,"uv_area":0.10000000000000007,"projected_area_m2":2.600000000000051,"vertices":[{"position_m":[111.57,100.0,10.0],"uv":[0.945,0.0],"source_face_index":0},{"position_m":[111.83,100.0,10.0],"uv":[0.955,0.0],"source_face_index":0},{"position_m":[111.83,100.45,10.0225],"uv":[0.955,0.45000000000000046],"source_face_index":0},{"position_m":[111.57,100.0,10.0],"uv":[0.945,0.0],"source_face_index":0},{"position_m":[111.83,100.45,10.0225],"uv":[0.955,0.45000000000000046],"source_face_index":0},{"position_m":[111.57,100.55,10.0275],"uv":[0.945,0.5500000000000005],"source_face_index":0},{"position_m":[111.57,100.55,10.0275],"uv":[0.945,0.5500000000000007],"source_face_index":1},{"position_m":[111.83,100.45,10.0225],"uv":[0.955,0.45000000000000057],"source_face_index":1},{"position_m":[111.83,110.0,10.5],"uv":[0.955,10.0],"source_face_index":1},{"position_m":[111.57,100.55,10.0275],"uv":[0.945,0.5500000000000007],"source_face_index":1},{"position_m":[111.83,110.0,10.5],"uv":[0.955,10.0],"source_face_index":1},{"position_m":[111.57,110.0,10.5],"uv":[0.945,10.0],"source_face_index":1}],"triangles":[[0,1,2],[3,4,5],[6,7,8],[9,10,11]]}],"source_strip_sha256":"0575e1b9c8e0e477a924f1c19c824180e766ef63e11ab623b7e2bbe296d5bbc6"})PAINT";
constexpr std::string_view PAINT_PIN="d5f0365888eeac9f0b4f9e107049e2a9bb1c517bee0f7b20db9d263a634989da";
struct PaintNegative { std::string_view from,to,pin; };
constexpr std::array<PaintNegative,14> paint_negatives{{
    {"\"schema_version\":1","\"schema_version\":1,\"schema_version\":1","eb724d7a48e47e98ed53d2609443128518423730ef9c22005c7c1cc88f75e9ed"},
    {"\"surface_count\":3","\"surface_count\":3,\"extra\":null","55f3ee92bd94667a057d81c64c13d2edb9c872d4e444cf78a6c0e3b2580b163c"},
    {"\"surface_count\":3","\"surface_count\":3.0","389d6168f39f181b96e98e4fc4d17bd69c346c076c6fdfa9d1bd067c7a1068b5"},
    {"\"source_face_index\":0","\"source_face_index\":1","25d1262f76d8cf39576c058bc01d6119999431bc53ef9a1bbf4d0dbd3c4c7ba5"},
    {"\"triangles\":[[0,1,2]","\"triangles\":[[0,1,3]","09f324ce6bf6de616972f2ea8c14ac167acd54438343e0b812e0970fbf9d27be"},
    {"\"u_bounds\":[0.045,0.055]","\"u_bounds\":[0.04,0.055]","04e34619aa8cc0fbf0700b927740641356abe34c75bb6f061c3de5b713d3f940"},
    {"\"dash_on_m\":4","\"dash_on_m\":5","a0fe4c86d95bf18c6ab8a466b44d7d67b7f0739e2fe1a02941d3bdf4afc46593"},
    {"\"source_strip_sha256\":\"0575","\"source_strip_sha256\":\"a575","11d37836754aa1c7149a58b488c2d66161a401b20a0eb679f1effb45b35efc09"},
    {"\"uv_area\":","\"extra\":1,\"uv_area\":","3f6c9a0844d861c1d539fd2e6def30c75ac888dfec0e57bd02ddcfb24f3f47e0"},
    {"\"position_m\":[88.17,100.0,10.0]","\"position_m\":[88.17,100.0,10.1]","68ce39ec260466756c4c898f8b572d98166629de1da47c5d0fdc595075c5be8f"},
    {"\"uv_area\":0.1","\"uv_area\":0.09","24e82fac2cab68e3cec98bdabbb299f237b4b039007a56a491f91f9cc17700c0"},
    {"\"projected_area_m2\":2.600000000000051","\"projected_area_m2\":2.0","ac9bc4811e3f4950bb0ad1bb73dbe273078cde8fb48db94cd6417354c126ce00"},
    {"\"position_m\":[99.87,104.0,10.2],\"uv\":[0.495,4]","\"position_m\":[99.87,105.0,10.25],\"uv\":[0.495,5]","e26a323694b05a14bc9db98e6192db52fdf08bd1cd06dca97952038436f23479"},
    {"\"vertex_count\":30","\"vertex_count\":31","769e56e9babcde8a108ec7a0ec0d424d2767e511cf1c04af5b918c0b184c93dc"}
}};
std::string change(std::string_view from,std::string_view to)
{
    std::string result(fixture);
    result.replace(result.find(from),from.size(),to);
    return result;
}
std::optional<Index> index()
{
    Manifest m{1,"forme.world.base","FORME-WORLD-MAIN","0.1.0","source-bootstrap",
        "metre","right-handed",{"east","north","up"},{0,0,0},"FORME_WORLD_LOCAL_ZERO",true,10000,
        "camera-relative-render-origin; preserve authoritative global coordinates",
        {0,0,0},{1024,1024,1200},{1024,1024,1200},{},{}};
    m.tiles.push_back({"T0000",0,0,{0,0},{1024,1024},"planned",std::nullopt});
    Spatial s{1,m.world_id,"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP",1024,
        {{"T0000",0,0,{0,0,1024,1024},"planned",std::nullopt}}};
    return Index::build(m,s);
}
}

namespace tut
{
struct world_road_json_data {};
typedef test_group<world_road_json_data> world_road_json_t;
typedef world_road_json_t::object world_road_json_object_t;
world_road_json_t world_road_json_tests("ForMeWorldRoadJson");

template<> template<>
void world_road_json_object_t::test<1>()
{
    static_assert(!std::is_copy_constructible_v<Ribbon> && std::is_move_constructible_v<Ribbon>);
    // Temporary caller string is gone on return; result owns its geometry.
    auto road=decode(std::string(fixture),pin);
    ensure("exact supplied bytes",road.has_value() && road->verifiedSourceSha256().has_value() &&
        *road->verifiedSourceSha256()==pin && !road->runtimeReady());
    const auto unverified=decode(fixture);
    ensure("optional pin not implied",unverified.has_value() && !unverified->verifiedSourceSha256());
    const auto view=road->view();
    ensure("typed geometry",ForMeWorldRoadProjection::valid(view) && view.vertices.size()==4 &&
        view.triangles.size()==2 && view.vertices[2].position[2]==10.5 && view.vertices[3].uv[1]==10);
    Ribbon moved(std::move(*road)); // old borrowed view must not be used again
    ensure("move ownership",road->view().vertices.empty() && !road->verifiedSourceSha256() &&
        ForMeWorldRoadProjection::valid(moved.view()) && moved.verifiedSourceSha256()==pin);

    const auto world=index();
    ensure("valid source index",world.has_value());
    ForMeWorldFrame::Controller controller;
    const auto owner=controller.attach("road-json",world->identity(),*world);
    ensure("road owner",owner.has_value());
    ForMeWorldFrame::Inputs input{{512,512,50},{0,0},0,8192,8192,1,{}};
    ensure("frame update",controller.update(*owner,1,input));
    const auto frame=controller.snapshot();
    ensure("frame",frame.has_value());
    const auto projected=ForMeWorldRoadProjection::projectAttributed(moved.view(),*frame,0,1);
    ensure("explicit typed projection",projected.has_value() && projected->positions.size()==4 &&
        projected->indices.size()==6 && projected->normals.size()==4 &&
        ForMeWorldRoadProjection::matchesFrame(*projected,*frame));

    ensure("exact whitespace changes hash only",decode(std::string(fixture)+" ").has_value() &&
        !decode(std::string(fixture)+" ",pin) && !decode(fixture,"bad"));
    ensure("trailing bytes",!decode(std::string(fixture)+" {}") && !decode(std::string(fixture)+" x"));
    ensure("duplicate decoded keys",!decode(change("\"schema_version\":1","\"schema_version\":1,\"schema_vers\\u0069on\":1")) &&
        !decode(change("\"position_m\":[87,100,10]","\"position_m\":[87,100,10],\"position_m\":[87,100,10]")));
    ensure("unknown metadata",!decode(change("\"section_count\":1","\"section_count\":1,\"extra\":null")) &&
        !decode(change("\"earthwork\":\"none\"","\"earthwork\":\"none\",\"extra\":1")));
    ensure("strict scalar kinds",!decode(change("\"schema_version\":1","\"schema_version\":true")) &&
        !decode(change("\"section_count\":1","\"section_count\":1.0")) &&
        !decode(change("\"position_m\":[87,100,10]","\"position_m\":[87,100,1e309]")));
    ensure("strict links and geometry",!decode(change("\"source_vertex_index\":0","\"source_vertex_index\":1")) &&
        !decode(change("\"uv\":[0,10]","\"uv\":[0,9]")) &&
        !decode(change("\"triangles\":[[0,1,2]","\"triangles\":[[0,1,3]")) &&
        !decode(change("\"projected_area_m2\":260","\"projected_area_m2\":259")));
    ensure("bounded exact profile",!decode(change("\"corridor_width_m\":26","\"corridor_width_m\":27")) &&
        !decode(change("\"source_z_m\":0","\"source_z_m\":1201")) &&
        !decode(change("\"needs_authored_resolution\":false","\"needs_authored_resolution\":true")) &&
        !decode(std::string(MAX_RIBBON_BYTES+1,' ')));
}

template<> template<>
void world_road_json_object_t::test<2>()
{
    static_assert(!std::is_copy_constructible_v<ShoulderPair> && std::is_move_constructible_v<ShoulderPair>);
    auto road=decode(fixture,pin);
    auto unverified=decode(fixture);
    ensure("verified ribbon required",road.has_value() && unverified.has_value() &&
        !decodeShoulders(shoulder_fixture,*unverified));
    // Both temporary input and parser DOM have gone; tile strings are owned.
    auto shoulders=decodeShoulders(std::string(shoulder_fixture),*road,SHOULDER_PIN);
    ensure("exact supplied bytes",shoulders.has_value() && shoulders->verifiedSourceSha256()==SHOULDER_PIN &&
        !shoulders->runtimeReady());
    auto no_pin=decodeShoulders(shoulder_fixture,*road);
    ensure("optional shoulder pin",no_pin.has_value() && !no_pin->verifiedSourceSha256());
    const auto view=shoulders->view();
    ensure("both linked sides",ForMeWorldRoadProjection::validShoulders(road->view(),view,pin) &&
        view.left.vertices.size()==4 && view.right.triangles.size()==2 &&
        view.left.vertices[0].tile_id=="T0000" && view.right.vertices[1].tile_id=="T0000");
    ShoulderPair moved(std::move(*shoulders));
    ensure("move owns surviving tile text",shoulders->view().left.vertices.empty() && !shoulders->verifiedSourceSha256() &&
        moved.view().left.vertices[0].tile_id=="T0000" &&
        ForMeWorldRoadProjection::validShoulders(road->view(),moved.view(),pin));
    const auto replace=[](std::string_view from,std::string_view to)
    {
        std::string text(shoulder_fixture);text.replace(text.find(from),from.size(),to);return text;
    };
    ensure("strict input bytes",!decodeShoulders(std::string(shoulder_fixture)+" ",*road,SHOULDER_PIN) &&
        !decodeShoulders(std::string(shoulder_fixture)+" {}",*road) &&
        !decodeShoulders(std::string(MAX_SHOULDER_BYTES+1,' '),*road));
    ensure("duplicate and unknown keys",!decodeShoulders(replace("\"station_count\":2","\"station_count\":2,\"station_count\":2"),*road) &&
        !decodeShoulders(replace("\"station_count\":2","\"station_count\":2,\"extra\":1"),*road) &&
        !decodeShoulders(replace("\"tile_id\":\"T0000\"","\"tile_id\":\"T0000\",\"road_vertex_index\":0"),*road));
    ensure("declared source binding",!decodeShoulders(replace(pin,std::string(64,'a')),*road));
    ensure("metadata closure",!decodeShoulders(replace("\"id\":\"T0000\"","\"id\":\"T0001\""),*road) &&
        !decodeShoulders(replace("\"tile_id\":\"T0000\"","\"tile_id\":\"T0001\""),*road) &&
        !decodeShoulders(replace("\"station_count\":2","\"station_count\":2.0"),*road));
    ensure("geometry and metadata consistency",!decodeShoulders(replace("\"position_m\":[84,100,9]","\"position_m\":[83,100,9]"),*road) &&
        !decodeShoulders(replace("\"road_vertex_index\":0","\"road_vertex_index\":1"),*road) &&
        !decodeShoulders(replace("\"design_offset_m\":1","\"design_offset_m\":2"),*road) &&
        !decodeShoulders(replace("\"projected_area_m2\":30","\"projected_area_m2\":29"),*road));
}

template<> template<>
void world_road_json_object_t::test<3>()
{
    static_assert(!std::is_copy_constructible_v<PaintProfile> && std::is_move_constructible_v<PaintProfile>);
    auto road=decode(fixture,pin);
    auto unverified=decode(fixture);
    ensure("verified ribbon mandatory",road.has_value() && unverified.has_value() &&
        !decodePaint(paint_fixture,*unverified,PAINT_PIN));
    auto paint=decodePaint(std::string(paint_fixture),*road,PAINT_PIN);
    ensure("verified explicit bytes",paint.has_value() && paint->verifiedSourceSha256()==PAINT_PIN &&
        !paint->runtimeReady() && ForMeWorldRoadPaint::valid(road->view(),paint->view(),pin));
    PaintProfile moved(std::move(*paint));
    ensure("metadata ownership after move",paint->verifiedSourceSha256().empty() &&
        paint->view().source_strip_sha256.empty() && moved.verifiedSourceSha256()==PAINT_PIN &&
        ForMeWorldRoadPaint::valid(road->view(),moved.view(),pin));
    ensure("mandatory exact marking pin",!decodePaint(paint_fixture,*road,"") &&
        !decodePaint(std::string(paint_fixture)+" ",*road,PAINT_PIN) &&
        !decodePaint(std::string(MAX_MARKING_BYTES+1,' '),*road,PAINT_PIN));
    // Each mutation has its own exact byte SHA, so failures below exercise
    // structure/geometry rather than merely the mandatory digest gate.
    for (const auto& mutation:paint_negatives)
    {
        std::string text(paint_fixture);
        text.replace(text.find(mutation.from),mutation.from.size(),mutation.to);
        ensure("reject structurally invalid exact-pin document",!decodePaint(text,*road,mutation.pin));
    }
    const auto world=index();
    ensure("source index",world.has_value());
    ForMeWorldFrame::Controller controller;
    const auto owner=controller.attach("paint-json",world->identity(),*world);
    ensure("owner",owner.has_value());
    ForMeWorldFrame::Inputs input{{512,512,50},{0,0},0,8192,8192,1,{}};
    ensure("frame update",controller.update(*owner,1,input));
    const auto frame=controller.snapshot();
    ensure("frame",frame.has_value());
    const auto mip=ForMeWorldRoadPaint::buildMipChain(road->view(),moved.view(),pin,*frame,0,1,256,128);
    ensure("explicit procedural mask only",mip.has_value() && mip->chain.levels.size()==9 &&
        mip->chain.levels.front().rg.size()==65536 && !mip->runtimeReady());
}

template<> template<>
void world_road_json_object_t::test<4>()
{
    using ForMeWorldRoadNative::Stage;
    using ForMeWorldRoadNative::SuppliedSource;
    using ForMeWorldRoadProjection::SurfaceKind;
    const auto world=index();
    ensure("source index",world.has_value());
    ForMeWorldFrame::Controller controller,foreign_controller;
    const auto owner=controller.attach("corridor-source",world->identity(),*world);
    const auto foreign_owner=foreign_controller.attach("corridor-source",world->identity(),*world);
    ensure("distinct frame owners",owner.has_value() && foreign_owner.has_value());
    ForMeWorldFrame::Inputs input{{512,512,50},{0,0},0,8192,8192,1,{}};
    ensure("frames",controller.update(*owner,1,input) && foreign_controller.update(*foreign_owner,1,input));
    const auto frame=controller.snapshot(),foreign=foreign_controller.snapshot();
    ensure("snapshots",frame.has_value() && foreign.has_value());

    // All byte buffers and pins below are owned by this temporary closure.
    // The returned native Stage must own geometry, images and digest text.
    auto stage=[&]()
    {
        const std::string r(fixture),s(shoulder_fixture),p(paint_fixture);
        const std::string rp(pin),sp(SHOULDER_PIN),pp(PAINT_PIN);
        return Stage::buildSourcePaintMipCorridor({r,rp},{s,sp},{p,pp},*frame,0,1,256,128);
    }();
    ensure("atomic source corridor",stage.has_value() && !stage->runtimeReady() && stage->matchesFrame(*frame) &&
        !stage->matchesFrame(*foreign) && stage->surfaces().size()==3 && !stage->paintMask() &&
        stage->paintImages().has_value() && stage->paintImages()->levels()==9 &&
        stage->sourcePins().has_value());
    ensure("owned provenance",stage->sourcePins()->ribbon_sha256==pin &&
        stage->sourcePins()->shoulders_sha256==SHOULDER_PIN && stage->sourcePins()->paint_sha256==PAINT_PIN);
    const auto& surfaces=stage->surfaces();
    ensure("three ordered attributed native surfaces",surfaces[0].kind()==SurfaceKind::Ribbon &&
        surfaces[1].kind()==SurfaceKind::LeftShoulder && surfaces[2].kind()==SurfaceKind::RightShoulder &&
        std::all_of(surfaces.begin(),surfaces.end(),[](const auto& surface)
        {
            return surface.firstSection()==0 && surface.sectionCount()==1 && surface.positions().size()==4 &&
                surface.normals().size()==4 && surface.tangents().size()==4 && surface.indices().size()==6;
        }));
    ensure("exact linked native edges",surfaces[0].positions()[0]==surfaces[1].positions()[1] &&
        surfaces[0].positions()[1]==surfaces[2].positions()[0]);

    // Compare the integrated source factory with the existing explicit typed
    // path; that older builder must still return no source pin metadata.
    const auto road=decode(fixture,pin);
    ensure("typed road",road.has_value());
    const auto sh=decodeShoulders(shoulder_fixture,*road,SHOULDER_PIN);
    const auto paint=decodePaint(paint_fixture,*road,PAINT_PIN);
    ensure("typed dependencies",sh.has_value() && paint.has_value());
    const auto typed=Stage::buildPaintMipCorridor(road->view(),sh->view(),paint->view(),pin,*frame,0,1,256,128);
    ensure("typed output unchanged",typed.has_value() && !typed->sourcePins() &&
        typed->paintImages().has_value() && typed->paintImages()->levels()==stage->paintImages()->levels());
    for (std::size_t n=0;n<stage->paintImages()->levels();++n)
    {
        const auto* a=stage->paintImages()->level(n);const auto* b=typed->paintImages()->level(n);
        LLImageDataSharedLock lock_a(a);LLImageDataSharedLock lock_b(b);
        ensure("identical CPU mip pixels",a->getWidth()==b->getWidth() && a->getHeight()==b->getHeight() &&
            a->getDataSize()==b->getDataSize() && std::equal(a->getData(),a->getData()+a->getDataSize(),b->getData()));
    }

    const SuppliedSource r{fixture,pin},s{shoulder_fixture,SHOULDER_PIN},p{paint_fixture,PAINT_PIN};
    const auto build=[&](const SuppliedSource& a,const SuppliedSource& b,const SuppliedSource& c)
    {
        return Stage::buildSourcePaintMipCorridor(a,b,c,*frame,0,1,256,128);
    };
    ensure("all pins mandatory",!build({fixture,""},s,p) && !build(r,{shoulder_fixture,""},p) &&
        !build(r,s,{paint_fixture,""}));
    ensure("each exact byte pin",!build({std::string(fixture)+" ",pin},s,p) &&
        !build(r,{std::string(shoulder_fixture)+" ",SHOULDER_PIN},p) &&
        !build(r,s,{std::string(paint_fixture)+" ",PAINT_PIN}));
    ensure("bad dimensions or source interval",!Stage::buildSourcePaintMipCorridor(r,s,p,*frame,0,1,255,128) &&
        !Stage::buildSourcePaintMipCorridor(r,s,p,*frame,0,0,256,128) &&
        !Stage::buildSourcePaintMipCorridor(r,s,p,*frame,1,1,256,128) &&
        !Stage::buildSourcePaintMipCorridor(r,s,p,*frame,std::numeric_limits<std::size_t>::max(),1,256,128));
    auto missing=*frame;missing.plan.selected.clear();
    ensure("no missing-tile fallback",!Stage::buildSourcePaintMipCorridor(r,s,p,missing,0,1,256,128));
    const std::string oversized(3*1024*1024,' ');
    ensure("joint byte limit",!build({oversized,pin},{oversized,SHOULDER_PIN},{oversized,PAINT_PIN}));

    Stage moved(std::move(*stage));
    ensure("source stage move ownership",!stage->sourcePins() && !stage->paintImages() &&
        stage->surfaces().empty() && moved.sourcePins().has_value() && moved.matchesFrame(*frame));
    input.camera={13000,512,50};input.enter_radius=26000;input.exit_radius=26000;
    ensure("newer rebase",controller.update(*owner,2,input));
    const auto now=controller.snapshot();
    ensure("stale stage refused on current frame",now.has_value() && !moved.matchesFrame(*now));
    const auto current=Stage::buildSourcePaintMipCorridor(r,s,p,*now,0,1,256,128);
    ensure("fresh source stage",current.has_value() && current->matchesFrame(*now) && current->sourcePins().has_value());
    // An explicit historical snapshot is not globally policed by this pure
    // factory; callers must always supply the current controller snapshot.
}
}

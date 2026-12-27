/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "linden_common.h"
#include "../formeworldroadjson.h"
#include "lltut.h"
#include <type_traits>
#include <utility>

namespace
{
using namespace ForMeWorldRoadJson;
using namespace ForMeWorldPackageIndex;
constexpr std::string_view fixture=R"JSON({"schema_version":1,"classification":"draft-road-ribbon-source-geometry","coordinate_system":"FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP","road_id":"ROAD-COAST-01","corridor_width_m":26,"miter_limit":2,"uv_convention":"U 0 left / 1 right; V horizontal chainage metres","source_vertices":[[100,100,0],[100,110,0]],"stations":[{"x_m":100,"y_m":100,"source_z_m":0,"terrain_z_m":10,"chainage_m":0,"terrain_grade_percent":null,"source_vertex_index":0,"design_z_m":10,"design_grade_percent":null,"design_offset_m":0,"earthwork":"none","terrain_grade_exceeds_design_limit":false,"needs_authored_resolution":false},{"x_m":100,"y_m":110,"source_z_m":0,"terrain_z_m":10.5,"chainage_m":10,"terrain_grade_percent":5,"source_vertex_index":1,"design_z_m":10.5,"design_grade_percent":5,"design_offset_m":0,"earthwork":"none","terrain_grade_exceeds_design_limit":false,"needs_authored_resolution":false}],"source_profile_sha256":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","source_axis_sha256":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","source_sha256":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","terrain_generator_sha256":"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa","authoring_max_grade_percent":8,"authoring_max_offset_m":20,"vertices":[{"position_m":[87,100,10],"uv":[0,0]},{"position_m":[113,100,10],"uv":[1,0]},{"position_m":[87,110,10.5],"uv":[0,10]},{"position_m":[113,110,10.5],"uv":[1,10]}],"triangles":[[0,1,2],[1,3,2]],"projected_area_m2":260,"horizontal_length_m":10,"section_count":1})JSON";
constexpr std::string_view pin="0575e1b9c8e0e477a924f1c19c824180e766ef63e11ab623b7e2bbe296d5bbc6";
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
}

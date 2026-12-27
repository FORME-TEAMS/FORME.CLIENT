/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldterrainprojection.h"

namespace ForMeWorldCityProjection
{
using ForMeWorldCoordinates::GlobalPosition;
using ForMeWorldCoordinates::RenderPosition;
using ForMeWorldPackageIndex::Rect;
using ForMeWorldPackageIndex::IndexIdentity;
using ForMeWorldOrigin::Attachment;
using ForMeWorldFrame::Snapshot;
using Triangle=std::array<std::uint32_t,3>;
constexpr std::size_t MAX_BUILDINGS=64;
constexpr std::string_view WORLD="FORME-WORLD-MAIN", TILE="T0403";
constexpr Rect BOUNDS{3072,4096,4096,5120};
constexpr std::array<Triangle,12> FACES{{{0,2,1},{0,3,2},{4,5,6},{4,6,7},
    {0,1,5},{0,5,4},{1,2,6},{1,6,5},{2,3,7},{2,7,6},{3,0,4},{3,4,7}}};
// OAR v1 supplied source; digest slots correspond to spec, planning, road,
// river, lake and generator respectively. Shape only, never verified bytes.
struct Building
{
    std::string_view key,asset_id,instance_id,use;
    Rect bounds_xy_m;
    double authored_mass_height_m,terrain_min_m,terrain_max_m;
    std::size_t terrain_grid_intersections;
    double draft_exclusion_distance_m,base_z_m,roof_z_m;
    std::array<GlobalPosition,8> vertices;
    std::array<Triangle,12> triangles;
};
struct City
{
    int schema_version;
    std::string_view classification,world_id,tile_id,coordinate_system,provenance;
    std::size_t building_count,vertex_count,triangle_count;
    std::array<std::string_view,6> source_sha256;
    std::string_view source_inventory_sha256,terrain_sha256;
    std::size_t terrain_samples_per_axis;
    double authoring_exclusion_margin_m;
    std::span<const Building> buildings;
};
struct Mesh
{
    std::string asset_id,instance_id,key,use;
    RenderPosition minimum,maximum;
    std::array<RenderPosition,8> positions;
    std::array<std::uint16_t,36> indices;
};
struct Packet
{
    IndexIdentity identity;
    Attachment attachment;
    std::uint64_t frame_sequence=0,origin_generation=0;
    GlobalPosition render_origin{};
    std::string tile_id;
    Rect tile_bounds{};
    std::vector<Mesh> buildings;
    static constexpr bool runtimeReady() { return false; }
};
namespace Detail
{
inline bool digest(std::string_view value)
{
    if (value.size()!=64) return false;
    for (char c:value)
        if (!ForMeWorldPackageIndex::asciiDigit(c) && !(c>='a' && c<='f')) return false;
    return true;
}
inline bool separated(const Rect& a,const Rect& b)
{
    // Strict separation: touching is rejected by the source producer too.
    return a[2]<b[0] || b[2]<a[0] || a[3]<b[1] || b[3]<a[1];
}
inline bool validBuilding(const Building& b)
{
    if (b.key.size()!=3 || b.key[0]!='B' || !ForMeWorldPackageIndex::asciiDigit(b.key[1]) ||
        !ForMeWorldPackageIndex::asciiDigit(b.key[2])) return false;
    const auto asset="FORME-BUILDING-CENTRAL-"+std::string(b.key)+"-BLOCKOUT";
    if (b.asset_id!=asset || b.instance_id!=asset+"@T0403:"+std::string(b.key) ||
        (b.use!="residential" && b.use!="commercial" && b.use!="mixed-use" && b.use!="public" && b.use!="leisure"))
        return false;
    const auto& p=b.bounds_xy_m;
    for (double n:p) if (!std::isfinite(n)) return false;
    if (!(BOUNDS[0]<p[0] && p[0]<p[2] && p[2]<BOUNDS[2] && BOUNDS[1]<p[1] && p[1]<p[3] &&
        p[3]<BOUNDS[3] && p[2]-p[0]<=96 && p[3]-p[1]<=96)) return false;
    for (double z:{b.authored_mass_height_m,b.terrain_min_m,b.terrain_max_m,b.draft_exclusion_distance_m,
        b.base_z_m,b.roof_z_m}) if (!std::isfinite(z)) return false;
    if (b.authored_mass_height_m<=0 || b.authored_mass_height_m>96 || b.terrain_min_m<0 ||
        b.terrain_max_m<b.terrain_min_m || b.terrain_max_m-b.terrain_min_m>32 ||
        b.base_z_m!=b.terrain_min_m || b.roof_z_m!=b.terrain_max_m+b.authored_mass_height_m ||
        b.roof_z_m<=b.base_z_m || b.roof_z_m>1200 || b.draft_exclusion_distance_m<=0 ||
        b.terrain_grid_intersections<4 || b.terrain_grid_intersections>11000 || b.triangles!=FACES) return false;
    // Exact supplied producer topology and coordinates, not reconstructed mesh.
    const std::array<GlobalPosition,8> expected{{{p[0],p[1],b.base_z_m},{p[2],p[1],b.base_z_m},
        {p[2],p[3],b.base_z_m},{p[0],p[3],b.base_z_m},{p[0],p[1],b.roof_z_m},
        {p[2],p[1],b.roof_z_m},{p[2],p[3],b.roof_z_m},{p[0],p[3],b.roof_z_m}}};
    return b.vertices==expected;
}
inline Rect xy(const Mesh& mesh)
{
    return {mesh.minimum[0],mesh.minimum[1],mesh.maximum[0],mesh.maximum[1]};
}
}
inline bool valid(const City& city)
{
    if (city.schema_version!=1 || city.classification!="draft-city-massing-source-geometry" ||
        city.world_id!=WORLD || city.tile_id!=TILE ||
        city.coordinate_system!="FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP" ||
        city.provenance!="Original FORME authoring; procedural volume-only study, no external assets." ||
        city.buildings.empty() || city.buildings.size()>MAX_BUILDINGS || city.building_count!=city.buildings.size() ||
        city.vertex_count!=8*city.buildings.size() || city.triangle_count!=12*city.buildings.size() ||
        city.terrain_samples_per_axis!=1024 || city.authoring_exclusion_margin_m!=8 ||
        !Detail::digest(city.source_inventory_sha256) || !Detail::digest(city.terrain_sha256)) return false;
    for (auto digest:city.source_sha256) if (!Detail::digest(digest)) return false;
    for (std::size_t i=0;i<city.buildings.size();++i)
    {
        const auto& b=city.buildings[i];
        if (!Detail::validBuilding(b) || (i && city.buildings[i-1].key>=b.key)) return false;
        for (std::size_t j=0;j<i;++j)
            if (!Detail::separated(city.buildings[j].bounds_xy_m,b.bounds_xy_m)) return false;
    }
    return true;
}
inline bool matchesFrame(const Packet& packet,const Snapshot& frame)
{
    const auto selected=ForMeWorldTerrainProjection::selectedTile(frame,TILE);
    return selected && selected->bounds==BOUNDS && packet.tile_id==TILE && packet.tile_bounds==BOUNDS &&
        frame.identity.world_id==WORLD && packet.identity==frame.identity &&
        packet.attachment==frame.origin.attachment && packet.frame_sequence==frame.origin.frame_sequence &&
        packet.origin_generation==frame.origin.origin_generation && packet.render_origin==frame.origin.render_origin;
}
// Explicit supplied source and already selected tile only. No fallback,
// file/network/asset lookup, activation, collision or engineering validation.
inline std::optional<Packet> project(const City& city,const Snapshot& frame)
{
    if (!valid(city)) return std::nullopt;
    Packet out{frame.identity,frame.origin.attachment,frame.origin.frame_sequence,
        frame.origin.origin_generation,frame.origin.render_origin,std::string(TILE),BOUNDS,{}};
    if (!matchesFrame(out,frame)) return std::nullopt;
    out.buildings.reserve(city.buildings.size());
    for (const auto& b:city.buildings)
    {
        Mesh mesh{std::string(b.asset_id),std::string(b.instance_id),std::string(b.key),std::string(b.use),{},{},{},{}};
        for (std::size_t i=0;i<b.vertices.size();++i)
        {
            const auto local=ForMeWorldCoordinates::toRenderLocal(b.vertices[i],out.render_origin);
            if (!local) return std::nullopt;
            mesh.positions[i]=*local;
        }
        mesh.minimum=mesh.positions[0]; mesh.maximum=mesh.positions[6];
        // Canonical axis-aligned box and strict extents preserve all outward
        // face windings after actual F32 narrowing, without float cross products.
        for (std::size_t axis=0;axis<3;++axis)
            if (mesh.minimum[axis]>=mesh.maximum[axis]) return std::nullopt;
        for (const auto& prior:out.buildings)
            if (!Detail::separated(Detail::xy(prior),Detail::xy(mesh))) return std::nullopt;
        std::size_t i=0;
        for (const auto& face:b.triangles)
            for (auto index:face) mesh.indices[i++]=static_cast<std::uint16_t>(index);
        out.buildings.push_back(std::move(mesh));
    }
    return out;
}
}

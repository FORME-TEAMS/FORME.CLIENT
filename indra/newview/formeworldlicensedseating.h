/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldlicensedfacade.h"

namespace ForMeWorldLicensedSeating
{
namespace Lamp=ForMeWorldLicensedLamp;
namespace Fac=ForMeWorldLicensedFacade;
namespace Mass=ForMeWorldCityProjection;
using Mass::GlobalPosition;
using Mass::RenderPosition;
using Mass::Rect;
using Mass::Snapshot;
using Lamp::UV;
using Lamp::Box;
using Lamp::Mesh;
using Lamp::Primitive;
using Lamp::AlphaMode;
constexpr std::string_view ASSET="FORME-STREET-ASSET-POLYHAVEN-MODULAR-SEATING-STRAIGHT",FALLBACK="FORME-STREET-ASSET-BENCH";
constexpr std::string_view MANIFEST_PATH="source-assets/props/polyhaven/modular_street_seating_straight/asset.manifest.json";
constexpr std::string_view MANIFEST_SHA="80a701c5734c39a988764df0327636c2a967164d60b2468de366d58b6dec832c";
constexpr std::string_view GLTF_SHA="7b4eacab97065df9be0aefd8292e2f2a0c9b2b84d2cae38dba98b18c656777a0";
constexpr std::string_view BUFFER_SHA="cc7c4a183cf12083be9e44693b6aea869f8371b75396449092daa270c89e2e96";
constexpr std::string_view LAMP_BINDING_SHA="e11bdb4339f64eb5affc449b5652551638a9f7558f119c5f0f53f61c4880e5dd";
constexpr std::size_t PARTS=10,VERTICES=9929,TRIANGLES=12498,REPLACEMENTS=12,PAIR_COMPARISONS=1302;
constexpr std::array<std::string_view,PARTS> NAMES{"crossbar","legs_double","legs_single","suspended_support_01","back_support_r","back_support_l","arm_rest_01","arm_rest_02","seat","seat_back"};
constexpr std::array<std::size_t,PARTS> VCOUNTS{52,2871,2140,1776,721,721,288,268,708,384},
    TCOUNTS{48,3488,2634,2756,1128,1128,375,357,408,176},MATERIAL_ORDER{0,1,1,1,2,0,0,0,3,3};
constexpr Box LOCAL{-0x1.e2742p-1,-0x1.573dep-2,0,0x1.e2742p-1,0x1.573dep-2,0x1.bbdc2cp-1};
constexpr Box FALLBACK_LOCAL{-.95,-.36,0,.95,.34,1.04};
constexpr std::array<Box,PARTS> BOUNDS{{
    {-0x1.d71788p-1,0x1.f1f938p-7,0x1.f5c28ap-3,0x1.e2742p-1,0x1.c42c62p-5,0x1.23d708p-2},
    {-0x1.e2742p-1,-0x1.0f2888p-2,0,-0x1.840cd6p-1,0x1.573dep-2,0x1.cccccep-2},
    {0x1.8e2fb8p-1,-0x1.0f2888p-2,0x1.8p-51,0x1.d1de3cp-1,0x1.573dep-2,0x1.cccccep-2},
    {-0x1.613d6cp-5,-0x1.fc8f36p-3,0x1.f42e4ep-3,0x1.01b5aep-4,0x1.465cfp-2,0x1.c7e0c4p-2},
    {0x1.998c5p-1,-0x1.573dep-2,0x1.b3333ap-2,0x1.dc1bacp-1,-0x1.4c0bd6p-3,0x1.bbdc2cp-1},
    {-0x1.d1f8dp-1,-0x1.573dep-2,0x1.b33338p-2,-0x1.8f6974p-1,-0x1.4c0bd6p-3,0x1.bbdc2ap-1},
    {0x1.a8e87ap-1,-0x1.0e8f44p-2,0x1.b33334p-2,0x1.d1de3ap-1,0x1.56dd48p-2,0x1.4f525ep-1},
    {-0x1.c7bb5ap-1,-0x1.0e8f44p-2,0x1.b33334p-2,-0x1.9ec59ap-1,0x1.76afd8p-3,0x1.2f1b5ap-1},
    {-0x1.d1f8cep-1,-0x1.0f2888p-2,0x1.c7ae18p-2,0x1.dc1baep-1,0x1.573dep-2,0x1.e147bp-2},
    {-0x1.a9030cp-1,-0x1.4cd542p-2,0x1.feed3p-2,0x1.b325ecp-1,-0x1.e6f284p-3,0x1.b95982p-1}}};
constexpr std::array<int,16> ENU_MATRIX{1,0,0,0,0,0,-1,0,0,1,0,0,0,0,0,1};
struct Part
{
    std::string_view name;
    Primitive primary;
    std::span<const UV> uv_secondary; // only seat part; retained, not used as primary texture coordinates
};
struct Geometry
{
    std::string_view asset_id,license,manifest_sha256,gltf_sha256,buffer_sha256;
    std::span<const Part> parts; // already assembled authored +Y-up asset from exact source
};
struct ExpectedPins
{
    std::string_view manifest,street,lamp_binding,lamp_manifest;
};
struct Replacement
{
    std::string_view id,source_piece_id,fallback_asset_id,replacement_asset_id;
    int quarter_turns_ccw;
    GlobalPosition fallback_origin,replacement_origin;
    Rect replacement_bounds;
    double ground_anchor_delta,terrain_min,terrain_max;
    std::size_t terrain_grid_intersections;
    double path_clearance,building_clearance,draft_exclusion_clearance;
};
struct Binding
{
    int schema_version;
    std::string_view classification,world_id,tile_id,coordinate_system,source_asset_manifest_path,replacement_asset_id,source_scope;
    std::string_view source_asset_manifest_sha256,source_lamp_binding_sha256,source_street_sha256,source_promenades_sha256,source_details_sha256,
        source_mass_sha256,source_inventory_sha256,terrain_sha256;
    std::array<int,16> source_to_local_enu_transform_row_major;
    double scale;
    GlobalPosition authoring_scale_xyz;
    std::size_t geometry_vertex_count,geometry_triangle_count,replacement_count,preserved_other_instance_count,expanded_vertex_count,expanded_triangle_count,pair_variant_comparisons;
    double minimum_all_variant_pair_clearance;
    std::span<const Replacement> replacements;
};
struct PartMesh
{
    std::string name;
    Mesh primary;
    std::vector<UV> uv_secondary;
};
struct Packet
{
    Mass::Packet binding;
    std::string asset_id,manifest_sha256,gltf_sha256,buffer_sha256,street_sha256,lamp_binding_sha256;
    std::array<PartMesh,PARTS> parts;
    std::vector<Lamp::Fallback> fallbacks;
    std::vector<Lamp::Instance> instances;
    static constexpr bool runtimeReady() { return false; }
};
namespace Detail
{
inline std::optional<std::array<PartMesh,PARTS>> meshes(const Geometry& source,std::string_view expected_manifest_digest)
{
    if (source.asset_id!=ASSET || source.license!="CC0-1.0" || expected_manifest_digest!=MANIFEST_SHA ||
        source.manifest_sha256!=expected_manifest_digest || source.gltf_sha256!=GLTF_SHA || source.buffer_sha256!=BUFFER_SHA ||
        source.parts.size()!=PARTS) return std::nullopt;
    std::array<PartMesh,PARTS> output{};
    for (std::size_t i=0;i<PARTS;++i)
    {
        const auto& src=source.parts[i];const auto& p=src.primary;auto& m=output[i].primary;
        if (src.name!=NAMES[i] || p.material_index!=MATERIAL_ORDER[i] || p.alpha!=AlphaMode::Opaque || !p.double_sided ||
            p.positions.size()!=VCOUNTS[i] || p.normals.size()!=VCOUNTS[i] || p.uv.size()!=VCOUNTS[i] || p.indices.size()!=3*TCOUNTS[i] ||
            src.uv_secondary.size()!=(i==8?VCOUNTS[i]:0)) return std::nullopt;
        output[i].name=src.name;m.material_index=p.material_index;m.alpha=p.alpha;m.double_sided=p.double_sided;
        m.positions.reserve(VCOUNTS[i]);m.normals.reserve(VCOUNTS[i]);Box bounds{10,10,10,-10,-10,-10};
        for (std::size_t j=0;j<VCOUNTS[i];++j)
        {
            const auto v=Lamp::Detail::toEnu(p.positions[j]),n=Lamp::Detail::toEnu(p.normals[j]);
            for (std::size_t k=0;k<3;++k)
            {
                if (!std::isfinite(v[k]) || !std::isfinite(n[k]) || v[k]<BOUNDS[i][k] || v[k]>BOUNDS[i][k+3]) return std::nullopt;
                bounds[k]=std::min(bounds[k],double(v[k]));bounds[k+3]=std::max(bounds[k+3],double(v[k]));
            }
            const double length=std::hypot(double(n[0]),double(n[1]),double(n[2]));
            if (!std::isfinite(length) || std::abs(length-1)>1e-5) return std::nullopt;
            for (float uv:p.uv[j]) if (!std::isfinite(uv) || uv<0 || uv>1) return std::nullopt;
            m.positions.push_back(v);m.normals.push_back(n);
        }
        if (bounds!=BOUNDS[i]) return std::nullopt;
        m.uv.assign(p.uv.begin(),p.uv.end());m.indices.assign(p.indices.begin(),p.indices.end());
        for (std::size_t j=0;j<m.indices.size();j+=3) if (!Lamp::Detail::triangle(m,j)) return std::nullopt;
        for (const auto& uv:src.uv_secondary) for (float x:uv) if (!std::isfinite(x) || x<0 || x>1) return std::nullopt;
        // Seat UV1 is an original auxiliary channel with some degenerate UV
        // triangles. Preserve it exactly; only UV0 is the material UV basis.
        output[i].uv_secondary.assign(src.uv_secondary.begin(),src.uv_secondary.end());
    }
    return output;
}
inline Rect rotated(const Box& box,int turn)
{
    Rect out{10,10,-10,-10};
    for (double x:{box[0],box[3]}) for (double y:{box[1],box[4]})
    {
        const auto p=Lamp::Detail::rotate(x,y,turn);
        for (std::size_t k=0;k<2;++k) {out[k]=std::min(out[k],p[k]);out[k+2]=std::max(out[k+2],p[k]);}
    }
    return out;
}
}
inline bool matchesFrame(const Packet& p,const Snapshot& frame)
{
    if (p.asset_id!=ASSET || p.manifest_sha256!=MANIFEST_SHA || p.gltf_sha256!=GLTF_SHA || p.buffer_sha256!=BUFFER_SHA ||
        p.street_sha256!=Lamp::STREET_SHA || p.lamp_binding_sha256!=LAMP_BINDING_SHA || p.instances.size()!=REPLACEMENTS ||
        p.fallbacks.size()!=Lamp::PLACEMENTS || !Mass::matchesFrame(p.binding,frame)) return false;
    for (std::size_t i=0;i<PARTS;++i)
    {
        const auto& part=p.parts[i];const auto& m=part.primary;
        if (part.name!=NAMES[i] || m.material_index!=MATERIAL_ORDER[i] || m.alpha!=AlphaMode::Opaque || !m.double_sided ||
            m.positions.size()!=VCOUNTS[i] || m.normals.size()!=VCOUNTS[i] || m.uv.size()!=VCOUNTS[i] || m.indices.size()!=3*TCOUNTS[i] ||
            part.uv_secondary.size()!=(i==8?VCOUNTS[i]:0)) return false;
    }
    return true;
}
// Caller supplies exact approved labels and already typed source. Revalidate
// previous lamp geometry and placements; compare all original/new footprint
// variants. Terrain, path/building/exclusion gaps remain declared metadata;
// no RAW source proof, seat interaction, collision, GL or IO.
inline std::optional<Packet> project(const Geometry& asset,const Lamp::StreetParent& parent,const Lamp::Geometry& lamp_asset,
    const Lamp::Binding& lamp_source,const Binding& b,const ExpectedPins& pins,const Snapshot& frame)
{
    if (pins.manifest!=MANIFEST_SHA || pins.street!=Lamp::STREET_SHA || pins.lamp_binding!=LAMP_BINDING_SHA || pins.lamp_manifest!=Lamp::MANIFEST_SHA ||
        b.schema_version!=1 || b.classification!="licensed-street-seating-visual-source-replacements" || b.world_id!=Mass::WORLD || b.tile_id!=Mass::TILE ||
        b.coordinate_system!="FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP" || b.source_asset_manifest_path!=MANIFEST_PATH || b.replacement_asset_id!=ASSET ||
        b.source_scope!="Visual authoring only; original bench assets and IDs retained as fallback, no runtime substitution, collisions, or usable seat interaction; original yaw preserved and source front oriented toward local +Y." ||
        b.source_asset_manifest_sha256!=pins.manifest || b.source_lamp_binding_sha256!=pins.lamp_binding || b.source_street_sha256!=pins.street ||
        b.source_mass_sha256!=Fac::MASS_SHA || b.source_details_sha256!=Fac::DETAILS_SHA || b.source_promenades_sha256!=Fac::PROMENADE_SHA ||
        b.source_inventory_sha256!=Fac::INVENTORY_SHA || b.terrain_sha256!=Fac::TERRAIN_SHA || parent.source_mass_sha256!=b.source_mass_sha256 ||
        parent.source_details_sha256!=b.source_details_sha256 || parent.source_promenades_sha256!=b.source_promenades_sha256 ||
        parent.source_inventory_sha256!=b.source_inventory_sha256 || parent.terrain_sha256!=b.terrain_sha256 ||
        b.source_to_local_enu_transform_row_major!=ENU_MATRIX || b.scale!=1 || b.authoring_scale_xyz!=GlobalPosition{1,1,1} ||
        b.geometry_vertex_count!=VERTICES || b.geometry_triangle_count!=TRIANGLES || b.replacement_count!=REPLACEMENTS || b.replacements.size()!=REPLACEMENTS ||
        b.preserved_other_instance_count!=Lamp::PLACEMENTS-REPLACEMENTS || b.expanded_vertex_count!=VERTICES*REPLACEMENTS ||
        b.expanded_triangle_count!=TRIANGLES*REPLACEMENTS || b.pair_variant_comparisons!=PAIR_COMPARISONS) return std::nullopt;
    auto prior=Lamp::project(lamp_asset,parent,lamp_source,pins.lamp_manifest,pins.street,frame);
    if (!prior || !Lamp::matchesFrame(*prior,frame)) return std::nullopt;
    Packet out{std::move(prior->binding),std::string(ASSET),std::string(MANIFEST_SHA),std::string(GLTF_SHA),std::string(BUFFER_SHA),
        std::string(Lamp::STREET_SHA),std::string(LAMP_BINDING_SHA),{},std::move(prior->fallbacks),{}};
    out.instances.reserve(REPLACEMENTS);
    std::array<std::array<Rect,2>,Lamp::PLACEMENTS> global{},render{};
    std::array<std::size_t,Lamp::PLACEMENTS> counts{};
    for (std::size_t i=0;i<Lamp::PLACEMENTS;++i)
    {
        const auto& p=parent.instances[i];global[i][0]=p.bounds;counts[i]=1;
        const auto lo=ForMeWorldCoordinates::toRenderLocal({p.bounds[0],p.bounds[1],p.origin[2]},frame.origin.render_origin);
        const auto hi=ForMeWorldCoordinates::toRenderLocal({p.bounds[2],p.bounds[3],p.origin[2]},frame.origin.render_origin);
        if (!lo || !hi || (*lo)[0]>=(*hi)[0] || (*lo)[1]>=(*hi)[1]) return std::nullopt;
        render[i][0]={(*lo)[0],(*lo)[1],(*hi)[0],(*hi)[1]};
        if (p.asset_id==Lamp::FALLBACK)
        {
            const auto it=std::find_if(prior->instances.begin(),prior->instances.end(),[&](const auto& q){return q.id==p.id;});
            if (it==prior->instances.end()) return std::nullopt;
            global[i][1]=it->global_bounds;render[i][1]=it->render_bounds;counts[i]=2;
        }
    }
    for (std::size_t i=0;i<REPLACEMENTS;++i)
    {
        const auto& q=b.replacements[i];
        if (i && b.replacements[i-1].id>=q.id) return std::nullopt;
        const auto it=std::find_if(parent.instances.begin(),parent.instances.end(),[&](const auto& p){return p.id==q.id;});
        if (it==parent.instances.end() || it->asset_id!=FALLBACK || q.fallback_asset_id!=FALLBACK || q.replacement_asset_id!=ASSET ||
            q.source_piece_id!=it->source_piece_id || q.quarter_turns_ccw!=it->quarter_turns_ccw || q.fallback_origin!=it->origin ||
            !Lamp::Detail::finite(q.replacement_origin) || q.replacement_origin[0]!=it->origin[0] || q.replacement_origin[1]!=it->origin[1] ||
            !std::isfinite(q.terrain_min) || !std::isfinite(q.terrain_max) || !std::isfinite(q.ground_anchor_delta) || q.terrain_min<0 ||
            q.terrain_max<q.terrain_min || q.terrain_max>1200 || q.terrain_max-q.terrain_min>.22 || q.replacement_origin[2]!=q.terrain_min ||
            q.ground_anchor_delta!=q.replacement_origin[2]-it->origin[2] || std::abs(q.ground_anchor_delta)>.22 || q.terrain_min+LOCAL[5]>1200 ||
            q.terrain_grid_intersections<4 || q.terrain_grid_intersections>11000 || !std::isfinite(q.path_clearance) || q.path_clearance<.8-1e-9 ||
            !std::isfinite(q.building_clearance) || q.building_clearance<1 || !std::isfinite(q.draft_exclusion_clearance) || q.draft_exclusion_clearance<1) return std::nullopt;
        const auto old=Detail::rotated(FALLBACK_LOCAL,q.quarter_turns_ccw),offset=Detail::rotated(LOCAL,q.quarter_turns_ccw);
        const Rect old_bounds{it->origin[0]+old[0],it->origin[1]+old[1],it->origin[0]+old[2],it->origin[1]+old[3]};
        const Rect box{q.replacement_origin[0]+offset[0],q.replacement_origin[1]+offset[1],q.replacement_origin[0]+offset[2],q.replacement_origin[1]+offset[3]};
        if (it->bounds!=old_bounds || q.replacement_bounds!=box || !Lamp::Detail::interior(box) ||
            !(old_bounds[0]<=box[0] && old_bounds[1]<=box[1] && box[2]<=old_bounds[2] && box[3]<=old_bounds[3])) return std::nullopt;
        const auto local=ForMeWorldCoordinates::toRenderLocal(q.replacement_origin,frame.origin.render_origin);
        if (!local) return std::nullopt;
        const float x0=(*local)[0]+static_cast<float>(offset[0]),y0=(*local)[1]+static_cast<float>(offset[1]),
            x1=(*local)[0]+static_cast<float>(offset[2]),y1=(*local)[1]+static_cast<float>(offset[3]),z1=(*local)[2]+static_cast<float>(LOCAL[5]);
        if (!std::isfinite(x0) || !std::isfinite(y0) || !std::isfinite(x1) || !std::isfinite(y1) || !std::isfinite(z1) ||
            x0>=x1 || y0>=y1 || (*local)[2]>=z1) return std::nullopt;
        const Rect actual{x0,y0,x1,y1};const auto j=static_cast<std::size_t>(it-parent.instances.begin());
        global[j][1]=box;render[j][1]=actual;counts[j]=2;
        out.instances.push_back({std::string(q.id),std::string(q.source_piece_id),q.replacement_origin,*local,q.quarter_turns_ccw,box,actual});
    }
    std::size_t comparisons=0;double minimum=std::numeric_limits<double>::infinity();
    for (std::size_t i=0;i<Lamp::PLACEMENTS;++i) for (std::size_t j=0;j<i;++j)
        for (std::size_t a=0;a<counts[i];++a) for (std::size_t c=0;c<counts[j];++c)
        {
            ++comparisons;minimum=std::min(minimum,Lamp::Detail::clearance(global[i][a],global[j][c]));
            if (!(Lamp::Detail::clearance(render[i][a],render[j][c])>0)) return std::nullopt;
        }
    if (comparisons!=PAIR_COMPARISONS || minimum<.5 || !Lamp::Detail::close(minimum,b.minimum_all_variant_pair_clearance)) return std::nullopt;
    auto parts=Detail::meshes(asset,pins.manifest);
    if (!parts) return std::nullopt;
    out.parts=std::move(*parts);
    if (!matchesFrame(out,frame)) return std::nullopt;
    return out;
}
}

/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldlicensedfacade.h"

namespace ForMeWorldLicensedEntrance
{
namespace Fac=ForMeWorldLicensedFacade;
namespace Lamp=ForMeWorldLicensedLamp;
namespace Mass=ForMeWorldCityProjection;
namespace Details=ForMeWorldCityDetails;
using Mass::GlobalPosition;
using Mass::RenderPosition;
using Mass::Snapshot;
using Lamp::Box;
using Lamp::UV;
using Lamp::Mesh;
using Lamp::Primitive;
using Lamp::AlphaMode;
constexpr std::string_view ASSET="FORME-ENTRANCE-POLYHAVEN-URBAN-SUBSET-01";
constexpr std::string_view MANIFEST_PATH="source-assets/props/polyhaven/urban_entrances/asset.manifest.json";
constexpr std::string_view MANIFEST_SHA="c041f13ee11aea88bc5bf4d83c4f2f1591820975bca3eb67e187a641e41767a9";
constexpr std::string_view GLTF_SHA="1a00d188e73416138fbce4e98875b84ce583a25b27737eeaca6088ad8b094ab3";
constexpr std::string_view BUFFER_SHA="fc763acdbd6272e0bc5e2da8f6ca2f2e9a9c9e11fc7831b8ed706978c47c1efb";
constexpr std::string_view PRIOR_PATH="source-assets/props/central-city-T0403-licensed-facade-binding.json";
constexpr std::string_view PRIOR_SHA="872755c8f16cef57ace35009a5ecaf5c0521c178885e80fe772580c328cf4b05";
constexpr std::string_view SHARED_TEXTURE_MANIFEST="../urban_facade_subset/asset.manifest.json";
constexpr std::string_view PREFIX="FORME-ENTRANCE-T0403-";
constexpr std::array<std::string_view,2> MODULE_IDS{"FORME-ENTRANCE-URBAN-GLAZED-01","FORME-ENTRANCE-URBAN-SOLID-01"};
constexpr std::size_t PRIMITIVES=5,INSTANCES=6,VERTICES=6460,TRIANGLES=8934,FALLBACKS=5;
constexpr std::array<std::size_t,PRIMITIVES> VCOUNTS{1778,1758,16,1904,1004},TCOUNTS{3264,1352,8,3520,790},MATERIAL_ORDER{2,0,1,2,0};
// Binary32 source extrema widened exactly; hexadecimal avoids decimal ULP drift.
constexpr std::array<Box,PRIMITIVES> BOUNDS{{
    {-0x1.800004p+1,-0x1.777a6p-25,0,0,0,0x1.800004p+1},
    {-0x1.1eb86ap+1,-0x1.9999ap-3,0,-0x1.851e56p-1,0x1.eb852p-3,0x1.67ae12p+1},
    {-0x1.ec451cp+0,0x1.28f5ep-3,0x1.192946p+1,-0x1.13bafcp+0,0x1.28f5ep-3,0x1.280e14p+1},
    {-0x1.800004p+1,0,0,0,0,0x1.800004p+1},
    {-0x1.07ae14p+1,-0x1.eb84e8p-6,0x1p-20,-0x1.e147a4p-1,0x1.9999b2p-3,0x1.2147b4p+1}}};
constexpr std::array<Box,2> LOCAL{{
    {-0x1.800004p+1,-0x1.9999ap-3,0,0,0x1.eb852p-3,0x1.800004p+1},
    {-0x1.800004p+1,-0x1.eb84e8p-6,0,0,0x1.9999b2p-3,0x1.800004p+1}}};
constexpr double STANDOFF=.39;
struct Geometry
{
    std::string_view asset_id,license,manifest_sha256,gltf_sha256,buffer_sha256,shared_texture_asset_path,shared_texture_asset_manifest_sha256;
    std::span<const Primitive> primitives; // module0 indices 0..2; module1 indices3..4, +Y up
};
struct ExpectedPins
{
    std::string_view manifest,prior_facade_binding;
    Fac::ExpectedPins facade;
};
struct Placement
{
    std::string_view instance_id,parent_instance_id,fallback_mass_asset_id,module_asset_id,anchor_face;
    int quarter_turns_ccw;
    GlobalPosition origin;
    Box world_bounds;
    double terrain_min,terrain_max;
    std::size_t terrain_grid_intersections;
    std::span<const std::string_view> projected_fallback_component_ids;
    double expanded_building_clearance,promenade_clearance,street_furniture_clearance,draft_exclusion_clearance;
};
struct Binding
{
    int schema_version;
    std::string_view classification,world_id,tile_id,coordinate_system,source_asset_manifest_path,source_prior_facade_binding_path,source_scope;
    std::string_view source_asset_manifest_sha256,source_prior_facade_binding_sha256,source_mass_sha256,source_details_sha256,
        source_promenades_sha256,source_street_sha256,terrain_sha256;
    double scale,wall_plane_standoff_m;
    std::size_t instance_count,expanded_vertex_count,expanded_triangle_count;
    std::span<const Placement> instances;
};
struct Instance
{
    std::string id,parent_instance_id,fallback_mass_asset_id,anchor_face;
    std::size_t module_index;
    int quarter_turns_ccw;
    GlobalPosition global_origin;
    RenderPosition render_origin; // translation only; no F32 vertex bake
    Box global_bounds,render_bounds;
    std::vector<std::string> projected_fallback_ids;
};
struct Packet
{
    Mass::Packet binding;
    std::string asset_id,manifest_sha256,gltf_sha256,buffer_sha256,shared_texture_manifest_sha256,prior_facade_binding_sha256,
        mass_sha256,details_sha256,promenade_sha256,street_sha256;
    std::array<Mesh,PRIMITIVES> meshes;
    std::vector<Instance> instances;
    static constexpr bool runtimeReady() { return false; }
};
namespace Detail
{
inline std::optional<std::array<Mesh,PRIMITIVES>> meshes(const Geometry& source,std::string_view expected_manifest_digest)
{
    if (source.asset_id!=ASSET || source.license!="CC0-1.0" || expected_manifest_digest!=MANIFEST_SHA ||
        source.manifest_sha256!=expected_manifest_digest || source.gltf_sha256!=GLTF_SHA || source.buffer_sha256!=BUFFER_SHA ||
        source.shared_texture_asset_path!=SHARED_TEXTURE_MANIFEST || source.shared_texture_asset_manifest_sha256!=Fac::MANIFEST_SHA ||
        source.primitives.size()!=PRIMITIVES) return std::nullopt;
    std::array<Mesh,PRIMITIVES> output{};
    for (std::size_t i=0;i<PRIMITIVES;++i)
    {
        const auto& p=source.primitives[i];auto& m=output[i];const auto material=MATERIAL_ORDER[i];
        if (p.material_index!=material || p.alpha!=(material==1?AlphaMode::Blend:AlphaMode::Opaque) || !p.double_sided ||
            p.positions.size()!=VCOUNTS[i] || p.normals.size()!=VCOUNTS[i] || p.uv.size()!=VCOUNTS[i] || p.indices.size()!=3*TCOUNTS[i]) return std::nullopt;
        m.material_index=material;m.alpha=p.alpha;m.double_sided=p.double_sided;m.positions.reserve(VCOUNTS[i]);m.normals.reserve(VCOUNTS[i]);
        Box bounds{10,10,10,-10,-10,-10};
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
            for (float uv:p.uv[j]) if (!std::isfinite(uv) || uv<-0x1p-23f || uv>1+0x1p-23f) return std::nullopt;
            m.positions.push_back(v);m.normals.push_back(n);
        }
        if (bounds!=BOUNDS[i]) return std::nullopt;
        m.uv.assign(p.uv.begin(),p.uv.end());m.indices.assign(p.indices.begin(),p.indices.end());
        for (std::size_t j=0;j<m.indices.size();j+=3) if (!Lamp::Detail::triangle(m,j)) return std::nullopt;
    }
    return output;
}
inline Box rotated(const Box& b,int turn)
{
    Box out{10,10,b[2],-10,-10,b[5]};
    for (double x:{b[0],b[3]}) for (double y:{b[1],b[4]})
    {
        const auto p=Lamp::Detail::rotate(x,y,turn);
        for (std::size_t k=0;k<2;++k) {out[k]=std::min(out[k],p[k]);out[k+3]=std::max(out[k+3],p[k]);}
    }
    return out;
}
}
inline bool matchesFrame(const Packet& p,const Snapshot& frame)
{
    if (p.asset_id!=ASSET || p.manifest_sha256!=MANIFEST_SHA || p.gltf_sha256!=GLTF_SHA || p.buffer_sha256!=BUFFER_SHA ||
        p.shared_texture_manifest_sha256!=Fac::MANIFEST_SHA || p.prior_facade_binding_sha256!=PRIOR_SHA || p.mass_sha256!=Fac::MASS_SHA ||
        p.details_sha256!=Fac::DETAILS_SHA || p.promenade_sha256!=Fac::PROMENADE_SHA || p.street_sha256!=Fac::STREET_SHA ||
        p.instances.size()!=INSTANCES || !Mass::matchesFrame(p.binding,frame)) return false;
    std::size_t fallback_count=0;
    for (std::size_t i=0;i<INSTANCES;++i)
    {
        const auto& q=p.instances[i];const auto module=i%2;
        if (q.module_index!=module || q.quarter_turns_ccw!=(module?3:1) || q.anchor_face!=(module?"west":"east") ||
            q.projected_fallback_ids.size()>FALLBACKS-fallback_count) return false;
        fallback_count+=q.projected_fallback_ids.size();
    }
    if (fallback_count!=FALLBACKS) return false;
    for (std::size_t i=0;i<PRIMITIVES;++i)
    {
        const auto& m=p.meshes[i];const auto material=MATERIAL_ORDER[i];
        if (m.material_index!=material || m.alpha!=(material==1?AlphaMode::Blend:AlphaMode::Opaque) || !m.double_sided ||
            m.positions.size()!=VCOUNTS[i] || m.normals.size()!=VCOUNTS[i] || m.uv.size()!=VCOUNTS[i] || m.indices.size()!=3*TCOUNTS[i]) return false;
    }
    return true;
}
// All typed inputs explicit. Revalidate the earlier source facade module and
// its original 27 bays; expected digest labels are not raw-byte provenance.
// Terrain anchor and promenade/street/exclusion gaps remain source metadata;
// no raw height validation, collision, usable door/cutout, or room/GL claim.
inline std::optional<Packet> project(const Geometry& asset,const Mass::City& mass,const Details::Source& details,
    const Fac::Geometry& prior_asset,const Fac::Binding& prior_source,const Binding& b,const ExpectedPins& pins,const Snapshot& frame)
{
    if (pins.manifest!=MANIFEST_SHA || pins.prior_facade_binding!=PRIOR_SHA || b.schema_version!=1 ||
        b.classification!="licensed-static-entrance-source-visual-replacements" || b.world_id!=Mass::WORLD || b.tile_id!=Mass::TILE ||
        b.coordinate_system!="FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP" || b.source_asset_manifest_path!=MANIFEST_PATH ||
        b.source_prior_facade_binding_path!=PRIOR_PATH || b.source_scope!="visual-only static entrance facades outside original mass, preserve fallback; not usable doors, ground paths, openings, interiors, collision, runtime or LOD" ||
        b.source_asset_manifest_sha256!=pins.manifest || b.source_prior_facade_binding_sha256!=pins.prior_facade_binding ||
        b.source_mass_sha256!=pins.facade.mass || b.source_details_sha256!=pins.facade.details || b.source_promenades_sha256!=pins.facade.promenade ||
        b.source_street_sha256!=pins.facade.street || b.terrain_sha256!=Fac::TERRAIN_SHA || mass.terrain_sha256!=b.terrain_sha256 || details.terrain_sha256!=b.terrain_sha256 ||
        b.scale!=1 || b.wall_plane_standoff_m!=STANDOFF || b.instance_count!=INSTANCES || b.instances.size()!=INSTANCES ||
        b.expanded_vertex_count!=19380 || b.expanded_triangle_count!=26802) return std::nullopt;
    const auto prior=Fac::project(prior_asset,mass,details,prior_source,pins.facade,frame);
    if (!prior || !Fac::matchesFrame(*prior,frame)) return std::nullopt;
    Packet out{{frame.identity,frame.origin.attachment,frame.origin.frame_sequence,frame.origin.origin_generation,
        frame.origin.render_origin,std::string(Mass::TILE),Mass::BOUNDS,{}},std::string(ASSET),std::string(MANIFEST_SHA),std::string(GLTF_SHA),
        std::string(BUFFER_SHA),std::string(Fac::MANIFEST_SHA),std::string(PRIOR_SHA),std::string(Fac::MASS_SHA),std::string(Fac::DETAILS_SHA),
        std::string(Fac::PROMENADE_SHA),std::string(Fac::STREET_SHA),{},{}};
    out.instances.reserve(INSTANCES);
    std::size_t fallback_count=0,total_vertices=0,total_triangles=0;
    for (std::size_t g=0;g<Fac::TARGETS.size();++g)
    {
        const auto key=Fac::TARGETS[g];
        const auto mb=std::find_if(mass.buildings.begin(),mass.buildings.end(),[&](const auto& x){return x.key==key;});
        const auto db=std::find_if(details.buildings.begin(),details.buildings.end(),[&](const auto& x){return x.key==key;});
        if (mb==mass.buildings.end() || db==details.buildings.end() || mb->use!="residential" || db->use!=mb->use) return std::nullopt;
        const auto& p=mb->bounds_xy_m;const double cy=(p[1]+p[3])/2;
        for (std::size_t module=0;module<2;++module)
        {
            const auto& q=b.instances[2*g+module];const auto& local_bounds=LOCAL[module];const int turn=module?3:1;
            const std::string_view face=module?"west":"east";
            const std::string id=std::string(PREFIX)+std::string(key)+(module?"-WEST":"-EAST");
            if (q.instance_id!=id || q.parent_instance_id!=mb->instance_id || q.fallback_mass_asset_id!=mb->asset_id || q.module_asset_id!=MODULE_IDS[module] ||
                q.anchor_face!=face || q.quarter_turns_ccw!=turn || !std::isfinite(q.terrain_min) || !std::isfinite(q.terrain_max) ||
                q.terrain_min<0 || q.terrain_max<q.terrain_min || q.terrain_max>1200 || q.terrain_max-q.terrain_min>.25 ||
                q.terrain_grid_intersections<4 || q.terrain_grid_intersections>11000 || q.projected_fallback_component_ids.size()>FALLBACKS-fallback_count ||
                !std::isfinite(q.promenade_clearance) || q.promenade_clearance<.015 || !std::isfinite(q.street_furniture_clearance) || q.street_furniture_clearance<.015 ||
                !std::isfinite(q.draft_exclusion_clearance) || q.draft_exclusion_clearance<.015) return std::nullopt;
            const double mid=(local_bounds[0]+local_bounds[3])/2;
            const GlobalPosition origin{module?p[0]-STANDOFF:p[2]+STANDOFF,cy-(module?-mid:mid),q.terrain_max-local_bounds[2]+.03};
            if (q.origin!=origin) return std::nullopt;
            const Box offset=Detail::rotated(local_bounds,turn);
            Box box{};for (std::size_t k=0;k<6;++k) box[k]=offset[k]+origin[k%3];
            if (q.world_bounds!=box || !Details::Detail::validBox(box) || !Lamp::Detail::interior(Details::Detail::xy(box)) ||
                !(mb->base_z_m<=box[2] && box[5]<mb->roof_z_m-1 && p[1]+2<box[1] && box[4]<p[3]-2)) return std::nullopt;
            double gap=std::numeric_limits<double>::infinity();
            for (const auto& other:details.buildings) gap=std::min(gap,Lamp::Detail::clearance(Details::Detail::xy(box),other.expanded_bounds));
            if (gap<.015 || !Lamp::Detail::close(q.expanded_building_clearance,gap)) return std::nullopt;
            for (const auto& other:prior->instances) if (Fac::Detail::overlap(box,other.global_bounds)) return std::nullopt;
            for (const auto& other:out.instances) if (Fac::Detail::overlap(box,other.global_bounds)) return std::nullopt;
            std::set<std::string_view> fallback;
            for (const auto& c:db->components)
                if (c.kind=="facade-panel" && c.anchor_face==face && std::min(box[4],c.bounds[4])>std::max(box[1],c.bounds[1]) &&
                    std::min(box[5],c.bounds[5])>std::max(box[2],c.bounds[2])) fallback.insert(c.id);
            if (!Fac::Detail::sameIds(q.projected_fallback_component_ids,fallback)) return std::nullopt;
            fallback_count+=fallback.size();
            const auto local=ForMeWorldCoordinates::toRenderLocal(origin,frame.origin.render_origin);
            if (!local) return std::nullopt;
            Box render{};for (std::size_t k=0;k<6;++k) render[k]=(*local)[k%3]+static_cast<float>(offset[k]);
            if (!Details::Detail::validBox(render)) return std::nullopt;
            // Prior source revalidated all parent expanded bounds in this frame.
            // Narrow the same extents for positive translated entrance gap;
            // no F32 baking or renderer seam proof.
            for (const auto& other:details.buildings)
            {
                Mass::Rect r{};for (std::size_t k=0;k<4;++k) r[k]=static_cast<float>(other.expanded_bounds[k]-frame.origin.render_origin[k%2]);
                if (!Mass::Detail::separated(Details::Detail::xy(render),r)) return std::nullopt;
            }
            out.instances.push_back({id,std::string(q.parent_instance_id),std::string(q.fallback_mass_asset_id),std::string(face),module,turn,
                origin,*local,box,render,Fac::Detail::own(q.projected_fallback_component_ids)});
            for (std::size_t k=module?3:0;k<(module?5u:3u);++k) {total_vertices+=VCOUNTS[k];total_triangles+=TCOUNTS[k];}
        }
    }
    if (fallback_count!=FALLBACKS || total_vertices!=b.expanded_vertex_count || total_triangles!=b.expanded_triangle_count) return std::nullopt;
    auto meshes=Detail::meshes(asset,pins.manifest);
    if (!meshes) return std::nullopt;
    out.meshes=std::move(*meshes);
    if (!matchesFrame(out,frame)) return std::nullopt;
    return out;
}
}

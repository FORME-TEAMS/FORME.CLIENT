/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldlicensedlamp.h"
#include "formeworldcitydetails.h"

namespace ForMeWorldLicensedFacade
{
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
constexpr std::string_view ASSET="FORME-FACADE-POLYHAVEN-URBAN-SUBSET-01";
constexpr std::string_view MANIFEST_PATH="source-assets/props/polyhaven/urban_facade_subset/asset.manifest.json";
constexpr std::string_view MANIFEST_SHA="da6321e914674419df9f30c5fc0966e81b92acc3b808a1e94ef6f4e28bb4b8f8";
constexpr std::string_view GLTF_SHA="24a8d680747b74015bb512f2e90a9f104f219dded31e4222cb07a3b922f5c238";
constexpr std::string_view BUFFER_SHA="d0a145e0ebd767104905d4b553110a4da195267c87ae76f9d84a942b26641f4d";
constexpr std::string_view MASS_SHA="e31f2ad3da8330dcd5e71b7ccf19f5f535ecd47b1ed070e5aee21f407ff40f09";
constexpr std::string_view DETAILS_SHA="6150a00ff52422ed3394a423d5527d05a6e3ff62cabeb1b3576ac9b69f13ac57";
constexpr std::string_view PROMENADE_SHA="5ce8f5a8b2748e2526b3ff97e9042c328e0b2bc6efa52d954dcde001ed99518a";
constexpr std::string_view STREET_SHA=Lamp::STREET_SHA;
constexpr std::string_view INVENTORY_SHA="9fb49d1956669e107ab6cc8051b788511e0679f044be370f3c330d128be06be0";
constexpr std::string_view TERRAIN_SHA="05ad12895a227d52bbc0085ddf83488bd3da9365bf94aefb54daba2dcfb53e34";
constexpr std::string_view PREFIX="FORME-FACADE-T0403-";
constexpr std::array<std::string_view,2> MODULE_IDS{"FORME-FACADE-URBAN-SMALL-01","FORME-FACADE-URBAN-DOUBLE-01"};
constexpr std::array<std::string_view,3> TARGETS{"B01","B03","B07"};
constexpr std::size_t PRIMITIVES=6,BAYS=27,SECTIONS=3,FALLBACKS=21,VERTICES=7432,TRIANGLES=9261;
constexpr std::array<std::size_t,PRIMITIVES> VCOUNTS{2036,1212,28,1676,2424,56},TCOUNTS{3776,833,14,2944,1666,28};
constexpr std::array<std::size_t,3> MATERIAL_ORDER{2,0,1};
constexpr Box LOCAL{-3.000000476837158,-0.1500074714422226,-3.427267074584961e-07,0.0,0.24000000953674316,3.000000476837158};
constexpr double WIDTH=LOCAL[3]-LOCAL[0],HEIGHT=LOCAL[5]-LOCAL[2],STANDOFF=.39,EPS=1e-9;
constexpr std::array<Box,PRIMITIVES> BOUNDS{{
    {-3.000000476837158,0,0,0,0,3.000000476837158},
    {-2.060009479522705,-0.1500074714422226,-3.427267074584961e-07,-0.9399904012680054,0.24000000953674316,2.299999475479126},
    {-1.820000171661377,0.08440019190311432,0.5677520632743835,-1.179999828338623,0.1344001144170761,2.0274810791015625},
    {-3.000000476837158,0,0,0,0,3.000000476837158},
    {-2.810009479522705,-0.1500074714422226,-3.427267074584961e-07,-0.18999040126800537,0.24000000953674316,2.299999475479126},
    {-2.570000171661377,0.08440019190311432,0.5677520632743835,-0.42999982833862305,0.1344001144170761,2.0274810791015625}}};
struct Geometry
{
    std::string_view asset_id,license,manifest_sha256,gltf_sha256,buffer_sha256;
    std::span<const Primitive> primitives; // exactly 3 per module, original glTF +Y up
};
struct ExpectedPins
{
    std::string_view manifest,mass,details,promenade,street;
};
struct Section
{
    std::string_view parent_key,parent_instance_id,fallback_mass_asset_id,anchor_face;
    std::span<const std::string_view> replacement_bay_ids,projected_fallback_visual_component_ids;
};
struct Bay
{
    std::string_view bay_id,parent_instance_id,module_asset_id,anchor_face;
    std::size_t row,column;
    GlobalPosition origin;
    int quarter_turns_ccw;
    Box world_bounds;
    std::span<const std::string_view> projected_fallback_component_ids;
    double expanded_building_clearance,promenade_clearance,street_furniture_clearance,draft_exclusion_clearance;
};
struct Binding
{
    int schema_version;
    std::string_view classification,world_id,tile_id,coordinate_system,source_asset_manifest_path,source_scope;
    std::string_view source_asset_manifest_sha256,source_mass_sha256,source_details_sha256,source_promenades_sha256,
        source_street_sha256,source_inventory_sha256,terrain_sha256;
    std::array<std::array<int,3>,3> source_to_local_enu_transform_row_major;
    double scale,wall_plane_standoff_m,bay_width_m,bay_height_m;
    std::size_t section_count,bay_count,expanded_vertex_count,expanded_triangle_count,projected_fallback_component_count;
    std::span<const Section> sections;
    std::span<const Bay> bays;
};
struct Instance
{
    std::string id,parent_instance_id;
    std::size_t module_index,row,column;
    GlobalPosition global_origin;
    RenderPosition render_origin; // translation only; no F32 vertex bake
    Box global_bounds,render_bounds;
    std::vector<std::string> projected_fallback_ids;
};
struct SectionMeta
{
    std::string parent_key,parent_instance_id,fallback_mass_asset_id;
    std::vector<std::string> replacement_bay_ids,projected_fallback_ids;
};
struct Packet
{
    Mass::Packet binding; // frame identity only
    std::string asset_id,manifest_sha256,gltf_sha256,buffer_sha256,mass_sha256,details_sha256,promenade_sha256,street_sha256;
    std::array<Mesh,PRIMITIVES> meshes; // reusable local ENU, module i uses [3*i,3*i+3)
    std::vector<Instance> instances;
    std::vector<SectionMeta> sections; // original fallback references retained, no activation
    static constexpr bool runtimeReady() { return false; }
};
namespace Detail
{
inline std::optional<std::array<Mesh,PRIMITIVES>> meshes(const Geometry& source,std::string_view expected_manifest_digest)
{
    if (source.asset_id!=ASSET || source.license!="CC0-1.0" || expected_manifest_digest!=MANIFEST_SHA ||
        source.manifest_sha256!=expected_manifest_digest || source.gltf_sha256!=GLTF_SHA || source.buffer_sha256!=BUFFER_SHA ||
        source.primitives.size()!=PRIMITIVES) return std::nullopt;
    std::array<Mesh,PRIMITIVES> output{};
    for (std::size_t i=0;i<PRIMITIVES;++i)
    {
        const auto& p=source.primitives[i];auto& m=output[i];const auto material=MATERIAL_ORDER[i%3];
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
            for (float uv:p.uv[j]) if (!std::isfinite(uv) || uv<-1.1920928955078125e-07f || uv>1) return std::nullopt;
            m.positions.push_back(v);m.normals.push_back(n);
        }
        if (bounds!=BOUNDS[i]) return std::nullopt;
        m.uv.assign(p.uv.begin(),p.uv.end());m.indices.assign(p.indices.begin(),p.indices.end());
        for (std::size_t j=0;j<m.indices.size();j+=3) if (!Lamp::Detail::triangle(m,j)) return std::nullopt;
    }
    return output;
}
inline bool overlap(const Box& a,const Box& b)
{
    for (std::size_t k=0;k<3;++k) if (std::min(a[k+3],b[k+3])-std::max(a[k],b[k])<=EPS) return false;
    return true;
}
inline bool sameIds(std::span<const std::string_view> given,const std::set<std::string_view>& expected)
{
    return given.size()==expected.size() && std::equal(given.begin(),given.end(),expected.begin());
}
inline std::vector<std::string> own(std::span<const std::string_view> ids)
{
    std::vector<std::string> result;result.reserve(ids.size());for (auto id:ids) result.emplace_back(id);return result;
}
}
inline bool matchesFrame(const Packet& p,const Snapshot& frame)
{
    if (p.asset_id!=ASSET || p.manifest_sha256!=MANIFEST_SHA || p.gltf_sha256!=GLTF_SHA || p.buffer_sha256!=BUFFER_SHA ||
        p.mass_sha256!=MASS_SHA || p.details_sha256!=DETAILS_SHA || p.promenade_sha256!=PROMENADE_SHA || p.street_sha256!=STREET_SHA ||
        p.instances.size()!=BAYS || p.sections.size()!=SECTIONS || !Mass::matchesFrame(p.binding,frame)) return false;
    std::size_t fallbacks=0;
    for (const auto& s:p.sections)
    {
        if (s.replacement_bay_ids.size()!=9 || s.projected_fallback_ids.size()>FALLBACKS-fallbacks) return false;
        fallbacks+=s.projected_fallback_ids.size();
    }
    if (fallbacks!=FALLBACKS) return false;
    for (std::size_t i=0;i<PRIMITIVES;++i)
    {
        const auto& m=p.meshes[i];const auto material=MATERIAL_ORDER[i%3];
        if (m.material_index!=material || m.alpha!=(material==1?AlphaMode::Blend:AlphaMode::Opaque) || !m.double_sided ||
            m.positions.size()!=VCOUNTS[i] || m.normals.size()!=VCOUNTS[i] || m.uv.size()!=VCOUNTS[i] || m.indices.size()!=3*TCOUNTS[i]) return false;
    }
    return true;
}
// All typed inputs explicit; approved digest labels do not prove bytes or
// source provenance. Promenade/street/exclusion gaps remain source metadata;
// only parent mass/detail clearance and bay/fallback geometry are rechecked.
// Local reused mesh never bakes translated F32 vertices; no seam, collision,
// aperture, room, renderer, material activation or IO claim.
inline std::optional<Packet> project(const Geometry& asset,const Mass::City& mass,const Details::Source& details,const Binding& b,
    const ExpectedPins& pins,const Snapshot& frame)
{
    if (pins.manifest!=MANIFEST_SHA || pins.mass!=MASS_SHA || pins.details!=DETAILS_SHA || pins.promenade!=PROMENADE_SHA || pins.street!=STREET_SHA ||
        b.schema_version!=1 || b.classification!="licensed-facade-source-visual-replacement-sections" || b.world_id!=Mass::WORLD || b.tile_id!=Mass::TILE ||
        b.coordinate_system!="FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP" || b.source_asset_manifest_path!=MANIFEST_PATH ||
        b.source_scope!="source-only visual replacement candidates; do not activate projected old decorative fallback simultaneously; original mass/visual geometry unchanged; no aperture, room or runtime claim" ||
        b.source_asset_manifest_sha256!=pins.manifest || b.source_mass_sha256!=pins.mass || b.source_details_sha256!=pins.details ||
        b.source_promenades_sha256!=pins.promenade || b.source_street_sha256!=pins.street || b.source_inventory_sha256!=INVENTORY_SHA || b.terrain_sha256!=TERRAIN_SHA ||
        mass.source_inventory_sha256!=b.source_inventory_sha256 || details.source_inventory_sha256!=b.source_inventory_sha256 ||
        mass.terrain_sha256!=b.terrain_sha256 || details.terrain_sha256!=b.terrain_sha256 || mass.buildings.size()!=9 || details.buildings.size()!=9 ||
        b.source_to_local_enu_transform_row_major!=Lamp::ENU || b.scale!=1 || b.wall_plane_standoff_m!=STANDOFF || b.bay_width_m!=WIDTH || b.bay_height_m!=HEIGHT ||
        b.section_count!=SECTIONS || b.sections.size()!=SECTIONS || b.bay_count!=BAYS || b.bays.size()!=BAYS ||
        b.expanded_vertex_count!=99012 || b.expanded_triangle_count!=125001 || b.projected_fallback_component_count!=FALLBACKS) return std::nullopt;
    auto parent=Details::project(mass,details,pins.mass,frame);
    if (!parent) return std::nullopt;
    Packet out{{frame.identity,frame.origin.attachment,frame.origin.frame_sequence,frame.origin.origin_generation,
        frame.origin.render_origin,std::string(Mass::TILE),Mass::BOUNDS,{}},std::string(ASSET),std::string(MANIFEST_SHA),std::string(GLTF_SHA),
        std::string(BUFFER_SHA),std::string(MASS_SHA),std::string(DETAILS_SHA),std::string(PROMENADE_SHA),std::string(STREET_SHA),{},{},{}};
    out.instances.reserve(BAYS);out.sections.reserve(SECTIONS);
    std::size_t total_fallback=0,total_vertices=0,total_triangles=0;
    for (std::size_t g=0;g<SECTIONS;++g)
    {
        const auto key=TARGETS[g];const auto& s=b.sections[g];
        const auto mb=std::find_if(mass.buildings.begin(),mass.buildings.end(),[&](const auto& x){return x.key==key;});
        const auto db=std::find_if(details.buildings.begin(),details.buildings.end(),[&](const auto& x){return x.key==key;});
        if (mb==mass.buildings.end() || db==details.buildings.end() || mb->use!="residential" || db->use!=mb->use ||
            s.parent_key!=key || s.parent_instance_id!=mb->instance_id || s.fallback_mass_asset_id!=mb->asset_id || s.anchor_face!="south" ||
            s.replacement_bay_ids.size()!=9 || s.projected_fallback_visual_component_ids.size()>FALLBACKS-total_fallback) return std::nullopt;
        const auto& p=mb->bounds_xy_m;const double left=(p[0]+p[2]-3*WIDTH)/2,lower=mb->terrain_max_m+1,plane=p[1]-STANDOFF;
        if (!(p[0]+2<left && left+3*WIDTH<p[2]-2 && mb->terrain_max_m<lower && lower+3*HEIGHT<mb->roof_z_m-1)) return std::nullopt;
        std::set<std::string_view> section_fallback;
        for (std::size_t row=0;row<3;++row) for (std::size_t col=0;col<3;++col)
        {
            const auto idx=3*row+col;const auto module=(row+col)%2;const auto& q=b.bays[9*g+idx];
            const std::string id=std::string(PREFIX)+std::string(key)+"-SOUTH-R0"+std::to_string(row+1)+"-C0"+std::to_string(col+1);
            const GlobalPosition origin{left+col*WIDTH-LOCAL[0],plane,lower+row*HEIGHT-LOCAL[2]};
            if (q.bay_id!=id || s.replacement_bay_ids[idx]!=id || q.parent_instance_id!=mb->instance_id || q.module_asset_id!=MODULE_IDS[module] ||
                q.anchor_face!="south" || q.row!=row+1 || q.column!=col+1 || q.quarter_turns_ccw!=0 || q.origin!=origin ||
                q.projected_fallback_component_ids.size()>FALLBACKS || !std::isfinite(q.promenade_clearance) || q.promenade_clearance<=0 ||
                !std::isfinite(q.street_furniture_clearance) || q.street_furniture_clearance<=0 ||
                !std::isfinite(q.draft_exclusion_clearance) || q.draft_exclusion_clearance<=0) return std::nullopt;
            Box box{};for (std::size_t k=0;k<6;++k) box[k]=LOCAL[k]+origin[k%3];
            if (q.world_bounds!=box || !Details::Detail::validBox(box) || !Lamp::Detail::interior(Details::Detail::xy(box))) return std::nullopt;
            double gap=std::numeric_limits<double>::infinity();
            for (const auto& other:details.buildings) gap=std::min(gap,Lamp::Detail::clearance(Details::Detail::xy(box),other.expanded_bounds));
            if (gap<.015-EPS || !Lamp::Detail::close(q.expanded_building_clearance,gap)) return std::nullopt;
            for (const auto& previous:out.instances) if (Detail::overlap(box,previous.global_bounds)) return std::nullopt;
            std::set<std::string_view> fallback;
            for (const auto& c:db->components)
                if (c.kind=="facade-panel" && c.anchor_face=="south" && std::min(box[3],c.bounds[3])>std::max(box[0],c.bounds[0]) &&
                    std::min(box[5],c.bounds[5])>std::max(box[2],c.bounds[2])) fallback.insert(c.id);
            if (!Detail::sameIds(q.projected_fallback_component_ids,fallback)) return std::nullopt;
            section_fallback.insert(fallback.begin(),fallback.end());
            const auto local=ForMeWorldCoordinates::toRenderLocal(origin,frame.origin.render_origin);
            if (!local) return std::nullopt;
            // Validate translated extents only, never translated vertices.
            Box render{};for (std::size_t k=0;k<6;++k) render[k]=(*local)[k%3]+static_cast<float>(LOCAL[k]);
            if (!Details::Detail::validBox(render)) return std::nullopt;
            for (const auto& other:parent->groups)
                if (!Mass::Detail::separated(Details::Detail::xy(render),other.local_expanded_bounds)) return std::nullopt;
            out.instances.push_back({id,std::string(q.parent_instance_id),module,row+1,col+1,origin,*local,box,render,
                Detail::own(q.projected_fallback_component_ids)});
            for (std::size_t k=3*module;k<3*module+3;++k) {total_vertices+=VCOUNTS[k];total_triangles+=TCOUNTS[k];}
        }
        if (section_fallback.empty() || !Detail::sameIds(s.projected_fallback_visual_component_ids,section_fallback)) return std::nullopt;
        total_fallback+=section_fallback.size();
        out.sections.push_back({std::string(s.parent_key),std::string(s.parent_instance_id),std::string(s.fallback_mass_asset_id),
            Detail::own(s.replacement_bay_ids),Detail::own(s.projected_fallback_visual_component_ids)});
    }
    if (total_fallback!=FALLBACKS || total_vertices!=b.expanded_vertex_count || total_triangles!=b.expanded_triangle_count) return std::nullopt;
    auto meshes=Detail::meshes(asset,pins.manifest);
    if (!meshes) return std::nullopt;
    out.meshes=std::move(*meshes);
    if (!matchesFrame(out,frame)) return std::nullopt;
    return out;
}
}

/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldlicensedentrance.h"

namespace ForMeWorldLicensedRoofline
{
namespace Ent=ForMeWorldLicensedEntrance;
namespace Fac=ForMeWorldLicensedFacade;
namespace Lamp=ForMeWorldLicensedLamp;
namespace Mass=ForMeWorldCityProjection;
namespace Details=ForMeWorldCityDetails;
using Mass::GlobalPosition;
using Mass::RenderPosition;
using Mass::Snapshot;
using Lamp::Box;
using Lamp::Mesh;
using Lamp::Primitive;
using Lamp::AlphaMode;
constexpr std::string_view ASSET="FORME-ROOFLINE-POLYHAVEN-URBAN-SUBSET-01";
constexpr std::string_view MANIFEST_PATH="source-assets/props/polyhaven/urban_roofline/asset.manifest.json";
constexpr std::string_view MANIFEST_SHA="abf90fb9bfb143d636681f419a52e4dbae36c1f4d2d43a0c87c64e79d357fd4d";
constexpr std::string_view GLTF_SHA="44a987f3713b7abf41f132e5549e9f349c5d4a3645f64a44cfb7c374b8a636ce";
constexpr std::string_view BUFFER_SHA="c274ce03c008e3496227f74b9785cb61620751f040ac1cdc12b837ef275b1506";
constexpr std::string_view ENTRANCE_PATH="source-assets/props/central-city-T0403-licensed-entrance-binding.json";
constexpr std::string_view ENTRANCE_SHA="f250f3cec58353d3b4540d506dd7c40f11a38461161e2f7d9af49af16c056cc4";
constexpr std::array<std::string_view,3> MODULE_IDS{"FORME-ROOFLINE-STRAIGHT-01","FORME-ROOFLINE-LEFT-CAP-01","FORME-ROOFLINE-RIGHT-CAP-01"};
constexpr std::size_t PRIMITIVES=3,INSTANCES=18,SECTIONS=3,VERTICES=2265,TRIANGLES=1568;
constexpr std::array<std::size_t,3> VCOUNTS{1003,631,631},TCOUNTS{684,442,442};
constexpr std::array<Box,3> BOUNDS{{
    {-3.000001907348633,-0.33000001311302185,0,-2.384185791015625e-7,0.09999996423721313,.75},
    {-0.4299984872341156,-0.33000004291534424,0,0.0000019073486328125,0.10000011324882507,.75},
    {0,-0.33000004291534424,0,0.4300003945827484,0.10000011324882507,.75}}};
constexpr double STANDOFF=.12,WIDTH=12.860007464885712;
struct Geometry
{
    std::string_view asset_id,license,manifest_sha256,gltf_sha256,buffer_sha256;
    std::span<const Primitive> primitives;
};
struct ExpectedPins
{
    std::string_view manifest,prior_entrance_binding;
    Ent::ExpectedPins entrance;
};
struct Placement
{
    std::string_view instance_id,parent_instance_id,fallback_roof_crown_component_id,module_asset_id,anchor_face;
    int quarter_turns_ccw;
    GlobalPosition origin;
    Box world_bounds;
    std::optional<double> preceding_bounds_seam;
    double building_mass_clearance,original_details_clearance,prior_facade_entrance_clearance;
};
struct Section
{
    std::string_view parent_key,parent_instance_id,fallback_mass_asset_id,fallback_roof_crown_component_id;
    double section_width;
    std::span<const std::string_view> instance_ids;
};
struct Binding
{
    int schema_version;
    std::string_view classification,world_id,tile_id,coordinate_system,source_asset_manifest_path,source_prior_facade_binding_path,
        source_prior_entrance_binding_path,source_scope;
    std::string_view source_asset_manifest_sha256,source_prior_facade_binding_sha256,source_prior_entrance_binding_sha256,
        source_mass_sha256,source_details_sha256,terrain_sha256;
    double scale,wall_plane_standoff_m;
    std::size_t section_count,instance_count,expanded_vertex_count,expanded_triangle_count;
    std::span<const Section> sections;
    std::span<const Placement> instances;
};
struct Instance
{
    std::string id,parent_instance_id,fallback_roof_crown_component_id;
    std::size_t module_index;
    GlobalPosition global_origin;
    RenderPosition render_origin;
    Box global_bounds,render_bounds;
};
struct Packet
{
    Mass::Packet binding;
    std::string asset_id,manifest_sha256,gltf_sha256,buffer_sha256,prior_facade_binding_sha256,prior_entrance_binding_sha256,mass_sha256,details_sha256;
    std::array<Mesh,PRIMITIVES> meshes;
    std::array<std::string,SECTIONS> crown_ids;
    std::vector<Instance> instances;
    static constexpr bool runtimeReady() {return false;}
};
namespace Detail
{
inline std::size_t module(std::size_t i) {return i==0?1:i==5?2:0;}
inline double gap(const Box& a,const Box& b)
{
    GlobalPosition d{};
    for (std::size_t i=0;i<3;++i) d[i]=std::max({0.,a[i]-b[i+3],b[i]-a[i+3]});
    return std::hypot(d[0],d[1],d[2]);
}
inline Box narrow(const Box& b,const Snapshot& frame)
{
    Box out{};
    for (std::size_t i=0;i<6;++i) out[i]=static_cast<float>(b[i]-frame.origin.render_origin[i%3]);
    return out;
}
inline std::optional<std::array<Mesh,PRIMITIVES>> meshes(const Geometry& source,std::string_view expected)
{
    if (source.asset_id!=ASSET || source.license!="CC0-1.0" || expected!=MANIFEST_SHA || source.manifest_sha256!=expected ||
        source.gltf_sha256!=GLTF_SHA || source.buffer_sha256!=BUFFER_SHA || source.primitives.size()!=PRIMITIVES) return std::nullopt;
    std::array<Mesh,PRIMITIVES> output{};
    for (std::size_t i=0;i<PRIMITIVES;++i)
    {
        const auto& p=source.primitives[i];auto& m=output[i];
        if (p.material_index!=0 || p.alpha!=AlphaMode::Opaque || !p.double_sided || p.positions.size()!=VCOUNTS[i] ||
            p.normals.size()!=VCOUNTS[i] || p.uv.size()!=VCOUNTS[i] || p.indices.size()!=3*TCOUNTS[i]) return std::nullopt;
        m.material_index=0;m.alpha=p.alpha;m.double_sided=p.double_sided;m.positions.reserve(VCOUNTS[i]);m.normals.reserve(VCOUNTS[i]);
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
            for (float uv:p.uv[j]) if (!std::isfinite(uv) || uv<-0x1p-19f || uv>1+0x1p-19f) return std::nullopt;
            m.positions.push_back(v);m.normals.push_back(n);
        }
        if (bounds!=BOUNDS[i]) return std::nullopt;
        m.uv.assign(p.uv.begin(),p.uv.end());m.indices.assign(p.indices.begin(),p.indices.end());
        for (std::size_t j=0;j<m.indices.size();j+=3) if (!Lamp::Detail::triangle(m,j)) return std::nullopt;
    }
    return output;
}
}
inline bool matchesFrame(const Packet& p,const Snapshot& frame)
{
    if (p.asset_id!=ASSET || p.manifest_sha256!=MANIFEST_SHA || p.gltf_sha256!=GLTF_SHA || p.buffer_sha256!=BUFFER_SHA ||
        p.prior_facade_binding_sha256!=Ent::PRIOR_SHA || p.prior_entrance_binding_sha256!=ENTRANCE_SHA ||
        p.mass_sha256!=Fac::MASS_SHA || p.details_sha256!=Fac::DETAILS_SHA || p.instances.size()!=INSTANCES ||
        !Mass::matchesFrame(p.binding,frame)) return false;
    for (std::size_t i=0;i<PRIMITIVES;++i)
    {
        const auto& m=p.meshes[i];
        if (m.material_index!=0 || m.alpha!=AlphaMode::Opaque || !m.double_sided || m.positions.size()!=VCOUNTS[i] ||
            m.normals.size()!=VCOUNTS[i] || m.uv.size()!=VCOUNTS[i] || m.indices.size()!=3*TCOUNTS[i]) return false;
    }
    for (std::size_t i=0;i<INSTANCES;++i)
        if (p.instances[i].module_index!=Detail::module(i%6) || p.instances[i].fallback_roof_crown_component_id!=p.crown_ids[i/6] ||
            p.crown_ids[i/6].empty() || !Details::Detail::validBox(p.instances[i].render_bounds)) return false;
    return true;
}
// All metadata labels are caller pins, never raw-byte trust. Retain all
// original crowns, mass, facade and entrance geometry (no substitution).
// Bounding seams are not watertight joints. No structure/roof access,
// collision, material activation, GPU, or world-baked vertex claim.
inline std::optional<Packet> project(const Geometry& asset,const Mass::City& mass,const Details::Source& details,
    const Fac::Geometry& facade_asset,const Fac::Binding& facade_source,const Ent::Geometry& entrance_asset,const Ent::Binding& entrance_source,
    const Binding& b,const ExpectedPins& pins,const Snapshot& frame)
{
    if (pins.manifest!=MANIFEST_SHA || pins.prior_entrance_binding!=ENTRANCE_SHA || b.schema_version!=1 ||
        b.classification!="licensed-static-roofline-source-visual-sections" || b.world_id!=Mass::WORLD || b.tile_id!=Mass::TILE ||
        b.coordinate_system!="FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP" || b.source_asset_manifest_path!=MANIFEST_PATH ||
        b.source_prior_facade_binding_path!=Ent::PRIOR_PATH || b.source_prior_entrance_binding_path!=ENTRANCE_PATH ||
        b.source_scope!="three capped decorative sections; retain exact old crown backer and mass; bounding seams only, not watertight joints, structural support, roof access, collision, runtime or LOD" ||
        b.source_asset_manifest_sha256!=pins.manifest || b.source_prior_facade_binding_sha256!=pins.entrance.prior_facade_binding ||
        b.source_prior_entrance_binding_sha256!=pins.prior_entrance_binding || b.source_mass_sha256!=pins.entrance.facade.mass ||
        b.source_details_sha256!=pins.entrance.facade.details || b.terrain_sha256!=Fac::TERRAIN_SHA || mass.terrain_sha256!=b.terrain_sha256 ||
        details.terrain_sha256!=b.terrain_sha256 || b.scale!=1 || b.wall_plane_standoff_m!=STANDOFF || b.section_count!=SECTIONS ||
        b.sections.size()!=SECTIONS || b.instance_count!=INSTANCES || b.instances.size()!=INSTANCES ||
        b.expanded_vertex_count!=15822 || b.expanded_triangle_count!=10860) return std::nullopt;
    const auto facade=Fac::project(facade_asset,mass,details,facade_source,pins.entrance.facade,frame);
    if (!facade || !Fac::matchesFrame(*facade,frame)) return std::nullopt;
    const auto entrance=Ent::project(entrance_asset,mass,details,facade_asset,facade_source,entrance_source,pins.entrance,frame);
    if (!entrance || !Ent::matchesFrame(*entrance,frame)) return std::nullopt;
    Packet out{{frame.identity,frame.origin.attachment,frame.origin.frame_sequence,frame.origin.origin_generation,
        frame.origin.render_origin,std::string(Mass::TILE),Mass::BOUNDS,{}},std::string(ASSET),std::string(MANIFEST_SHA),std::string(GLTF_SHA),
        std::string(BUFFER_SHA),std::string(Ent::PRIOR_SHA),std::string(ENTRANCE_SHA),std::string(Fac::MASS_SHA),std::string(Fac::DETAILS_SHA),{},{},{}};
    out.instances.reserve(INSTANCES);
    for (std::size_t g=0;g<SECTIONS;++g)
    {
        const auto key=Fac::TARGETS[g];const auto& section=b.sections[g];
        const auto mb=std::find_if(mass.buildings.begin(),mass.buildings.end(),[&](const auto& x){return x.key==key;});
        const auto db=std::find_if(details.buildings.begin(),details.buildings.end(),[&](const auto& x){return x.key==key;});
        if (mb==mass.buildings.end() || db==details.buildings.end() || section.parent_key!=key || section.parent_instance_id!=mb->instance_id ||
            section.fallback_mass_asset_id!=mb->asset_id || section.section_width!=WIDTH || section.instance_ids.size()!=6) return std::nullopt;
        const auto crown=std::find_if(db->components.begin(),db->components.end(),[](const auto& c){return c.kind=="roof-crown" && c.anchor_face=="roof";});
        if (crown==db->components.end() || section.fallback_roof_crown_component_id!=crown->id ||
            std::count_if(db->components.begin(),db->components.end(),[](const auto& c){return c.kind=="roof-crown" && c.anchor_face=="roof";})!=1) return std::nullopt;
        out.crown_ids[g]=std::string(crown->id);
        const auto& cb=crown->bounds;const auto& pb=mb->bounds_xy_m;
        double cursor=(cb[0]+cb[3]-WIDTH)/2;
        if (cursor<cb[0]+1 || cursor+WIDTH>cb[3]-1 || cb[2]!=mb->roof_z_m || cb[5]-cb[2]<1.5) return std::nullopt;
        for (std::size_t i=0;i<6;++i)
        {
            const auto mod=Detail::module(i);const auto& off=BOUNDS[mod];const auto& q=b.instances[g*6+i];
            const std::string id="FORME-ROOFLINE-T0403-"+std::string(key)+"-SOUTH-0"+std::to_string(i+1);
            if (q.instance_id!=id || section.instance_ids[i]!=id || q.parent_instance_id!=mb->instance_id ||
                q.fallback_roof_crown_component_id!=crown->id || q.module_asset_id!=MODULE_IDS[mod] || q.anchor_face!="south-of-roof-crown" ||
                q.quarter_turns_ccw!=0 || (i==0?q.preceding_bounds_seam.has_value():q.preceding_bounds_seam!=std::optional<double>{0.})) return std::nullopt;
            const GlobalPosition origin{cursor-off[0],cb[1]-STANDOFF,cb[5]-off[5]};
            if (q.origin!=origin || !Lamp::Detail::close(origin[2],mb->roof_z_m+1.45)) return std::nullopt;
            Box box{};for (std::size_t k=0;k<6;++k) box[k]=origin[k%3]+off[k];
            if (q.world_bounds!=box || !Details::Detail::validBox(box) || !Lamp::Detail::interior(Details::Detail::xy(box)) ||
                !(cb[0]<box[0] && box[3]<cb[3] && box[4]<cb[1] && cb[2]<box[2] && box[5]<=cb[5]+1e-8 &&
                  pb[0]<=box[0] && box[3]<=pb[2] && pb[1]<=box[1] && box[4]<=pb[3])) return std::nullopt;
            cursor+=off[3]-off[0];
            const auto local=ForMeWorldCoordinates::toRenderLocal(origin,frame.origin.render_origin);
            if (!local) return std::nullopt;
            Box render{};for (std::size_t k=0;k<6;++k) render[k]=(*local)[k%3]+static_cast<float>(off[k]);
            if (!Details::Detail::validBox(render)) return std::nullopt;
            double gm=std::numeric_limits<double>::infinity(),gd=gm,gp=gm;
            for (const auto& other:mass.buildings)
            {
                const auto old=Details::Detail::parentBox(other);
                gm=std::min(gm,Detail::gap(box,old));
                if (Detail::gap(render,Detail::narrow(old,frame))<=0) return std::nullopt;
            }
            for (const auto& group:details.buildings) for (const auto& other:group.components)
            {
                gd=std::min(gd,Detail::gap(box,other.bounds));
                if (Detail::gap(render,Detail::narrow(other.bounds,frame))<=0) return std::nullopt;
            }
            const auto previousGap=[&](const auto& previous){
                for (const auto& other:previous) {gp=std::min(gp,Detail::gap(box,other.global_bounds));if (Detail::gap(render,other.render_bounds)<=0) return false;}
                return true;
            };
            if (!previousGap(facade->instances) || !previousGap(entrance->instances) || gm<1.44 || gd<.015 || gp<15 ||
                !Lamp::Detail::close(q.building_mass_clearance,gm) || !Lamp::Detail::close(q.original_details_clearance,gd) ||
                !Lamp::Detail::close(q.prior_facade_entrance_clearance,gp)) return std::nullopt;
            for (std::size_t j=0;j<out.instances.size();++j)
            {
                const auto& other=out.instances[j];
                const bool adjacent=i>0 && j+1==out.instances.size();
                if (adjacent)
                {
                    if (other.global_bounds[3]!=box[0] || std::abs(other.render_bounds[3]-render[0])>.002) return std::nullopt;
                }
                else if (Detail::gap(box,other.global_bounds)<=0 || Detail::gap(render,other.render_bounds)<=0) return std::nullopt;
            }
            out.instances.push_back({id,std::string(mb->instance_id),std::string(crown->id),mod,origin,*local,box,render});
        }
    }
    auto meshes=Detail::meshes(asset,pins.manifest);
    if (!meshes) return std::nullopt;
    out.meshes=std::move(*meshes);
    if (!matchesFrame(out,frame)) return std::nullopt;
    return out;
}
}

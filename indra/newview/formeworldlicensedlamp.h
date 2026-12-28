/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcityprojection.h"

namespace ForMeWorldLicensedLamp
{
namespace Mass=ForMeWorldCityProjection;
using Mass::GlobalPosition;
using Mass::RenderPosition;
using Mass::Rect;
using Mass::Snapshot;
using UV=std::array<float,2>;
using Box=std::array<double,6>;
constexpr std::string_view ASSET="FORME-STREET-ASSET-POLYHAVEN-LAMP-01",FALLBACK="FORME-STREET-ASSET-LAMP";
constexpr std::string_view MANIFEST_PATH="source-assets/props/polyhaven/street_lamp_01/asset.manifest.json";
constexpr std::string_view MANIFEST_SHA="7d002041f2ecd2303ece4c08653488e577a1e61a1349bfd3ab84fe1b0bce02e1";
constexpr std::string_view GLTF_SHA="2b05b970492f9e93794f50b1fe3686552366a9dafeba810b2da3819f909df279";
constexpr std::string_view BUFFER_SHA="c283db9b6d95835d9e8fc1692829acadcb21a0623b2daaa7231cec1440488401";
constexpr std::string_view STREET_SHA="60f67f6c7e2e2b3bea83c101e39bf6d5fe4486063ba1f3701575c05154f16414";
constexpr std::string_view PREFIX="FORME-STREET-T0403-",PED_PREFIX="FORME-PED-T0403-";
constexpr std::size_t PRIMITIVES=3,VERTICES=17664,TRIANGLES=30610,PLACEMENTS=28,REPLACEMENTS=12;
constexpr std::array<std::size_t,3> VCOUNTS{17260,256,148},TCOUNTS{30050,336,224};
constexpr std::array<std::array<int,3>,3> ENU{{{1,0,0},{0,0,-1},{0,1,0}}};
constexpr std::array<Box,3> BOUNDS{{
    {-0.35216811299324036,-0.19324658811092377,0.0,0.35216811299324036,0.19324657320976257,3.8705554008483887},
    {-0.17362673580646515,-0.1738712638616562,3.1376543045043945,0.17362673580646515,0.17394879460334778,3.509547710418701},
    {-0.029966535046696663,-0.029995419085025787,3.2271063327789307,0.030023464933037758,0.02999458834528923,3.301558494567871}}};
enum class AlphaMode { Opaque,Blend };
struct Primitive
{
    std::size_t material_index;
    AlphaMode alpha;
    bool double_sided;
    std::span<const RenderPosition> positions,normals; // original glTF +Y up, metres
    std::span<const UV> uv;
    std::span<const std::uint16_t> indices;
};
struct Geometry
{
    std::string_view asset_id,license,manifest_sha256,gltf_sha256,buffer_sha256;
    std::span<const Primitive> primitives;
};
struct FallbackPlacement
{
    std::string_view id,asset_id,source_piece_id;
    GlobalPosition origin;
    int quarter_turns_ccw;
    Rect bounds;
};
struct StreetParent
{
    std::string_view classification,world_id,tile_id,coordinate_system,source_mass_sha256,source_details_sha256,
        source_promenades_sha256,source_inventory_sha256,terrain_sha256;
    std::span<const FallbackPlacement> instances;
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
    std::string_view source_asset_manifest_sha256,source_street_sha256,source_promenades_sha256,source_details_sha256,
        source_mass_sha256,source_inventory_sha256,terrain_sha256;
    std::array<std::array<int,3>,3> source_to_local_enu_transform_row_major;
    double scale;
    std::size_t geometry_vertex_count,geometry_triangle_count,replacement_count,preserved_other_instance_count,expanded_vertex_count,expanded_triangle_count;
    double minimum_all_instance_pair_clearance;
    std::span<const Replacement> replacements;
};
struct Mesh
{
    std::size_t material_index;
    AlphaMode alpha;
    bool double_sided;
    std::vector<RenderPosition> positions,normals; // reusable local ENU, not translated
    std::vector<UV> uv;
    std::vector<std::uint16_t> indices;
};
struct Fallback
{
    std::string id,asset_id,source_piece_id;
    GlobalPosition origin;
    int quarter_turns_ccw;
    Rect bounds;
};
struct Instance
{
    std::string id,source_piece_id;
    GlobalPosition global_origin;
    RenderPosition render_origin;
    int quarter_turns_ccw;
    Rect global_bounds,render_bounds;
};
struct Packet
{
    Mass::Packet binding; // frame metadata only
    std::string asset_id,manifest_sha256,gltf_sha256,buffer_sha256,street_sha256;
    std::array<Mesh,PRIMITIVES> meshes;
    std::vector<Fallback> fallbacks; // all original metadata retained, not activated
    std::vector<Instance> instances;
    static constexpr bool runtimeReady() { return false; }
};
namespace Detail
{
inline RenderPosition toEnu(const RenderPosition& v) { return {v[0],-v[2],v[1]}; }
inline std::array<double,2> rotate(double x,double y,int turn)
{
    switch (turn) {case 1:return {-y,x};case 2:return {-x,-y};case 3:return {y,-x};default:return {x,y};}
}
inline Rect rotatedBounds(int turn)
{
    const auto& b=BOUNDS[0];Rect result{1,1,-1,-1};
    for (double x:{b[0],b[3]}) for (double y:{b[1],b[4]})
    {
        const auto p=rotate(x,y,turn);result[0]=std::min(result[0],p[0]);result[1]=std::min(result[1],p[1]);
        result[2]=std::max(result[2],p[0]);result[3]=std::max(result[3],p[1]);
    }
    return result;
}
inline bool finite(const GlobalPosition& p)
{
    return std::all_of(p.begin(),p.end(),[](double x){return std::isfinite(x);});
}
inline bool interior(const Rect& b)
{
    return Mass::BOUNDS[0]<b[0] && b[0]<b[2] && b[2]<Mass::BOUNDS[2] &&
        Mass::BOUNDS[1]<b[1] && b[1]<b[3] && b[3]<Mass::BOUNDS[3];
}
inline double clearance(const Rect& a,const Rect& b)
{
    return std::hypot(std::max({0.,a[0]-b[2],b[0]-a[2]}),std::max({0.,a[1]-b[3],b[1]-a[3]}));
}
inline bool close(double a,double b) { return std::isfinite(a) && std::isfinite(b) && std::abs(a-b)<=std::max(1e-9,std::abs(b)*1e-12); }
inline bool triangle(const Mesh& m,std::size_t i)
{
    const auto a=m.indices[i],b=m.indices[i+1],c=m.indices[i+2];
    if (a>=m.positions.size() || b>=m.positions.size() || c>=m.positions.size() || a==b || b==c || a==c) return false;
    GlobalPosition u{},v{};
    for (std::size_t k=0;k<3;++k) {u[k]=double(m.positions[b][k])-m.positions[a][k];v[k]=double(m.positions[c][k])-m.positions[a][k];}
    const double area=std::hypot(u[1]*v[2]-u[2]*v[1],u[2]*v[0]-u[0]*v[2],u[0]*v[1]-u[1]*v[0]);
    const auto& x=m.uv[a];const auto& y=m.uv[b];const auto& z=m.uv[c];
    const double uv_area=(double(y[0])-x[0])*(double(z[1])-x[1])-(double(y[1])-x[1])*(double(z[0])-x[0]);
    return std::isfinite(area) && area>0 && std::isfinite(uv_area) && uv_area!=0;
}
inline std::optional<std::array<Mesh,PRIMITIVES>> meshes(const Geometry& source,std::string_view expected_manifest_digest)
{
    if (source.asset_id!=ASSET || source.license!="CC0-1.0" || expected_manifest_digest!=MANIFEST_SHA ||
        source.manifest_sha256!=expected_manifest_digest || source.gltf_sha256!=GLTF_SHA || source.buffer_sha256!=BUFFER_SHA ||
        source.primitives.size()!=PRIMITIVES) return std::nullopt;
    std::array<Mesh,PRIMITIVES> output{};
    for (std::size_t i=0;i<PRIMITIVES;++i)
    {
        const auto& p=source.primitives[i];auto& m=output[i];
        if (p.material_index!=i || p.alpha!=(i==1?AlphaMode::Blend:AlphaMode::Opaque) || !p.double_sided ||
            p.positions.size()!=VCOUNTS[i] || p.normals.size()!=VCOUNTS[i] || p.uv.size()!=VCOUNTS[i] || p.indices.size()!=3*TCOUNTS[i]) return std::nullopt;
        m.material_index=i;m.alpha=p.alpha;m.double_sided=p.double_sided;m.positions.reserve(VCOUNTS[i]);m.normals.reserve(VCOUNTS[i]);
        Box bounds{10,10,10,-10,-10,-10};
        for (std::size_t j=0;j<VCOUNTS[i];++j)
        {
            const auto v=toEnu(p.positions[j]),n=toEnu(p.normals[j]);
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
        for (std::size_t j=0;j<m.indices.size();j+=3) if (!triangle(m,j)) return std::nullopt;
    }
    return output;
}
inline bool routeSuffix(std::string_view suffix)
{
    return suffix.size()==6 && (suffix[0]=='H' || suffix[0]=='V') && suffix[1]=='0' &&
        (suffix[2]=='1' || suffix[2]=='2') && suffix[3]=='-' && suffix[4]=='0' && suffix[5]>='1' && suffix[5]<='3';
}
inline bool junctionSuffix(std::string_view suffix)
{
    return suffix.size()==7 && suffix[0]=='H' && suffix[1]=='0' && (suffix[2]=='1' || suffix[2]=='2') &&
        suffix[3]=='-' && suffix[4]=='V' && suffix[5]=='0' && (suffix[6]=='1' || suffix[6]=='2');
}
inline bool validParent(const StreetParent& parent)
{
    if (parent.classification!="draft-city-street-furniture-source-geometry" || parent.world_id!=Mass::WORLD || parent.tile_id!=Mass::TILE ||
        parent.coordinate_system!="FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP" || parent.instances.size()!=PLACEMENTS ||
        !Mass::Detail::digest(parent.source_mass_sha256) || !Mass::Detail::digest(parent.source_details_sha256) ||
        !Mass::Detail::digest(parent.source_promenades_sha256) || !Mass::Detail::digest(parent.source_inventory_sha256) || !Mass::Detail::digest(parent.terrain_sha256)) return false;
    std::size_t lamps=0,benches=0,planters=0;
    for (std::size_t i=0;i<parent.instances.size();++i)
    {
        const auto& p=parent.instances[i];
        if (!p.id.starts_with(PREFIX) || p.id.size()>PREFIX.size()+15 || !p.source_piece_id.starts_with(PED_PREFIX) ||
            p.source_piece_id.size()>PED_PREFIX.size()+7 || (i && parent.instances[i-1].id>=p.id) ||
            !finite(p.origin) || p.origin[2]<0 || p.origin[2]>1200 || p.quarter_turns_ccw<0 || p.quarter_turns_ccw>3 ||
            !interior(p.bounds) || p.origin[0]<p.bounds[0] || p.origin[0]>p.bounds[2] || p.origin[1]<p.bounds[1] || p.origin[1]>p.bounds[3]) return false;
        auto suffix=p.id.substr(PREFIX.size());
        if (p.asset_id==FALLBACK && suffix.starts_with("LAMP-")) {suffix.remove_prefix(5);++lamps;if (!routeSuffix(suffix)) return false;}
        else if (p.asset_id=="FORME-STREET-ASSET-BENCH" && suffix.starts_with("BENCH-")) {suffix.remove_prefix(6);++benches;if (!routeSuffix(suffix)) return false;}
        else if (p.asset_id=="FORME-STREET-ASSET-PLANTER" && suffix.starts_with("PLANTER-")) {suffix.remove_prefix(8);++planters;if (!junctionSuffix(suffix)) return false;}
        else return false;
        if (p.source_piece_id.substr(PED_PREFIX.size())!=suffix) return false;
        for (std::size_t j=0;j<i;++j) if (clearance(p.bounds,parent.instances[j].bounds)<.5) return false;
    }
    return lamps==12 && benches==12 && planters==4;
}
}
inline bool matchesFrame(const Packet& packet,const Snapshot& frame)
{
    if (packet.asset_id!=ASSET || packet.manifest_sha256!=MANIFEST_SHA || packet.gltf_sha256!=GLTF_SHA || packet.buffer_sha256!=BUFFER_SHA ||
        packet.street_sha256!=STREET_SHA || packet.instances.size()!=REPLACEMENTS || packet.fallbacks.size()!=PLACEMENTS || !Mass::matchesFrame(packet.binding,frame))
        return false;
    for (std::size_t i=0;i<PRIMITIVES;++i)
    {
        const auto& m=packet.meshes[i];
        if (m.material_index!=i || m.alpha!=(i==1?AlphaMode::Blend:AlphaMode::Opaque) || !m.double_sided ||
            m.positions.size()!=VCOUNTS[i] || m.normals.size()!=VCOUNTS[i] || m.uv.size()!=VCOUNTS[i] || m.indices.size()!=3*TCOUNTS[i])
            return false;
    }
    return true;
}
// All typed inputs are explicit. Expected digest labels compare only to the
// exact approved asset/street identities and source metadata, not raw bytes.
// Local geometry remains separate from F32 instance translation and exact
// cardinal rotation; no renderer, tangent basis, lights, collision or IO.
inline std::optional<Packet> project(const Geometry& asset,const StreetParent& parent,const Binding& source,
    std::string_view expected_manifest_digest,std::string_view expected_street_digest,const Snapshot& frame)
{
    if (expected_manifest_digest!=MANIFEST_SHA || expected_street_digest!=STREET_SHA || !Detail::validParent(parent) ||
        source.schema_version!=1 || source.classification!="licensed-street-lamp-visual-source-replacements" ||
        source.world_id!=Mass::WORLD || source.tile_id!=Mass::TILE || source.coordinate_system!="FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP" ||
        source.source_scope!="visual authoring only; original lamp asset and original placements preserved as fallback; no runtime substitution or collision" ||
        source.source_asset_manifest_path!=MANIFEST_PATH || source.replacement_asset_id!=ASSET || source.source_asset_manifest_sha256!=expected_manifest_digest ||
        source.source_street_sha256!=expected_street_digest || source.source_mass_sha256!=parent.source_mass_sha256 ||
        source.source_details_sha256!=parent.source_details_sha256 || source.source_promenades_sha256!=parent.source_promenades_sha256 ||
        source.source_inventory_sha256!=parent.source_inventory_sha256 || source.terrain_sha256!=parent.terrain_sha256 ||
        source.source_to_local_enu_transform_row_major!=ENU || source.scale!=1 || source.geometry_vertex_count!=VERTICES ||
        source.geometry_triangle_count!=TRIANGLES || source.replacement_count!=REPLACEMENTS || source.replacements.size()!=REPLACEMENTS ||
        source.preserved_other_instance_count!=PLACEMENTS-REPLACEMENTS || source.expanded_vertex_count!=VERTICES*REPLACEMENTS ||
        source.expanded_triangle_count!=TRIANGLES*REPLACEMENTS || !std::isfinite(source.minimum_all_instance_pair_clearance) || source.minimum_all_instance_pair_clearance<.5) return std::nullopt;
    Packet out{{frame.identity,frame.origin.attachment,frame.origin.frame_sequence,frame.origin.origin_generation,
        frame.origin.render_origin,std::string(Mass::TILE),Mass::BOUNDS,{}},std::string(ASSET),std::string(MANIFEST_SHA),std::string(GLTF_SHA),
        std::string(BUFFER_SHA),std::string(STREET_SHA),{},{},{}};
    if (!Mass::matchesFrame(out.binding,frame)) return std::nullopt;
    std::array<Rect,PLACEMENTS> globalBounds{},renderBounds{};
    out.fallbacks.reserve(PLACEMENTS);out.instances.reserve(REPLACEMENTS);
    for (std::size_t i=0;i<PLACEMENTS;++i)
    {
        const auto& p=parent.instances[i];globalBounds[i]=p.bounds;
        const auto lo=ForMeWorldCoordinates::toRenderLocal({p.bounds[0],p.bounds[1],p.origin[2]},frame.origin.render_origin);
        const auto hi=ForMeWorldCoordinates::toRenderLocal({p.bounds[2],p.bounds[3],p.origin[2]},frame.origin.render_origin);
        if (!lo || !hi || (*lo)[0]>=(*hi)[0] || (*lo)[1]>=(*hi)[1]) return std::nullopt;
        renderBounds[i]={(*lo)[0],(*lo)[1],(*hi)[0],(*hi)[1]};
        out.fallbacks.push_back({std::string(p.id),std::string(p.asset_id),std::string(p.source_piece_id),p.origin,p.quarter_turns_ccw,p.bounds});
    }
    for (std::size_t i=0;i<REPLACEMENTS;++i)
    {
        const auto& p=source.replacements[i];
        if (i && source.replacements[i-1].id>=p.id) return std::nullopt;
        const auto it=std::find_if(parent.instances.begin(),parent.instances.end(),[&](const auto& f){return f.id==p.id;});
        if (it==parent.instances.end() || it->asset_id!=FALLBACK || p.fallback_asset_id!=FALLBACK || p.replacement_asset_id!=ASSET ||
            p.source_piece_id!=it->source_piece_id || p.quarter_turns_ccw!=it->quarter_turns_ccw || p.fallback_origin!=it->origin ||
            !Detail::finite(p.replacement_origin) || p.replacement_origin[0]!=p.fallback_origin[0] || p.replacement_origin[1]!=p.fallback_origin[1] ||
            !std::isfinite(p.terrain_min) || !std::isfinite(p.terrain_max) || !std::isfinite(p.ground_anchor_delta) ||
            p.terrain_min<0 || p.terrain_max<p.terrain_min || p.terrain_max>1200 || p.terrain_max-p.terrain_min>.22 ||
            p.replacement_origin[2]!=p.terrain_min || p.terrain_min+BOUNDS[0][5]>1200 ||
            p.ground_anchor_delta!=p.replacement_origin[2]-p.fallback_origin[2] || std::abs(p.ground_anchor_delta)>.22 ||
            p.terrain_grid_intersections<4 || p.terrain_grid_intersections>11000 || !std::isfinite(p.path_clearance) || p.path_clearance<.8-1e-9 ||
            !std::isfinite(p.building_clearance) || p.building_clearance<1 || !std::isfinite(p.draft_exclusion_clearance) || p.draft_exclusion_clearance<1) return std::nullopt;
        const auto offset=Detail::rotatedBounds(p.quarter_turns_ccw);
        const Rect expected{p.replacement_origin[0]+offset[0],p.replacement_origin[1]+offset[1],
            p.replacement_origin[0]+offset[2],p.replacement_origin[1]+offset[3]};
        if (!Detail::interior(expected) || p.replacement_bounds!=expected) return std::nullopt;
        const auto local=ForMeWorldCoordinates::toRenderLocal(p.replacement_origin,frame.origin.render_origin);
        if (!local) return std::nullopt;
        // Validate the represented F32 translation + local rotated extents,
        // without ever baking that translation into shared geometry vertices.
        const float x0=(*local)[0]+static_cast<float>(offset[0]),y0=(*local)[1]+static_cast<float>(offset[1]),
            x1=(*local)[0]+static_cast<float>(offset[2]),y1=(*local)[1]+static_cast<float>(offset[3]),
            z1=(*local)[2]+static_cast<float>(BOUNDS[0][5]);
        if (!std::isfinite(x0) || !std::isfinite(y0) || !std::isfinite(x1) || !std::isfinite(y1) || !std::isfinite(z1) ||
            x0>=x1 || y0>=y1 || (*local)[2]>=z1) return std::nullopt;
        const Rect actual{x0,y0,x1,y1};const auto j=static_cast<std::size_t>(it-parent.instances.begin());
        globalBounds[j]=expected;renderBounds[j]=actual;
        out.instances.push_back({std::string(p.id),std::string(p.source_piece_id),p.replacement_origin,*local,p.quarter_turns_ccw,expected,actual});
    }
    double minimum=std::numeric_limits<double>::infinity();
    for (std::size_t i=0;i<PLACEMENTS;++i) for (std::size_t j=0;j<i;++j)
    {
        minimum=std::min(minimum,Detail::clearance(globalBounds[i],globalBounds[j]));
        if (!(Detail::clearance(renderBounds[i],renderBounds[j])>0)) return std::nullopt;
    }
    if (minimum<.5 || !Detail::close(minimum,source.minimum_all_instance_pair_clearance)) return std::nullopt;
    auto meshes=Detail::meshes(asset,expected_manifest_digest);
    if (!meshes) return std::nullopt;
    out.meshes=std::move(*meshes);
    return out;
}
}

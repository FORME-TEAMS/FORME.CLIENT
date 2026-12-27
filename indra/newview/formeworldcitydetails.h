/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcityprojection.h"

namespace ForMeWorldCityDetails
{
namespace Mass=ForMeWorldCityProjection;
using Mass::GlobalPosition;
using Mass::RenderPosition;
using Mass::Rect;
using Mass::Triangle;
using Mass::Snapshot;
using Box=std::array<double,6>; // min XYZ, max XYZ
constexpr std::size_t MAX_COMPONENTS=4096,MAX_PER_BUILDING=500;
struct Component
{
    std::string_view key,id,kind,anchor_face,material_id;
    Box bounds;
    std::array<GlobalPosition,8> vertices;
    std::array<Triangle,12> triangles;
};
struct Group
{
    std::string_view parent_asset_id,parent_instance_id,key,use;
    Box parent_bounds;
    Rect expanded_bounds;
    std::size_t component_count;
    std::span<const Component> components;
};
struct Source
{
    int schema_version;
    std::string_view classification,world_id,tile_id,coordinate_system,provenance;
    std::size_t building_count,component_count,facade_panel_count,roof_crown_count,vertex_count,triangle_count;
    std::string_view source_parent_sha256,source_style_sha256,terrain_sha256,source_inventory_sha256;
    std::span<const Group> buildings;
};
struct Mesh
{
    std::string key,id,kind,anchor_face,material_id;
    RenderPosition minimum,maximum;
    std::array<RenderPosition,8> positions;
    std::array<std::uint16_t,36> indices;
};
struct GroupPacket
{
    std::string parent_instance_id;
    Rect local_expanded_bounds;
    std::vector<Mesh> components;
};
struct Packet
{
    Mass::Packet mass;
    std::vector<GroupPacket> groups;
    static constexpr bool runtimeReady() { return false; }
};
namespace Detail
{
inline Box parentBox(const Mass::Building& b)
{
    return {b.bounds_xy_m[0],b.bounds_xy_m[1],b.base_z_m,b.bounds_xy_m[2],b.bounds_xy_m[3],b.roof_z_m};
}
inline Box localBox(const RenderPosition& lo,const RenderPosition& hi)
{
    return {lo[0],lo[1],lo[2],hi[0],hi[1],hi[2]};
}
inline Rect xy(const Box& box) { return {box[0],box[1],box[3],box[4]}; }
inline void expand(Rect& a,const Rect& b)
{
    a[0]=std::min(a[0],b[0]);a[1]=std::min(a[1],b[1]);
    a[2]=std::max(a[2],b[2]);a[3]=std::max(a[3],b[3]);
}
inline bool overlap(const Box& a,const Box& b)
{
    for (std::size_t i=0;i<3;++i)
        if (std::min(a[i+3],b[i+3])<=std::max(a[i],b[i])) return false;
    return true;
}
inline std::string_view material(std::string_view use)
{
    if (use=="residential") return "FORME-MAT-RESIDENTIAL-ACCENT";
    if (use=="commercial") return "FORME-MAT-COMMERCIAL-ACCENT";
    if (use=="mixed-use") return "FORME-MAT-MIXED-ACCENT";
    if (use=="public") return "FORME-MAT-PUBLIC-ACCENT";
    if (use=="leisure") return "FORME-MAT-LEISURE-ACCENT";
    return {};
}
inline int side(std::string_view face)
{
    if (face=="south") return 0;
    if (face=="east") return 1;
    if (face=="north") return 2;
    if (face=="west") return 3;
    if (face=="roof") return 4;
    return -1;
}
inline bool panelKey(std::string_view key,std::string_view face)
{
    if (!key.starts_with(face)) return false;
    key.remove_prefix(face.size());
    if (key.size()!=8 || key.substr(0,2)!="-r" || key.substr(4,2)!="-b") return false;
    using ForMeWorldPackageIndex::asciiDigit;
    for (auto i:{2u,3u,6u,7u}) if (!asciiDigit(key[i])) return false;
    return key.substr(2,2)!="00" && key.substr(6,2)!="00";
}
inline bool validBox(const Box& box)
{
    for (std::size_t i=0;i<3;++i)
        if (!std::isfinite(box[i]) || !std::isfinite(box[i+3]) || box[i]>=box[i+3]) return false;
    return true;
}
inline bool anchored(const Box& b,const Box& p,int face,double ground)
{
    if (!validBox(b)) return false;
    if (face==4) return p[0]<b[0] && b[3]<p[3] && p[1]<b[1] && b[4]<p[4] && b[2]==p[5];
    if (!(ground<b[2] && b[5]<p[5])) return false;
    if (face==0 || face==2)
        return p[0]<b[0] && b[3]<p[3] && (face==0?b[4]==p[1] && b[1]<p[1]:b[1]==p[4] && p[4]<b[4]);
    if (face==1 || face==3)
        return p[1]<b[1] && b[4]<p[4] && (face==1?b[0]==p[3] && p[3]<b[3]:b[3]==p[0] && b[0]<p[0]);
    return false;
}
inline bool sourceDepth(const Box& b,const Box& p,int face)
{
    switch(face)
    {
    case 0:return p[1]-.20<=b[1] && b[1]<=p[1]-.05;
    case 1:return p[3]+.05<=b[3] && b[3]<=p[3]+.20;
    case 2:return p[4]+.05<=b[4] && b[4]<=p[4]+.20;
    case 3:return p[0]-.20<=b[0] && b[0]<=p[0]-.05;
    case 4:return p[5]+1<=b[5] && b[5]<=p[5]+5;
    default:return false;
    }
}
inline bool validComponent(const Component& c,const Mass::Building& parent,const Box& box,int face)
{
    if (face<0 || c.key.size()>16 || c.id!=std::string(parent.instance_id)+"/"+std::string(c.key) ||
        c.triangles!=Mass::FACES || !anchored(c.bounds,box,face,parent.terrain_max_m) ||
        !sourceDepth(c.bounds,box,face) || c.bounds[2]<0 || c.bounds[5]>1200) return false;
    if (face==4)
    {
        if (c.key!="roof-crown" || c.kind!="roof-crown" || c.material_id!="FORME-MAT-ROOF-CROWN-ACCENT") return false;
    }
    else if (!panelKey(c.key,c.anchor_face) || c.kind!="facade-panel" || c.material_id!=material(parent.use)) return false;
    const auto& b=c.bounds;
    const std::array<GlobalPosition,8> expected{{{b[0],b[1],b[2]},{b[3],b[1],b[2]},
        {b[3],b[4],b[2]},{b[0],b[4],b[2]},{b[0],b[1],b[5]},{b[3],b[1],b[5]},
        {b[3],b[4],b[5]},{b[0],b[4],b[5]}}};
    return c.vertices==expected;
}
inline bool interior(const Rect& b)
{
    return Mass::BOUNDS[0]<b[0] && b[0]<b[2] && b[2]<Mass::BOUNDS[2] &&
        Mass::BOUNDS[1]<b[1] && b[1]<b[3] && b[3]<Mass::BOUNDS[3];
}
}
inline bool matchesFrame(const Packet& packet,const Snapshot& frame)
{
    return Mass::matchesFrame(packet.mass,frame);
}
// Caller supplies both source objects and expected parent digest text. No
// hashing, parsing, style regeneration, exclusion proof, IO or collision.
inline std::optional<Packet> project(const Mass::City& mass,const Source& source,
    std::string_view expected_parent_digest,const Snapshot& frame)
{
    if (source.schema_version!=1 || source.classification!="draft-city-decorative-detail-source-geometry" ||
        source.world_id!=Mass::WORLD || source.tile_id!=Mass::TILE ||
        source.coordinate_system!="FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP" ||
        source.provenance!="Original FORME decorative source massing details; no external assets." ||
        !Mass::Detail::digest(expected_parent_digest) || source.source_parent_sha256!=expected_parent_digest ||
        !Mass::Detail::digest(source.source_style_sha256) || source.terrain_sha256!=mass.terrain_sha256 ||
        source.source_inventory_sha256!=mass.source_inventory_sha256 ||
        source.buildings.empty() || source.buildings.size()>Mass::MAX_BUILDINGS ||
        source.building_count!=source.buildings.size() || source.buildings.size()!=mass.buildings.size() ||
        source.component_count>MAX_COMPONENTS || source.facade_panel_count>MAX_COMPONENTS ||
        source.roof_crown_count!=source.buildings.size() ||
        source.component_count!=source.facade_panel_count+source.roof_crown_count ||
        source.vertex_count!=8*source.component_count || source.triangle_count!=12*source.component_count)
        return std::nullopt;
    auto parent=Mass::project(mass,frame);
    if (!parent) return std::nullopt;
    Packet out{std::move(*parent),{}};
    std::vector<Rect> expanded;
    std::size_t count=0,panels=0,crowns=0;
    out.groups.reserve(source.buildings.size());expanded.reserve(source.buildings.size());
    for (std::size_t g=0;g<source.buildings.size();++g)
    {
        const auto& b=mass.buildings[g];const auto& group=source.buildings[g];const auto& pm=out.mass.buildings[g];
        const auto box=Detail::parentBox(b),localParent=Detail::localBox(pm.minimum,pm.maximum);
        if (group.parent_asset_id!=b.asset_id || group.parent_instance_id!=b.instance_id || group.key!=b.key ||
            group.use!=b.use || group.parent_bounds!=box || group.components.empty() ||
            group.components.size()>MAX_PER_BUILDING || group.component_count!=group.components.size() ||
            group.components.size()>MAX_COMPONENTS-count) return std::nullopt;
        Rect bounds=Detail::xy(box);
        GroupPacket result{pm.instance_id,Detail::xy(localParent),{}};
        const auto ground=ForMeWorldCoordinates::toRenderLocal({box[0],box[1],b.terrain_max_m},out.mass.render_origin);
        if (!ground) return std::nullopt;
        result.components.reserve(group.components.size());
        std::set<std::string_view> keys;
        std::array<bool,5> faces{};
        for (std::size_t i=0;i<group.components.size();++i)
        {
            const auto& c=group.components[i];const int face=Detail::side(c.anchor_face);
            if (!Detail::validComponent(c,b,box,face) || !keys.insert(c.key).second ||
                (face==4 && faces[4])) return std::nullopt;
            faces[static_cast<std::size_t>(face)]=true;
            for (std::size_t j=0;j<i;++j)
                if (Detail::overlap(c.bounds,group.components[j].bounds)) return std::nullopt;
            Detail::expand(bounds,Detail::xy(c.bounds));
            Mesh mesh{std::string(c.key),std::string(c.id),std::string(c.kind),std::string(c.anchor_face),
                std::string(c.material_id),{},{},{},{}};
            for (std::size_t v=0;v<c.vertices.size();++v)
            {
                auto local=ForMeWorldCoordinates::toRenderLocal(c.vertices[v],out.mass.render_origin);
                if (!local) return std::nullopt;
                mesh.positions[v]=*local;
            }
            mesh.minimum=mesh.positions[0];mesh.maximum=mesh.positions[6];
            const auto localBox=Detail::localBox(mesh.minimum,mesh.maximum);
            if (!Detail::anchored(localBox,localParent,face,(*ground)[2])) return std::nullopt;
            for (const auto& prior:result.components)
                if (Detail::overlap(localBox,Detail::localBox(prior.minimum,prior.maximum))) return std::nullopt;
            Detail::expand(result.local_expanded_bounds,Detail::xy(localBox));
            std::size_t k=0;
            for (const auto& triangle:c.triangles)
                for (auto v:triangle) mesh.indices[k++]=static_cast<std::uint16_t>(v);
            result.components.push_back(std::move(mesh));
            ++count;if (face==4) ++crowns;else ++panels;
        }
        if (!std::all_of(faces.begin(),faces.end(),[](bool v){return v;}) || !Detail::interior(bounds) ||
            bounds!=group.expanded_bounds) return std::nullopt;
        for (std::size_t j=0;j<expanded.size();++j)
            if (!Mass::Detail::separated(bounds,expanded[j]) ||
                !Mass::Detail::separated(result.local_expanded_bounds,out.groups[j].local_expanded_bounds)) return std::nullopt;
        expanded.push_back(bounds);out.groups.push_back(std::move(result));
    }
    if (count!=source.component_count || panels!=source.facade_panel_count || crowns!=source.roof_crown_count) return std::nullopt;
    return out;
}
}

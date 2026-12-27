/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcitydetails.h"

namespace ForMeWorldCityMaterials
{
namespace Mass=ForMeWorldCityProjection;
namespace Details=ForMeWorldCityDetails;
using Mass::GlobalPosition;
using Mass::RenderPosition;
using Mass::Snapshot;
using Pair=std::array<double,2>;
constexpr std::size_t MATERIAL_COUNT=13,MAX_SOLIDS=Details::MAX_COMPONENTS+Mass::MAX_BUILDINGS;
constexpr std::array<std::string_view,MATERIAL_COUNT> IDS{"FORME-MAT-CITY-BASE","FORME-MAT-CITY-ROOF",
    "FORME-MAT-COMMERCIAL-ACCENT","FORME-MAT-COMMERCIAL-WALL","FORME-MAT-LEISURE-ACCENT","FORME-MAT-LEISURE-WALL",
    "FORME-MAT-MIXED-ACCENT","FORME-MAT-MIXED-WALL","FORME-MAT-PUBLIC-ACCENT","FORME-MAT-PUBLIC-WALL",
    "FORME-MAT-RESIDENTIAL-ACCENT","FORME-MAT-RESIDENTIAL-WALL","FORME-MAT-ROOF-CROWN-ACCENT"};
struct Material
{
    std::string_view id;
    GlobalPosition base_color_linear_rgb;
    double roughness,metallic;
};
struct Face
{
    std::string_view face,material_id;
    std::array<std::uint32_t,2> triangle_indices;
    std::array<std::uint32_t,4> vertex_indices;
    std::array<Pair,4> uv_m;
};
struct Solid
{
    std::string_view source_solid_id,parent_instance_id,kind;
    std::array<Face,6> faces;
};
struct Source
{
    int schema_version;
    std::string_view classification,world_id,tile_id,coordinate_system,provenance,uv_units;
    std::size_t material_count,solid_count,face_count,triangle_count,face_corner_count;
    std::string_view source_mass_sha256,source_details_sha256,source_palette_sha256,terrain_sha256,source_inventory_sha256;
    std::span<const Material> materials;
    std::span<const Solid> solids;
};
struct MaterialPacket
{
    std::string id;
    RenderPosition base_color_linear_rgb;
    float roughness,metallic;
};
struct FacePacket
{
    std::uint8_t material_index;
    std::array<RenderPosition,4> positions;
    std::array<std::array<float,2>,4> uv_m;
    RenderPosition normal;
    std::array<float,4> tangent;
    std::array<std::uint16_t,6> indices; // face-local corners 0..3
};
struct SolidPacket
{
    std::string source_solid_id,parent_instance_id,kind;
    std::array<FacePacket,6> faces;
};
struct Packet
{
    Details::Packet geometry;
    std::array<MaterialPacket,MATERIAL_COUNT> materials;
    std::vector<SolidPacket> solids;
    static constexpr bool runtimeReady() { return false; }
};
namespace Detail
{
struct Axis { std::size_t index; int sign; };
struct FaceInfo
{
    std::string_view name;
    std::array<std::uint32_t,4> corners;
    Axis u,v;
};
constexpr std::array<FaceInfo,6> FACES{{{"bottom",{0,1,2,3},{0,1},{1,-1}},
    {"roof",{4,5,6,7},{0,1},{1,1}}, {"south",{0,1,4,5},{0,1},{2,1}},
    {"east",{1,2,5,6},{1,1},{2,1}}, {"north",{2,3,6,7},{0,-1},{2,1}},
    {"west",{0,3,4,7},{1,-1},{2,1}}}};
inline std::string_view wall(std::string_view use)
{
    if (use=="residential") return IDS[11];
    if (use=="commercial") return IDS[3];
    if (use=="mixed-use") return IDS[7];
    if (use=="public") return IDS[9];
    if (use=="leisure") return IDS[5];
    return {};
}
inline std::optional<std::size_t> materialIndex(std::string_view id)
{
    const auto it=std::find(IDS.begin(),IDS.end(),id);
    if (it==IDS.end()) return std::nullopt;
    return static_cast<std::size_t>(it-IDS.begin());
}
inline std::optional<std::array<MaterialPacket,MATERIAL_COUNT>> palette(std::span<const Material> input)
{
    if (input.size()!=MATERIAL_COUNT) return std::nullopt;
    std::array<MaterialPacket,MATERIAL_COUNT> out{};
    std::array<bool,MATERIAL_COUNT> seen{};
    for (const auto& m:input)
    {
        const auto i=materialIndex(m.id);
        if (!i || seen[*i] || !std::isfinite(m.roughness) || m.roughness<.6 || m.roughness>1 || m.metallic!=0)
            return std::nullopt;
        auto& dst=out[*i];dst.id=m.id;dst.roughness=static_cast<float>(m.roughness);dst.metallic=0;
        for (std::size_t k=0;k<3;++k)
        {
            if (!std::isfinite(m.base_color_linear_rgb[k]) || m.base_color_linear_rgb[k]<0 || m.base_color_linear_rgb[k]>1)
                return std::nullopt;
            dst.base_color_linear_rgb[k]=static_cast<float>(m.base_color_linear_rgb[k]);
        }
        seen[*i]=true;
    }
    return out;
}
inline RenderPosition unit(Axis a)
{
    RenderPosition r{};r[a.index]=static_cast<float>(a.sign);return r;
}
inline RenderPosition cross(const RenderPosition& a,const RenderPosition& b)
{
    return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};
}
inline double axisUV(const GlobalPosition& p,Axis axis,const GlobalPosition& lo,const GlobalPosition& hi)
{
    return axis.sign==1?p[axis.index]-lo[axis.index]:hi[axis.index]-p[axis.index];
}
// Caller has already validated canonical source geometry and its frame-local
// projection using Mass/Details. Match the exact OAR assignment, preserve seams.
inline std::optional<SolidPacket> projectSolid(const Solid& solid,std::string_view id,std::string_view parent,
    std::string_view kind,std::string_view wall_or_detail,const std::array<GlobalPosition,8>& source,
    const std::array<RenderPosition,8>& local,std::array<bool,MATERIAL_COUNT>& used)
{
    if (solid.source_solid_id!=id || solid.parent_instance_id!=parent || solid.kind!=kind ||
        (kind!="mass" && kind!="facade-panel" && kind!="roof-crown")) return std::nullopt;
    const auto& lo=source[0];const auto& hi=source[6];
    for (std::size_t k=0;k<3;++k)
        if (!std::isfinite(hi[k]-lo[k]) || hi[k]-lo[k]<=0 || hi[k]-lo[k]>128) return std::nullopt;
    SolidPacket out{std::string(id),std::string(parent),std::string(kind),{}};
    auto staged=used;
    for (std::size_t i=0;i<6;++i)
    {
        const auto& spec=FACES[i];const auto& face=solid.faces[i];auto& result=out.faces[i];
        const auto expected=kind=="mass" && i<2?IDS[i]:wall_or_detail;
        const auto material=materialIndex(expected);
        if (!material || face.face!=spec.name || face.material_id!=expected || face.vertex_indices!=spec.corners ||
            face.triangle_indices!=std::array<std::uint32_t,2>{static_cast<std::uint32_t>(2*i),static_cast<std::uint32_t>(2*i+1)})
            return std::nullopt;
        result.material_index=static_cast<std::uint8_t>(*material);staged[*material]=true;
        const auto u=unit(spec.u),v=unit(spec.v);
        result.normal=cross(u,v);result.tangent={u[0],u[1],u[2],1};
        for (std::size_t j=0;j<4;++j)
        {
            const auto corner=spec.corners[j];const auto& p=source[corner];
            const Pair expected_uv{axisUV(p,spec.u,lo,hi),axisUV(p,spec.v,lo,hi)};
            if (face.uv_m[j]!=expected_uv) return std::nullopt;
            result.positions[j]=local[corner];
            result.uv_m[j]={static_cast<float>(expected_uv[0]),static_cast<float>(expected_uv[1])};
        }
        // A metric UV side must remain positive after F32 narrowing as well.
        if (static_cast<float>(hi[spec.u.index]-lo[spec.u.index])<=0 ||
            static_cast<float>(hi[spec.v.index]-lo[spec.v.index])<=0) return std::nullopt;
        std::size_t cursor=0;
        for (std::size_t t=2*i;t<2*i+2;++t)
            for (auto index:Mass::FACES[t])
            {
                const auto it=std::find(spec.corners.begin(),spec.corners.end(),index);
                if (it==spec.corners.end()) return std::nullopt;
                result.indices[cursor++]=static_cast<std::uint16_t>(it-spec.corners.begin());
            }
    }
    used=staged;
    return out;
}
}
inline bool matchesFrame(const Packet& packet,const Snapshot& frame)
{
    return Details::matchesFrame(packet.geometry,frame);
}
// Expected digest text binds supplied source metadata only; no byte hashing,
// palette texture lookup, native renderer/GL or material activation.
inline std::optional<Packet> project(const Mass::City& mass,const Details::Source& details,const Source& source,
    std::string_view expected_mass_digest,std::string_view expected_details_digest,const Snapshot& frame)
{
    if (source.schema_version!=1 || source.classification!="draft-city-material-uv-source-assignments" ||
        source.world_id!=Mass::WORLD || source.tile_id!=Mass::TILE ||
        source.coordinate_system!="FORME_WORLD_GLOBAL_METRES_X_EAST_Y_NORTH_Z_UP" ||
        source.provenance!="Original FORME untextured matte palette; no external assets." ||
        source.uv_units!="metres-per-face-local-origin" || !Mass::Detail::digest(expected_mass_digest) ||
        !Mass::Detail::digest(expected_details_digest) || source.source_mass_sha256!=expected_mass_digest ||
        source.source_details_sha256!=expected_details_digest || !Mass::Detail::digest(source.source_palette_sha256) ||
        source.terrain_sha256!=details.terrain_sha256 || source.source_inventory_sha256!=details.source_inventory_sha256 ||
        source.material_count!=MATERIAL_COUNT || source.solids.empty() || source.solids.size()>MAX_SOLIDS ||
        source.solid_count!=source.solids.size() || source.face_count!=6*source.solid_count ||
        source.triangle_count!=12*source.solid_count || source.face_corner_count!=24*source.solid_count) return std::nullopt;
    auto palette=Detail::palette(source.materials);
    if (!palette) return std::nullopt;
    auto geometry=Details::project(mass,details,expected_mass_digest,frame);
    if (!geometry) return std::nullopt;
    if (source.solid_count!=details.component_count+mass.building_count) return std::nullopt;
    Packet out{std::move(*geometry),std::move(*palette),{}};out.solids.reserve(source.solid_count);
    std::array<bool,MATERIAL_COUNT> used{};
    for (std::size_t g=0;g<mass.buildings.size();++g)
    {
        const auto& b=mass.buildings[g];const auto& bm=out.geometry.mass.buildings[g];
        auto solid=Detail::projectSolid(source.solids[out.solids.size()],b.instance_id,b.instance_id,"mass",
            Detail::wall(b.use),b.vertices,bm.positions,used);
        if (!solid) return std::nullopt;
        out.solids.push_back(std::move(*solid));
        for (std::size_t i=0;i<details.buildings[g].components.size();++i)
        {
            const auto& c=details.buildings[g].components[i];const auto& cm=out.geometry.groups[g].components[i];
            solid=Detail::projectSolid(source.solids[out.solids.size()],c.id,b.instance_id,c.kind,c.material_id,
                c.vertices,cm.positions,used);
            if (!solid) return std::nullopt;
            out.solids.push_back(std::move(*solid));
        }
    }
    if (out.solids.size()!=source.solid_count || !std::all_of(used.begin(),used.end(),[](bool v){return v;}))
        return std::nullopt;
    return out;
}
}

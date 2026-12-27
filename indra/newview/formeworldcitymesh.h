/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcitymaterials.h"

namespace ForMeWorldCityMesh
{
namespace Materials=ForMeWorldCityMaterials;
namespace Mass=ForMeWorldCityProjection;
namespace Details=ForMeWorldCityDetails;
using Mass::RenderPosition;
using Mass::Snapshot;
constexpr std::size_t MAX_GROUP_SOLIDS=Details::MAX_PER_BUILDING+1;
constexpr std::size_t MAX_GROUP_VERTICES=24*MAX_GROUP_SOLIDS,MAX_GROUP_INDICES=36*MAX_GROUP_SOLIDS;
static_assert(MAX_GROUP_VERTICES<=std::numeric_limits<std::uint16_t>::max());
struct SolidIdentity
{
    std::string source_solid_id,parent_instance_id,kind;
};
// Ranges reference the owning group's stable solid table, not a runtime entity.
struct FaceRange
{
    std::size_t solid_index,face_index,first_vertex,first_index;
};
struct Batch
{
    std::uint8_t material_index=0;
    std::vector<RenderPosition> positions,normals;
    std::vector<std::array<float,4>> tangents;
    std::vector<std::array<float,2>> uv_m;
    std::vector<std::uint16_t> indices;
    std::vector<FaceRange> faces;
};
struct Group
{
    std::string parent_instance_id;
    RenderPosition minimum{},maximum{};
    std::vector<SolidIdentity> solids;
    std::vector<Batch> batches; // ascending material index, no empty batches
};
struct Packet
{
    Mass::Packet binding; // only frame metadata retained, not source geometry arrays
    std::array<Materials::MaterialPacket,Materials::MATERIAL_COUNT> materials;
    std::vector<Group> groups;
    static constexpr bool runtimeReady() { return false; }
};
inline bool matchesFrame(const Packet& packet,const Snapshot& frame)
{
    return !packet.groups.empty() && Mass::matchesFrame(packet.binding,frame);
}
namespace Detail
{
// Only internally validated Materials::project output is passed here.
inline std::optional<Packet> batch(Materials::Packet&& source)
{
    if (source.geometry.groups.empty() || source.geometry.groups.size()!=source.geometry.mass.buildings.size() ||
        source.geometry.groups.size()>Mass::MAX_BUILDINGS || source.solids.empty() ||
        source.solids.size()>Materials::MAX_SOLIDS) return std::nullopt;
    Packet out{std::move(source.geometry.mass),std::move(source.materials),{}};
    out.groups.reserve(source.geometry.groups.size());
    std::size_t cursor=0;
    for (std::size_t g=0;g<source.geometry.groups.size();++g)
    {
        if (g>=out.binding.buildings.size()) return std::nullopt;
        const auto& group=source.geometry.groups[g];const auto& mass=out.binding.buildings[g];
        const auto count=group.components.size()+1;
        if (cursor>source.solids.size() || count>MAX_GROUP_SOLIDS || count>source.solids.size()-cursor) return std::nullopt;
        Group result{group.parent_instance_id,mass.minimum,mass.maximum,{},{}};
        result.solids.reserve(count);
        std::array<Batch,Materials::MATERIAL_COUNT> bins{};
        std::array<std::size_t,Materials::MATERIAL_COUNT> face_counts{};
        // Bound and reserve each material bin exactly, preserving source face order.
        for (std::size_t j=0;j<count;++j)
            for (const auto& face:source.solids[cursor+j].faces)
            {
                if (face.material_index>=bins.size()) return std::nullopt;
                ++face_counts[face.material_index];
            }
        for (std::size_t i=0;i<bins.size();++i)
        {
            auto& bin=bins[i];const auto n=face_counts[i];bin.material_index=static_cast<std::uint8_t>(i);
            bin.positions.reserve(4*n);bin.normals.reserve(4*n);bin.tangents.reserve(4*n);bin.uv_m.reserve(4*n);
            bin.indices.reserve(6*n);bin.faces.reserve(n);
        }
        for (std::size_t j=0;j<count;++j)
        {
            auto& solid=source.solids[cursor++];
            result.solids.push_back({std::move(solid.source_solid_id),std::move(solid.parent_instance_id),std::move(solid.kind)});
            for (std::size_t f=0;f<solid.faces.size();++f)
            {
                const auto& face=solid.faces[f];auto& dest=bins[face.material_index];
                const std::size_t base=dest.positions.size(),index=dest.indices.size();
                if (base+4>MAX_GROUP_VERTICES || index+6>MAX_GROUP_INDICES) return std::nullopt;
                dest.faces.push_back({j,f,base,index});
                for (std::size_t v=0;v<4;++v)
                {
                    const auto& p=face.positions[v];dest.positions.push_back(p);dest.normals.push_back(face.normal);
                    dest.tangents.push_back(face.tangent);dest.uv_m.push_back(face.uv_m[v]);
                    for (std::size_t k=0;k<3;++k)
                    {
                        result.minimum[k]=std::min(result.minimum[k],p[k]);
                        result.maximum[k]=std::max(result.maximum[k],p[k]);
                    }
                }
                for (auto v:face.indices)
                {
                    if (v>=4) return std::nullopt;
                    dest.indices.push_back(static_cast<std::uint16_t>(base+v));
                }
            }
        }
        result.batches.reserve(bins.size());
        for (auto& bin:bins) if (!bin.faces.empty()) result.batches.push_back(std::move(bin));
        out.groups.push_back(std::move(result));
    }
    if (cursor!=source.solids.size()) return std::nullopt;
    out.binding.buildings.clear();
    return out;
}
}
// Caller supplies source data and the current frame; no bypass of admission.
inline std::optional<Packet> build(const Mass::City& mass,const Details::Source& details,const Materials::Source& source,
    std::string_view expected_mass_digest,std::string_view expected_details_digest,const Snapshot& frame)
{
    auto attributed=Materials::project(mass,details,source,expected_mass_digest,expected_details_digest,frame);
    if (!attributed) return std::nullopt;
    return Detail::batch(std::move(*attributed));
}
}

/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldroadprojection.h"

namespace ForMeWorldRoadAsphalt
{
namespace Road=ForMeWorldRoadProjection;
using Road::Strip;
using Road::Snapshot;
using Road::Pair;
constexpr std::size_t MAX_STATIONS=2048; // OAR coastal source producer
constexpr double REPEAT_METRES=2.1,MAX_WIDTH_METRES=52;
constexpr std::string_view ROAD_ID="ROAD-COAST-01";
constexpr std::string_view MATERIAL_ID="FORME-MAT-POLYHAVEN-ASPHALT-01";
constexpr std::string_view MANIFEST_PATH="source-assets/textures/polyhaven/asphalt_01/material.manifest.json";
constexpr std::string_view MANIFEST_SHA="0edf6556b27238e48406a61e106887304d40eabcedb2eba04c8ca7b4e488671f";
constexpr std::string_view UV_CONVENTION="U signed transverse horizontal metres / repeat; V existing centreline chainage metres / repeat; unwrapped, repeat sampling required";
struct Binding
{
    int schema_version;
    std::string_view classification,road_id,coordinate_system,material_id,material_manifest_path,uv_convention;
    std::string_view source_road_sha256,source_material_manifest_sha256;
    Pair texture_repeat_m;
    std::size_t parent_vertex_count,parent_triangle_count;
    double transverse_width_min_m,transverse_width_max_m;
    std::span<const Pair> source_vertex_uv;
};
struct Packet
{
    Road::Packet ribbon; // unchanged marking UV, geometry and authored shading basis
    std::string material_id,material_manifest_path,source_road_sha256,source_material_manifest_sha256;
    Pair texture_repeat_m{};
    std::vector<std::array<float,2>> texture_uv;
    static constexpr bool runtimeReady() { return false; }
};
namespace Detail
{
inline bool close(double a,double b)
{
    // Two libm hypot implementations can differ by a last-place rounding.
    return std::isfinite(a) && std::isfinite(b) && std::abs(a-b)<=std::abs(b)*1e-12;
}
}
inline bool valid(const Strip& road,const Binding& binding,std::string_view expected_road_digest,
    std::string_view expected_manifest_digest)
{
    if (road.vertices.size()>2*MAX_STATIONS || !Road::valid(road) || road.road_id!=ROAD_ID ||
        binding.schema_version!=1 || binding.classification!="licensed-road-visual-material-source-binding" ||
        binding.road_id!=road.road_id || binding.coordinate_system!=road.coordinate_system ||
        binding.material_id!=MATERIAL_ID || binding.material_manifest_path!=MANIFEST_PATH || binding.uv_convention!=UV_CONVENTION ||
        !Road::Detail::validDigest(expected_road_digest) || binding.source_road_sha256!=expected_road_digest ||
        expected_manifest_digest!=MANIFEST_SHA || binding.source_material_manifest_sha256!=expected_manifest_digest ||
        binding.texture_repeat_m!=Pair{REPEAT_METRES,REPEAT_METRES} || binding.parent_vertex_count!=road.vertices.size() ||
        binding.parent_triangle_count!=road.triangles.size() || binding.source_vertex_uv.size()!=road.vertices.size() ||
        !(binding.transverse_width_min_m>0 && binding.transverse_width_max_m>=binding.transverse_width_min_m &&
          binding.transverse_width_max_m<=MAX_WIDTH_METRES)) return false;
    double width_min=std::numeric_limits<double>::infinity(),width_max=0;
    for (std::size_t i=0;i<road.vertices.size();i+=2)
    {
        const auto& l=road.vertices[i];const auto& r=road.vertices[i+1];
        const auto& u=binding.source_vertex_uv[i];const auto& v=binding.source_vertex_uv[i+1];
        if (l.position[2]!=r.position[2] || l.position[2]<0 || l.position[2]>1200) return false;
        const double w=std::hypot(r.position[0]-l.position[0],r.position[1]-l.position[1]);
        if (!std::isfinite(w) || w<=0 || w>MAX_WIDTH_METRES) return false;
        width_min=std::min(width_min,w);width_max=std::max(width_max,w);
        const double across=w/(2*REPEAT_METRES),along=l.uv[1]/REPEAT_METRES;
        if (!(u[0]<0 && v[0]>0 && u[0]==-v[0]) || !Detail::close(u[0],-across) ||
            !Detail::close(v[0],across) || u[1]!=along || v[1]!=along) return false;
    }
    if (!Detail::close(binding.transverse_width_min_m,width_min) || !Detail::close(binding.transverse_width_max_m,width_max)) return false;
    for (const auto& t:road.triangles)
        if (!Road::Detail::positive(binding.source_vertex_uv[t[0]],binding.source_vertex_uv[t[1]],binding.source_vertex_uv[t[2]])) return false;
    return true;
}
inline bool matchesFrame(const Packet& packet,const Snapshot& frame)
{
    return packet.material_id==MATERIAL_ID && packet.material_manifest_path==MANIFEST_PATH &&
        packet.source_material_manifest_sha256==MANIFEST_SHA && Road::Detail::validDigest(packet.source_road_sha256) &&
        packet.texture_repeat_m==Pair{REPEAT_METRES,REPEAT_METRES} && packet.ribbon.surface==Road::SurfaceKind::Ribbon &&
        packet.ribbon.road_id==ROAD_ID && packet.texture_uv.size()==packet.ribbon.positions.size() &&
        Road::matchesFrame(packet.ribbon,frame);
}
// Caller supplies typed source, expected digest text and selected current frame.
// This neither hashes source buffers nor reads the three approved PNG maps.
// Separate texture UV may be non-isometric on turns/grades; existing authored
// tangent basis is preserved, not rederived or certified for normal-map shaders.
inline std::optional<Packet> build(const Strip& road,const Binding& binding,std::string_view expected_road_digest,
    std::string_view expected_manifest_digest,const Snapshot& frame,std::size_t first_section,std::size_t section_count)
{
    if (!valid(road,binding,expected_road_digest,expected_manifest_digest)) return std::nullopt;
    auto ribbon=Road::projectAttributed(road,frame,first_section,section_count);
    if (!ribbon) return std::nullopt;
    Packet out{std::move(*ribbon),std::string(binding.material_id),std::string(binding.material_manifest_path),
        std::string(binding.source_road_sha256),std::string(binding.source_material_manifest_sha256),binding.texture_repeat_m,{}};
    const std::size_t start=2*first_section,count=out.ribbon.positions.size();
    out.texture_uv.reserve(count);
    for (std::size_t i=0;i<count;++i)
    {
        const auto& uv=binding.source_vertex_uv[start+i];
        const std::array<float,2> narrowed{static_cast<float>(uv[0]),static_cast<float>(uv[1])};
        if (!std::isfinite(narrowed[0]) || !std::isfinite(narrowed[1])) return std::nullopt;
        out.texture_uv.push_back(narrowed);
    }
    for (std::size_t i=0;i<out.ribbon.indices.size();i+=3)
        if (!Road::Detail::positive(out.texture_uv[out.ribbon.indices[i]],out.texture_uv[out.ribbon.indices[i+1]],
            out.texture_uv[out.ribbon.indices[i+2]])) return std::nullopt;
    return out;
}
}

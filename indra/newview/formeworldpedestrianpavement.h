/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldpedestrianprojection.h"

namespace ForMeWorldPedestrianPavement
{
namespace Ped=ForMeWorldPedestrianProjection;
namespace Mass=ForMeWorldCityProjection;
namespace Details=ForMeWorldCityDetails;
using Ped::Snapshot;
using Pair=std::array<double,2>;
using RenderUV=std::array<float,2>;
constexpr std::size_t VERTICES=16794,TRIANGLES=28848,SEAMS=25,SEAM_SAMPLES=182;
constexpr double REPEAT=3.1;
constexpr Pair ANCHOR{3072,4096};
constexpr std::string_view MATERIAL_ID="FORME-MAT-POLYHAVEN-PAVEMENT-04";
constexpr std::string_view MANIFEST_PATH="source-assets/textures/polyhaven/pavement_04/material.manifest.json";
constexpr std::string_view MANIFEST_SHA="51d8b8f10bec5a63c0de75cdde3eeada9fce209b0b93807bacbf426a6b1fc249";
constexpr std::string_view PROMENADE_SHA="5ce8f5a8b2748e2526b3ff97e9042c328e0b2bc6efa52d954dcde001ed99518a";
constexpr std::string_view UV_CONVENTION="U east and V north; tile-relative horizontal metres / repeat, unwrapped. Repeat sampling required; runtime tangent orientation not validated.";
constexpr std::string_view FALLBACK="Exact original promenade source geometry and IDs remain unchanged; fallback is the existing untextured visual.";
struct PieceBinding
{
    std::string_view piece_id;
    std::size_t parent_vertex_count,parent_triangle_count;
    std::span<const Pair> source_vertex_uv;
};
struct Binding
{
    int schema_version;
    std::string_view classification,world_id,tile_id,coordinate_system,material_id,material_manifest_path;
    Pair texture_repeat_m,uv_anchor_xy_m;
    std::string_view uv_convention,fallback,source_promenade_sha256,source_material_manifest_sha256;
    std::size_t piece_count,parent_vertex_count,parent_triangle_count,shared_edge_count,shared_edge_vertex_comparisons;
    std::span<const PieceBinding> pieces;
};
struct PieceUV
{
    std::string piece_id;
    std::vector<RenderUV> texture_uv;
};
struct Packet
{
    Ped::Packet geometry; // unchanged original fallback geometry and tile metre UV
    std::string material_id,material_manifest_path,source_promenade_sha256,source_material_manifest_sha256;
    Pair texture_repeat_m{},uv_anchor_xy_m{};
    std::vector<PieceUV> pieces;
    static constexpr bool runtimeReady() { return false; }
};
namespace Detail
{
template<class UV> inline bool positive(const UV& a,const UV& b,const UV& c)
{
    const double area=(double(b[0])-a[0])*(double(c[1])-a[1])-(double(b[1])-a[1])*(double(c[0])-a[0]);
    return std::isfinite(area) && area>0;
}
inline std::optional<PieceUV> pieceUV(const Ped::Piece& p,const Ped::Mesh& mesh,const PieceBinding& b)
{
    if (!p.id.starts_with(Ped::PREFIX) || p.id.size()>Ped::PREFIX.size()+7 ||
        p.vertices.size()>Ped::MAX_PIECE_VERTICES || p.triangles.size()>TRIANGLES || p.vertices.size()<4 ||
        p.triangles.size()<2 || b.piece_id!=p.id || mesh.id!=p.id || b.parent_vertex_count!=p.vertices.size() ||
        b.parent_triangle_count!=p.triangles.size() || b.source_vertex_uv.size()!=p.vertices.size() ||
        mesh.positions.size()!=p.vertices.size() || mesh.tile_uv_m.size()!=p.vertices.size() || mesh.indices.size()!=3*p.triangles.size())
        return std::nullopt;
    PieceUV out{std::string(p.id),{}};out.texture_uv.reserve(p.vertices.size());
    for (std::size_t i=0;i<p.vertices.size();++i)
    {
        const auto& v=p.vertices[i];const auto& uv=b.source_vertex_uv[i];
        if (!(ANCHOR[0]<=v[0] && v[0]<=ANCHOR[0]+1024 && ANCHOR[1]<=v[1] && v[1]<=ANCHOR[1]+1024) ||
            !(0<=v[2] && v[2]<=1200) ||
            uv!=Pair{(v[0]-ANCHOR[0])/REPEAT,(v[1]-ANCHOR[1])/REPEAT}) return std::nullopt;
        out.texture_uv.push_back({static_cast<float>(uv[0]),static_cast<float>(uv[1])});
    }
    for (std::size_t i=0;i<p.triangles.size();++i)
    {
        const auto& t=p.triangles[i];
        for (std::size_t k=0;k<3;++k) if (t[k]>=p.vertices.size() || mesh.indices[3*i+k]!=t[k]) return std::nullopt;
        if (!positive(b.source_vertex_uv[t[0]],b.source_vertex_uv[t[1]],b.source_vertex_uv[t[2]]) ||
            !positive(out.texture_uv[t[0]],out.texture_uv[t[1]],out.texture_uv[t[2]])) return std::nullopt;
    }
    return out;
}
}
inline bool matchesFrame(const Packet& packet,const Snapshot& frame)
{
    if (packet.material_id!=MATERIAL_ID || packet.material_manifest_path!=MANIFEST_PATH || packet.source_promenade_sha256!=PROMENADE_SHA ||
        packet.source_material_manifest_sha256!=MANIFEST_SHA || packet.texture_repeat_m!=Pair{REPEAT,REPEAT} || packet.uv_anchor_xy_m!=ANCHOR ||
        packet.pieces.size()!=Ped::PIECES || !Ped::matchesFrame(packet.geometry,frame)) return false;
    std::size_t nv=0,nt=0;
    for (std::size_t i=0;i<Ped::PIECES;++i)
    {
        const auto& p=packet.pieces[i];const auto& mesh=packet.geometry.pieces[i];
        if (p.piece_id!=mesh.id || p.texture_uv.size()!=mesh.positions.size() || mesh.tile_uv_m.size()!=mesh.positions.size() ||
            p.texture_uv.size()<4 || p.texture_uv.size()>Ped::MAX_PIECE_VERTICES || p.texture_uv.size()>VERTICES-nv ||
            mesh.indices.size()<6 || mesh.indices.size()%3 || mesh.indices.size()/3>TRIANGLES-nt) return false;
        nv+=p.texture_uv.size();nt+=mesh.indices.size()/3;
    }
    return nv==VERTICES && nt==TRIANGLES;
}
// Caller supplies typed source, exact approved digest labels and current frame.
// This does not compare encoded bytes, prove provenance or install a material.
inline std::optional<Packet> build(const Mass::City& mass,const Details::Source& details,const Ped::Source& source,const Binding& b,
    std::string_view expected_mass_digest,std::string_view expected_details_digest,std::string_view expected_promenade_digest,
    std::string_view expected_manifest_digest,const Snapshot& frame)
{
    if (b.schema_version!=1 || b.classification!="licensed-city-pavement-visual-material-source-binding" || b.world_id!=Mass::WORLD ||
        b.tile_id!=Mass::TILE || b.coordinate_system!=source.coordinate_system || b.material_id!=MATERIAL_ID || b.material_manifest_path!=MANIFEST_PATH ||
        b.texture_repeat_m!=Pair{REPEAT,REPEAT} || b.uv_anchor_xy_m!=ANCHOR || b.uv_convention!=UV_CONVENTION || b.fallback!=FALLBACK ||
        expected_promenade_digest!=PROMENADE_SHA || b.source_promenade_sha256!=expected_promenade_digest || expected_manifest_digest!=MANIFEST_SHA ||
        b.source_material_manifest_sha256!=expected_manifest_digest || b.piece_count!=Ped::PIECES || b.pieces.size()!=Ped::PIECES ||
        source.pieces.size()!=Ped::PIECES || source.piece_count!=Ped::PIECES || b.parent_vertex_count!=VERTICES || source.vertex_count!=VERTICES ||
        b.parent_triangle_count!=TRIANGLES || source.triangle_count!=TRIANGLES || b.shared_edge_count!=SEAMS || source.shared_edge_count!=SEAMS ||
        b.shared_edge_vertex_comparisons!=SEAM_SAMPLES || source.shared_edge_vertex_comparisons!=SEAM_SAMPLES) return std::nullopt;
    std::size_t count=0;
    for (std::size_t i=0;i<Ped::PIECES;++i)
    {
        const auto& p=source.pieces[i];const auto& x=b.pieces[i];
        if (x.piece_id!=p.id || x.parent_vertex_count!=p.vertices.size() || x.parent_triangle_count!=p.triangles.size() ||
            x.source_vertex_uv.size()!=p.vertices.size() || x.source_vertex_uv.size()>VERTICES-count) return std::nullopt;
        count+=x.source_vertex_uv.size();
    }
    if (count!=VERTICES) return std::nullopt;
    auto geometry=Ped::project(mass,details,source,expected_mass_digest,expected_details_digest,frame);
    if (!geometry) return std::nullopt;
    Packet out{std::move(*geometry),std::string(b.material_id),std::string(b.material_manifest_path),std::string(b.source_promenade_sha256),
        std::string(b.source_material_manifest_sha256),b.texture_repeat_m,b.uv_anchor_xy_m,{}};out.pieces.reserve(Ped::PIECES);
    for (std::size_t i=0;i<Ped::PIECES;++i)
    {
        auto piece=Detail::pieceUV(source.pieces[i],out.geometry.pieces[i],b.pieces[i]);
        if (!piece) return std::nullopt;
        out.pieces.push_back(std::move(*piece));
    }
    std::size_t seams=0,samples=0;
    for (std::size_t i=0;i<Ped::PIECES;++i) for (std::size_t j=i+1;j<Ped::PIECES;++j)
    {
        const auto& a=source.pieces[i];const auto& c=source.pieces[j];const auto edge=Ped::Detail::shared(a.bounds,c.bounds);
        if (!edge) continue;
        const auto ia=Ped::Detail::edgeIndices(a,*edge),ic=Ped::Detail::edgeIndices(c,*edge);
        if (ia.size()<2 || ia.size()!=ic.size()) return std::nullopt;
        for (std::size_t k=0;k<ia.size();++k)
            if (b.pieces[i].source_vertex_uv[ia[k]]!=b.pieces[j].source_vertex_uv[ic[k]] ||
                out.pieces[i].texture_uv[ia[k]]!=out.pieces[j].texture_uv[ic[k]]) return std::nullopt;
        ++seams;samples+=ia.size();
    }
    if (seams!=SEAMS || samples!=SEAM_SAMPLES || !matchesFrame(out,frame)) return std::nullopt;
    return out;
}
}

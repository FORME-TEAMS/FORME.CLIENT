/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldterrainprojection.h"
#include "formeworldterrainlod.h"

namespace ForMeWorldTerrainAttributes
{
using ForMeWorldTerrainProjection::Packet;
using ForMeWorldTerrainProjection::Mesh;
using ForMeWorldTerrainProjection::Snapshot;
using ForMeWorldCoordinates::GlobalPosition;
using ForMeWorldPackageIndex::Pair;
using ForMeWorldPackageIndex::TileInfo;
using Normal=std::array<float,3>;
using Tangent=std::array<float,4>;
using WorldUv=std::array<float,2>;
enum class Edge : std::size_t { West, East, South, North };
struct EdgeSamples
{
    std::string_view neighbor_id;
    std::size_t resolution=0,stride=0;
    // Ordered south->north for W/E, west->east for S/N. Explicit data only.
    std::span<const GlobalPosition> shared,inward;
};
using Neighbors=std::array<std::optional<EdgeSamples>,4>;
struct UvProfile
{
    Pair origin{}; // stable world anchor, NOT moving render origin
    double metres_per_repeat=0;
};
struct BatchAttributes
{
    std::vector<Normal> normals;
    std::vector<Tangent> tangents;
    std::vector<WorldUv> world_uv;
};
enum class BasisSource { MeshSlope, RawSampleSlope };
struct AttributedPacket
{
    Packet projection;
    UvProfile uv_profile;
    std::array<bool,4> neighbor_used{};
    std::vector<BatchAttributes> attributes;
    BasisSource basis_source=BasisSource::MeshSlope;
    static constexpr bool runtimeReady() { return false; }
};

namespace Detail
{
inline const GlobalPosition& edgeVertex(const Mesh& mesh,Edge edge,std::size_t n)
{
    const std::size_t side=mesh.source_axis.size();
    switch (edge)
    {
    case Edge::West: return mesh.vertices[n*side];
    case Edge::East: return mesh.vertices[n*side+side-1];
    case Edge::South: return mesh.vertices[n];
    case Edge::North: return mesh.vertices[(side-1)*side+n];
    }
    return mesh.vertices.front(); // only internal valid enum values are used
}
inline double gridCoordinate(double origin,std::size_t sample,std::size_t last)
{
    constexpr double size=ForMeWorldTerrain::TILE_METRES;
    return sample==last ? origin+size : origin+static_cast<double>(sample)*(size/static_cast<double>(last));
}
inline bool edgeValid(const Mesh& mesh,const TileInfo& tile,Edge edge,const EdgeSamples& samples)
{
    const std::size_t side=mesh.source_axis.size(),last=mesh.source_axis.back();
    if (samples.resolution!=last+1 || samples.stride!=mesh.stride ||
        samples.shared.size()!=side || samples.inward.size()!=side) return false;
    int x=tile.x,y=tile.y;
    switch(edge)
    {
    case Edge::West: --x; break;
    case Edge::East: ++x; break;
    case Edge::South: --y; break;
    case Edge::North: ++y; break;
    default: return false;
    }
    if (!ForMeWorldPackageIndex::tileId(samples.neighbor_id,x,y)) return false;
    constexpr double size=ForMeWorldTerrain::TILE_METRES;
    const bool horizontal=edge==Edge::West || edge==Edge::East;
    const bool lower=edge==Edge::West || edge==Edge::South;
    const std::size_t inward_sample=mesh.source_axis[lower ? side-2 : 1];
    const double inward_axis=gridCoordinate((horizontal ? x : y)*size,inward_sample,last);
    for (std::size_t n=0;n<side;++n)
    {
        const auto& shared=edgeVertex(mesh,edge,n);
        if (samples.shared[n]!=shared) return false;
        const auto& inward=samples.inward[n];
        if (inward[0]!=(horizontal ? inward_axis : shared[0]) ||
            inward[1]!=(horizontal ? shared[1] : inward_axis) || !std::isfinite(inward[2])) return false;
    }
    return true;
}
inline std::optional<Normal> slopeNormal(const GlobalPosition& west,const GlobalPosition& east,
                                        const GlobalPosition& south,const GlobalPosition& north)
{
    const double dx=east[0]-west[0],dy=north[1]-south[1];
    if (!std::isfinite(dx) || !std::isfinite(dy) || dx<=0 || dy<=0) return std::nullopt;
    const double sx=(east[2]-west[2])/dx, sy=(north[2]-south[2])/dy;
    if (!std::isfinite(sx) || !std::isfinite(sy)) return std::nullopt;
    const double length=std::hypot(sx,sy,1.0);
    if (!std::isfinite(length) || length<=0) return std::nullopt;
    const Normal normal{static_cast<float>(-sx/length),static_cast<float>(-sy/length),static_cast<float>(1.0/length)};
    const double unit=std::hypot(static_cast<double>(normal[0]),static_cast<double>(normal[1]),static_cast<double>(normal[2]));
    if (!std::isfinite(unit) || std::abs(unit-1.0)>1e-6 || normal[2]<=0) return std::nullopt;
    return normal;
}
// Smooth heightfield basis for U east / V north and positive repeat scale.
// This is not triangle-averaged legacy/Mikk tangent generation.
inline std::optional<Tangent> eastTangent(const Normal& normal)
{
    const double nx=normal[0],ny=normal[1],nz=normal[2];
    const double unit=std::hypot(nx,ny,nz);
    if (!std::isfinite(unit) || std::abs(unit-1.0)>1e-6 || nz<=0) return std::nullopt;
    const double length=std::hypot(nx,nz);
    if (!std::isfinite(length) || length<=0) return std::nullopt;
    const Tangent tangent{static_cast<float>(nz/length),0.f,static_cast<float>(-nx/length),1.f};
    const double tx=tangent[0],tz=tangent[2];
    const double tangent_unit=std::hypot(tx,tz),dot=nx*tx+nz*tz;
    // B = +cross(N,T), pointing toward increasing V (north).
    const double bx=ny*tz,by=nz*tx-nx*tz,bz=-ny*tx;
    const double bitangent_unit=std::hypot(bx,by,bz);
    if (!std::isfinite(tangent_unit) || !std::isfinite(dot) || !std::isfinite(bitangent_unit) ||
        std::abs(tangent_unit-1.0)>1e-6 || std::abs(dot)>1e-6 ||
        std::abs(bitangent_unit-1.0)>2e-6 || tx<=0 || by<=0) return std::nullopt;
    return tangent;
}
inline std::optional<WorldUv> worldUv(const GlobalPosition& vertex,const UvProfile& profile)
{
    if (!std::isfinite(profile.metres_per_repeat) || profile.metres_per_repeat<=0) return std::nullopt;
    WorldUv uv{};
    for (std::size_t axis=0;axis<2;++axis)
    {
        if (!std::isfinite(vertex[axis]) || !std::isfinite(profile.origin[axis])) return std::nullopt;
        const double value=(vertex[axis]-profile.origin[axis])/profile.metres_per_repeat;
        if (!std::isfinite(value) || std::abs(value)>std::numeric_limits<float>::max()) return std::nullopt;
        uv[axis]=static_cast<float>(value);
    }
    return uv;
}
}

namespace Detail
{
// Shared batch preparation. The existing mesh-slope mode and opt-in
// RAW32 sample-slope mode differ only by their normal provider.
template<class NormalProvider>
inline std::optional<AttributedPacket> buildGrid(const Mesh& mesh,Packet&& projected,
    const UvProfile& profile,const std::array<bool,4>& used,BasisSource basis,NormalProvider normalAt)
{
    const std::size_t side=mesh.source_axis.size();
    std::vector<Normal> normals;
    std::vector<Tangent> tangents;
    std::vector<WorldUv> uvs;
    normals.reserve(mesh.vertices.size()); tangents.reserve(mesh.vertices.size()); uvs.reserve(mesh.vertices.size());
    for (std::size_t r=0;r<side;++r)
        for (std::size_t c=0;c<side;++c)
        {
            const auto& center=mesh.vertices[r*side+c];
            const auto normal=normalAt(r,c);
            const auto tangent=normal ? eastTangent(*normal) : std::nullopt;
            const auto uv=worldUv(center,profile);
            if (!normal || !tangent || !uv || (c && (*uv)[0]<=uvs.back()[0]) ||
                (r && (*uv)[1]<=uvs[(r-1)*side+c][1])) return std::nullopt;
            normals.push_back(*normal); tangents.push_back(*tangent); uvs.push_back(*uv);
        }
    AttributedPacket result{std::move(projected),profile,used,{},basis};
    result.attributes.reserve(result.projection.batches.size());
    for (const auto& batch:result.projection.batches)
    {
        BatchAttributes attributes;
        attributes.normals.reserve(batch.positions.size()); attributes.tangents.reserve(batch.positions.size()); attributes.world_uv.reserve(batch.positions.size());
        for (std::size_t r=0;r<batch.rows;++r)
            for (std::size_t c=0;c<batch.columns;++c)
            {
                const auto n=(batch.row_begin+r)*side+batch.column_begin+c;
                attributes.normals.push_back(normals[n]); attributes.tangents.push_back(tangents[n]); attributes.world_uv.push_back(uvs[n]);
            }
        result.attributes.push_back(std::move(attributes));
    }
    return result;
}
}

// CPU attributes for a future runtime-owned drawable. world_uv is NOT legacy
// ownership/composition tex0/tex1; material binding and GL are absent.
inline std::optional<AttributedPacket> build(const Mesh& mesh,const Snapshot& frame,
    const UvProfile& profile,const Neighbors& neighbors={})
{
    auto projected=ForMeWorldTerrainProjection::project(mesh,frame);
    const auto selected=ForMeWorldTerrainProjection::selectedTile(frame,mesh.tile_id);
    if (!projected || !selected) return std::nullopt;
    const std::size_t side=mesh.source_axis.size();
    std::array<bool,4> used{};
    for (std::size_t edge=0;edge<neighbors.size();++edge)
    {
        if (!neighbors[edge]) continue;
        if (!Detail::edgeValid(mesh,*selected,static_cast<Edge>(edge),*neighbors[edge])) return std::nullopt;
        used[edge]=true;
    }
    return Detail::buildGrid(mesh,std::move(*projected),profile,used,BasisSource::MeshSlope,
        [&](std::size_t r,std::size_t c)
        {
            const auto& center=mesh.vertices[r*side+c];
            const auto& west=c ? mesh.vertices[r*side+c-1] : neighbors[0] ? neighbors[0]->inward[r] : center;
            const auto& east=c+1<side ? mesh.vertices[r*side+c+1] : neighbors[1] ? neighbors[1]->inward[r] : center;
            const auto& south=r ? mesh.vertices[(r-1)*side+c] : neighbors[2] ? neighbors[2]->inward[c] : center;
            const auto& north=r+1<side ? mesh.vertices[(r+1)*side+c] : neighbors[3] ? neighbors[3]->inward[c] : center;
            return Detail::slopeNormal(west,east,south,north);
        });
}

// Each neighbor's chosen stride may be finer, equal, or coarser than this
// tile's. Borrowed source data only; no package trust or activation implied.
struct RawLodNeighbor
{
    const ForMeWorldTerrain::Heightfield* field=nullptr;
    std::size_t stride=0;
};
using RawLodNeighbors=std::array<std::optional<RawLodNeighbor>,4>;

namespace Detail
{
inline std::optional<Normal> rawNormal(const ForMeWorldTerrain::Heightfield& field,
    const RawLodNeighbors& neighbors,std::size_t row,std::size_t column)
{
    const std::size_t last=field.resolution()-1;
    const auto center=field.sample(row,column);
    if (!center) return std::nullopt;
    const auto west=column ? field.sample(row,column-1) : neighbors[0] ? neighbors[0]->field->sample(row,last-1) : center;
    const auto east=column<last ? field.sample(row,column+1) : neighbors[1] ? neighbors[1]->field->sample(row,1) : center;
    const auto south=row ? field.sample(row-1,column) : neighbors[2] ? neighbors[2]->field->sample(last-1,column) : center;
    const auto north=row<last ? field.sample(row+1,column) : neighbors[3] ? neighbors[3]->field->sample(1,column) : center;
    if (!west || !east || !south || !north) return std::nullopt;
    // The RAW32 lattice has fixed nominal spacing independent of selected
    // mesh LOD and render origin. Use raw heights, not conformed edge Z.
    const double step=ForMeWorldTerrain::TILE_METRES/static_cast<double>(last);
    const double dx=step*((column>0 || neighbors[0] ? 1 : 0)+(column<last || neighbors[1] ? 1 : 0));
    const double dy=step*((row>0 || neighbors[2] ? 1 : 0)+(row<last || neighbors[3] ? 1 : 0));
    return slopeNormal({0,0,*west},{dx,0,*east},{0,0,*south},{0,dy,*north});
}
}

// Opt-in source mode: conform geometry to any coarser selected neighbor,
// but derive shading normals from the original RAW32 lattice. Reciprocal
// neighbors give equal basis at shared coarse/fine anchors; between anchors,
// T-junction topology and interpolated-normal continuity remain open.
inline std::optional<AttributedPacket> buildRawLod(
    const ForMeWorldTerrain::Heightfield& field,std::size_t stride,const Snapshot& frame,
    const UvProfile& profile,const RawLodNeighbors& neighbors={})
{
    if (stride==0 || stride>=field.resolution()) return std::nullopt;
    const auto last=field.resolution()-1;
    ForMeWorldTerrainLod::Neighbors coarse{};
    std::array<bool,4> used{};
    for (std::size_t n=0;n<neighbors.size();++n)
    {
        if (!neighbors[n]) continue;
        const auto& source=*neighbors[n];
        if (!source.field || source.stride==0 || source.stride>last ||
            std::max(stride,source.stride)%std::min(stride,source.stride) ||
            !ForMeWorldTerrainLod::Detail::sharedBorder(field,*source.field,
                static_cast<ForMeWorldTerrainLod::Edge>(n))) return std::nullopt;
        if (source.stride>stride) coarse[n]=ForMeWorldTerrainLod::CoarseNeighbor{source.field,source.stride};
        used[n]=true;
    }
    const auto mesh=ForMeWorldTerrainLod::conform(field,stride,coarse);
    if (!mesh) return std::nullopt;
    auto projected=ForMeWorldTerrainProjection::project(*mesh,frame);
    if (!projected) return std::nullopt;
    return Detail::buildGrid(*mesh,std::move(*projected),profile,used,BasisSource::RawSampleSlope,
        [&](std::size_t r,std::size_t c)
        {
            return Detail::rawNormal(field,neighbors,mesh->source_axis[r],mesh->source_axis[c]);
        });
}

// Explicit generated-source pins and chosen LOD for this one synchronous
// build. A supplied edge is required to resolve; omitted edges use the
// existing one-sided boundary policy (not automatic neighbor discovery).
struct CachedSource
{
    std::string_view tile_id,expected_digest;
    std::size_t resolution=0,stride=0;
};
using CachedNeighbors=std::array<std::optional<CachedSource>,4>;

inline std::optional<AttributedPacket> buildCachedRawLod(
    const ForMeWorldFrame::Controller& controller,const ForMeWorldFrame::Attachment& attachment,
    std::uint64_t sequence,const CachedSource& center,const UvProfile& profile,
    const CachedNeighbors& neighbors={})
{
    // Capture only the controller's current accepted frame, never a caller's
    // possibly stale or fabricated snapshot. Controller is single-owner.
    const auto frame=controller.snapshot();
    if (!frame || frame->origin.attachment!=attachment || frame->origin.frame_sequence!=sequence)
        return std::nullopt;
    const auto valid=[](const CachedSource& source)
    {
        return source.resolution>=ForMeWorldTerrain::MIN_RESOLUTION &&
            source.resolution<=ForMeWorldTerrain::MAX_RESOLUTION && source.resolution%256==0 &&
            source.stride>0 && source.stride<source.resolution;
    };
    if (!valid(center)) return std::nullopt;
    const auto tile=ForMeWorldTerrainProjection::selectedTile(*frame,center.tile_id);
    if (!tile) return std::nullopt;
    // The four directions are distinct and never the center. Validate all
    // requested sources before copying. At most five distinct cache fields
    // means aggregate logical sample copies cannot exceed its 64 MiB budget.
    for (std::size_t n=0;n<neighbors.size();++n)
    {
        if (!neighbors[n]) continue;
        const auto& source=*neighbors[n];
        if (!valid(source) || source.resolution!=center.resolution ||
            std::max(center.stride,source.stride)%std::min(center.stride,source.stride))
            return std::nullopt;
        const auto other=ForMeWorldTerrainProjection::selectedTile(*frame,source.tile_id);
        if (!other || !ForMeWorldTerrainLod::Detail::adjacent(*tile,*other,
            static_cast<ForMeWorldTerrainLod::Edge>(n))) return std::nullopt;
    }
    const auto read=[&](const CachedSource& source)
    {
        return controller.copyTerrainSource(attachment,sequence,source.tile_id,
            source.resolution,source.expected_digest);
    };
    const auto field=read(center);
    if (!field) return std::nullopt;
    std::array<std::optional<ForMeWorldTerrain::Heightfield>,4> fields;
    RawLodNeighbors raw{};
    for (std::size_t n=0;n<neighbors.size();++n)
    {
        if (!neighbors[n]) continue;
        fields[n]=read(*neighbors[n]);
        if (!fields[n]) return std::nullopt;
        raw[n]=RawLodNeighbor{&*fields[n],neighbors[n]->stride};
    }
    // Local borrowed pointers never escape; returned packet owns the existing
    // CPU projection/attribute arrays, not the source fields or cache entries.
    // Projection/mesh allocations and snapshot/container overhead are separate
    // from the bounded logical source-copy budget.
    return buildRawLod(*field,center.stride,*frame,profile,raw);
}
}

/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldterrainprojection.h"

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
struct AttributedPacket
{
    Packet projection;
    UvProfile uv_profile;
    std::array<bool,4> neighbor_used{};
    std::vector<BatchAttributes> attributes;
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
    std::vector<Normal> normals;
    std::vector<Tangent> tangents;
    std::vector<WorldUv> uvs;
    normals.reserve(mesh.vertices.size()); tangents.reserve(mesh.vertices.size()); uvs.reserve(mesh.vertices.size());
    for (std::size_t r=0;r<side;++r)
        for (std::size_t c=0;c<side;++c)
        {
            const auto& center=mesh.vertices[r*side+c];
            const auto& west=c ? mesh.vertices[r*side+c-1] : neighbors[0] ? neighbors[0]->inward[r] : center;
            const auto& east=c+1<side ? mesh.vertices[r*side+c+1] : neighbors[1] ? neighbors[1]->inward[r] : center;
            const auto& south=r ? mesh.vertices[(r-1)*side+c] : neighbors[2] ? neighbors[2]->inward[c] : center;
            const auto& north=r+1<side ? mesh.vertices[(r+1)*side+c] : neighbors[3] ? neighbors[3]->inward[c] : center;
            const auto normal=Detail::slopeNormal(west,east,south,north);
            const auto tangent=normal ? Detail::eastTangent(*normal) : std::nullopt;
            const auto uv=Detail::worldUv(center,profile);
            if (!normal || !tangent || !uv || (c && (*uv)[0]<=uvs.back()[0]) ||
                (r && (*uv)[1]<=uvs[(r-1)*side+c][1])) return std::nullopt;
            normals.push_back(*normal); tangents.push_back(*tangent); uvs.push_back(*uv);
        }
    AttributedPacket result{std::move(*projected),profile,used,{}};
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

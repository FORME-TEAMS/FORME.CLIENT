/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldterrain.h"
#include <algorithm>
#include <array>
#include <cmath>

namespace ForMeWorldTerrainLod
{
using ForMeWorldTerrain::Heightfield;
using ForMeWorldTerrain::Mesh;
using ForMeWorldTerrain::TILE_METRES;
using ForMeWorldPackageIndex::TileInfo;
enum class Edge : std::size_t { West, East, South, North };

// Borrowed for a synchronous build only. A supplied neighbor is source data,
// not a package-identity, filesystem integrity or renderer authority proof.
struct CoarseNeighbor
{
    const Heightfield* field=nullptr;
    std::size_t stride=0;
};
using Neighbors=std::array<std::optional<CoarseNeighbor>,4>;

namespace Detail
{
inline bool adjacent(const TileInfo& fine,const TileInfo& coarse,Edge edge)
{
    int dx=0,dy=0;
    switch (edge)
    {
    case Edge::West: dx=-1; break;
    case Edge::East: dx=1; break;
    case Edge::South: dy=-1; break;
    case Edge::North: dy=1; break;
    default: return false;
    }
    const auto& b=fine.bounds;
    return coarse.x==fine.x+dx && coarse.y==fine.y+dy &&
        ForMeWorldPackageIndex::tileId(coarse.id,coarse.x,coarse.y) &&
        coarse.bounds==ForMeWorldPackageIndex::Rect{
            b[0]+dx*TILE_METRES,b[1]+dy*TILE_METRES,
            b[2]+dx*TILE_METRES,b[3]+dy*TILE_METRES};
}

inline std::optional<float> edgeSample(const Heightfield& field,Edge edge,
    std::size_t n,bool neighbor)
{
    const auto last=field.resolution()-1;
    switch (edge)
    {
    case Edge::West: return field.sample(n,neighbor ? last : 0);
    case Edge::East: return field.sample(n,neighbor ? 0 : last);
    case Edge::South: return field.sample(neighbor ? last : 0,n);
    case Edge::North: return field.sample(neighbor ? 0 : last,n);
    }
    return std::nullopt;
}

inline bool sharedBorder(const Heightfield& fine,const Heightfield& other,Edge edge)
{
    const auto resolution=fine.resolution();
    if (resolution<ForMeWorldTerrain::MIN_RESOLUTION || other.resolution()!=resolution ||
        !adjacent(fine.tile(),other.tile(),edge)) return false;
    for (std::size_t i=0;i<resolution;++i)
    {
        const auto one=edgeSample(fine,edge,i,false);
        const auto two=edgeSample(other,edge,i,true);
        if (!one || !two || *one!=*two) return false;
    }
    return true;
}

inline std::size_t edgeVertex(std::size_t side,Edge edge,std::size_t n)
{
    switch (edge)
    {
    case Edge::West: return n*side;
    case Edge::East: return n*side+side-1;
    case Edge::South: return n;
    case Edge::North: return (side-1)*side+n;
    }
    return 0; // internal caller supplies only the four enum values
}
}

// Nested same-resolution LOD: align the finer edge to each straight coarse
// segment without changing XY, indices, corners, or any interior height.
// This is geometric source conformance only; T-junction topology, GPU
// rounding, mixed-LOD normals, collision and renderer integration are open.
inline std::optional<Mesh> conform(const Heightfield& fine,std::size_t stride,
    const Neighbors& neighbors)
{
    if (stride==0 || stride>=fine.resolution()) return std::nullopt;
    const auto last=fine.resolution()-1;
    // Require entire shared RAW32 border numerically equal, not merely
    // endpoints currently represented by either LOD.
    for (std::size_t n=0;n<neighbors.size();++n)
    {
        if (!neighbors[n]) continue;
        const auto edge=static_cast<Edge>(n);
        const auto& source=*neighbors[n];
        if (!source.field || source.stride<=stride || source.stride>last || source.stride%stride ||
            !Detail::sharedBorder(fine,*source.field,edge)) return std::nullopt;
    }
    auto mesh=fine.mesh(stride);
    if (!mesh) return std::nullopt;
    const auto side=mesh->source_axis.size();
    for (std::size_t n=0;n<neighbors.size();++n)
    {
        if (!neighbors[n]) continue;
        const auto edge=static_cast<Edge>(n);
        const auto coarse=neighbors[n]->stride;
        const std::size_t axis=(edge==Edge::West || edge==Edge::East) ? 1 : 0;
        for (std::size_t i=1;i+1<side;++i)
        {
            const auto sample=mesh->source_axis[i];
            if (sample%coarse==0) continue; // coarse anchors remain raw
            const auto lo=(sample/coarse)*coarse;
            const auto hi=std::min(lo+coarse,last);
            const auto lo_index=lo/stride;
            const auto hi_index=(hi==last) ? side-1 : hi/stride;
            const auto& a=mesh->vertices[Detail::edgeVertex(side,edge,lo_index)];
            const auto& b=mesh->vertices[Detail::edgeVertex(side,edge,hi_index)];
            auto& p=mesh->vertices[Detail::edgeVertex(side,edge,i)];
            const double length=b[axis]-a[axis];
            const double t=(p[axis]-a[axis])/length;
            if (!std::isfinite(length) || length<=0 ||
                !std::isfinite(t) || t<=0 || t>=1) return std::nullopt;
            const double z=std::lerp(a[2],b[2],t);
            if (!std::isfinite(z)) return std::nullopt;
            p[2]=z;
        }
    }
    return mesh;
}
}

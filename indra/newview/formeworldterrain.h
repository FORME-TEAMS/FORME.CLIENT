/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldpackageindex.h"
#include <bit>
#include <cstdint>
#include <span>

namespace ForMeWorldTerrain
{
using ForMeWorldPackageIndex::Index;
using ForMeWorldPackageIndex::TileInfo;
using ForMeWorldCoordinates::GlobalPosition;
constexpr std::size_t MIN_RESOLUTION=256, MAX_RESOLUTION=4096;
constexpr std::size_t MAX_MESH_VERTICES=1048576, MAX_MESH_INDICES=6291456;
constexpr double TILE_METRES=1024.0; // current OAR RAW32 generator profile only

// Full-resolution source-triangle result (global metres), not rendered LOD,
// collider, or authority. A grid edge chooses the positive-side cell except
// at the terminal border; the SW-SE-NW triangle owns the shared diagonal.
struct SurfaceSample
{
    GlobalPosition position{},normal{};
    std::size_t row=0,column=0;
    bool upper_triangle=false;
};

struct Mesh
{
    std::string tile_id;
    std::size_t stride=0;
    std::vector<std::size_t> source_axis;
    std::vector<GlobalPosition> vertices;
    std::vector<std::uint32_t> indices;
    static constexpr bool runtimeReady() { return false; }
};

// Supplied IEEE-754 float32 little-endian RAW32 samples, row south->north,
// column west->east, inclusive border. No path, resource or renderer access.
class Heightfield
{
    TileInfo mTile;
    std::size_t mResolution=0;
    std::vector<float> mSamples;
    Heightfield()=default;
public:
    std::size_t resolution() const { return mResolution; }
    TileInfo tile() const { return mTile; }
    std::optional<float> sample(std::size_t row,std::size_t column) const
    {
        if (mSamples.size()!=mResolution*mResolution || row>=mResolution || column>=mResolution) return std::nullopt;
        return mSamples[row*mResolution+column];
    }
    static std::optional<Heightfield> decode(const Index& index,std::string_view tile_id,
        std::size_t resolution,std::span<const std::byte> bytes)
    {
        static_assert(sizeof(float)==4 && std::numeric_limits<float>::is_iec559);
        if (resolution<MIN_RESOLUTION || resolution>MAX_RESOLUTION || resolution%256 ||
            bytes.size()!=resolution*resolution*4) return std::nullopt;
        std::optional<TileInfo> tile;
        for (const auto& entry:index.tiles())
            if (entry.id==tile_id) { tile=entry; break; }
        if (!tile || tile->bounds[2]-tile->bounds[0]!=TILE_METRES || tile->bounds[3]-tile->bounds[1]!=TILE_METRES)
            return std::nullopt;
        const auto bounds=index.worldBounds();
        Heightfield result;
        result.mTile=std::move(*tile);
        result.mResolution=resolution;
        result.mSamples.reserve(resolution*resolution);
        for (std::size_t offset=0;offset<bytes.size();offset+=4)
        {
            const std::uint32_t bits=std::to_integer<std::uint32_t>(bytes[offset]) |
                (std::to_integer<std::uint32_t>(bytes[offset+1])<<8) |
                (std::to_integer<std::uint32_t>(bytes[offset+2])<<16) |
                (std::to_integer<std::uint32_t>(bytes[offset+3])<<24);
            const float height=std::bit_cast<float>(bits);
            if (!std::isfinite(height) || height<bounds.first[2] || height>bounds.second[2]) return std::nullopt;
            result.mSamples.push_back(height);
        }
        return result;
    }

    // Query the explicit field, with inclusive borders. No implicit logical
    // tile lookup or sample/mesh allocation. Uses the same computed XY lattice
    // and SW-SE-NW / SE-NE-NW split as mesh(1).
    std::optional<SurfaceSample> surfaceAt(double x,double y) const
    {
        if (mResolution<MIN_RESOLUTION || mSamples.size()!=mResolution*mResolution ||
            !std::isfinite(x) || !std::isfinite(y) || x<mTile.bounds[0] || x>mTile.bounds[2] ||
            y<mTile.bounds[1] || y>mTile.bounds[3]) return std::nullopt;
        const auto last=mResolution-1;
        const double step=TILE_METRES/static_cast<double>(last);
        // Binary search the actual binary64 lattice instead of rounding
        // (query-origin)/step, which can misclassify represented boundaries.
        const auto coordinate=[&](std::size_t axis,std::size_t n)
        {return n==last ? mTile.bounds[axis+2] : mTile.bounds[axis]+static_cast<double>(n)*step;};
        const auto cell=[&](std::size_t axis,double query)
        {
            std::size_t low=0,high=last;
            while(high-low>1)
            {
                const auto mid=low+(high-low)/2;
                if (coordinate(axis,mid)<=query) low=mid; else high=mid;
            }
            return low;
        };
        const auto c=cell(0,x),r=cell(1,y);
        const double x0=coordinate(0,c),x1=coordinate(0,c+1);
        const double y0=coordinate(1,r),y1=coordinate(1,r+1);
        const double u=(x-x0)/(x1-x0),v=(y-y0)/(y1-y0);
        const double a=mSamples[r*mResolution+c],b=mSamples[r*mResolution+c+1];
        const double n=mSamples[(r+1)*mResolution+c],d=mSamples[(r+1)*mResolution+c+1];
        const bool upper=u>1-v;
        const double sx=(upper?d-n:b-a)/(x1-x0);
        const double sy=(upper?d-b:n-a)/(y1-y0);
        // Preserve exact shared-border interpolation in both adjacent cells.
        double z;
        if (u==0) z=std::lerp(a,n,v);
        else if (u==1) z=std::lerp(b,d,v);
        else if (v==0) z=std::lerp(a,b,u);
        else if (v==1) z=std::lerp(n,d,u);
        else if (u==1-v) z=std::lerp(b,n,v);
        else if (upper) z=(1-v)*b+(u-(1-v))*d+(1-u)*n;
        else z=((1-v)-u)*a+u*b+v*n;
        const double length=std::hypot(sx,sy,1.0);
        if (!std::isfinite(z) || !std::isfinite(length) || length<=0) return std::nullopt;
        return SurfaceSample{{x,y,z},{-sx/length,-sy/length,1.0/length},r,c,upper};
    }

    // Uniform source-index stride with the final N-1 border always retained.
    // Same-resolution/same-stride shared borders agree when source heights do;
    // mixed LOD stitching, normals, textures and collision are not implemented.
    std::optional<Mesh> mesh(std::size_t stride) const
    {
        if (mResolution<MIN_RESOLUTION || mSamples.size()!=mResolution*mResolution || stride==0 || stride>=mResolution)
            return std::nullopt;
        const std::size_t last=mResolution-1;
        const std::size_t side=last/stride+1+(last%stride!=0);
        const std::size_t vertices=side*side, indices=6*(side-1)*(side-1);
        if (vertices>MAX_MESH_VERTICES || indices>MAX_MESH_INDICES) return std::nullopt;
        Mesh result;
        result.tile_id=mTile.id; result.stride=stride;
        result.source_axis.reserve(side);
        for (std::size_t n=0;n<last;n+=stride) result.source_axis.push_back(n);
        result.source_axis.push_back(last);
        const double step=TILE_METRES/static_cast<double>(last);
        std::vector<double> xs,ys;
        xs.reserve(side); ys.reserve(side);
        for (std::size_t n:result.source_axis)
        {
            const double x=n==last ? mTile.bounds[2] : mTile.bounds[0]+static_cast<double>(n)*step;
            const double y=n==last ? mTile.bounds[3] : mTile.bounds[1]+static_cast<double>(n)*step;
            if (!std::isfinite(x) || !std::isfinite(y) || (!xs.empty() && (x<=xs.back() || y<=ys.back()))) return std::nullopt;
            xs.push_back(x); ys.push_back(y);
        }
        result.vertices.reserve(vertices); result.indices.reserve(indices);
        for (std::size_t row=0;row<side;++row)
            for (std::size_t column=0;column<side;++column)
                result.vertices.push_back({xs[column],ys[row],mSamples[result.source_axis[row]*mResolution+result.source_axis[column]]});
        for (std::size_t row=0;row+1<side;++row)
            for (std::size_t column=0;column+1<side;++column)
            {
                const auto a=static_cast<std::uint32_t>(row*side+column);
                const auto b=a+1, c=a+static_cast<std::uint32_t>(side), d=c+1;
                // SW,SE,NW / SE,NE,NW: right-handed +Z winding.
                result.indices.insert(result.indices.end(),{a,b,c,b,d,c});
            }
        return result;
    }
};
}

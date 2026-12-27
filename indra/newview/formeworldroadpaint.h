/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldroadprojection.h"

namespace ForMeWorldRoadPaint
{
using ForMeWorldRoadProjection::Strip;
using ForMeWorldRoadProjection::Packet;
using ForMeWorldFrame::Snapshot;
constexpr std::size_t MIN_DIMENSION=16,MAX_DIMENSION=1024;
constexpr std::size_t MAX_MIP_LEVELS=11,MAX_MIP_RG_BYTES=2796202;
constexpr std::size_t MAX_STATIONS=2048;
constexpr std::string_view EDGE_MATERIAL="FORME-ROAD-EDGE-PAINT";
constexpr std::string_view CENTRE_MATERIAL="FORME-ROAD-CENTRE-PAINT";
constexpr double PERIOD_M=10,ON_M=4;

struct Band
{
    std::string_view id,material_id;
    std::array<double,2> u_bounds;
    std::optional<double> dash_on_m,dash_period_m;
};
// Typed authored paint metadata only; no overlay triangles are admitted as
// renderer geometry, and the declared pin does not authenticate source bytes.
struct Profile
{
    int schema_version;
    std::string_view classification,road_id,coordinate_system,source_strip_sha256;
    std::size_t source_face_count,surface_count;
    std::array<Band,3> bands;
};
struct Mask
{
    std::string road_id,source_strip_sha256;
    std::size_t width=0,height=0;
    // Row major, interleaved R=edge, G=centre, linear U8 coverage (not sRGB).
    // First row begins at V=0. One period in V, entire [0,1] road U.
    std::vector<std::uint8_t> rg;
    static constexpr double periodMetres() { return PERIOD_M; }
    static constexpr bool runtimeReady() { return false; }
};
struct PaintedRibbon
{
    Packet ribbon;
    Mask mask;
    static constexpr bool runtimeReady() { return false; }
};
struct MipChain
{
    // Largest to smallest, no stored duplicate base mask.
    std::vector<Mask> levels;
    static constexpr bool runtimeReady() { return false; }
};
struct PaintedMipRibbon
{
    Packet ribbon;
    MipChain chain;
    static constexpr bool runtimeReady() { return false; }
};
namespace Detail
{
inline bool validDimension(std::size_t n)
{
    return n>=MIN_DIMENSION && n<=MAX_DIMENSION && (n&(n-1))==0;
}
inline bool bandMatches(const Band& band,std::string_view id,std::string_view material,
    std::array<double,2> bounds,bool dashed)
{
    return band.id==id && band.material_id==material && band.u_bounds==bounds &&
        (dashed ? band.dash_on_m==ON_M && band.dash_period_m==PERIOD_M :
                  !band.dash_on_m && !band.dash_period_m);
}
// Integer intersections: authored U thousandths and V tenths of a period.
// Pixel box [i*S,(i+1)*S] versus authored band [low*N,high*N].
// No floating rounding or sampling near band boundaries is needed.
inline std::uint32_t overlap(std::uint32_t i,std::uint32_t n,std::uint32_t scale,
    std::uint32_t low,std::uint32_t high)
{
    const auto first=std::max(i*scale,low*n),last=std::min((i+1)*scale,high*n);
    return last>first ? last-first : 0;
}
inline std::uint8_t quantize(std::uint32_t numerator,std::uint32_t denominator)
{
    return static_cast<std::uint8_t>((numerator*255+denominator/2)/denominator);
}
inline Mask makeMask(const Strip& road,std::string_view digest,std::size_t width,std::size_t height)
{
    Mask mask{std::string(road.road_id),std::string(digest),width,height,{}};
    mask.rg.reserve(width*height*2); // At most 2 MiB.
    const auto w=static_cast<std::uint32_t>(width),h=static_cast<std::uint32_t>(height);
    for (std::uint32_t y=0;y<h;++y)
    {
        const auto dash=overlap(y,h,10,0,4);
        for (std::uint32_t x=0;x<w;++x)
        {
            const auto edge=overlap(x,w,1000,45,55)+overlap(x,w,1000,945,955);
            const auto centre=overlap(x,w,1000,495,505);
            mask.rg.push_back(quantize(edge,1000));
            mask.rg.push_back(quantize(centre*dash,10000));
        }
    }
    return mask;
}
}
// Exact v1 producer-specific profile, not a lane graph or traffic rule. The
// underlying typed Strip has no physical-width field; this is authored UV.
inline bool valid(const Strip& road,const Profile& profile,std::string_view expected_strip_sha256)
{
    if (!ForMeWorldRoadProjection::valid(road) || road.road_id!="ROAD-COAST-01" ||
        road.vertices.size()/2>MAX_STATIONS || profile.schema_version!=1 ||
        profile.classification!="draft-road-paint-source-geometry" ||
        profile.road_id!=road.road_id || profile.coordinate_system!=road.coordinate_system ||
        !ForMeWorldRoadProjection::Detail::validDigest(expected_strip_sha256) ||
        profile.source_strip_sha256!=expected_strip_sha256 ||
        profile.source_face_count!=road.triangles.size() || profile.surface_count!=profile.bands.size() ||
        !Detail::bandMatches(profile.bands[0],"left-accent",EDGE_MATERIAL,{.045,.055},false) ||
        !Detail::bandMatches(profile.bands[1],"centre-accent",CENTRE_MATERIAL,{.495,.505},true) ||
        !Detail::bandMatches(profile.bands[2],"right-accent",EDGE_MATERIAL,{.945,.955},false)) return false;
    for (std::size_t i=0;i<road.vertices.size();++i)
    {
        const auto& v=road.vertices[i];
        if (v.uv[1]>20000 || v.position[0]>8192 || v.position[1]>8192 ||
            v.position[2]<0 || v.position[2]>1200 ||
            (i>=2 && v.uv[1]-road.vertices[i-2].uv[1]>128)) return false;
    }
    for (const auto& face:road.triangles)
        if (ForMeWorldRoadProjection::Detail::crossXY(road.vertices[face[0]].position,
            road.vertices[face[1]].position,road.vertices[face[2]].position)<=1e-7) return false;
    return true;
}
// Explicit frame-bound attributed ribbon and coverage mask, both or neither.
// A future renderer would sample U clamped, V/periodMetres() repeated, linear
// coverage channels. No texture objects, filtering, mips, GL or decal draw.
inline std::optional<PaintedRibbon> build(const Strip& road,const Profile& profile,std::string_view expected_strip_sha256,
    const Snapshot& frame,std::size_t first_section,std::size_t section_count,std::size_t width,std::size_t height)
{
    if (!Detail::validDimension(width) || !Detail::validDimension(height) ||
        !valid(road,profile,expected_strip_sha256)) return std::nullopt;
    auto ribbon=ForMeWorldRoadProjection::projectAttributed(road,frame,first_section,section_count);
    if (!ribbon) return std::nullopt;
    return PaintedRibbon{std::move(*ribbon),Detail::makeMask(road,expected_strip_sha256,width,height)};
}

// Explicit full analytic mip chain for the same authored source. Every level
// integrates the original period, not the preceding level's quantized bytes.
// Rectangular levels halve each axis independently down to one texel. No GPU
// mip generator, filtering, texture upload or interpretation is performed.
inline std::optional<PaintedMipRibbon> buildMipChain(const Strip& road,const Profile& profile,
    std::string_view expected_strip_sha256,const Snapshot& frame,std::size_t first_section,
    std::size_t section_count,std::size_t width,std::size_t height)
{
    if (!Detail::validDimension(width) || !Detail::validDimension(height) ||
        !valid(road,profile,expected_strip_sha256)) return std::nullopt;
    auto ribbon=ForMeWorldRoadProjection::projectAttributed(road,frame,first_section,section_count);
    if (!ribbon) return std::nullopt;
    MipChain chain;
    chain.levels.reserve(MAX_MIP_LEVELS);
    std::size_t bytes=0;
    while (true)
    {
        const auto count=2*width*height; // validated 1..1024, no overflow
        if (chain.levels.size()>=MAX_MIP_LEVELS || count>MAX_MIP_RG_BYTES-bytes) return std::nullopt;
        chain.levels.push_back(Detail::makeMask(road,expected_strip_sha256,width,height));
        bytes+=count;
        if (width==1 && height==1) break;
        width=std::max<std::size_t>(1,width/2);height=std::max<std::size_t>(1,height/2);
    }
    return PaintedMipRibbon{std::move(*ribbon),std::move(chain)};
}
}

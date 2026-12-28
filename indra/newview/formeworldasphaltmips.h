/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldroadasphalt.h"

namespace ForMeWorldAsphaltMips
{
namespace Asphalt=ForMeWorldRoadAsphalt;
constexpr std::size_t SIDE=1024,PIXELS=SIDE*SIDE,LEVEL_COUNT=11;
constexpr std::size_t MAX_OUTPUT_BYTES=7*1398101; // RGB + RGB + L, all levels
constexpr std::size_t MAX_WORKING_SAMPLES=PIXELS+PIXELS/4; // previous + next, seven double scalars/sample
constexpr std::string_view BASE_PNG_SHA="106b286e2b6dcff33e74e1f6ab60c243a2d935c0cd6ee903cf70d7b9c6f600d4";
constexpr std::string_view NORMAL_PNG_SHA="72c296befb1c074f48d08da421a5793b3931deca62421069beee250df48fb2c1";
constexpr std::string_view ROUGHNESS_PNG_SHA="ba3d14f68c2da963077de404802627aeab600d1a01235d9a3c994a773e2a5bd8";
struct Input
{
    std::string_view material_id,manifest_sha256,base_png_sha256,normal_png_sha256,roughness_png_sha256;
    std::size_t width,height;
    std::span<const std::uint8_t> base_srgb,normal_gl,roughness_linear; // tightly packed RGB/RGB/L, same row order
};
struct Level
{
    std::size_t width=0,height=0;
    std::vector<std::uint8_t> base_srgb,normal_gl,roughness_linear;
};
struct Chain
{
    std::string material_id,manifest_sha256,base_png_sha256,normal_png_sha256,roughness_png_sha256;
    std::vector<Level> levels;
    static constexpr bool runtimeReady() { return false; }
};
namespace Detail
{
using Vec=std::array<double,3>;
struct Sample
{
    Vec base{},mean_normal{};
    double roughness_byte=0;
};
inline double srgbLinear(std::uint8_t byte)
{
    const double s=byte/255.;return s<=.04045?s/12.92:std::pow((s+.055)/1.055,2.4);
}
inline std::uint8_t unitByte(double x)
{
    return static_cast<std::uint8_t>(std::floor(255*std::clamp(x,0.,1.)+.5));
}
inline std::uint8_t srgbByte(double value)
{
    const double x=std::clamp(value,0.,1.);
    return unitByte(x<=.0031308?12.92*x:1.055*std::pow(x,1./2.4)-.055);
}
inline std::optional<Vec> sourceNormal(const std::uint8_t* src)
{
    Vec v{};for (std::size_t k=0;k<3;++k) v[k]=2.*src[k]/255-1;
    const double length=std::hypot(v[0],v[1],v[2]);
    // Approved source maps encode near-unit tangent-space normals in the
    // positive-Z hemisphere. GL +Y is kept as authored, never green-flipped.
    if (!std::isfinite(length) || length<.98 || length>1.02 || v[2]<=0) return std::nullopt;
    for (double& component:v) component/=length;
    return v;
}
inline std::optional<std::array<std::uint8_t,3>> normalByte(const Vec& v)
{
    const double length=std::hypot(v[0],v[1],v[2]);
    if (!std::isfinite(length) || length<=1e-12 || v[2]<=0) return std::nullopt;
    return std::array<std::uint8_t,3>{unitByte((v[0]/length+1)/2),unitByte((v[1]/length+1)/2),unitByte((v[2]/length+1)/2)};
}
// Shared bounded numeric core; approved-material wrappers must validate all
// declared digest/identity labels first. No encoded-byte proof or IO here.
inline std::optional<Chain> buildPixels(const Input& input)
{
    if (input.material_id.empty() || input.material_id.size()>64 || input.manifest_sha256.size()!=64 ||
        input.base_png_sha256.size()!=64 || input.normal_png_sha256.size()!=64 || input.roughness_png_sha256.size()!=64 ||
        input.width!=SIDE || input.height!=SIDE || input.base_srgb.size()!=3*PIXELS ||
        input.normal_gl.size()!=3*PIXELS || input.roughness_linear.size()!=PIXELS) return std::nullopt;
    std::array<double,256> linear{};
    for (std::size_t i=0;i<linear.size();++i) linear[i]=Detail::srgbLinear(static_cast<std::uint8_t>(i));
    std::vector<Detail::Sample> current(PIXELS);
    for (std::size_t i=0;i<PIXELS;++i)
    {
        const auto n=Detail::sourceNormal(input.normal_gl.data()+3*i);
        if (!n) return std::nullopt;
        auto& sample=current[i];sample.mean_normal=*n;
        for (std::size_t k=0;k<3;++k) sample.base[k]=linear[input.base_srgb[3*i+k]];
        sample.roughness_byte=input.roughness_linear[i];
    }
    Chain out{std::string(input.material_id),std::string(input.manifest_sha256),std::string(input.base_png_sha256),
        std::string(input.normal_png_sha256),std::string(input.roughness_png_sha256),{}};
    out.levels.reserve(LEVEL_COUNT);
    Level base;base.width=SIDE;base.height=SIDE;
    base.base_srgb.assign(input.base_srgb.begin(),input.base_srgb.end());
    base.normal_gl.assign(input.normal_gl.begin(),input.normal_gl.end());
    base.roughness_linear.assign(input.roughness_linear.begin(),input.roughness_linear.end());
    out.levels.push_back(std::move(base));
    std::size_t side=SIDE;
    while (side>1)
    {
        const auto next_side=side/2;
        std::vector<Detail::Sample> next(next_side*next_side);
        Level level;level.width=next_side;level.height=next_side;
        level.base_srgb.reserve(3*next.size());level.normal_gl.reserve(3*next.size());level.roughness_linear.reserve(next.size());
        for (std::size_t y=0;y<next_side;++y) for (std::size_t x=0;x<next_side;++x)
        {
            auto& dst=next[y*next_side+x];const auto a=2*y*side+2*x;
            const std::array<std::size_t,4> indices{a,a+1,a+side,a+side+1};
            // Every level is the box mean of original decoded samples. Carry
            // unquantized, unnormalized means; normalize only the emitted normal,
            // so no recursive renormalization bias or byte requantization occurs.
            for (std::size_t k=0;k<3;++k)
            {
                for (auto i:indices) {dst.base[k]+=current[i].base[k]*.25;dst.mean_normal[k]+=current[i].mean_normal[k]*.25;}
                level.base_srgb.push_back(Detail::srgbByte(dst.base[k]));
            }
            for (auto i:indices) dst.roughness_byte+=current[i].roughness_byte*.25;
            level.roughness_linear.push_back(static_cast<std::uint8_t>(std::floor(dst.roughness_byte+.5)));
            const auto encoded=Detail::normalByte(dst.mean_normal);
            if (!encoded) return std::nullopt;
            level.normal_gl.insert(level.normal_gl.end(),encoded->begin(),encoded->end());
        }
        out.levels.push_back(std::move(level));current=std::move(next);side=next_side;
    }
    return out;
}
inline bool chainShape(const Chain& chain)
{
    if (chain.levels.size()!=LEVEL_COUNT) return false;
    for (std::size_t i=0;i<LEVEL_COUNT;++i)
    {
        const auto side=SIDE>>i,pixels=side*side;
        const auto& level=chain.levels[i];
        if (level.width!=side || level.height!=side || level.base_srgb.size()!=3*pixels ||
            level.normal_gl.size()!=3*pixels || level.roughness_linear.size()!=pixels) return false;
    }
    return true;
}
}
// Caller supplies already-decoded raw rows and declared exact approved source
// PNG/manifest pins. These text comparisons do not verify encoded bytes,
// provenance, decoding or package trust. No image IO, GL or shader behavior.
inline std::optional<Chain> build(const Input& input,std::string_view expected_manifest_digest)
{
    if (input.material_id!=Asphalt::MATERIAL_ID || expected_manifest_digest!=Asphalt::MANIFEST_SHA ||
        input.manifest_sha256!=expected_manifest_digest || input.base_png_sha256!=BASE_PNG_SHA ||
        input.normal_png_sha256!=NORMAL_PNG_SHA || input.roughness_png_sha256!=ROUGHNESS_PNG_SHA) return std::nullopt;
    return Detail::buildPixels(input);
}
// Metadata and shape compatibility only; no texture binding or activation.
inline bool matchesMaterial(const Chain& chain,const Asphalt::Packet& road)
{
    return chain.material_id==Asphalt::MATERIAL_ID && road.material_id==chain.material_id &&
        road.material_manifest_path==Asphalt::MANIFEST_PATH && chain.manifest_sha256==Asphalt::MANIFEST_SHA &&
        road.source_material_manifest_sha256==chain.manifest_sha256 && chain.base_png_sha256==BASE_PNG_SHA &&
        chain.normal_png_sha256==NORMAL_PNG_SHA && chain.roughness_png_sha256==ROUGHNESS_PNG_SHA && Detail::chainShape(chain);
}
}

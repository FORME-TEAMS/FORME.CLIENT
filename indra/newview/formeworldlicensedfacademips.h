/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldlicensedfacadematerial.h"
#include "formeworldasphaltmips.h"

namespace ForMeWorldLicensedFacadeMips
{
namespace Source=ForMeWorldLicensedFacadeMaterial;
namespace Color=ForMeWorldAsphaltMips::Detail;
using Source::Image;
using Source::Snapshot;
constexpr std::size_t SIDE=Source::SIDE,LEVEL_COUNT=12;
constexpr std::size_t MAX_OUTPUT_BYTES=20*5592405;
constexpr std::size_t MAX_REDUCED_BYTES=MAX_OUTPUT_BYTES-Source::OUTPUT_BYTES;
using Reduced=std::array<Image,LEVEL_COUNT-1>;
namespace Detail
{
enum class Mode {Srgb,Glass,Normal,LinearRG};
using Sample=std::array<double,4>;
constexpr std::size_t MAX_WORK_SAMPLES=SIDE*SIDE/4+SIDE*SIDE/16;
constexpr std::size_t MAX_WORK_BYTES=MAX_WORK_SAMPLES*sizeof(Sample);
static_assert(MAX_OUTPUT_BYTES==111848100 && MAX_REDUCED_BYTES==27962020);
inline std::size_t components(Mode mode)
{
    return mode==Mode::Glass?4:mode==Mode::LinearRG?2:3;
}
inline std::array<double,3> normal(const std::array<double,3>& v)
{
    const double n=std::hypot(v[0],v[1],v[2]);
    if (!std::isfinite(n) || n<=1e-12) return {0,0,1};
    return {v[0]/n,v[1]/n,v[2]/n};
}
inline Sample decode(const std::uint8_t* src,Mode mode,const std::array<double,256>& linear)
{
    Sample out{};
    if (mode==Mode::LinearRG) {out[0]=src[0];out[1]=src[1];return out;}
    if (mode==Mode::Normal)
    {
        // JPEG source vectors may be non-unit and have negative Z. Normalize
        // each original vector for equal angular weight, without flipping Y.
        const auto v=normal({2.*src[0]/255-1,2.*src[1]/255-1,2.*src[2]/255-1});
        for (std::size_t k=0;k<3;++k) out[k]=v[k];
        return out;
    }
    const double alpha=mode==Mode::Glass?src[3]/255.:1.;
    for (std::size_t k=0;k<3;++k) out[k]=linear[src[k]]*alpha;
    out[3]=alpha;
    return out;
}
inline void emit(const Sample& s,Mode mode,std::vector<std::uint8_t>& out)
{
    if (mode==Mode::LinearRG)
    {
        for (std::size_t k=0;k<2;++k) out.push_back(static_cast<std::uint8_t>(std::floor(std::clamp(s[k],0.,255.)+.5)));
        return;
    }
    if (mode==Mode::Normal)
    {
        const auto v=normal({s[0],s[1],s[2]});
        for (double k:v) out.push_back(Color::unitByte((k+1)/2));
        return;
    }
    // Straight alpha storage; box filter premultiplied linear-light RGB.
    if (mode==Mode::Glass)
    {
        const auto alpha=Color::unitByte(s[3]);
        for (std::size_t k=0;k<3;++k) out.push_back(alpha>0?Color::srgbByte(s[k]/s[3]):0);
        out.push_back(alpha);
    }
    else for (std::size_t k=0;k<3;++k) out.push_back(Color::srgbByte(s[k]));
}
inline std::optional<Reduced> reduce(const Image& base,Mode mode)
{
    const auto c=components(mode);
    if (!Source::Detail::shape(base,c)) return std::nullopt;
    std::array<double,256> linear{};
    for (std::size_t i=0;i<linear.size();++i) linear[i]=Color::srgbLinear(static_cast<std::uint8_t>(i));
    Reduced levels{};
    std::vector<Sample> current;
    std::size_t side=SIDE;
    for (std::size_t l=0;l<levels.size();++l)
    {
        const auto nextSide=side/2;
        std::vector<Sample> next(nextSide*nextSide);
        auto& image=levels[l];image.width=nextSide;image.height=nextSide;image.components=c;image.pixels.reserve(c*next.size());
        for (std::size_t y=0;y<nextSide;++y) for (std::size_t x=0;x<nextSide;++x)
        {
            auto& dst=next[y*nextSide+x];const auto a=2*y*side+2*x;
            const std::array<std::size_t,4> indices{a,a+1,a+side,a+side+1};
            // Every level is an unquantized mean of original decoded samples,
            // not a recursive average of quantized or renormalized output.
            for (auto i:indices)
            {
                const auto value=l==0?decode(base.pixels.data()+c*i,mode,linear):current[i];
                for (std::size_t k=0;k<4;++k) dst[k]+=value[k]*.25;
            }
            emit(dst,mode,image.pixels);
        }
        current=std::move(next);side=nextSide;
    }
    return levels;
}
inline bool shape(const Reduced& levels,std::size_t c)
{
    for (std::size_t i=0;i<levels.size();++i)
    {
        const auto side=SIDE>>(i+1);const auto& image=levels[i];
        if (image.width!=side || image.height!=side || image.components!=c || image.pixels.size()!=side*side*c) return false;
    }
    return true;
}
}
// Own the original valid B01 source stage as level zero, then seven reduced
// chains (objects/glass share normal and rough-metal). No geometry retention,
// PNG/JPEG decoder, premultiplied GPU format, upload, shader or rendering claim.
class Stage
{
public:
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    Stage(Stage&&)=default;
    Stage& operator=(Stage&&)=default;
    static constexpr bool runtimeReady() {return false;}
    // Explicit transfer completion; invalidates all borrowed image views.
    void discard() && noexcept {mSource.reset();mBase={};mNormals={};mRoughMetal={};}
    const Source::Stage* source() const {return mSource?&*mSource:nullptr;}
    const Image* base(std::size_t map,std::size_t level) const {return image(mBase,mSource?&mSource->base():nullptr,map,level);}
    const Image* normals(std::size_t map,std::size_t level) const {return image(mNormals,mSource?&mSource->normals():nullptr,map,level);}
    const Image* roughMetal(std::size_t map,std::size_t level) const {return image(mRoughMetal,mSource?&mSource->roughMetal():nullptr,map,level);}
    bool matchesFrame(const Snapshot& f) const
    {
        return mSource && mSource->matchesFrame(f) && Detail::shape(mBase[0],3) && Detail::shape(mBase[1],4) && Detail::shape(mBase[2],3) &&
            Detail::shape(mNormals[0],3) && Detail::shape(mNormals[1],3) && Detail::shape(mRoughMetal[0],2) && Detail::shape(mRoughMetal[1],2);
    }
    static std::optional<Stage> build(Source::Stage&& source,const Snapshot& frame)
    {
        if (!source.matchesFrame(frame)) return std::nullopt;
        Stage out;
        for (std::size_t i=0;i<3;++i)
        {
            auto levels=Detail::reduce(source.base()[i],i==1?Detail::Mode::Glass:Detail::Mode::Srgb);
            if (!levels) return std::nullopt;
            out.mBase[i]=std::move(*levels);
        }
        for (std::size_t i=0;i<2;++i)
        {
            auto n=Detail::reduce(source.normals()[i],Detail::Mode::Normal);
            auto r=Detail::reduce(source.roughMetal()[i],Detail::Mode::LinearRG);
            if (!n || !r) return std::nullopt;
            out.mNormals[i]=std::move(*n);out.mRoughMetal[i]=std::move(*r);
        }
        out.mSource.emplace(std::move(source));
        if (!out.matchesFrame(frame)) return std::nullopt;
        return std::optional<Stage>{std::move(out)};
    }
private:
    Stage()=default;
    template<std::size_t N> static const Image* image(const std::array<Reduced,N>& images,const std::array<Image,N>* source,
        std::size_t map,std::size_t level)
    {
        if (!source || map>=N || level>=LEVEL_COUNT) return nullptr;
        return level==0?&(*source)[map]:&images[map][level-1];
    }
    std::optional<Source::Stage> mSource;
    std::array<Reduced,3> mBase;
    std::array<Reduced,2> mNormals,mRoughMetal;
};
}

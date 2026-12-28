/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldlicensedfacadeuploadprep.h"
#include <new>
#include <limits>
#include <cmath>
#include <utility>

namespace ForMeWorldLicensedFacadeUploadPrep
{
namespace
{
static_assert(sizeof(LLVector4a)==16 && sizeof(LLVector2)==8 && sizeof(U16)==2);
static_assert(CORNER_BYTES==610236 && REPACKED_IMAGE_BYTES==33554430 && TOTAL_IMAGE_BYTES==145402530);
bool imageShape(const LLImageRaw* image,std::size_t side,S8 c)
{
    return image && side>0 && side<=Source::SIDE && !image->isBufferInvalid() && image->getWidth()==side && image->getHeight()==side &&
        image->getComponents()==c && image->getDataSize()==static_cast<S32>(side*side*c);
}
bool cornerShape(const Corners& c,std::size_t count)
{
    return c.positions.size()==count && c.normals.size()==count && c.uv.size()==count && c.source_indices.size()==count && c.local_indices.size()==count;
}
std::optional<Corners> expand(const Draw::Geo::Mesh& source,const Draw::Draw& draw)
{
    const auto count=draw.index_count;
    if (!count || count%3 || count>std::numeric_limits<U16>::max() || source.indices.size()!=count ||
        source.local_positions.size()!=draw.vertex_count || source.local_normals.size()!=draw.vertex_count || source.uv.size()!=draw.vertex_count) return std::nullopt;
    Corners out;out.positions.reserve(count);out.normals.reserve(count);out.uv.reserve(count);out.source_indices.reserve(count);out.local_indices.reserve(count);
    for (std::size_t i=0;i<count;++i)
    {
        const auto id=source.indices[i];if (id>=draw.vertex_count) return std::nullopt;
        const auto& p=source.local_positions[id];const auto& n=source.local_normals[id];const auto& uv=source.uv[id];
        for (S32 k=0;k<4;++k) if (!std::isfinite(p[k]) || !std::isfinite(n[k])) return std::nullopt;
        const double norm=std::hypot(double(n[0]),double(n[1]),double(n[2]));
        if (p[3]!=0 || n[3]!=0 || std::abs(norm-1)>1e-5 || !std::isfinite(uv.mV[0]) || !std::isfinite(uv.mV[1])) return std::nullopt;
        out.positions.push_back(p);out.normals.push_back(n);out.uv.push_back(uv);out.source_indices.push_back(id);out.local_indices.push_back(static_cast<U16>(i));
    }
    return out;
}
LLPointer<LLImageRaw> repack(const LLImageRaw* input,std::size_t side,bool plaster)
{
    if (!imageShape(input,side,2)) return {};
    LLPointer<LLImageRaw> output=new LLImageRaw(static_cast<U16>(side),static_cast<U16>(side),3);
    if (!output) return {};
    // LLImageGL defaults two-component to LA; explicitly prepare a separate
    // linear RGB CPU map instead. R is neutral, never source AO. Original
    // roughness/metal live in G/B; no native GL format or gamma state here.
    LLImageDataLock srcLock(input);LLImageDataLock dstLock(output.get());
    if (!imageShape(input,side,2) || !imageShape(output.get(),side,3) || !input->getData() || !output->getData()) return {};
    const auto* in=input->getData();auto* out=output->getData();
    for (std::size_t i=0;i<side*side;++i)
    {
        if (plaster && in[2*i+1]!=0) return {};
        out[3*i]=255;out[3*i+1]=in[2*i];out[3*i+2]=in[2*i+1];
    }
    return output;
}
}
Stage::Stage(Stage&& other) noexcept :mDraw(std::move(other.mDraw)),mCorners(std::move(other.mCorners)),mRoughRGB(std::move(other.mRoughRGB))
{other.mDraw.reset();other.mCorners={};other.mRoughRGB={};}
std::optional<Encoding> Stage::encoding(std::size_t draw,Channel channel) const
{
    if (!mDraw || draw>=mDraw->draws().size()) return std::nullopt;
    switch(channel)
    {
        case Channel::BaseSrgb:return mDraw->draws()[draw].pass==Draw::Pass::Blend?Encoding::SrgbRGBWithStraightLinearAlpha:Encoding::SrgbRGB;
        case Channel::NormalLinear:return Encoding::LinearNormalRGB;
        case Channel::NeutralRoughMetalRGB:return Encoding::LinearNeutralRoughMetalRGB;
    }
    return std::nullopt;
}
const LLImageRaw* Stage::image(std::size_t draw,Channel channel,std::size_t level) const &
{
    if (!mDraw || draw>=mDraw->draws().size() || level>=Draw::Stage::MipsLevels()) return nullptr;
    switch(channel)
    {
        case Channel::BaseSrgb:return mDraw->image(draw,Draw::Channel::BaseSrgb,level);
        case Channel::NormalLinear:return mDraw->image(draw,Draw::Channel::NormalGL,level);
        case Channel::NeutralRoughMetalRGB:return mRoughRGB[draw==0?1:0][level].get();
    }
    return nullptr;
}
bool Stage::matchesFrame(const Snapshot& f) const
{
    if (!mDraw || !mDraw->matchesFrame(f) || mDraw->draws().size()!=mCorners.size()) return false;
    for (std::size_t i=0;i<mCorners.size();++i) if (!cornerShape(mCorners[i],mDraw->draws()[i].index_count)) return false;
    for (const auto& maps:mRoughRGB) for (std::size_t l=0;l<maps.size();++l)
        if (!imageShape(maps[l].get(),Source::SIDE>>l,3)) return false;
    return true;
}
std::optional<Stage> Stage::build(Draw::Stage&& source,const Snapshot& frame)
{
    if (!source.matchesFrame(frame) || source.draws().size()!=Draw::Stage::DRAW_COUNT) return std::nullopt;
    try
    {
        Stage out;std::size_t count=0;
        for (std::size_t i=0;i<out.mCorners.size();++i)
        {
            const auto* mesh=source.mesh(i);if (!mesh) return std::nullopt;
            auto corners=expand(*mesh,source.draws()[i]);if (!corners) return std::nullopt;
            count+=corners->local_indices.size();out.mCorners[i]=std::move(*corners);
        }
        if (count!=CORNERS) return std::nullopt;
        // Objects and glass reuse the same source and same new RGB map.
        for (std::size_t l=0;l<Draw::Stage::MipsLevels();++l)
        {
            const auto* common=source.image(1,Draw::Channel::RoughMetalRG,l);
            if (common!=source.image(2,Draw::Channel::RoughMetalRG,l)) return std::nullopt;
            out.mRoughRGB[0][l]=repack(common,Source::SIDE>>l,false);
            out.mRoughRGB[1][l]=repack(source.image(0,Draw::Channel::RoughMetalRG,l),Source::SIDE>>l,true);
            if (!out.mRoughRGB[0][l] || !out.mRoughRGB[1][l]) return std::nullopt;
        }
        // All allocation and shape checks are complete; the existing draw
        // owner moves without image copies. Returned failures leave it intact.
        // Fatal native allocator termination remains outside this transaction.
        out.mDraw.emplace(std::move(source));
        return std::optional<Stage>{std::move(out)};
    }
    catch(const std::bad_alloc&) {return std::nullopt;}
}
}

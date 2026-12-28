/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldcoastaldraw.h"
#include <limits>

namespace ForMeWorldCoastalDraw
{
namespace
{
std::optional<Range> rangeFor(const Material::Stage& source,std::size_t interval,std::size_t surface)
{
    const auto* upload=source.source();if(!upload)return std::nullopt;
    const auto* packet=upload->packet(interval,surface);const auto material=source.materialIndex(interval,surface);
    if(!packet||!material||!source.material(*material))return std::nullopt;
    const auto n=packet->indices.size();
    if(!n||n>769*6||n%6||packet->vertices.size()!=64*n||n-1>std::numeric_limits<U16>::max())return std::nullopt;
    for(std::size_t i=0;i<n;++i)if(packet->indices[i]!=i)return std::nullopt;
    return Range{interval,surface,*material,0,static_cast<U16>(n-1),static_cast<U32>(n),0,LLRender::TRIANGLES};
}
}
Stage::Stage(Stage&& other) noexcept :mSource(std::move(other.mSource)),mRanges(std::move(other.mRanges))
{other.mSource.reset();other.mRanges.clear();}
const Upload::Packet* Stage::packet(std::size_t draw) const &
{
    if(!mSource||draw>=mRanges.size())return nullptr;
    const auto& range=mRanges[draw];return mSource->source()->packet(range.interval,range.surface);
}
const LLImageRaw* Stage::image(std::size_t material,S32 uniform,std::size_t level) const &
{
    if(!mSource)return nullptr;
    for(const auto& slot:SLOTS)if(slot.uniform==uniform)return mSource->image(material,slot.texture,level);
    return nullptr;
}
const ForMeWorldRoadNative::PaintImages* Stage::markings() const &
{
    if(!mSource)return nullptr;
    const auto& paint=mSource->source()->source()->road().paintImages();
    return paint?&*paint:nullptr;
}
bool Stage::matchesFrame(const Snapshot& frame) const
{
    if(!mSource||!mSource->matchesFrame(frame)||mRanges.size()!=3*mSource->source()->intervals()||mRanges.size()>MAX_DRAWS)return false;
    std::size_t corners=0;
    for(std::size_t i=0;i<mRanges.size();++i)
    {
        const auto expected=rangeFor(*mSource,i/3,i%3);
        const auto& actual=mRanges[i];
        if(!expected||actual.interval!=expected->interval||actual.surface!=expected->surface||actual.material!=expected->material||
            actual.start!=expected->start||actual.end!=expected->end||actual.count!=expected->count||actual.offset!=expected->offset||
            actual.mode!=expected->mode||actual.count>Upload::Tangents::Stage::MAX_CORNERS-corners)return false;
        corners+=actual.count;
    }
    return true;
}
std::optional<Stage> Stage::build(Material::Stage&& source,const Snapshot& frame)
{
    if(!source.matchesFrame(frame)||source.source()->intervals()>Upload::SelectedStage::MAX_INTERVALS)return std::nullopt;
    try
    {
        Stage result;
        result.mRanges.reserve(3*source.source()->intervals());
        std::size_t corners=0;
        for(std::size_t n=0;n<source.source()->intervals();++n)for(std::size_t s=0;s<3;++s)
        {
            auto range=rangeFor(source,n,s);
            if(!range||range->count>Upload::Tangents::Stage::MAX_CORNERS-corners)return std::nullopt;
            corners+=range->count;result.mRanges.push_back(*range);
        }
        // Every range was checked before taking immutable source ownership.
        result.mSource.emplace(std::move(source));
        return std::optional<Stage>{std::move(result)};
    }
    catch(const std::bad_alloc&) {return std::nullopt;}
}
}

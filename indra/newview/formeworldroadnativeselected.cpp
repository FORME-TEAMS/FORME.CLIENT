/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldroadnativeselected.h"

namespace ForMeWorldRoadNative
{
namespace C=ForMeWorldCoastalArchive;
using C::Road::Packet;
SelectedStage::SelectedStage(SelectedStage&& other) noexcept :
    mBinding(std::move(other.mBinding)),mIntervals(std::move(other.mIntervals)),mPaintImages(std::move(other.mPaintImages))
{
    other.mBinding.reset();other.mIntervals.clear();other.mPaintImages.reset();
}
bool SelectedStage::matchesFrame(const Snapshot& frame) const
{
    if (!mBinding || !mBinding->attachment.owner || frame.identity!=mBinding->identity ||
        frame.origin.attachment!=mBinding->attachment || frame.origin.frame_sequence!=mBinding->sequence ||
        frame.origin.origin_generation!=mBinding->generation || frame.origin.render_origin!=mBinding->origin ||
        frame.plan.selected.size()!=mBinding->selected.size() || mIntervals.empty()==mPaintImages.has_value())
        return false;
    for (std::size_t i=0;i<mBinding->selected.size();++i)
    {
        const auto& a=mBinding->selected[i];const auto& b=frame.plan.selected[i].tile;
        if (a.id!=b.id || a.x!=b.x || a.y!=b.y || a.bounds!=b.bounds || a.status!=b.status) return false;
    }
    for (const auto& interval:mIntervals)
        if (!interval.matchesFrame(frame) || interval.surfaces().size()!=3 ||
            interval.paintImages() || interval.paintMask()) return false;
    return true;
}
std::optional<SelectedStage> SelectedStage::build(const C::Owner& owner,
    const ForMeWorldFrame::Controller& controller,const ForMeWorldFrame::Attachment& attachment,
    std::uint64_t sequence,std::size_t section_budget,std::size_t interval_budget,std::size_t width,std::size_t height)
{
    try
    {
        const auto frame=controller.snapshot();
        if (!frame || frame->origin.attachment!=attachment || frame->origin.frame_sequence!=sequence) return std::nullopt;
        auto source=owner.projectSelected(controller,attachment,sequence,section_budget,interval_budget,width,height);
        if (!source || !source->matchesFrame(*frame)) return std::nullopt;
        SelectedStage result;
        result.mBinding.emplace(Binding{std::move(source->identity),attachment,sequence,source->origin_generation,
            source->render_origin,std::move(source->selected_tiles)});
        result.mIntervals.reserve(source->sections.size());
        for (auto& section:source->sections)
        {
            std::vector<Packet> packets;
            packets.reserve(3);
            packets.push_back(std::move(section.ribbon));
            packets.push_back(std::move(section.shoulders.left));
            packets.push_back(std::move(section.shoulders.right));
            auto interval=Stage::fromPackets(std::move(packets),*frame,true);
            if (!interval) return std::nullopt;
            result.mIntervals.push_back(std::move(*interval));
        }
        // Exactly one native marking chain, using the existing explicitly
        // linear RG->RGBA CPU conversion. No duplicate images per interval.
        if (!result.mIntervals.empty())
        {
            auto images=Stage::fromMips(std::move(source->markings),C::Json::ROAD_ID,C::RIBBON_SHA);
            if (!images) return std::nullopt;
            result.mPaintImages.emplace(std::move(*images));
        }
        if (!result.matchesFrame(*frame)) return std::nullopt;
        return std::optional<SelectedStage>{std::move(result)};
    }
    catch (const std::bad_alloc&) {return std::nullopt;}
}
}

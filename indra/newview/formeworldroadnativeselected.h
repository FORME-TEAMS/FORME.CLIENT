/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldroadnative.h"
#include "formeworldcoastalarchive.h"

namespace ForMeWorldRoadNative
{
// Explicit native CPU staging of selected exact coastal source intervals.
// Every interval owns three existing RoadNative surfaces, one shared marking
// image chain for the whole road. Not PBR images, GL, draw or live mapping.
class SelectedStage final
{
public:
    SelectedStage(const SelectedStage&)=delete;
    SelectedStage& operator=(const SelectedStage&)=delete;
    SelectedStage(SelectedStage&& other) noexcept;
    SelectedStage& operator=(SelectedStage&&)=delete;
    static std::optional<SelectedStage> build(const ForMeWorldCoastalArchive::Owner& owner,
        const ForMeWorldFrame::Controller& controller,const ForMeWorldFrame::Attachment& attachment,
        std::uint64_t sequence,std::size_t section_budget,std::size_t interval_budget,std::size_t width,std::size_t height);
    // Empty intervals with no paint are a valid selected frame with no road.
    const std::vector<Stage>& intervals() const & {return mIntervals;}
    const std::vector<Stage>& intervals() const &&=delete;
    const std::optional<PaintImages>& paintImages() const & {return mPaintImages;}
    const std::optional<PaintImages>& paintImages() const &&=delete;
    bool matchesFrame(const Snapshot& frame) const;
    static constexpr bool runtimeReady(){return false;}
private:
    // The source metadata is retained after consuming all geometry and mip
    // arrays, not as a second portable copy. No external mutable packet input.
    struct Binding
    {
        ForMeWorldPackageIndex::IndexIdentity identity;
        ForMeWorldFrame::Attachment attachment;
        std::uint64_t sequence,generation;
        ForMeWorldCoordinates::GlobalPosition origin;
        std::vector<ForMeWorldPackageIndex::TileInfo> selected;
    };
    SelectedStage()=default;
    std::optional<Binding> mBinding;
    std::vector<Stage> mIntervals;
    std::optional<PaintImages> mPaintImages;
};
}

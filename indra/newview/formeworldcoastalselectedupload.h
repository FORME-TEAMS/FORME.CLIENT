/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcoastalupload.h"
#include "formeworldcoastalnativeselected.h"

namespace ForMeWorldCoastalUpload
{
// Selected CPU renderer layout: independent MikkTSpace callback per surface
// of each admitted interval, followed by the same LLVertexBuffer corner
// layout as the original single corridor. No GL, drawable, or world mapping.
// Boundary tangents may differ when the selected interval changes; no visual
// continuity claim is made. Original native geometry/UV/images stay owned.
class SelectedStage final
{
public:
    SelectedStage(const SelectedStage&)=delete;
    SelectedStage& operator=(const SelectedStage&)=delete;
    SelectedStage(SelectedStage&& other) noexcept;
    SelectedStage& operator=(SelectedStage&&)=delete;
    static constexpr bool runtimeReady(){return false;}
    static constexpr std::size_t MAX_INTERVALS=32;
    static std::optional<SelectedStage> build(ForMeWorldCoastalNative::SelectedStage&& source,const Snapshot& frame);
    bool matchesFrame(const Snapshot& frame) const;
    const ForMeWorldCoastalNative::SelectedStage* source() const & {return mSource?&*mSource:nullptr;}
    const ForMeWorldCoastalNative::SelectedStage* source() const &&=delete;
    std::size_t intervals() const {return mSource?mPackets.size():0;}
    const Packet* packet(std::size_t interval,std::size_t surface) const &
    {return mSource&&interval<mPackets.size()&&surface<3?&mPackets[interval][surface]:nullptr;}
    const Packet* packet(std::size_t,std::size_t) const &&=delete;
private:
    SelectedStage()=default;
    std::optional<ForMeWorldCoastalNative::SelectedStage> mSource;
    std::vector<std::array<Packet,3>> mPackets;
};
}

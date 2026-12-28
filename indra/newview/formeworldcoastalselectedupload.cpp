/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldcoastalselectedupload.h"

namespace ForMeWorldCoastalUpload
{
SelectedStage::SelectedStage(SelectedStage&& other) noexcept :
    mSource(std::move(other.mSource)),mPackets(std::move(other.mPackets))
{
    other.mSource.reset();other.mPackets.clear();
}
bool SelectedStage::matchesFrame(const Snapshot& frame) const
{
    if (!mSource || !mSource->matchesFrame(frame) || mSource->road().intervals().size()!=mPackets.size() ||
        mPackets.size()>MAX_INTERVALS) return false;
    std::size_t corners=0;
    for (std::size_t n=0;n<mPackets.size();++n)
    {
        const auto& surfaces=mSource->road().intervals()[n].surfaces();
        if (surfaces.size()!=3) return false;
        for (std::size_t s=0;s<3;++s)
        {
            const auto& p=mPackets[n][s];
            if (p.indices.empty() || p.indices.size()!=surfaces[s].indices().size() ||
                p.indices.size()>Tangents::Stage::MAX_CORNERS-corners || p.vertices.size()!=64*p.indices.size()) return false;
            corners+=p.indices.size();
        }
    }
    return true;
}
std::optional<SelectedStage> SelectedStage::build(ForMeWorldCoastalNative::SelectedStage&& source,const Snapshot& frame)
{
    if (!source.matchesFrame(frame) || source.road().intervals().size()>MAX_INTERVALS) return std::nullopt;
    try
    {
        SelectedStage result;
        result.mPackets.resize(source.road().intervals().size());
        std::size_t corners=0;
        for (std::size_t n=0;n<result.mPackets.size();++n)
        {
            const auto& surfaces=source.road().intervals()[n].surfaces();
            if (surfaces.size()!=3) return std::nullopt;
            for (std::size_t s=0;s<3;++s)
            {
                const auto& surface=surfaces[s];const auto uv=source.textureUv(n,s);
                auto tangents=Tangents::Detail::buildSurface(surface,uv);
                if (!tangents || tangents->size()>Tangents::Stage::MAX_CORNERS-corners ||
                    !Detail::packSurface(result.mPackets[n][s],surface,*tangents,uv)) return std::nullopt;
                corners+=tangents->size();
                // Corner tangent array is scratch only. The exact packed
                // tangent lane remains, no second retained tangent array.
            }
        }
        // Until all layouts pass the caller's source is unchanged. For an
        // empty selected frame there are no packets and no images to upload.
        result.mSource.emplace(std::move(source));
        return std::optional<SelectedStage>{std::move(result)};
    }
    catch (...) {return std::nullopt;}
}
}

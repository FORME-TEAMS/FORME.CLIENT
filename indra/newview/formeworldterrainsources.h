/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldpackageintegrity.h"
#include "formeworldterrain.h"
#include "formeworldtileplan.h"
#include <type_traits>

namespace ForMeWorldFrame { class Controller; }
namespace ForMeWorldFrame::detail
{
// Logical decoded sample budget. Container overhead, caller-owned supplied
// byte buffers and independent Heightfield copies are outside this budget.
constexpr std::size_t MAX_RESIDENT_TERRAIN_BYTES=64u*1024u*1024u;
constexpr std::size_t MAX_RESIDENT_TERRAIN_TILES=16;

// Internal single-owner retention, scoped to one Controller attachment.
// Generated RAW32 is NOT part of the source-bootstrap inventory. The caller
// supplies the expected digest; matching it is not evidence of package trust.
class TerrainSources
{
    friend class ForMeWorldFrame::Controller;
    struct Entry
    {
        std::string digest;
        std::size_t resolution;
        std::optional<ForMeWorldTerrain::Heightfield> field;
    };
    // Small digest/resolution pins persist until detach even after eviction;
    // a selected tile cannot silently change its source within an attachment.
    std::map<std::string,Entry,std::less<>> mEntries;
    std::size_t mBytes=0, mCount=0;
    bool retain(const ForMeWorldPackageIndex::Index& index,std::string_view tile_id,
        std::size_t resolution,std::string_view digest,std::span<const std::byte> bytes)
    {
        using namespace ForMeWorldTerrain;
        using namespace ForMeWorldPackageIntegrity;
        if (resolution<MIN_RESOLUTION || resolution>MAX_RESOLUTION || resolution%256 ||
            bytes.size()!=resolution*resolution*sizeof(float) || bytes.size()>MAX_FILE_BYTES)
            return false;
        auto found=mEntries.find(tile_id);
        if (found!=mEntries.end() &&
            (found->second.resolution!=resolution || found->second.digest!=digest)) return false;
        const bool resident=found!=mEntries.end() && found->second.field.has_value();
        if (!resident && (mCount>=MAX_RESIDENT_TERRAIN_TILES ||
            bytes.size()>MAX_RESIDENT_TERRAIN_BYTES-mBytes ||
            (found==mEntries.end() && mEntries.size()>=ForMeWorldPackageIndex::MAX_TILES)))
            return false;
        // An inert label for the shared one-file digest check, not a path
        // resolver or a claim that the generated RAW32 belongs to a manifest.
        const std::array<DeclaredFile,1> expected{{{tile_id,digest}}};
        const std::array<SuppliedFile,1> supplied{{{tile_id,bytes}}};
        if (!contentsMatch(expected,supplied)) return false;
        if (resident) return true;
        auto field=Heightfield::decode(index,tile_id,resolution,bytes);
        if (!field) return false;
        static_assert(std::is_nothrow_move_constructible_v<Heightfield>);
        // All potentially throwing work precedes counter updates. An unsuccessful
        // first load never pins its digest. Reload preserves the original pin.
        if (found==mEntries.end())
            mEntries.emplace(std::string(tile_id),Entry{std::string(digest),resolution,std::move(field)});
        else
            found->second.field.emplace(std::move(*field));
        mBytes+=bytes.size();
        ++mCount;
        return true;
    }
    std::optional<ForMeWorldTerrain::Heightfield> copy(std::string_view tile_id,
        std::size_t resolution,std::string_view digest) const
    {
        const auto found=mEntries.find(tile_id);
        if (found==mEntries.end() || found->second.resolution!=resolution || found->second.digest!=digest)
            return std::nullopt;
        return found->second.field;
    }
    void retainSelected(const ForMeWorldTilePlan::Plan& plan) noexcept
    {
        for (auto& [id,entry]:mEntries)
        {
            if (!entry.field) continue;
            const auto selected=std::any_of(plan.selected.begin(),plan.selected.end(),
                [&](const auto& candidate){return candidate.tile.id==id;});
            if (selected) continue;
            entry.field.reset();
            mBytes-=entry.resolution*entry.resolution*sizeof(float);
            --mCount;
        }
    }
    void clear() noexcept
    {
        mEntries.clear();
        mBytes=0;
        mCount=0;
    }
};
}

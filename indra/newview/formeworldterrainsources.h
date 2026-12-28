/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldpackageintegrity.h"
#include "formeworldterrain.h"
#include "formeworldtileplan.h"
#include <type_traits>

namespace ForMeWorldFrame
{
class Controller;
struct TerrainPin
{
    std::string_view tile_id,expected_digest;
    std::size_t resolution;
};
struct TerrainInput
{
    std::string_view tile_id;
    std::size_t resolution;
    std::string_view expected_digest;
    std::span<const std::byte> bytes;
};
}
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
    // Stage only missing decoded fields, never copy the resident cache.
    // The total logical sample footprint of resident + pending fields stays
    // inside the existing retention budget throughout successful staging.
    bool retainBatch(const ForMeWorldPackageIndex::Index& index,std::span<const TerrainInput> inputs)
    {
        using namespace ForMeWorldTerrain;
        using namespace ForMeWorldPackageIntegrity;
        if (inputs.empty() || inputs.size()>MAX_RESIDENT_TERRAIN_TILES) return false;
        std::map<std::string,Entry,std::less<>> pending;
        std::set<std::string_view> ids;
        auto nextBytes=mBytes,nextCount=mCount,nextPins=mEntries.size();
        for (const auto& source:inputs)
        {
            const auto tile_id=source.tile_id;
            const auto resolution=source.resolution;
            const auto digest=source.expected_digest;
            const auto bytes=source.bytes;
            if (!ids.insert(tile_id).second ||
                resolution<MIN_RESOLUTION || resolution>MAX_RESOLUTION || resolution%256 ||
                bytes.size()!=resolution*resolution*sizeof(float) || bytes.size()>MAX_FILE_BYTES)
                return false;
            const auto found=mEntries.find(tile_id);
            const bool fresh=found==mEntries.end();
            if (!fresh && (found->second.resolution!=resolution || found->second.digest!=digest))
                return false;
            const bool resident=!fresh && found->second.field.has_value();
            if (!resident && (nextCount>=MAX_RESIDENT_TERRAIN_TILES ||
                bytes.size()>MAX_RESIDENT_TERRAIN_BYTES-nextBytes ||
                (fresh && nextPins>=ForMeWorldPackageIndex::MAX_TILES)))
                return false;
            // Inert label for verified-by-caller RAW32, not a path or trust claim.
            const std::array<DeclaredFile,1> expected{{{tile_id,digest}}};
            const std::array<SuppliedFile,1> supplied{{{tile_id,bytes}}};
            if (!contentsMatch(expected,supplied)) return false;
            if (resident) continue;
            auto field=Heightfield::decode(index,tile_id,resolution,bytes);
            if (!field) return false;
            pending.emplace(std::string(tile_id),Entry{std::string(digest),resolution,std::move(field)});
            nextBytes+=bytes.size();
            ++nextCount;
            if (fresh) ++nextPins;
        }
        // All admission, allocation and decode have finished. Transfer preallocated
        // map nodes (same std::allocator; nonthrowing string comparisons). Nodes
        // left in pending are evicted pins that already exist in mEntries.
        mEntries.merge(pending);
        static_assert(std::is_nothrow_move_constructible_v<Heightfield>);
        for (auto& [id,entry]:pending)
            mEntries.find(id)->second.field.emplace(std::move(*entry.field));
        mBytes=nextBytes;
        mCount=nextCount;
        return true;
    }
    bool retain(const ForMeWorldPackageIndex::Index& index,std::string_view tile_id,
        std::size_t resolution,std::string_view digest,std::span<const std::byte> bytes)
    {
        const std::array<TerrainInput,1> input{{{tile_id,resolution,digest,bytes}}};
        return retainBatch(index,input);
    }
    const ForMeWorldTerrain::Heightfield* field(const TerrainPin& pin) const
    {
        const auto found=mEntries.find(pin.tile_id);
        if (found==mEntries.end() || found->second.resolution!=pin.resolution ||
            found->second.digest!=pin.expected_digest || !found->second.field)
            return nullptr;
        return &*found->second.field;
    }
    std::optional<ForMeWorldTerrain::Heightfield> copy(std::string_view tile_id,
        std::size_t resolution,std::string_view digest) const
    {
        const auto* resident=field({tile_id,digest,resolution});
        return resident?std::optional<ForMeWorldTerrain::Heightfield>{*resident}:std::nullopt;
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

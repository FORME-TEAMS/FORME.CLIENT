/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldorigin.h"
#include "formeworldtileplan.h"
#include "formeworldterrainsources.h"
#include "formeworldterrainlod.h"

namespace ForMeWorldFrame
{
using ForMeWorldPackageIndex::Index;
using ForMeWorldPackageIndex::IndexIdentity;
using ForMeWorldPackageIndex::Pair;
using ForMeWorldOrigin::Attachment;
using ForMeWorldOrigin::GlobalPosition;
using ForMeWorldOrigin::ProxyInput;

struct Inputs
{
    GlobalPosition camera{};
    Pair velocity{}; // global XY metres/second
    double prediction_seconds=0, enter_radius=0, exit_radius=0;
    std::size_t max_tiles=0;
    std::span<const ProxyInput> proxies;
};
struct Snapshot
{
    IndexIdentity identity;
    ForMeWorldOrigin::Snapshot origin;
    ForMeWorldTilePlan::Plan plan;
    static constexpr bool runtimeReady() { return false; }
};

// Single owner/thread. Coordinates and IDs are supplied by the caller; this
// controller has no file resolver, activation, renderer or authority access.
class Controller
{
    struct FramePlan
    {
        std::uint64_t sequence=0;
        Attachment attachment;
        ForMeWorldTilePlan::Plan plan;
    };
    ForMeWorldOrigin::Service mOrigin;
    std::optional<Index> mIndex;
    std::optional<FramePlan> mPlan;
    detail::TerrainSources mTerrain;
    bool selected(const Attachment& attachment,std::uint64_t sequence,std::string_view tile_id) const
    {
        return mIndex && mPlan && mPlan->attachment==attachment && mPlan->sequence==sequence &&
            std::any_of(mPlan->plan.selected.begin(),mPlan->plan.selected.end(),
                [&](const auto& candidate){return candidate.tile.id==tile_id;});
    }
public:
    Controller()=default;
    Controller(const Controller&)=delete;
    Controller& operator=(const Controller&)=delete;
    Controller(Controller&&)=delete;
    Controller& operator=(Controller&&)=delete;

    std::optional<Attachment> attach(std::string_view context,const IndexIdentity& expected,const Index& index)
    {
        if (mIndex || index.size()==0 || expected.scope!="source-bootstrap" || index.identity()!=expected)
            return std::nullopt;
        Index staged=index; // copy before mutating origin ownership
        auto attachment=mOrigin.attach(context);
        if (!attachment) return std::nullopt;
        static_assert(std::is_nothrow_move_constructible_v<Index>);
        mIndex.emplace(std::move(staged));
        return attachment;
    }
    bool detach(const Attachment& attachment)
    {
        if (!mIndex || !mOrigin.detach(attachment)) return false;
        mPlan.reset();
        mTerrain.clear();
        mIndex.reset();
        return true;
    }
    bool update(const Attachment& attachment,std::uint64_t sequence,const Inputs& inputs)
    {
        if (!mIndex || sequence==0 || (mPlan && sequence<=mPlan->sequence)) return false;
        // Hysteresis comes only from this attachment's previously accepted plan.
        std::vector<std::string_view> previous;
        if (mPlan)
        {
            previous.reserve(mPlan->plan.selected.size());
            for (const auto& candidate:mPlan->plan.selected) previous.push_back(candidate.tile.id);
        }
        const ForMeWorldTilePlan::Request request{{inputs.camera[0],inputs.camera[1]},inputs.velocity,
            inputs.prediction_seconds,inputs.enter_radius,inputs.exit_radius,inputs.max_tiles,previous};
        auto planned=ForMeWorldTilePlan::build(*mIndex,request);
        if (!planned) return false;
        FramePlan staged{sequence,attachment,std::move(*planned)};
        // Origin service validates and stages its own complete value. A rejected
        // frame leaves both old plans untouched. Following success, moving the
        // staged plan cannot throw or expose a mixed frame to this single owner.
        if (!mOrigin.update(attachment,sequence,inputs.camera,inputs.proxies)) return false;
        static_assert(std::is_nothrow_move_constructible_v<FramePlan>);
        mPlan.emplace(std::move(staged));
        mTerrain.retainSelected(mPlan->plan); // no allocation after the accepted frame
        return true;
    }
    // Only the current accepted frame may retain/read explicitly supplied
    // generated RAW32. Returned fields are independent copies, not frame-bound
    // renderer packets; callers own the copy and its separate memory budget.
    bool retainTerrainSource(const Attachment& attachment,std::uint64_t sequence,
        std::string_view tile_id,std::size_t resolution,std::string_view expected_digest,
        std::span<const std::byte> bytes)
    {
        return selected(attachment,sequence,tile_id) &&
            mTerrain.retain(*mIndex,tile_id,resolution,expected_digest,bytes);
    }
    // One selected-frame batch, all-or-none source retention. Existing pins and
    // resident fields survive a refused batch. No IO or background work here.
    bool retainTerrainSources(const Attachment& attachment,std::uint64_t sequence,
        std::span<const TerrainInput> inputs)
    {
        if (inputs.empty() || inputs.size()>detail::MAX_RESIDENT_TERRAIN_TILES) return false;
        for (const auto& source:inputs)
            if (!selected(attachment,sequence,source.tile_id)) return false;
        return mTerrain.retainBatch(*mIndex,inputs);
    }
    // Inspect matching resident sources without copying height samples.
    // These are current-frame checks, not borrowed pointers or trust claims.
    bool hasTerrainSource(const Attachment& attachment,std::uint64_t sequence,const TerrainPin& pin) const
    {
        return selected(attachment,sequence,pin.tile_id) && mTerrain.field(pin)!=nullptr;
    }
    // Synchronous full-resolution source query for a caller-supplied tile
    // pin. The exact current owner+sequence is checked; no cache copy or
    // auto-tile ownership. A returned value is not a live/authoritative hit.
    std::optional<ForMeWorldTerrain::SurfaceSample> sampleTerrainSurface(
        const Attachment& attachment,std::uint64_t sequence,const TerrainPin& pin,double x,double y) const
    {
        if (!selected(attachment,sequence,pin.tile_id)) return std::nullopt;
        const auto* field=mTerrain.field(pin);
        return field ? field->surfaceAt(x,y) : std::nullopt;
    }
    bool terrainSourcesShareBorder(const Attachment& attachment,std::uint64_t sequence,
        const TerrainPin& center,const TerrainPin& neighbor,ForMeWorldTerrainLod::Edge edge) const
    {
        if (!selected(attachment,sequence,center.tile_id) || !selected(attachment,sequence,neighbor.tile_id))
            return false;
        const auto* a=mTerrain.field(center);const auto* b=mTerrain.field(neighbor);
        return a && b && ForMeWorldTerrainLod::Detail::sharedBorder(*a,*b,edge);
    }
    std::optional<ForMeWorldTerrain::Heightfield> copyTerrainSource(const Attachment& attachment,
        std::uint64_t sequence,std::string_view tile_id,std::size_t resolution,
        std::string_view expected_digest) const
    {
        if (!selected(attachment,sequence,tile_id)) return std::nullopt;
        return mTerrain.copy(tile_id,resolution,expected_digest);
    }
    std::optional<Snapshot> snapshot() const
    {
        if (!mIndex || !mPlan) return std::nullopt;
        auto origin=mOrigin.snapshot();
        if (!origin || origin->frame_sequence!=mPlan->sequence) return std::nullopt;
        return Snapshot{mIndex->identity(),std::move(*origin),mPlan->plan};
    }
};
}

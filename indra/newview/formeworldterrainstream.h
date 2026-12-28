/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldterrainattributes.h"
#include <bit>

namespace ForMeWorldTerrainStream
{
using ForMeWorldFrame::Controller;
using ForMeWorldFrame::TerrainPin;
using ForMeWorldFrame::Attachment;
using ForMeWorldFrame::Snapshot;
namespace A=ForMeWorldTerrainAttributes;
namespace L=ForMeWorldTerrainLod;
namespace P=ForMeWorldTerrainProjection;
namespace T=ForMeWorldTerrain;
constexpr std::size_t MAX_TILES=16,MAX_STRIDE=2048;
constexpr std::size_t MAX_FRAME_VERTICES=MAX_TILES*P::MAX_PROJECTED_VERTICES;
constexpr std::size_t MAX_FRAME_INDICES=MAX_TILES*T::MAX_MESH_INDICES;
struct Policy
{
    std::size_t near_stride=0,far_stride=0; // power-of-two source sample steps
    double band_metres=0; // one LOD step per complete horizontal distance band
    std::size_t vertex_budget=0,index_budget=0; // projected stream, duplicate chunk borders included
};
struct Tile
{
    ForMeWorldPackageIndex::TileInfo info;
    std::string digest;
    std::size_t resolution=0,stride=0,projected_vertices=0,projected_indices=0;
    std::array<std::optional<std::size_t>,4> neighbors{}; // W,E,S,N indices in this plan
    TerrainPin pin() const & {return {info.id,digest,resolution};}
    TerrainPin pin() const &&=delete;
    A::CachedSource cached() const & {return {info.id,digest,resolution,stride};}
    A::CachedSource cached() const &&=delete;
};
// Deterministic resident-source frame planner, not asynchronous IO or a
// renderer. Every selected tile must have a pinned resident RAW32 source.
// Selected cardinal neighbors must have identical RAW borders; absent
// unselected neighbors are explicit one-sided edges, never inferred data.
class Plan final
{
public:
    Plan(const Plan&)=delete;Plan& operator=(const Plan&)=delete;
    Plan(Plan&&) noexcept=default;Plan& operator=(Plan&&)=delete;
    std::span<const Tile> tiles() const & {return mAttachment.owner?std::span<const Tile>(mTiles):std::span<const Tile>{};}
    std::span<const Tile> tiles() const &&=delete;
    std::size_t vertices() const {return mAttachment.owner?mVertices:0;}
    std::size_t indices() const {return mAttachment.owner?mIndices:0;}
    static constexpr bool runtimeReady(){return false;}
    bool matchesFrame(const Snapshot& f) const
    {
        if (!mAttachment.owner || f.identity!=mIdentity || f.origin.attachment!=mAttachment ||
            f.origin.frame_sequence!=mSequence || f.origin.origin_generation!=mGeneration ||
            f.origin.render_origin!=mOrigin || f.plan.selected.size()!=mTiles.size()) return false;
        for (std::size_t i=0;i<mTiles.size();++i)
        {
            const auto& expected=mTiles[i].info;const auto& actual=f.plan.selected[i].tile;
            if (actual.id!=expected.id || actual.x!=expected.x || actual.y!=expected.y ||
                actual.bounds!=expected.bounds || actual.status!=expected.status) return false;
        }
        return true;
    }
    static std::optional<Plan> build(const Controller& controller,const Attachment& attachment,
        std::uint64_t sequence,std::span<const TerrainPin> pins,const Policy& policy)
    {
        const auto frame=controller.snapshot();
        if (!frame || frame->origin.attachment!=attachment || frame->origin.frame_sequence!=sequence ||
            pins.empty() || pins.size()>MAX_TILES || pins.size()!=frame->plan.selected.size() ||
            !std::has_single_bit(policy.near_stride) || !std::has_single_bit(policy.far_stride) ||
            policy.near_stride>policy.far_stride || policy.far_stride>MAX_STRIDE ||
            !std::isfinite(policy.band_metres) || policy.band_metres<=0 ||
            !policy.vertex_budget || policy.vertex_budget>MAX_FRAME_VERTICES ||
            !policy.index_budget || policy.index_budget>MAX_FRAME_INDICES) return std::nullopt;
        Plan result(*frame);
        std::set<std::string_view> uniquePins;
        for (const auto& pin:pins)
            if (!uniquePins.insert(pin.tile_id).second) return std::nullopt;
        for (const auto& candidate:frame->plan.selected)
        {
            const auto found=std::find_if(pins.begin(),pins.end(),
                [&](const auto& pin){return pin.tile_id==candidate.tile.id;});
            const auto tile=P::selectedTile(*frame,candidate.tile.id);
            if (found==pins.end() || !tile || found->resolution<T::MIN_RESOLUTION ||
                found->resolution>T::MAX_RESOLUTION || found->resolution%256 ||
                policy.far_stride>=found->resolution || !controller.hasTerrainSource(attachment,sequence,*found) ||
                !std::isfinite(candidate.camera_distance) || candidate.camera_distance<0) return std::nullopt;
            std::size_t stride=policy.near_stride;
            double remaining=candidate.camera_distance;
            // Do not divide a huge distance and cast it to an integer. This
            // loop is bounded by the power-of-two stride range.
            while (stride<policy.far_stride && remaining>=policy.band_metres)
            {
                remaining-=policy.band_metres;
                stride*=2;
            }
            result.mTiles.push_back({*tile,std::string(found->expected_digest),found->resolution,stride,0,0,{}});
        }
        constexpr std::array<int,4> dx{-1,1,0,0},dy{0,0,-1,1};
        for (std::size_t i=0;i<result.mTiles.size();++i)
            for (std::size_t edge=0;edge<4;++edge)
            {
                auto& tile=result.mTiles[i];
                for (std::size_t j=0;j<result.mTiles.size();++j)
                {
                    const auto& other=result.mTiles[j];
                    if (other.info.x!=tile.info.x+dx[edge] || other.info.y!=tile.info.y+dy[edge]) continue;
                    if (tile.neighbors[edge] || !L::Detail::adjacent(tile.info,other.info,static_cast<L::Edge>(edge)) ||
                        tile.resolution!=other.resolution ||
                        !controller.terrainSourcesShareBorder(attachment,sequence,tile.pin(),other.pin(),static_cast<L::Edge>(edge)))
                        return std::nullopt;
                    tile.neighbors[edge]=j;
                }
            }
        // Refine the coarse side of every cardinal edge to at most 2:1.
        // Strides only decrease to another valid power of two, so this
        // reaches a fixed point in at most MAX_TILES*log2(MAX_STRIDE) edits.
        bool changed;
        do
        {
            changed=false;
            for (auto& tile:result.mTiles)
                for (const auto& neighbor:tile.neighbors)
                    if (neighbor && tile.stride>2*result.mTiles[*neighbor].stride)
                    {
                        tile.stride=2*result.mTiles[*neighbor].stride;
                        changed=true;
                    }
        }while(changed);
        for (auto& tile:result.mTiles)
        {
            const auto last=tile.resolution-1;
            const auto side=last/tile.stride+1+(last%tile.stride!=0);
            if (side<2 || side>P::MAX_SIDE) return std::nullopt;
            const auto chunks=(side-1+P::CHUNK_CELLS-1)/P::CHUNK_CELLS;
            const auto duplicated=side+chunks-1;
            tile.projected_vertices=duplicated*duplicated;
            tile.projected_indices=6*(side-1)*(side-1);
            if (side*side>T::MAX_MESH_VERTICES || chunks*chunks>P::MAX_BATCHES ||
                tile.projected_vertices>P::MAX_PROJECTED_VERTICES || tile.projected_indices>T::MAX_MESH_INDICES ||
                tile.projected_vertices>policy.vertex_budget-result.mVertices ||
                tile.projected_indices>policy.index_budget-result.mIndices) return std::nullopt;
            result.mVertices+=tile.projected_vertices;result.mIndices+=tile.projected_indices;
        }
        return std::optional<Plan>{std::move(result)};
    }
    // Build just one selected CPU packet. Current binding and actual cache
    // are rechecked by the existing cache-composed mixed LOD path.
    std::optional<A::AttributedPacket> mesh(const Controller& controller,std::string_view tile_id,
        const A::UvProfile& profile) const
    {
        const auto frame=controller.snapshot();
        if (!frame || !matchesFrame(*frame)) return std::nullopt;
        const auto found=std::find_if(mTiles.begin(),mTiles.end(),
            [&](const auto& tile){return tile.info.id==tile_id;});
        if (found==mTiles.end()) return std::nullopt;
        const auto& tile=*found;
        A::CachedNeighbors neighbors{};
        for (std::size_t edge=0;edge<4;++edge)
            if (tile.neighbors[edge]) neighbors[edge]=mTiles[*tile.neighbors[edge]].cached();
        auto packet=A::buildCachedRawLod(controller,mAttachment,mSequence,tile.cached(),profile,neighbors);
        if (!packet || !P::matchesFrame(packet->projection,*frame)) return std::nullopt;
        for (std::size_t edge=0;edge<4;++edge)
            if (packet->neighbor_used[edge]!=tile.neighbors[edge].has_value()) return std::nullopt;
        std::size_t v=0,i=0;
        for (const auto& batch:packet->projection.batches){v+=batch.positions.size();i+=batch.indices.size();}
        if (v!=tile.projected_vertices || i!=tile.projected_indices) return std::nullopt;
        return packet;
    }
private:
    explicit Plan(const Snapshot& f):mIdentity(f.identity),mAttachment(f.origin.attachment),
        mSequence(f.origin.frame_sequence),mGeneration(f.origin.origin_generation),mOrigin(f.origin.render_origin){}
    ForMeWorldPackageIndex::IndexIdentity mIdentity;
    Attachment mAttachment;
    std::uint64_t mSequence,mGeneration;
    ForMeWorldCoordinates::GlobalPosition mOrigin;
    std::vector<Tile> mTiles;
    std::size_t mVertices=0,mIndices=0;
};
}

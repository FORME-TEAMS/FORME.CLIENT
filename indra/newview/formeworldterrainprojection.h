/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldterrain.h"
#include "formeworldframe.h"
#include <algorithm>

namespace ForMeWorldTerrainProjection
{
using ForMeWorldCoordinates::GlobalPosition;
using ForMeWorldCoordinates::RenderPosition;
using ForMeWorldPackageIndex::IndexIdentity;
using ForMeWorldPackageIndex::Rect;
using ForMeWorldPackageIndex::TileInfo;
using ForMeWorldOrigin::Attachment;
using ForMeWorldTerrain::Mesh;
using ForMeWorldFrame::Snapshot;
constexpr std::size_t CHUNK_CELLS=254;
constexpr std::size_t MAX_SIDE=1024, MAX_BATCHES=25, MAX_PROJECTED_VERTICES=1028u*1028u;

// CPU arrays match the native position/index scalar types. They are NOT an
// LLVertexBuffer, terrain draw pool, normals, textures or a drawable.
struct Batch
{
    std::size_t row_begin=0,column_begin=0,rows=0,columns=0;
    std::vector<RenderPosition> positions;
    std::vector<std::uint16_t> indices;
};
struct Packet
{
    IndexIdentity identity;
    Attachment attachment;
    std::uint64_t frame_sequence=0,origin_generation=0;
    GlobalPosition render_origin{};
    std::string tile_id;
    Rect tile_bounds{};
    std::vector<Batch> batches;
    static constexpr bool runtimeReady() { return false; }
};

inline std::optional<TileInfo> selectedTile(const Snapshot& frame,std::string_view id)
{
    using namespace ForMeWorldPackageIndex;
    if (frame.identity.scope!="source-bootstrap" || !worldId(frame.identity.world_id) ||
        !packageId(frame.identity.package_id) || !versionId(frame.identity.version) ||
        !frame.origin.attachment.owner || frame.origin.attachment.incarnation==0 ||
        !ForMeWorldOrigin::validId(frame.origin.attachment.context) || frame.origin.frame_sequence==0 ||
        frame.origin.origin_generation==0 || frame.plan.selected.size()>MAX_TILES) return std::nullopt;
    for (double component:frame.origin.render_origin) if (!std::isfinite(component)) return std::nullopt;
    std::optional<TileInfo> result;
    for (const auto& candidate:frame.plan.selected)
    {
        const auto& tile=candidate.tile;
        if (tile.id!=id) continue;
        if (result || !tileId(tile.id,tile.x,tile.y) || !statusName(tile.status)) return std::nullopt;
        constexpr double size=ForMeWorldTerrain::TILE_METRES;
        if (tile.bounds!=Rect{tile.x*size,tile.y*size,(tile.x+1)*size,(tile.y+1)*size}) return std::nullopt;
        result=tile;
    }
    return result;
}

// A value packet is useful only for the same accepted frame/owner and tile.
// This is an attachment/sequence consistency check, not an authority proof.
inline bool matchesFrame(const Packet& packet,const Snapshot& frame)
{
    const auto selected=selectedTile(frame,packet.tile_id);
    return selected && selected->bounds==packet.tile_bounds && packet.identity==frame.identity &&
        packet.attachment==frame.origin.attachment && packet.frame_sequence==frame.origin.frame_sequence &&
        packet.origin_generation==frame.origin.origin_generation && packet.render_origin==frame.origin.render_origin;
}

inline std::optional<Packet> project(const Mesh& mesh,const Snapshot& frame)
{
    const auto selected=selectedTile(frame,mesh.tile_id);
    if (!selected) return std::nullopt;
    const std::size_t side=mesh.source_axis.size();
    if (side<2 || side>MAX_SIDE || mesh.source_axis.front()!=0) return std::nullopt;
    const std::size_t last=mesh.source_axis.back();
    if (last<ForMeWorldTerrain::MIN_RESOLUTION-1 || last>=ForMeWorldTerrain::MAX_RESOLUTION ||
        (last+1)%256 || mesh.stride==0 || mesh.stride>last ||
        side!=last/mesh.stride+1+(last%mesh.stride!=0) ||
        mesh.vertices.size()!=side*side || mesh.indices.size()!=6*(side-1)*(side-1) ||
        mesh.vertices.size()>ForMeWorldTerrain::MAX_MESH_VERTICES || mesh.indices.size()>ForMeWorldTerrain::MAX_MESH_INDICES)
        return std::nullopt;
    for (std::size_t n=0;n<side;++n)
        if (mesh.source_axis[n]!=std::min(n*mesh.stride,last)) return std::nullopt;
    // Prove complete canonical grid topology before allocating output.
    std::size_t cursor=0;
    for (std::size_t r=0;r+1<side;++r)
        for (std::size_t c=0;c+1<side;++c)
        {
            const auto a=static_cast<std::uint32_t>(r*side+c), b=a+1, d=a+static_cast<std::uint32_t>(side), e=d+1;
            for (auto index:std::array<std::uint32_t,6>{a,b,d,b,e,d})
                if (mesh.indices[cursor++]!=index) return std::nullopt;
        }
    const std::size_t chunks=(side-1+CHUNK_CELLS-1)/CHUNK_CELLS;
    const std::size_t duplicated_side=side+chunks-1;
    if (chunks*chunks>MAX_BATCHES || duplicated_side*duplicated_side>MAX_PROJECTED_VERTICES) return std::nullopt;
    const Rect bounds=selected->bounds;
    const double step=ForMeWorldTerrain::TILE_METRES/static_cast<double>(last);
    std::vector<RenderPosition> local;
    local.reserve(mesh.vertices.size());
    for (std::size_t r=0;r<side;++r)
        for (std::size_t c=0;c<side;++c)
        {
            const auto& global=mesh.vertices[r*side+c];
            const auto x=mesh.source_axis[c], y=mesh.source_axis[r];
            const double expected_x=x==last ? bounds[2] : bounds[0]+static_cast<double>(x)*step;
            const double expected_y=y==last ? bounds[3] : bounds[1]+static_cast<double>(y)*step;
            if (global[0]!=expected_x || global[1]!=expected_y) return std::nullopt;
            const auto position=ForMeWorldCoordinates::toRenderLocal(global,frame.origin.render_origin);
            if (!position || (c && (*position)[0]<=local.back()[0]) ||
                (r && (*position)[1]<=local[(r-1)*side+c][1])) return std::nullopt;
            local.push_back(*position);
        }
    Packet result{frame.identity,frame.origin.attachment,frame.origin.frame_sequence,
        frame.origin.origin_generation,frame.origin.render_origin,mesh.tile_id,bounds,{}};
    result.batches.reserve(chunks*chunks);
    for (std::size_t r=0;r+1<side;r+=CHUNK_CELLS)
        for (std::size_t c=0;c+1<side;c+=CHUNK_CELLS)
        {
            const std::size_t rows=std::min(CHUNK_CELLS,side-1-r)+1;
            const std::size_t columns=std::min(CHUNK_CELLS,side-1-c)+1;
            Batch batch{r,c,rows,columns,{},{}};
            batch.positions.reserve(rows*columns);
            batch.indices.reserve(6*(rows-1)*(columns-1));
            for (std::size_t y=0;y<rows;++y)
                for (std::size_t x=0;x<columns;++x)
                    batch.positions.push_back(local[(r+y)*side+c+x]);
            for (std::size_t y=0;y+1<rows;++y)
                for (std::size_t x=0;x+1<columns;++x)
                {
                    const auto a=static_cast<std::uint16_t>(y*columns+x);
                    const auto b=static_cast<std::uint16_t>(a+1), d=static_cast<std::uint16_t>(a+columns), e=static_cast<std::uint16_t>(d+1);
                    batch.indices.insert(batch.indices.end(),{a,b,d,b,e,d});
                }
            result.batches.push_back(std::move(batch));
        }
    return result;
}
}

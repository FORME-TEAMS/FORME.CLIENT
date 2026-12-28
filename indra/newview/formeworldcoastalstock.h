/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcoastaldraw.h"

namespace ForMeWorldCoastalStock
{
namespace Draw=ForMeWorldCoastalDraw;
namespace Upload=ForMeWorldCoastalUpload;
using Upload::Snapshot;
// Exact opaque non-rigged PBR mask used by LLVolumeGeometryManager.
// Stock pbropaqueV reads diffuse_color; neutral normalized U8 RGBA required.
// TEXCOORD1 belongs to the separate road marking source, not this shader.
constexpr U32 ATTRIBUTES=LLVertexBuffer::MAP_VERTEX|LLVertexBuffer::MAP_NORMAL|
    LLVertexBuffer::MAP_TEXCOORD0|LLVertexBuffer::MAP_COLOR|LLVertexBuffer::MAP_TANGENT;
constexpr std::size_t MAX_VERTEX_BYTES=60*Upload::Tangents::Stage::MAX_CORNERS+8*Draw::Stage::MAX_DRAWS;
// LLVertexBuffer aligns every array to 16. A complete road section has
// six corners per surface, so 4*n color bytes need at most 8 bytes padding.
constexpr std::size_t vertexBytes(std::size_t n)
{
    return n&&n<=769*6&&n%6==0 ? 56*n+((4*n+15)&~std::size_t(15)) : 0;
}
// CPU stock-shader attribute adaptation. Original selected draw/source
// remains owned for independent marking and previous renderer resources;
// no shader binding, native LLVertexBuffer allocation, GL or actual draw.
class Stage final
{
public:
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    Stage(Stage&& other) noexcept;
    Stage& operator=(Stage&&)=delete;
    static std::optional<Stage> build(Draw::Stage&& source,const Snapshot& frame);
    bool matchesFrame(const Snapshot& frame) const;
    const Draw::Stage* source() const & {return mSource?&*mSource:nullptr;}
    const Draw::Stage* source() const &&=delete;
    std::span<const Draw::Range> ranges() const & {return mSource?mSource->ranges():std::span<const Draw::Range>{};}
    std::span<const Draw::Range> ranges() const &&=delete;
    const Upload::Packet* packet(std::size_t draw) const &
    {return mSource&&draw<mPackets.size()?&mPackets[draw]:nullptr;}
    const Upload::Packet* packet(std::size_t) const &&=delete;
    static constexpr bool runtimeReady(){return false;}
private:
    Stage()=default;
    std::optional<Draw::Stage> mSource;
    std::vector<Upload::Packet> mPackets;
};
}

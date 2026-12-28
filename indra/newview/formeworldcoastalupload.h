/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcoastaltangents.h"
#include "llvertexbuffer.h"

namespace ForMeWorldCoastalUpload
{
namespace Tangents=ForMeWorldCoastalTangents;
using Tangents::Snapshot;
// Renderer layout only, no GL buffers, texture upload, shader or draw.
constexpr U32 ATTRIBUTES=LLVertexBuffer::MAP_VERTEX|LLVertexBuffer::MAP_NORMAL|
    LLVertexBuffer::MAP_TEXCOORD0|LLVertexBuffer::MAP_TEXCOORD1|LLVertexBuffer::MAP_TANGENT;
constexpr std::size_t MAX_VERTEX_BYTES=Tangents::Stage::MAX_CORNERS*64;
constexpr std::size_t MAX_INDEX_BYTES=Tangents::Stage::MAX_CORNERS*sizeof(U16);
struct Packet
{
    std::array<U32,LLVertexBuffer::TYPE_MAX> offsets{};
    std::vector<std::uint8_t> vertices;
    std::vector<U16> indices;
};
namespace Detail
{
// Exact original corner-order LLVertexBuffer layout used by both paths.
bool packSurface(Packet& out,const ForMeWorldRoadNative::Surface& surface,
    std::span<const LLVector4a> tangents,std::span<const LLVector2> pbr);
}
class Stage final
{
public:
    Stage(const Stage&)=delete;Stage& operator=(const Stage&)=delete;
    Stage(Stage&& other) noexcept;
    Stage& operator=(Stage&&)=delete;
    static constexpr bool runtimeReady(){return false;}
    static std::optional<Stage> build(Tangents::Stage&& source,const Snapshot& frame);
    bool matchesFrame(const Snapshot& frame) const;
    const Tangents::Stage* source() const & {return mSource?&*mSource:nullptr;}
    const Tangents::Stage* source() const &&=delete;
    const Packet* packet(std::size_t surface) const & {return mSource&&surface<3?&mPackets[surface]:nullptr;}
    const Packet* packet(std::size_t) const &&=delete;
private:
    Stage()=default;
    std::optional<Tangents::Stage> mSource;
    std::array<Packet,3> mPackets;
};
}

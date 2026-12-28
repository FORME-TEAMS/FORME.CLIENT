/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldcoastalstock.h"
#include <cstring>
#include <algorithm>

namespace ForMeWorldCoastalStock
{
namespace
{
bool offsetsMatch(const Upload::Packet& p,std::size_t n)
{
    const auto bytes=vertexBytes(n);
    return bytes&&p.vertices.size()==bytes&&p.offsets[LLVertexBuffer::TYPE_VERTEX]==0&&
        p.offsets[LLVertexBuffer::TYPE_NORMAL]==16*n&&p.offsets[LLVertexBuffer::TYPE_TEXCOORD0]==32*n&&
        p.offsets[LLVertexBuffer::TYPE_TEXCOORD1]==0&&p.offsets[LLVertexBuffer::TYPE_COLOR]==40*n&&
        p.offsets[LLVertexBuffer::TYPE_TANGENT]==bytes-16*n;
}
bool copyLane(Upload::Packet& out,const Upload::Packet& in,U32 type,std::size_t bytes)
{
    const auto a=out.offsets[type],b=in.offsets[type];
    if(a>out.vertices.size()||bytes>out.vertices.size()-a||b>in.vertices.size()||bytes>in.vertices.size()-b)return false;
    std::memcpy(out.vertices.data()+a,in.vertices.data()+b,bytes);
    return true;
}
bool pack(Upload::Packet& out,const Upload::Packet& in)
{
    const auto n=in.indices.size(),expected=vertexBytes(n);
    if(!expected||in.vertices.size()!=64*n)return false;
    const auto bytes=LLVertexBuffer::calcOffsets(ATTRIBUTES,out.offsets.data(),static_cast<U32>(n));
    if(bytes!=expected)return false;
    out.vertices.resize(bytes);
    if(!offsetsMatch(out,n))return false;
    if(!copyLane(out,in,LLVertexBuffer::TYPE_VERTEX,16*n)||
        !copyLane(out,in,LLVertexBuffer::TYPE_NORMAL,16*n)||
        !copyLane(out,in,LLVertexBuffer::TYPE_TEXCOORD0,8*n)||
        !copyLane(out,in,LLVertexBuffer::TYPE_TANGENT,16*n))return false;
    // Stock diffuse_color is normalized GL_UNSIGNED_BYTE. White RGBA is
    // the neutral multiplier for the authored base map and opaque alpha.
    std::fill_n(out.vertices.data()+out.offsets[LLVertexBuffer::TYPE_COLOR],4*n,std::uint8_t(255));
    out.indices=in.indices;
    return true;
}
}
Stage::Stage(Stage&& other) noexcept:mSource(std::move(other.mSource)),mPackets(std::move(other.mPackets))
{other.mSource.reset();other.mPackets.clear();}
bool Stage::matchesFrame(const Snapshot& frame) const
{
    if(!mSource||!mSource->matchesFrame(frame)||mPackets.size()!=mSource->ranges().size())return false;
    std::size_t total=0;
    for(std::size_t i=0;i<mPackets.size();++i)
    {
        const auto* original=mSource->packet(i);const auto& p=mPackets[i];
        if(!original||p.indices!=original->indices||!offsetsMatch(p,p.indices.size())||
            p.vertices.size()>MAX_VERTEX_BYTES-total)return false;
        total+=p.vertices.size();
    }
    return true;
}
std::optional<Stage> Stage::build(Draw::Stage&& source,const Snapshot& frame)
{
    if(!source.matchesFrame(frame))return std::nullopt;
    try
    {
        Stage result;
        result.mPackets.resize(source.ranges().size());
        std::size_t total=0;
        for(std::size_t i=0;i<result.mPackets.size();++i)
        {
            const auto* original=source.packet(i);auto& packet=result.mPackets[i];
            if(!original||!pack(packet,*original)||packet.vertices.size()>MAX_VERTEX_BYTES-total)return std::nullopt;
            total+=packet.vertices.size();
        }
        // Transfer only after every stock packet is prepared. Empty selection
        // is valid and owns no additional stock buffers.
        result.mSource.emplace(std::move(source));
        return std::optional<Stage>{std::move(result)};
    }
    catch(const std::bad_alloc&) {return std::nullopt;}
}
}

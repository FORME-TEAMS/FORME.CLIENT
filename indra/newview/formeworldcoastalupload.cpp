/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldcoastalupload.h"
#include <cstring>
#include <limits>
#include <utility>

namespace ForMeWorldCoastalUpload
{
namespace
{
static_assert(sizeof(LLVector4a)==16 && sizeof(LLVector2)==8 && sizeof(U16)==2);
static_assert(MAX_VERTEX_BYTES==885888 && MAX_INDEX_BYTES==27684);
bool layout(Packet& out,std::size_t n)
{
    if(!n||n>769*6||n%6||n>std::numeric_limits<U16>::max())return false;
    const U32 size=LLVertexBuffer::calcOffsets(ATTRIBUTES,out.offsets.data(),static_cast<U32>(n));
    // n is an even number of corners, so each array occupies a multiple of 16.
    if(size!=64*n||out.offsets[LLVertexBuffer::TYPE_VERTEX]!=0||
        out.offsets[LLVertexBuffer::TYPE_NORMAL]!=16*n||
        out.offsets[LLVertexBuffer::TYPE_TEXCOORD0]!=32*n||
        out.offsets[LLVertexBuffer::TYPE_TEXCOORD1]!=40*n||
        out.offsets[LLVertexBuffer::TYPE_TANGENT]!=48*n)return false;
    out.vertices.resize(size);
    out.indices.resize(n);
    return true;
}
template<class V> bool put(Packet& packet,U32 attribute,std::size_t corner,const V& value)
{
    const std::size_t offset=packet.offsets[attribute]+corner*sizeof(V);
    if(offset>packet.vertices.size()||sizeof(V)>packet.vertices.size()-offset)return false;
    std::memcpy(packet.vertices.data()+offset,&value,sizeof(V));
    return true;
}
}
bool Detail::packSurface(Packet& out,const ForMeWorldRoadNative::Surface& surface,
    std::span<const LLVector4a> tangents,std::span<const LLVector2> pbr)
{
    const auto& original=surface.indices();const auto n=original.size();
    if(tangents.size()!=n||!layout(out,n))return false;
    for(std::size_t i=0;i<n;++i)
    {
        const auto j=original[i];
        if(j>=surface.positions().size()||j>=surface.normals().size()||j>=pbr.size()||j>=surface.uv().size())return false;
        if(!put(out,LLVertexBuffer::TYPE_VERTEX,i,surface.positions()[j])||
            !put(out,LLVertexBuffer::TYPE_NORMAL,i,surface.normals()[j])||
            !put(out,LLVertexBuffer::TYPE_TEXCOORD0,i,pbr[j])||
            !put(out,LLVertexBuffer::TYPE_TEXCOORD1,i,surface.uv()[j])||
            !put(out,LLVertexBuffer::TYPE_TANGENT,i,tangents[i]))return false;
        out.indices[i]=static_cast<U16>(i);
    }
    return true;
}
namespace
{
bool pack(Packet& out,const Tangents::Stage& stage,std::size_t s)
{
    const auto* source=stage.source();if(!source)return false;
    return Detail::packSurface(out,source->road().surfaces()[s],stage.tangents(s),source->textureUv(s));
}
}
Stage::Stage(Stage&& other) noexcept:mSource(std::move(other.mSource)),mPackets(std::move(other.mPackets))
{other.mSource.reset();other.mPackets={};}
bool Stage::matchesFrame(const Snapshot& frame) const
{
    if(!mSource||!mSource->matchesFrame(frame))return false;
    for(std::size_t s=0;s<3;++s)
        if(mPackets[s].indices.empty()||mPackets[s].indices.size()!=mSource->tangents(s).size()||
            mPackets[s].vertices.size()!=64*mPackets[s].indices.size())return false;
    return true;
}
std::optional<Stage> Stage::build(Tangents::Stage&& source,const Snapshot& frame)
{
    if(!source.matchesFrame(frame))return std::nullopt;
    try
    {
        Stage result;
        for(std::size_t s=0;s<3;++s)if(!pack(result.mPackets[s],source,s))return std::nullopt;
        result.mSource.emplace(std::move(source));
        return std::optional<Stage>{std::move(result)};
    }
    catch(...) {return std::nullopt;}
}
}

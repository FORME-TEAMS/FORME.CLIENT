/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldlicensedfacadetangents.h"
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>
#include <cfloat>
#include <mikktspace/mikktspace.hh>

namespace ForMeWorldLicensedFacadeTangents
{
namespace
{
static_assert(sizeof(LLVector4a)==16 && TANGENT_BYTES==221904);
using UnitNormal=std::array<float,3>;
// Match the existing LLVolumeFace callback contract, including F32 normal
// normalization and unflipped UV. Mikk groups identical attributes internally;
// this adapter keeps the original expanded corner order and never rewelds it.
class Callback
{
public:
    explicit Callback(const Upload::Corners& corners) : mCorners(corners),mNormals(corners.positions.size()),
        mTangents(corners.positions.size()),mWritten(corners.positions.size(),0) {}
    bool prepare()
    {
        const auto count=mCorners.positions.size();
        if (!count || count%3 || count>std::numeric_limits<U16>::max() || mCorners.normals.size()!=count || mCorners.uv.size()!=count ||
            mCorners.source_indices.size()!=count || mCorners.local_indices.size()!=count) return false;
        for (std::size_t i=0;i<count;++i)
        {
            if (mCorners.local_indices[i]!=i) return false;
            const auto& p=mCorners.positions[i];const auto& n=mCorners.normals[i];const auto& uv=mCorners.uv[i];
            for (S32 k=0;k<4;++k) if (!std::isfinite(p[k]) || !std::isfinite(n[k])) return false;
            if (p[3]!=0 || n[3]!=0 || !std::isfinite(uv.mV[0]) || !std::isfinite(uv.mV[1])) return false;
            const float length=std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
            if (!std::isfinite(length) || std::abs(length-1.f)>1e-5f) return false;
            const float inv=1.f/length;
            mNormals[i]={n[0]*inv,n[1]*inv,n[2]*inv};
        }
        return true;
    }
    std::uint32_t GetNumFaces() {return static_cast<std::uint32_t>(mCorners.positions.size()/3);}
    std::uint32_t GetNumVerticesOfFace(std::uint32_t face)
    {
        if (face>=GetNumFaces()) {mValid=false;return 0;}
        return 3;
    }
    mikk::float3 GetPosition(std::uint32_t face,std::uint32_t vertex)
    {
        const auto i=index(face,vertex);if (!i) return {0.f,0.f,0.f};
        const auto& p=mCorners.positions[*i];return {p[0],p[1],p[2]};
    }
    mikk::float3 GetNormal(std::uint32_t face,std::uint32_t vertex)
    {
        const auto i=index(face,vertex);if (!i) return {0.f,0.f,1.f};
        const auto& n=mNormals[*i];return {n[0],n[1],n[2]};
    }
    mikk::float3 GetTexCoord(std::uint32_t face,std::uint32_t vertex)
    {
        const auto i=index(face,vertex);if (!i) return {0.f,0.f,1.f};
        const auto& uv=mCorners.uv[*i];return {uv.mV[0],uv.mV[1],1.f};
    }
    void SetTangentSpace(std::uint32_t face,std::uint32_t vertex,mikk::float3 t,bool orientation)
    {
        const auto i=index(face,vertex);if (!i) return;
        if (mWritten[*i]) {mValid=false;return;}
        const auto& n=mNormals[*i];
        const double length=std::hypot(double(t.x),double(t.y),double(t.z));
        const double dot=double(t.x)*n[0]+double(t.y)*n[1]+double(t.z)*n[2];
        if (!std::isfinite(length) || !std::isfinite(dot) || std::abs(length-1)>5e-4 || std::abs(dot)>5e-4)
        {mValid=false;return;}
        mTangents[*i]=LLVector4a(t.x,t.y,t.z,orientation?1.f:-1.f);mWritten[*i]=1;
    }
    std::optional<std::vector<LLVector4a>> finish()
    {
        if (!mValid || std::find(mWritten.begin(),mWritten.end(),0)!=mWritten.end()) return std::nullopt;
        return std::move(mTangents);
    }
private:
    std::optional<std::size_t> index(std::uint32_t face,std::uint32_t vertex)
    {
        if (face>=GetNumFaces() || vertex>=3) {mValid=false;return std::nullopt;}
        return std::size_t(face)*3+vertex;
    }
    const Upload::Corners& mCorners;
    std::vector<UnitNormal> mNormals;
    std::vector<LLVector4a> mTangents;
    std::vector<std::uint8_t> mWritten;
    bool mValid=true;
};
}
Stage::Stage(Stage&& other) noexcept :mSource(std::move(other.mSource)),mTangents(std::move(other.mTangents))
{other.mSource.reset();other.mTangents={};}
bool Stage::tangentReady() const
{
    if (!mSource || mSource->draws().size()!=mTangents.size()) return false;
    std::size_t count=0;
    for (std::size_t i=0;i<mTangents.size();++i)
    {
        const auto* c=mSource->corners(i);
        if (!c || mTangents[i].size()!=c->positions.size() || mTangents[i].size()!=mSource->draws()[i].index_count) return false;
        count+=mTangents[i].size();
    }
    return count==TANGENTS;
}
bool Stage::matchesFrame(const Snapshot& frame) const
{return tangentReady() && mSource->matchesFrame(frame);}
std::optional<Stage> Stage::build(Upload::Stage&& source,const Snapshot& frame)
{
    if (!source.matchesFrame(frame) || source.draws().size()!=Upload::Draw::Stage::DRAW_COUNT) return std::nullopt;
    try
    {
        Stage out;std::size_t count=0;
        for (std::size_t i=0;i<out.mTangents.size();++i)
        {
            const auto* corners=source.corners(i);const auto expected=source.draws()[i].index_count;
            if (!corners || corners->positions.size()!=expected || !expected || expected>65535 || expected>TANGENTS-count) return std::nullopt;
            Callback data(*corners);if (!data.prepare()) return std::nullopt;
            mikk::Mikktspace ctx(data);ctx.genTangSpace();
            auto tangents=data.finish();if (!tangents || tangents->size()!=expected) return std::nullopt;
            count+=expected;out.mTangents[i]=std::move(*tangents);
        }
        if (count!=TANGENTS) return std::nullopt;
        out.mSource.emplace(std::move(source)); // no fallible operation after transfer
        return std::optional<Stage>{std::move(out)};
    }
    catch (...) {return std::nullopt;} // same dependency exceptions may reject; native fatal termination remains out of scope
}
}

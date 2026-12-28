/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldcoastaltangents.h"
#include <algorithm>
#include <cmath>
#include <cfloat>
#include <limits>
#include <cstdint>
#include <utility>
#include <mikktspace/mikktspace.hh>

namespace ForMeWorldCoastalTangents
{
namespace
{
using Surface=ForMeWorldRoadNative::Surface;
class Callback
{
public:
    Callback(const Surface& surface,std::span<const LLVector2> uv)
        :mSurface(surface),mUv(uv),mNormals(surface.positions().size()),
         mTangents(surface.indices().size()),mWritten(surface.indices().size(),0){}
    bool prepare()
    {
        const auto count=mSurface.positions().size();
        const auto corners=mSurface.indices().size();
        if (!count || count>1540 || !corners || corners%3 || corners>769*6 ||
            mSurface.normals().size()!=count || mUv.size()!=count) return false;
        for (std::size_t i=0;i<count;++i)
        {
            const auto& p=mSurface.positions()[i];const auto& n=mSurface.normals()[i];const auto& uv=mUv[i];
            for(S32 k=0;k<4;++k) if (!std::isfinite(p[k]) || !std::isfinite(n[k])) return false;
            if (p[3]!=0 || n[3]!=0 || !std::isfinite(uv.mV[0]) || !std::isfinite(uv.mV[1])) return false;
            const float length=std::sqrt(n[0]*n[0]+n[1]*n[1]+n[2]*n[2]);
            if (!std::isfinite(length) || std::abs(length-1.f)>1e-5f) return false;
            const float inv=1.f/length;
            mNormals[i]={n[0]*inv,n[1]*inv,n[2]*inv};
        }
        for (auto i:mSurface.indices()) if(i>=count) return false;
        return true;
    }
    std::uint32_t GetNumFaces(){return static_cast<std::uint32_t>(mSurface.indices().size()/3);}
    std::uint32_t GetNumVerticesOfFace(std::uint32_t face)
    {if(face>=GetNumFaces()){mValid=false;return 0;}return 3;}
    mikk::float3 GetPosition(std::uint32_t face,std::uint32_t vertex)
    {
        auto i=index(face,vertex);if(!i)return {0.f,0.f,0.f};
        const auto& p=mSurface.positions()[mSurface.indices()[*i]];return {p[0],p[1],p[2]};
    }
    mikk::float3 GetNormal(std::uint32_t face,std::uint32_t vertex)
    {
        auto i=index(face,vertex);if(!i)return {0.f,0.f,1.f};
        const auto& n=mNormals[mSurface.indices()[*i]];return {n[0],n[1],n[2]};
    }
    mikk::float3 GetTexCoord(std::uint32_t face,std::uint32_t vertex)
    {
        auto i=index(face,vertex);if(!i)return {0.f,0.f,1.f};
        const auto& uv=mUv[mSurface.indices()[*i]];return {uv.mV[0],uv.mV[1],1.f};
    }
    void SetTangentSpace(std::uint32_t face,std::uint32_t vertex,mikk::float3 t,bool orientation)
    {
        auto i=index(face,vertex);if(!i)return;
        if(mWritten[*i]){mValid=false;return;}
        const auto& n=mNormals[mSurface.indices()[*i]];
        const double length=std::hypot(double(t.x),double(t.y),double(t.z));
        const double dot=double(t.x)*n[0]+double(t.y)*n[1]+double(t.z)*n[2];
        if(!std::isfinite(length)||!std::isfinite(dot)||std::abs(length-1)>5e-4||std::abs(dot)>5e-4)
        {mValid=false;return;}
        mTangents[*i]=LLVector4a(t.x,t.y,t.z,orientation?1.f:-1.f);mWritten[*i]=1;
    }
    std::optional<std::vector<LLVector4a>> finish()
    {
        if(!mValid||std::find(mWritten.begin(),mWritten.end(),0)!=mWritten.end())return std::nullopt;
        return std::move(mTangents);
    }
private:
    std::optional<std::size_t> index(std::uint32_t face,std::uint32_t vertex)
    {if(face>=GetNumFaces()||vertex>=3){mValid=false;return std::nullopt;}return std::size_t(face)*3+vertex;}
    const Surface& mSurface;
    std::span<const LLVector2> mUv;
    std::vector<std::array<float,3>> mNormals;
    std::vector<LLVector4a> mTangents;
    std::vector<std::uint8_t> mWritten;
    bool mValid=true;
};
}
std::optional<std::vector<LLVector4a>> Detail::buildSurface(const ForMeWorldRoadNative::Surface& surface,
    std::span<const LLVector2> uv)
{
    Callback data(surface,uv);if(!data.prepare())return std::nullopt;
    mikk::Mikktspace ctx(data);ctx.genTangSpace();
    return data.finish();
}
Stage::Stage(Stage&& other) noexcept:mSource(std::move(other.mSource)),mTangents(std::move(other.mTangents))
{other.mSource.reset();other.mTangents={};}
bool Stage::matchesFrame(const Snapshot& frame) const
{
    if(!mSource||!mSource->matchesFrame(frame)||mSource->road().surfaces().size()!=3)return false;
    for(std::size_t s=0;s<3;++s)
        if(mTangents[s].empty()||mTangents[s].size()!=mSource->road().surfaces()[s].indices().size())return false;
    return true;
}
std::optional<Stage> Stage::build(Native::Stage&& source,const Snapshot& frame)
{
    if(!source.matchesFrame(frame)||source.road().surfaces().size()!=3)return std::nullopt;
    try
    {
        Stage result;std::size_t count=0;
        for(std::size_t s=0;s<3;++s)
        {
            const auto& surface=source.road().surfaces()[s];
            auto tangents=Detail::buildSurface(surface,source.textureUv(s));if(!tangents||tangents->size()>MAX_CORNERS-count)return std::nullopt;
            count+=tangents->size();result.mTangents[s]=std::move(*tangents);
        }
        result.mSource.emplace(std::move(source));
        return std::optional<Stage>{std::move(result)};
    }
    catch (...) {return std::nullopt;}
}
}

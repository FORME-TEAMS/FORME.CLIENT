/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldcoastalgltf.h"
#include "formeworldpbrnativeimage.h"

namespace ForMeWorldCoastalGltf
{
namespace
{
using ForMeWorldPbrNativeImage::copyImage;
using ForMeWorldPbrNativeImage::imageShape;
namespace Mips=ForMeWorldAsphaltMips;
bool factors(const LLGLTFMaterial& m)
{
    if (m.mAlphaMode!=LLGLTFMaterial::ALPHA_MODE_OPAQUE || m.mDoubleSided ||
        m.mOverrideAlphaMode || m.mOverrideDoubleSided || m.mMetallicFactor!=0.f ||
        m.mRoughnessFactor!=1.f || m.mLocalTexDataDigest!=0) return false;
    for(std::size_t i=0;i<4;++i)if(m.mBaseColor.mV[i]!=1.f)return false;
    for(std::size_t i=0;i<3;++i)if(m.mEmissiveColor.mV[i]!=0.f)return false;
    for(std::size_t i=0;i<LLGLTFMaterial::GLTF_TEXTURE_INFO_COUNT;++i)
    {
        const auto& t=m.mTextureTransform[i];
        if(!m.mTextureId[i].isNull()||t.mScale.mV[0]!=1.f||t.mScale.mV[1]!=1.f||
            t.mOffset.mV[0]!=0.f||t.mOffset.mV[1]!=0.f||t.mRotation!=0.f)return false;
    }
    return true;
}
LLPointer<LLGLTFMaterial> makeMaterial()
{
    LLPointer<LLGLTFMaterial> m=new LLGLTFMaterial;
    if(!m)return {};
    m->setBaseColorFactor(LLColor4(1.f,1.f,1.f,1.f));
    m->setEmissiveColorFactor(LLColor3(0.f,0.f,0.f));
    m->setMetallicFactor(0.f);m->setRoughnessFactor(1.f);
    m->setAlphaMode(LLGLTFMaterial::ALPHA_MODE_OPAQUE);m->setDoubleSided(false);
    // Source UVs already contain the metric repeat. No texture UUIDs,
    // no local asset registration and no extra factor applied in shader.
    for(std::size_t k=0;k<LLGLTFMaterial::GLTF_TEXTURE_INFO_COUNT;++k)
    {
        const auto slot=static_cast<LLGLTFMaterial::TextureInfo>(k);
        m->setTextureScale(slot,LLVector2(1.f,1.f));m->setTextureOffset(slot,LLVector2(0.f,0.f));
        m->setTextureRotation(slot,0.f);
    }
    if(!factors(*m.get()))return {};
    return m;
}
LLPointer<LLImageRaw> packOrm(const LLImageRaw* rough,std::size_t side)
{
    if(!rough)return {};
    std::vector<std::uint8_t> rgb;
    {
        LLImageDataSharedLock lock(rough);
        if(!imageShape(rough,side,1)||!rough->getData())return {};
        const auto* data=rough->getData();const auto pixels=side*side;
        rgb.resize(3*pixels);
        for(std::size_t i=0;i<pixels;++i)
        {
            rgb[3*i]=255; // no authored AO map: neutral, not baked AO
            rgb[3*i+1]=data[i]; // exact linear roughness level
            rgb[3*i+2]=0; // asphalt/gravel chosen as dielectric
        }
    }
    // Shared helper checks dimensions/size/invalid allocation and releases
    // portable RGB backing bytes after the native copy; do not flip rows.
    return copyImage(rgb,side,3);
}
}
Stage::Stage(Stage&& other) noexcept :
    mSource(std::move(other.mSource)),mMaterials(std::move(other.mMaterials)),mOrm(std::move(other.mOrm))
{
    other.mSource.reset();other.mMaterials={};for(auto& levels:other.mOrm)levels.clear();
}
std::optional<std::size_t> Stage::materialIndex(std::size_t interval,std::size_t surface) const
{
    if(!mSource||!mSource->packet(interval,surface))return std::nullopt;
    const auto& group=mSource->source()->road().intervals()[interval];
    if(surface>=group.surfaces().size())return std::nullopt;
    switch(group.surfaces()[surface].kind())
    {
        case ForMeWorldRoadNative::SurfaceKind::Ribbon:return 0;
        case ForMeWorldRoadNative::SurfaceKind::LeftShoulder:
        case ForMeWorldRoadNative::SurfaceKind::RightShoulder:return 1;
    }
    return std::nullopt;
}
const LLGLTFMaterial* Stage::material(std::size_t index) const &
{
    return mSource&&index<mMaterials.size()?mMaterials[index].get():nullptr;
}
const LLImageRaw* Stage::image(std::size_t m,LLGLTFMaterial::TextureInfo slot,std::size_t level) const &
{
    if(!material(m)||level>=Mips::LEVEL_COUNT)return nullptr;
    switch(slot)
    {
        case LLGLTFMaterial::GLTF_TEXTURE_INFO_BASE_COLOR:return mSource->source()->image(m,0,level);
        case LLGLTFMaterial::GLTF_TEXTURE_INFO_NORMAL:return mSource->source()->image(m,1,level);
        case LLGLTFMaterial::GLTF_TEXTURE_INFO_METALLIC_ROUGHNESS:return level<mOrm[m].size()?mOrm[m][level].get():nullptr;
        default:return nullptr;
    }
}
bool Stage::matchesFrame(const Snapshot& frame) const
{
    if(!mSource||!mSource->matchesFrame(frame))return false;
    if(!mSource->intervals())return !mMaterials[0]&&!mMaterials[1]&&mOrm[0].empty()&&mOrm[1].empty();
    for(std::size_t m=0;m<2;++m)
    {
        const auto* descriptor=material(m);
        if(!descriptor||!factors(*descriptor)||mOrm[m].size()!=Mips::LEVEL_COUNT)return false;
        for(std::size_t l=0;l<Mips::LEVEL_COUNT;++l)
        {
            const auto side=Mips::SIDE>>l;
            if(!imageShape(image(m,LLGLTFMaterial::GLTF_TEXTURE_INFO_BASE_COLOR,l),side,3)||
                !imageShape(image(m,LLGLTFMaterial::GLTF_TEXTURE_INFO_NORMAL,l),side,3)||
                !imageShape(image(m,LLGLTFMaterial::GLTF_TEXTURE_INFO_METALLIC_ROUGHNESS,l),side,3))return false;
        }
    }
    return true;
}
std::optional<Stage> Stage::build(Upload::SelectedStage&& source,const Snapshot& frame)
{
    if(!source.matchesFrame(frame))return std::nullopt;
    try
    {
        Stage result;
        if(source.intervals())
        {
            const auto* native=source.source();
            for(std::size_t m=0;m<2;++m)
            {
                auto descriptor=makeMaterial();if(!descriptor)return std::nullopt;
                result.mMaterials[m]=std::move(descriptor);
                result.mOrm[m].reserve(Mips::LEVEL_COUNT);
                for(std::size_t l=0;l<Mips::LEVEL_COUNT;++l)
                {
                    const auto side=Mips::SIDE>>l;
                    auto orm=packOrm(native->image(m,2,l),side);if(!orm)return std::nullopt;
                    result.mOrm[m].push_back(std::move(orm));
                }
            }
        }
        // All descriptor/ORM admission finished before source ownership is
        // transferred. Previous selected source remains intact on refusal.
        result.mSource.emplace(std::move(source));
        return std::optional<Stage>{std::move(result)};
    }
    catch(const std::bad_alloc&) {return std::nullopt;}
}
}

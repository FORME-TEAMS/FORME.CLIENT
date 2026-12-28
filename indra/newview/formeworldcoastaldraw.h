/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcoastalgltf.h"
#include "llrender.h"
#include "llshadermgr.h"

namespace ForMeWorldCoastalDraw
{
namespace Material=ForMeWorldCoastalGltf;
namespace Upload=ForMeWorldCoastalUpload;
using Upload::Snapshot;
// Mirrors LLFetchedGLTFMaterial::bind's actual stock glTF PBR sampler
// uniforms, not texture unit numbers. Emissive uses zero factor, and marking
// textures are separate: the stock shader does not draw the road markings.
struct Slot {S32 uniform;LLGLTFMaterial::TextureInfo texture;};
constexpr std::array<Slot,3> SLOTS{{
    {LLShaderMgr::DIFFUSE_MAP,LLGLTFMaterial::GLTF_TEXTURE_INFO_BASE_COLOR},
    {LLShaderMgr::BUMP_MAP,LLGLTFMaterial::GLTF_TEXTURE_INFO_NORMAL},
    {LLShaderMgr::SPECULAR_MAP,LLGLTFMaterial::GLTF_TEXTURE_INFO_METALLIC_ROUGHNESS}}};
// CPU metadata matching LLDrawInfo start/end/count/offset and
// LLRenderPass::pushGLTFBatch drawRange arguments. Not an LLDrawInfo,
// drawable, texture, shader binding or call to drawRange.
struct Range
{
    std::size_t interval=0,surface=0,material=0;
    U16 start=0,end=0;
    U32 count=0,offset=0;
    U8 mode=LLRender::TRIANGLES;
};
class Stage final
{
public:
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    Stage(Stage&& other) noexcept;
    Stage& operator=(Stage&&)=delete;
    static constexpr std::size_t MAX_DRAWS=3*Upload::SelectedStage::MAX_INTERVALS;
    static constexpr std::size_t RGB_PBR_BYTES=2*9*1398101;
    static std::optional<Stage> build(Material::Stage&& source,const Snapshot& frame);
    bool matchesFrame(const Snapshot& frame) const;
    const Material::Stage* source() const & {return mSource?&*mSource:nullptr;}
    const Material::Stage* source() const &&=delete;
    std::span<const Range> ranges() const & {return mSource?std::span<const Range>(mRanges):std::span<const Range>{};}
    std::span<const Range> ranges() const &&=delete;
    const Upload::Packet* packet(std::size_t draw) const &;
    const Upload::Packet* packet(std::size_t) const &&=delete;
    const LLImageRaw* image(std::size_t material,S32 uniform,std::size_t level) const &;
    const LLImageRaw* image(std::size_t,S32,std::size_t) const &&=delete;
    const ForMeWorldRoadNative::PaintImages* markings() const &;
    const ForMeWorldRoadNative::PaintImages* markings() const &&=delete;
    static constexpr bool runtimeReady(){return false;}
private:
    Stage()=default;
    std::optional<Material::Stage> mSource;
    std::vector<Range> mRanges;
};
}

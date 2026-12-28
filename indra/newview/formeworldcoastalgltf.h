/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcoastalselectedupload.h"
#include "llgltfmaterial.h"

namespace ForMeWorldCoastalGltf
{
namespace Upload=ForMeWorldCoastalUpload;
namespace Native=ForMeWorldCoastalNative;
using Upload::Snapshot;
// CPU preparation for the existing viewer glTF material contract. The two
// immutable material descriptors have no texture UUIDs or fetched binding.
// Base/normal image views borrow the owned selected source; new ORM images
// pack neutral AO, original roughness and dielectric metalness. The separate
// road marking chain is retained, NOT implemented by the stock glTF shader.
// No local texture registration, network asset, GL, draw or scene activation.
class Stage final
{
public:
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    Stage(Stage&& other) noexcept;
    Stage& operator=(Stage&&)=delete;
    static constexpr std::size_t ORM_BYTES=2*3*1398101; // 2 RGB sets of 1024..1 mips
    static std::optional<Stage> build(Upload::SelectedStage&& source,const Snapshot& frame);
    bool matchesFrame(const Snapshot& frame) const;
    const Upload::SelectedStage* source() const & {return mSource?&*mSource:nullptr;}
    const Upload::SelectedStage* source() const &&=delete;
    // Material 0 asphalt; material 1 shared gravel on both shoulders.
    std::optional<std::size_t> materialIndex(std::size_t interval,std::size_t surface) const;
    const LLGLTFMaterial* material(std::size_t index) const &;
    const LLGLTFMaterial* material(std::size_t) const &&=delete;
    // Exact viewer glTF slots; base and normal borrow source images,
    // metallic-roughness supplies owned RGB ORM, emissive has no image.
    const LLImageRaw* image(std::size_t material,LLGLTFMaterial::TextureInfo slot,std::size_t level) const &;
    const LLImageRaw* image(std::size_t,LLGLTFMaterial::TextureInfo,std::size_t) const &&=delete;
    static constexpr bool runtimeReady(){return false;}
private:
    Stage()=default;
    std::optional<Upload::SelectedStage> mSource;
    std::array<LLPointer<LLGLTFMaterial>,2> mMaterials;
    std::array<std::vector<LLPointer<LLImageRaw>>,2> mOrm;
};
}

/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldlicensedfacadematerial.h"
#include "formeworldpackageintegrity.h"
#include <memory>

namespace ForMeWorldLicensedFacadeSource
{
namespace Fac=ForMeWorldLicensedFacade;
namespace Material=ForMeWorldLicensedFacadeMaterial;
namespace Integrity=ForMeWorldPackageIntegrity;
constexpr std::string_view BINDING_PATH="source-assets/props/central-city-T0403-licensed-facade-binding.json";
constexpr std::string_view BINDING_SHA="872755c8f16cef57ace35009a5ecaf5c0521c178885e80fe772580c328cf4b05";
struct FileSpec {std::string_view path,sha256;std::size_t size;};
constexpr std::array<FileSpec,11> FILES{{
    {Fac::MANIFEST_PATH,Fac::MANIFEST_SHA,14298},
    {"source-assets/props/polyhaven/urban_facade_subset/urban_facade_subset.gltf",Fac::GLTF_SHA,6401},
    {"source-assets/props/polyhaven/urban_facade_subset/urban_facade_subset.bin",Fac::BUFFER_SHA,293392},
    {BINDING_PATH,BINDING_SHA,25403},
    {"source-assets/props/polyhaven/urban_facade_subset/textures/modular_urban_apartments_facade_objects_diff_2k.jpg",Material::DIGESTS[0],2013153},
    {"source-assets/props/polyhaven/urban_facade_subset/textures/objects_glass_rgba_2k.png",Material::DIGESTS[1],4575178},
    {"source-assets/props/polyhaven/urban_facade_subset/textures/modular_urban_apartments_facade_plaster_diff_2k.jpg",Material::DIGESTS[2],2238064},
    {"source-assets/props/polyhaven/urban_facade_subset/textures/modular_urban_apartments_facade_objects_nor_gl_2k.jpg",Material::DIGESTS[3],2064585},
    {"source-assets/props/polyhaven/urban_facade_subset/textures/modular_urban_apartments_facade_plaster_nor_gl_2k.jpg",Material::DIGESTS[4],4895944},
    {"source-assets/props/polyhaven/urban_facade_subset/textures/modular_urban_apartments_facade_objects_arm_2k.jpg",Material::DIGESTS[5],2748860},
    {"source-assets/props/polyhaven/urban_facade_subset/textures/modular_urban_apartments_facade_plaster_arm_2k.jpg",Material::DIGESTS[6],2352206}}};
constexpr std::size_t MAX_SOURCE_BYTES=21227484;
constexpr std::size_t RETAINED_ENCODED_BYTES=MAX_SOURCE_BYTES-FILES[0].size-FILES[1].size-FILES[2].size;
// Exact known OAR facade source only. No generic glTF reader, filesystem IO,
// package installation/trust, native codec, typed binding proof or activation.
// Caller supplies stable bytes for the duration of decode; decode copies first
// and SHA-verifies those owned copies, then decodes only the exact fixed layout.
class Bundle final
{
public:
    Bundle(const Bundle&)=delete;
    Bundle& operator=(const Bundle&)=delete;
    Bundle(Bundle&&) noexcept=default;
    Bundle& operator=(Bundle&&)=delete;
    static constexpr bool runtimeReady() {return false;}
    static std::optional<Bundle> decode(std::span<const Integrity::SuppliedFile> files);
    bool verified() const {return bool(mStorage);}
    Fac::Geometry geometry() const &
    {
        if (!mStorage) return {};
        return {Fac::ASSET,"CC0-1.0",Fac::MANIFEST_SHA,Fac::GLTF_SHA,Fac::BUFFER_SHA,mStorage->primitives};
    }
    Fac::Geometry geometry() const &&=delete;
    // Raw byte-matched binding JSON only. No typed view or correspondence to
    // any caller-supplied Fac::Binding is asserted by this owner.
    std::optional<Integrity::SuppliedFile> bindingBytes() const &
    {if (!mStorage) return std::nullopt;return Integrity::SuppliedFile{BINDING_PATH,mStorage->binding};}
    std::optional<Integrity::SuppliedFile> bindingBytes() const &&=delete;
    std::optional<Integrity::SuppliedFile> encodedTexture(std::size_t i) const &
    {
        if (!mStorage || i>=mStorage->textures.size()) return std::nullopt;
        return Integrity::SuppliedFile{FILES[4+i].path,mStorage->textures[i]};
    }
    std::optional<Integrity::SuppliedFile> encodedTexture(std::size_t) const &&=delete;
private:
    struct Storage
    {
        std::array<std::vector<Fac::RenderPosition>,Fac::PRIMITIVES> positions,normals;
        std::array<std::vector<Fac::UV>,Fac::PRIMITIVES> uv;
        std::array<std::vector<std::uint16_t>,Fac::PRIMITIVES> indices;
        std::array<Fac::Primitive,Fac::PRIMITIVES> primitives{};
        std::vector<std::byte> binding;
        std::array<std::vector<std::byte>,7> textures;
    };
    Bundle() :mStorage(std::make_unique<Storage>()) {}
    std::unique_ptr<Storage> mStorage;
};
}

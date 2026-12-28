/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldlicensedfacade.h"

namespace ForMeWorldLicensedFacadeMaterial
{
namespace Fac=ForMeWorldLicensedFacade;
namespace Lamp=ForMeWorldLicensedLamp;
namespace Mass=ForMeWorldCityProjection;
namespace Details=ForMeWorldCityDetails;
using Mass::Snapshot;
using Lamp::AlphaMode;
constexpr std::size_t SIDE=2048,PIXELS=SIDE*SIDE,INPUT_BYTES=22*PIXELS,OUTPUT_BYTES=20*PIXELS;
constexpr std::string_view BAY="FORME-FACADE-T0403-B01-SOUTH-R01-C01";
constexpr std::string_view PARENT="FORME-BUILDING-CENTRAL-B01-BLOCKOUT@T0403:B01";
constexpr std::string_view FALLBACK="FORME-BUILDING-CENTRAL-B01-BLOCKOUT@T0403:B01/south-r01-b03";
constexpr std::array<std::string_view,7> PATHS{
    "textures/modular_urban_apartments_facade_objects_diff_2k.jpg","textures/objects_glass_rgba_2k.png",
    "textures/modular_urban_apartments_facade_plaster_diff_2k.jpg","textures/modular_urban_apartments_facade_objects_nor_gl_2k.jpg",
    "textures/modular_urban_apartments_facade_plaster_nor_gl_2k.jpg","textures/modular_urban_apartments_facade_objects_arm_2k.jpg",
    "textures/modular_urban_apartments_facade_plaster_arm_2k.jpg"};
constexpr std::array<std::string_view,7> DIGESTS{
    "0fe0a7ef75c49a7f4f16699b6bfe99f8455f384aefe256d5d0f568fd730c4a26","98e4c9494889630004e252e6a80bd6f1a095b14389bbba117bf80385da0c4e60",
    "56189b59a07675924e8c82d2aa963f861c60191fef337e29cca8f09b47767f72","8c3cfb763c1343eed3082ba5f256f9d9c80775f6199aca9dc6434843e7b7a9dd",
    "582ac0de84d07e45d467ac898d2c14492db2258d06fbeba65644c25a346564ec","8573bb7a15e809f635aa71fb0348355f93195394f1788bf05ea68ca4daa2e887",
    "0658b150074321691cdd81e04d0c42966034f45f4c74b501ec497a29c4144375"};
constexpr std::array<std::size_t,7> COMPONENTS{3,4,3,3,3,3,3};
struct DecodedMap
{
    std::string_view source_path,source_sha256;
    std::size_t width,height,components;
    std::span<const std::uint8_t> pixels;
};
struct Input
{
    std::string_view source_manifest_sha256;
    std::array<DecodedMap,7> maps;
};
struct Image
{
    std::size_t width{},height{},components{};
    std::vector<std::uint8_t> pixels;
};
struct Material
{
    std::size_t base_index,normal_index,rough_metal_index;
    AlphaMode alpha;
    bool double_sided;
    // glTF: absent occlusionTexture -> neutral; not packed R.
    std::uint8_t neutral_occlusion;
    double metallic_factor;
};
constexpr std::array<Material,3> MATERIALS{{
    {0,0,0,AlphaMode::Opaque,true,255,1},
    {1,0,0,AlphaMode::Blend,true,255,1},
    {2,1,1,AlphaMode::Opaque,true,255,0}}};
namespace Detail
{
inline bool shape(const Image& image,std::size_t c)
{
    return image.width==SIDE && image.height==SIDE && image.components==c && image.pixels.size()==PIXELS*c;
}
inline bool valid(const Input& in,std::string_view expected_manifest)
{
    if (expected_manifest!=Fac::MANIFEST_SHA || in.source_manifest_sha256!=expected_manifest) return false;
    for (std::size_t i=0;i<in.maps.size();++i)
    {
        const auto& m=in.maps[i];
        if (m.source_path!=PATHS[i] || m.source_sha256!=DIGESTS[i] || m.width!=SIDE || m.height!=SIDE ||
            m.components!=COMPONENTS[i] || m.pixels.size()!=PIXELS*COMPONENTS[i]) return false;
    }
    return true;
}
inline Image copy(const DecodedMap& m)
{
    return {SIDE,SIDE,m.components,{m.pixels.begin(),m.pixels.end()}};
}
inline Image roughMetal(const DecodedMap& m,bool zeroMetal)
{
    Image out{SIDE,SIDE,2,std::vector<std::uint8_t>(2*PIXELS)};
    for (std::size_t i=0;i<PIXELS;++i)
    {
        out.pixels[2*i]=m.pixels[3*i+1]; // linear G, never sRGB
        out.pixels[2*i+1]=zeroMetal?0:m.pixels[3*i+2]; // linear B * source factor
    }
    return out;
}
}
// CPU source-only ownership. RGB/RGBA base bytes remain sRGB (alpha linear);
// GL +Y normal byte maps remain untouched, including JPEG quantization.
// Output rough/metal channels are linear; no AO texture, mip, GL, shader,
// tangent-basis, decoded-byte provenance or visual/runtime acceptance claim.
class Stage
{
public:
    Stage(const Stage&)=delete;
    Stage& operator=(const Stage&)=delete;
    Stage(Stage&&)=default;
    Stage& operator=(Stage&&)=default;
    static constexpr bool runtimeReady() {return false;}
    const std::array<Image,3>& base() const {return mBase;}
    const std::array<Image,2>& normals() const {return mNormals;}
    const std::array<Image,2>& roughMetal() const {return mRoughMetal;}
    const std::array<Material,3>& materials() const {return MATERIALS;}
    const std::string& bay() const {return mBay;}
    const std::string& parent() const {return mParent;}
    const std::vector<std::string>& fallbacks() const {return mFallbacks;}
    bool matchesFrame(const Snapshot& f) const
    {
        return mManifest==Fac::MANIFEST_SHA && mBay==BAY && mParent==PARENT && mFallbacks.size()==1 && mFallbacks[0]==FALLBACK &&
            Mass::matchesFrame(mFrame,f) && Detail::shape(mBase[0],3) && Detail::shape(mBase[1],4) && Detail::shape(mBase[2],3) &&
            Detail::shape(mNormals[0],3) && Detail::shape(mNormals[1],3) && Detail::shape(mRoughMetal[0],2) && Detail::shape(mRoughMetal[1],2);
    }
    static std::optional<Stage> build(const Input& in,const Fac::Geometry& asset,const Mass::City& mass,const Details::Source& details,
        const Fac::Binding& source,const Fac::ExpectedPins& pins,const Snapshot& frame)
    {
        if (!Detail::valid(in,pins.manifest)) return std::nullopt;
        auto prior=Fac::project(asset,mass,details,source,pins,frame);
        if (!prior || !Fac::matchesFrame(*prior,frame)) return std::nullopt;
        const auto bay=std::find_if(prior->instances.begin(),prior->instances.end(),[](const auto& x){return x.id==BAY;});
        if (bay==prior->instances.end() || bay->parent_instance_id!=PARENT || bay->module_index!=0 || bay->row!=1 || bay->column!=1 ||
            bay->projected_fallback_ids.size()!=1 || bay->projected_fallback_ids[0]!=FALLBACK) return std::nullopt;
        // Small module has original material order plaster, objects, glass.
        for (std::size_t i=0;i<3;++i)
        {
            const auto& mesh=prior->meshes[i];const auto material=Fac::MATERIAL_ORDER[i];
            if (material>=MATERIALS.size() || mesh.material_index!=material || mesh.alpha!=MATERIALS[material].alpha ||
                mesh.double_sided!=MATERIALS[material].double_sided) return std::nullopt;
        }
        Stage out;out.mFrame=std::move(prior->binding);out.mManifest=std::string(pins.manifest);out.mBay=bay->id;out.mParent=bay->parent_instance_id;
        out.mFallbacks=bay->projected_fallback_ids;
        prior.reset(); // no geometry retained while allocating the source image set
        for (std::size_t i=0;i<3;++i) out.mBase[i]=Detail::copy(in.maps[i]);
        for (std::size_t i=0;i<2;++i) {out.mNormals[i]=Detail::copy(in.maps[3+i]);out.mRoughMetal[i]=Detail::roughMetal(in.maps[5+i],i==1);}
        if (!out.matchesFrame(frame)) return std::nullopt;
        return std::optional<Stage>{std::move(out)};
    }
private:
    Stage()=default;
    Mass::Packet mFrame;
    std::string mManifest,mBay,mParent;
    std::vector<std::string> mFallbacks;
    std::array<Image,3> mBase;
    std::array<Image,2> mNormals,mRoughMetal;
};
}

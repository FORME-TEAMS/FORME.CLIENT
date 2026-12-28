/** Test-only metadata surrogate. Not LLGLTFMaterial ABI, fetching, GL or shader. */
#pragma once
#include "linden_common.h"
#include "v2math.h"
#include <array>
struct LLColor3 {float mV[3];LLColor3(float x,float y,float z):mV{x,y,z}{}};
struct LLColor4 {float mV[4];LLColor4(float x,float y,float z,float w):mV{x,y,z,w}{}};
struct FakeMaterialUUID {bool null=true;bool isNull()const{return null;}};
class LLGLTFMaterial
{
public:
    enum AlphaMode {ALPHA_MODE_OPAQUE,ALPHA_MODE_BLEND,ALPHA_MODE_MASK};
    enum TextureInfo : std::uint32_t {GLTF_TEXTURE_INFO_BASE_COLOR,GLTF_TEXTURE_INFO_NORMAL,
        GLTF_TEXTURE_INFO_METALLIC_ROUGHNESS,GLTF_TEXTURE_INFO_OCCLUSION=GLTF_TEXTURE_INFO_METALLIC_ROUGHNESS,
        GLTF_TEXTURE_INFO_EMISSIVE,GLTF_TEXTURE_INFO_COUNT};
    struct TextureTransform {LLVector2 mOffset{0,0},mScale{1,1};float mRotation=0;};
    std::array<FakeMaterialUUID,GLTF_TEXTURE_INFO_COUNT> mTextureId{};
    std::array<TextureTransform,GLTF_TEXTURE_INFO_COUNT> mTextureTransform{};
    LLColor4 mBaseColor{1,1,1,1};
    LLColor3 mEmissiveColor{0,0,0};
    float mMetallicFactor=1,mRoughnessFactor=1;
    AlphaMode mAlphaMode=ALPHA_MODE_OPAQUE;
    bool mDoubleSided=false,mOverrideDoubleSided=false,mOverrideAlphaMode=false;
    std::uint64_t mLocalTexDataDigest=0;
    void setBaseColorFactor(const LLColor4& v,bool=false){mBaseColor=v;}
    void setEmissiveColorFactor(const LLColor3& v,bool=false){mEmissiveColor=v;}
    void setMetallicFactor(float v,bool=false){mMetallicFactor=v;}
    void setRoughnessFactor(float v,bool=false){mRoughnessFactor=v;}
    void setAlphaMode(S32 v,bool=false){mAlphaMode=static_cast<AlphaMode>(v);}
    void setDoubleSided(bool v,bool=false){mDoubleSided=v;}
    void setTextureScale(TextureInfo t,const LLVector2& v){mTextureTransform[t].mScale=v;}
    void setTextureOffset(TextureInfo t,const LLVector2& v){mTextureTransform[t].mOffset=v;}
    void setTextureRotation(TextureInfo t,float v){mTextureTransform[t].mRotation=v;}
};

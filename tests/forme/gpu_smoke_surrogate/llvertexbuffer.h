#pragma once
#include <cstdint>
using U32=std::uint32_t;
class LLVertexBuffer
{
public:
    enum {TYPE_VERTEX,TYPE_NORMAL,TYPE_TEXCOORD0,TYPE_TEXCOORD1,TYPE_TEXCOORD2,TYPE_TEXCOORD3,TYPE_COLOR,TYPE_EMISSIVE,TYPE_TANGENT,TYPE_WEIGHT,TYPE_WEIGHT4,TYPE_CLOTHWEIGHT,TYPE_JOINT,TYPE_TEXTURE_INDEX,TYPE_MAX};
    enum {MAP_VERTEX=1<<TYPE_VERTEX,MAP_NORMAL=1<<TYPE_NORMAL,MAP_TEXCOORD0=1<<TYPE_TEXCOORD0,MAP_TANGENT=1<<TYPE_TANGENT};
    static U32 calcOffsets(const U32& mask,U32* offsets,U32 n)
    {
        constexpr U32 bytes[TYPE_MAX]={16,16,8,8,8,8,4,4,16,4,16,16,8,16};U32 off=0;
        for(U32 i=0;i<TYPE_TEXTURE_INDEX;++i) if(mask&(1u<<i)) {offsets[i]=off;off+=bytes[i]*n;off=(off+15)&~15u;}
        offsets[TYPE_TEXTURE_INDEX]=offsets[TYPE_VERTEX]+12;return off;
    }
};

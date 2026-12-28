/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldlicensedfacadegpusmoke.h"
#include "llgl.h"
#include "llthread.h"
#include "llvertexbuffer.h"
#include <cstring>
#include <limits>

namespace ForMeWorldLicensedFacadeGpuSmoke
{
namespace
{
namespace Upload=Tangents::Upload;
constexpr std::array<GLenum,8> UNPACK{GL_UNPACK_ALIGNMENT,GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_ROWS,GL_UNPACK_SKIP_PIXELS,
    GL_UNPACK_IMAGE_HEIGHT,GL_UNPACK_SKIP_IMAGES,GL_UNPACK_SWAP_BYTES,GL_UNPACK_LSB_FIRST};
constexpr U32 ATTRIBUTES=LLVertexBuffer::MAP_VERTEX|LLVertexBuffer::MAP_NORMAL|LLVertexBuffer::MAP_TEXCOORD0|LLVertexBuffer::MAP_TANGENT;
static_assert(sizeof(LLVector4a)==16 && sizeof(LLVector2)==8 && sizeof(U16)==2 && TOTAL_BYTES==123837320);
bool noError() {return glGetError()==GL_NO_ERROR;}
using Epoch=std::uint64_t;
bool current(Epoch epoch) {return epoch!=0 && on_main_thread() && gGLManager.renderContextGeneration()==epoch;}
bool cleanError(Epoch epoch) {return current(epoch) && noError() && current(epoch);}
template<class F> bool inEpoch(Epoch epoch,F&& operation)
{
    if (!current(epoch)) return false;
    operation();
    return current(epoch);
}
struct SavedState
{
    GLint texture=0,pbo=0,copy=0,active=0;
    std::array<GLint,UNPACK.size()> unpack{};
    bool read(Epoch epoch)
    {
        const auto get=[&](GLenum p,GLint& v){return inEpoch(epoch,[&]{glGetIntegerv(p,&v);});};
        if (!get(GL_ACTIVE_TEXTURE,active) || !get(GL_TEXTURE_BINDING_2D,texture) ||
            !get(GL_PIXEL_UNPACK_BUFFER_BINDING,pbo) || !get(GL_COPY_WRITE_BUFFER_BINDING,copy)) return false;
        for (std::size_t i=0;i<UNPACK.size();++i) if (!get(UNPACK[i],unpack[i])) return false;
        return cleanError(epoch);
    }
    bool operator==(const SavedState&) const=default;
    bool restore(Epoch epoch) const
    {
        // Never issue a restoration call into a retired lifecycle generation.
        if (!inEpoch(epoch,[&]{glBindTexture(GL_TEXTURE_2D,static_cast<GLuint>(texture));}) ||
            !inEpoch(epoch,[&]{glBindBuffer(GL_PIXEL_UNPACK_BUFFER,static_cast<GLuint>(pbo));}) ||
            !inEpoch(epoch,[&]{glBindBuffer(GL_COPY_WRITE_BUFFER,static_cast<GLuint>(copy));})) return false;
        for (std::size_t i=0;i<UNPACK.size();++i) if (!inEpoch(epoch,[&]{glPixelStorei(UNPACK[i],unpack[i]);})) return false;
        return true;
    }
};
// No raw GL state or name is restored/deleted in a different generation.
// This is an extra lifecycle guard, not an OS context identity or cross-thread GL lock.
struct Resources
{
    explicit Resources(Epoch id) : epoch(id) {}
    Epoch epoch;
    SavedState saved;
    std::array<GLuint,7> textures{};
    std::array<GLuint,6> buffers{};
    bool active=false;
    ~Resources() {if (active) finish();}
    bool begin()
    {
        if (!saved.read(epoch)) return false;
        active=true;
        if (!inEpoch(epoch,[&]{glBindBuffer(GL_PIXEL_UNPACK_BUFFER,0);})) return false;
        for (std::size_t i=0;i<UNPACK.size();++i)
            if (!inEpoch(epoch,[&]{glPixelStorei(UNPACK[i],i==0?1:0);})) return false;
        return true;
    }
    bool finish()
    {
        if (!active) return true;
        active=false;
        if (!current(epoch) || !saved.restore(epoch)) return false;
        if (!inEpoch(epoch,[&]{glDeleteTextures(static_cast<GLsizei>(textures.size()),textures.data());}) ||
            !inEpoch(epoch,[&]{glDeleteBuffers(static_cast<GLsizei>(buffers.size()),buffers.data());})) return false;
        const bool restored=cleanError(epoch);SavedState after;
        const bool stateRead=after.read(epoch);
        return restored && stateRead && saved==after;
    }
};
struct TextureSpec
{
    std::size_t draw;
    Upload::Channel channel;
    Upload::Encoding encoding;
    GLint internal;
    GLenum external;
    S8 components;
};
constexpr std::array<TextureSpec,7> TEXTURES{{
    {1,Upload::Channel::BaseSrgb,Upload::Encoding::SrgbRGB,GL_SRGB8,GL_RGB,3},
    {2,Upload::Channel::BaseSrgb,Upload::Encoding::SrgbRGBWithStraightLinearAlpha,GL_SRGB8_ALPHA8,GL_RGBA,4},
    {0,Upload::Channel::BaseSrgb,Upload::Encoding::SrgbRGB,GL_SRGB8,GL_RGB,3},
    {1,Upload::Channel::NormalLinear,Upload::Encoding::LinearNormalRGB,GL_RGB8,GL_RGB,3},
    {0,Upload::Channel::NormalLinear,Upload::Encoding::LinearNormalRGB,GL_RGB8,GL_RGB,3},
    {1,Upload::Channel::NeutralRoughMetalRGB,Upload::Encoding::LinearNeutralRoughMetalRGB,GL_RGB8,GL_RGB,3},
    {0,Upload::Channel::NeutralRoughMetalRGB,Upload::Encoding::LinearNeutralRoughMetalRGB,GL_RGB8,GL_RGB,3}}};
bool textureShape(const LLImageRaw* image,std::size_t side,S8 c)
{
    return image && !image->isBufferInvalid() && image->getWidth()==side && image->getHeight()==side && image->getComponents()==c &&
        image->getDataSize()==static_cast<S32>(side*side*c);
}
bool uploadTextures(const Upload::Stage& source,Resources& owned,Result& report)
{
    if (!inEpoch(owned.epoch,[&]{glGenTextures(static_cast<GLsizei>(owned.textures.size()),owned.textures.data());}) || !cleanError(owned.epoch)) return false;
    for (std::size_t i=0;i<TEXTURES.size();++i)
    {
        const auto& spec=TEXTURES[i];if (!owned.textures[i] || source.encoding(spec.draw,spec.channel)!=spec.encoding) return false;
        const auto param=[&](GLenum p,GLint v){return inEpoch(owned.epoch,[&]{glTexParameteri(GL_TEXTURE_2D,p,v);});};
        if (!inEpoch(owned.epoch,[&]{glBindTexture(GL_TEXTURE_2D,owned.textures[i]);}) ||
            !param(GL_TEXTURE_BASE_LEVEL,0) || !param(GL_TEXTURE_MAX_LEVEL,11) || !param(GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR) ||
            !param(GL_TEXTURE_MAG_FILTER,GL_LINEAR) || !param(GL_TEXTURE_WRAP_S,GL_REPEAT) || !param(GL_TEXTURE_WRAP_T,GL_REPEAT) ||
            !cleanError(owned.epoch)) return false;
        for (std::size_t l=0;l<12;++l)
        {
            const auto side=std::size_t(2048)>>l;const auto* image=source.image(spec.draw,spec.channel,l);
            if (!textureShape(image,side,spec.components)) return false;
            LLImageDataLock lock(image);
            if (!image->getData() || !textureShape(image,side,spec.components)) return false;
            const auto glSide=static_cast<GLsizei>(side);const auto level=static_cast<GLint>(l);
            if (!inEpoch(owned.epoch,[&]{glTexImage2D(GL_TEXTURE_2D,level,spec.internal,glSide,glSide,0,spec.external,GL_UNSIGNED_BYTE,image->getData());}) ||
                !cleanError(owned.epoch)) return false;
            GLint w=0,h=0,internal=0;
            const auto query=[&](GLenum p,GLint& v){return inEpoch(owned.epoch,[&]{glGetTexLevelParameteriv(GL_TEXTURE_2D,level,p,&v);});};
            if (!query(GL_TEXTURE_WIDTH,w) || !query(GL_TEXTURE_HEIGHT,h) || !query(GL_TEXTURE_INTERNAL_FORMAT,internal) ||
                !cleanError(owned.epoch) || w!=glSide || h!=glSide || internal!=spec.internal) return false;
            ++report.texture_levels;report.texture_bytes+=static_cast<std::size_t>(image->getDataSize());
        }
    }
    return report.texture_levels==84 && report.texture_bytes==TEXTURE_BYTES;
}
bool buffer(Epoch epoch,GLuint name,const void* bytes,std::size_t n)
{
    if (!name || !bytes || !n || n>static_cast<std::size_t>(std::numeric_limits<GLint>::max())) return false;
    if (!inEpoch(epoch,[&]{glBindBuffer(GL_COPY_WRITE_BUFFER,name);}) ||
        !inEpoch(epoch,[&]{glBufferData(GL_COPY_WRITE_BUFFER,static_cast<GLsizeiptr>(n),bytes,GL_STATIC_DRAW);}) || !cleanError(epoch)) return false;
    GLint size=0;
    return inEpoch(epoch,[&]{glGetBufferParameteriv(GL_COPY_WRITE_BUFFER,GL_BUFFER_SIZE,&size);}) && cleanError(epoch) && size==static_cast<GLint>(n);
}
bool uploadBuffers(const Tangents::Stage& tangents,Resources& owned,Result& report)
{
    const auto* source=tangents.source();if (!source || source->draws().size()!=3) return false;
    if (!inEpoch(owned.epoch,[&]{glGenBuffers(static_cast<GLsizei>(owned.buffers.size()),owned.buffers.data());}) || !cleanError(owned.epoch)) return false;
    for (std::size_t i=0;i<3;++i)
    {
        const auto* c=source->corners(i);const auto t=tangents.tangents(i);const auto count=source->draws()[i].index_count;
        if (!c || !count || count>11328 || c->positions.size()!=count || c->normals.size()!=count || c->uv.size()!=count ||
            c->local_indices.size()!=count || t.size()!=count) return false;
        std::array<U32,LLVertexBuffer::TYPE_MAX> offsets{};
        const auto size=LLVertexBuffer::calcOffsets(ATTRIBUTES,offsets.data(),static_cast<U32>(count));
        if (!size || size>634368) return false;
        // Existing LLVertexBuffer layout calculation only. We avoid its pool
        // and global flush/mapped-buffer list in this diagnostic. Zero padding.
        std::vector<std::uint8_t> vertex(size,0);
        const auto copy=[&](std::size_t off,const void* p,std::size_t n){
            if (!p || off>vertex.size() || n>vertex.size()-off) return false;
            std::memcpy(vertex.data()+off,p,n);return true;
        };
        if (!copy(offsets[LLVertexBuffer::TYPE_VERTEX],c->positions.data(),count*sizeof(LLVector4a)) ||
            !copy(offsets[LLVertexBuffer::TYPE_NORMAL],c->normals.data(),count*sizeof(LLVector4a)) ||
            !copy(offsets[LLVertexBuffer::TYPE_TEXCOORD0],c->uv.data(),count*sizeof(LLVector2)) ||
            !copy(offsets[LLVertexBuffer::TYPE_TANGENT],t.data(),count*sizeof(LLVector4a))) return false;
        if (!buffer(owned.epoch,owned.buffers[2*i],vertex.data(),vertex.size())) return false;
        ++report.vertex_buffers;report.vertex_bytes+=vertex.size();
        if (!buffer(owned.epoch,owned.buffers[2*i+1],c->local_indices.data(),count*sizeof(U16))) return false;
        ++report.index_buffers;report.index_bytes+=count*sizeof(U16);
    }
    return report.vertex_buffers==3 && report.index_buffers==3 && report.vertex_bytes==VERTEX_BYTES && report.index_bytes==INDEX_BYTES;
}
}
Result run(const Tangents::Stage& source,const Snapshot& frame,bool opted_in)
{
    Result report;
    if (!opted_in) return report;
    if (!source.matchesFrame(frame) || !source.tangentReady() || !source.source()) {report.status=Status::InvalidSource;return report;}
    if (!on_main_thread() || !gGLManager.mInited || gGLManager.mIsDisabled || gGLManager.mGLVersion<3.3f)
    {report.status=Status::InvalidContext;return report;}
    const auto epoch=gGLManager.renderContextGeneration();
    if (!epoch) {report.status=Status::InvalidContext;return report;}
    report.context_generation=epoch;
    // Refuse to hide a preceding error; glGetError necessarily consumes it.
    if (!cleanError(epoch)) {report.status=current(epoch)?Status::PreexistingError:Status::ContextRetired;return report;}
    const unsigned char* version=nullptr;
    if (!inEpoch(epoch,[&]{version=glGetString(GL_VERSION);})) {report.status=Status::ContextRetired;return report;}
    if (!version) {report.status=Status::InvalidContext;return report;}
    GLint maxTexture=0;
    if (!inEpoch(epoch,[&]{glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maxTexture);}) || !cleanError(epoch) || maxTexture<2048)
    {report.status=current(epoch)?Status::InvalidContext:Status::ContextRetired;return report;}
    Resources owned(epoch);
    if (!owned.begin()) {report.status=current(epoch)?Status::StateQueryFailed:Status::ContextRetired;return report;}
    report.status=Status::UploadFailed;
    try
    {
        if (cleanError(epoch) && uploadTextures(*source.source(),owned,report) && uploadBuffers(source,owned,report)) report.status=Status::Passed;
    }
    catch (...) {} // caller source remains valid; restore/delete only within same epoch
    const bool finished=owned.finish();
    if (!current(epoch)) report.status=Status::ContextRetired;
    else if (!finished) report.status=Status::CleanupFailed;
    return report;
}
}

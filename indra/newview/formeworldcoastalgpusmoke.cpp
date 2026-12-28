/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldcoastalgpusmoke.h"
#include "llgl.h"
#include "llthread.h"
#include <algorithm>
#include <limits>

namespace ForMeWorldCoastalGpuSmoke
{
namespace
{
// Keep the existing licensed-facade smoke context/state contract.
constexpr std::array<GLenum,8> UNPACK{GL_UNPACK_ALIGNMENT,GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_ROWS,GL_UNPACK_SKIP_PIXELS,
    GL_UNPACK_IMAGE_HEIGHT,GL_UNPACK_SKIP_IMAGES,GL_UNPACK_SWAP_BYTES,GL_UNPACK_LSB_FIRST};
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
    explicit Resources(Epoch id,std::size_t count) : epoch(id),buffer_count(count) {}
    Epoch epoch;
    SavedState saved;
    std::array<GLuint,7> textures{};
    std::array<GLuint,Upload::SelectedStage::MAX_INTERVALS*3*2> buffers{};
    std::size_t buffer_count=0; // exact generated/deleted names; bounded by runImpl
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
            !inEpoch(epoch,[&]{glDeleteBuffers(static_cast<GLsizei>(buffer_count),buffers.data());})) return false;
        const bool restored=cleanError(epoch);SavedState after;
        const bool stateRead=after.read(epoch);
        return restored && stateRead && saved==after;
    }
};
bool shape(const LLImageRaw* image,std::size_t width,std::size_t height,S8 components)
{
    return image && !image->isBufferInvalid() && image->getWidth()==width && image->getHeight()==height &&
        image->getComponents()==components && image->getDataSize()==static_cast<S32>(width*height*components);
}
template<class Image> bool texture(Resources& owned,Result& report,std::size_t slot,
    std::size_t levels,std::size_t width,std::size_t height,S8 components,GLint internal,GLenum external,Image imageAt)
{
    if(slot>=owned.textures.size() || !owned.textures[slot] || !levels || levels>11 ||
        !width || width>1024 || !height || height>1024) return false;
    const auto param=[&](GLenum p,GLint v){return inEpoch(owned.epoch,[&]{glTexParameteri(GL_TEXTURE_2D,p,v);});};
    if(!inEpoch(owned.epoch,[&]{glBindTexture(GL_TEXTURE_2D,owned.textures[slot]);}) ||
        !param(GL_TEXTURE_BASE_LEVEL,0) || !param(GL_TEXTURE_MAX_LEVEL,static_cast<GLint>(levels-1)) ||
        !param(GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR) || !param(GL_TEXTURE_MAG_FILTER,GL_LINEAR) ||
        !param(GL_TEXTURE_WRAP_S,GL_REPEAT) || !param(GL_TEXTURE_WRAP_T,GL_REPEAT) || !cleanError(owned.epoch)) return false;
    for(std::size_t l=0;l<levels;++l)
    {
        const auto* image=imageAt(l);if(!image)return false;
        LLImageDataSharedLock lock(image);
        if(!shape(image,width,height,components)||!image->getData())return false;
        if((width==1 && height==1)!=(l+1==levels))return false;
        const auto w=static_cast<GLsizei>(width),h=static_cast<GLsizei>(height);
        const auto glLevel=static_cast<GLint>(l);
        if(!inEpoch(owned.epoch,[&]{glTexImage2D(GL_TEXTURE_2D,glLevel,internal,w,h,0,external,GL_UNSIGNED_BYTE,image->getData());}) ||
           !cleanError(owned.epoch))return false;
        GLint actualW=0,actualH=0,actualFormat=0;
        const auto query=[&](GLenum p,GLint& v){return inEpoch(owned.epoch,[&]{glGetTexLevelParameteriv(GL_TEXTURE_2D,glLevel,p,&v);});};
        if(!query(GL_TEXTURE_WIDTH,actualW)||!query(GL_TEXTURE_HEIGHT,actualH)||
            !query(GL_TEXTURE_INTERNAL_FORMAT,actualFormat)||!cleanError(owned.epoch)||
            actualW!=w||actualH!=h||actualFormat!=internal)return false;
        ++report.texture_levels;report.texture_bytes+=static_cast<std::size_t>(image->getDataSize());
        width=std::max<std::size_t>(1,width/2);height=std::max<std::size_t>(1,height/2);
    }
    return true;
}
template<class ImageAt> bool uploadMaterialTextures(Resources& owned,Result& report,
    const ForMeWorldRoadNative::PaintImages& paint,bool packedOrm,bool shaderDecodesBase,ImageAt imageAt)
{
    if(!inEpoch(owned.epoch,[&]{glGenTextures(static_cast<GLsizei>(owned.textures.size()),owned.textures.data());})||
        !cleanError(owned.epoch))return false;
    const std::array<GLint,3> internal{static_cast<GLint>(shaderDecodesBase?GL_RGB8:GL_SRGB8),GL_RGB8,static_cast<GLint>(packedOrm?GL_RGB8:GL_R8)};
    const std::array<GLenum,3> external{GL_RGB,GL_RGB,static_cast<GLenum>(packedOrm?GL_RGB:GL_RED)};
    for(std::size_t m=0;m<2;++m)for(std::size_t k=0;k<3;++k)
    {
        if(!texture(owned,report,m*3+k,11,1024,1024,k==2&&!packedOrm?1:3,internal[k],external[k],
            [&](std::size_t l){return imageAt(m,k,l);}))return false;
    }
    const auto bytes=packedOrm?ForMeWorldCoastalDraw::Stage::RGB_PBR_BYTES:ForMeWorldCoastalNative::Stage::PBR_BYTES;
    if(report.texture_levels!=66||report.texture_bytes!=bytes)return false;
    const auto* first=paint.level(0);if(!first)return false;
    const auto before=report.texture_bytes;
    if(!texture(owned,report,6,paint.levels(),first->getWidth(),first->getHeight(),4,GL_RGBA8,GL_RGBA,
        [&](std::size_t l){return paint.level(l);}))return false;
    return report.texture_levels==66+paint.levels()&&
        report.texture_bytes-before<=ForMeWorldRoadNative::PaintImages::MAX_RGBA_BYTES;
}
template<class Native> bool uploadTextures(const Native* native,Resources& owned,Result& report)
{
    if(!native||!native->road().paintImages())return false;
    return uploadMaterialTextures(owned,report,*native->road().paintImages(),false,false,
        [&](std::size_t m,std::size_t k,std::size_t l){return native->image(m,k,l);});
}
bool uploadTextures(const ForMeWorldCoastalDraw::Stage* source,Resources& owned,Result& report)
{
    if(!source||!source->markings())return false;
    return uploadMaterialTextures(owned,report,*source->markings(),true,false,
        [&](std::size_t m,std::size_t k,std::size_t l){return source->image(m,ForMeWorldCoastalDraw::SLOTS[k].uniform,l);});
}
bool uploadTextures(const ForMeWorldCoastalStock::Stage* source,Resources& owned,Result& report)
{
    if(!source||!source->source()||!source->source()->markings())return false;
    const auto* draw=source->source();
    // The audited stock shader explicitly decodes diffuseMap from sRGB.
    // Store encoded base bytes in RGB8; SRGB8 would decode before shader.
    return uploadMaterialTextures(owned,report,*draw->markings(),true,true,
        [&](std::size_t m,std::size_t k,std::size_t l){return draw->image(m,ForMeWorldCoastalDraw::SLOTS[k].uniform,l);});
}
bool buffer(Epoch epoch,GLuint name,const void* bytes,std::size_t n)
{
    if (!name || !bytes || !n || n>static_cast<std::size_t>(std::numeric_limits<GLint>::max())) return false;
    if (!inEpoch(epoch,[&]{glBindBuffer(GL_COPY_WRITE_BUFFER,name);}) ||
        !inEpoch(epoch,[&]{glBufferData(GL_COPY_WRITE_BUFFER,static_cast<GLsizeiptr>(n),bytes,GL_STATIC_DRAW);}) || !cleanError(epoch)) return false;
    GLint size=0;
    return inEpoch(epoch,[&]{glGetBufferParameteriv(GL_COPY_WRITE_BUFFER,GL_BUFFER_SIZE,&size);}) && cleanError(epoch) && size==static_cast<GLint>(n);
}
template<class PacketAt> bool uploadBuffers(std::size_t count,PacketAt packetAt,Resources& owned,Result& report,bool stockPbr)
{
    if(!count || count*2!=owned.buffer_count || owned.buffer_count>owned.buffers.size()) return false;
    if(!inEpoch(owned.epoch,[&]{glGenBuffers(static_cast<GLsizei>(owned.buffer_count),owned.buffers.data());})||
        !cleanError(owned.epoch))return false;
    // COPY_WRITE_BUFFER is not VAO state; do not bind ELEMENT_ARRAY_BUFFER.
    for(std::size_t s=0;s<count;++s)
    {
        const auto* p=packetAt(s);
        if(!p||p->indices.empty()||p->indices.size()>769*6)return false;
        const auto expected=stockPbr?ForMeWorldCoastalStock::vertexBytes(p->indices.size()):64*p->indices.size();
        if(!expected||p->vertices.size()!=expected)return false;
        if(!buffer(owned.epoch,owned.buffers[2*s],p->vertices.data(),p->vertices.size()))return false;
        ++report.vertex_buffers;report.vertex_bytes+=p->vertices.size();
        if(!buffer(owned.epoch,owned.buffers[2*s+1],p->indices.data(),p->indices.size()*sizeof(U16)))return false;
        ++report.index_buffers;report.index_bytes+=p->indices.size()*sizeof(U16);
    }
    return report.vertex_buffers==count&&report.index_buffers==count&&
        report.vertex_bytes<=(stockPbr?ForMeWorldCoastalStock::MAX_VERTEX_BYTES:Upload::MAX_VERTEX_BYTES)&&report.index_bytes<=Upload::MAX_INDEX_BYTES;
}
template<class Native,class PacketAt> Result runImpl(const Native* native,std::size_t count,PacketAt packetAt,bool stockPbr=false)
{
    Result report;
    if(!native || !count || count>3*Upload::SelectedStage::MAX_INTERVALS)
    {report.status=Status::InvalidSource;return report;}
    if(!on_main_thread()||!gGLManager.mInited||gGLManager.mIsDisabled||gGLManager.mGLVersion<3.3f)
    {report.status=Status::InvalidContext;return report;}
    const auto epoch=gGLManager.renderContextGeneration();
    if(!epoch){report.status=Status::InvalidContext;return report;}
    report.context_generation=epoch;
    if(!cleanError(epoch)){report.status=current(epoch)?Status::PreexistingError:Status::ContextRetired;return report;}
    const unsigned char* version=nullptr;
    if(!inEpoch(epoch,[&]{version=glGetString(GL_VERSION);}))
    {report.status=Status::ContextRetired;return report;}
    if(!version){report.status=Status::InvalidContext;return report;}
    GLint maxTexture=0;
    if(!inEpoch(epoch,[&]{glGetIntegerv(GL_MAX_TEXTURE_SIZE,&maxTexture);})||!cleanError(epoch)||maxTexture<1024)
    {report.status=current(epoch)?Status::InvalidContext:Status::ContextRetired;return report;}
    Resources owned(epoch,2*count);
    if(!owned.begin())
    {
        const bool finished=owned.finish();
        report.status=!current(epoch)?Status::ContextRetired:(!finished?Status::CleanupFailed:Status::StateQueryFailed);
        return report;
    }
    report.status=Status::UploadFailed;
    try
    {
        if(cleanError(epoch)&&uploadTextures(native,owned,report)&&uploadBuffers(count,packetAt,owned,report,stockPbr))
            report.status=Status::Passed;
    }
    catch(...) {}
    const bool finished=owned.finish();
    if(!current(epoch))report.status=Status::ContextRetired;
    else if(!finished)report.status=Status::CleanupFailed;
    return report;
}
}
Result run(const Upload::Stage& source,const Snapshot& frame,bool opted_in)
{
    if(!opted_in)return {};
    if(!source.matchesFrame(frame)){Result report;report.status=Status::InvalidSource;return report;}
    const auto* tangent=source.source();const auto* native=tangent?tangent->source():nullptr;
    return runImpl(native,3,[&](std::size_t s){return source.packet(s);});
}
Result run(const Upload::SelectedStage& source,const Snapshot& frame,bool opted_in)
{
    if(!opted_in)return {};
    if(!source.matchesFrame(frame) || !source.intervals() || source.intervals()>Upload::SelectedStage::MAX_INTERVALS)
    {Result report;report.status=Status::InvalidSource;return report;}
    return runImpl(source.source(),3*source.intervals(),[&](std::size_t s){return source.packet(s/3,s%3);});
}
Result run(const ForMeWorldCoastalDraw::Stage& source,const Snapshot& frame,bool opted_in)
{
    if(!opted_in)return {};
    if(!source.matchesFrame(frame)||source.ranges().empty()||source.ranges().size()>ForMeWorldCoastalDraw::Stage::MAX_DRAWS)
    {Result report;report.status=Status::InvalidSource;return report;}
    return runImpl(&source,source.ranges().size(),[&](std::size_t s){return source.packet(s);});
}
Result run(const ForMeWorldCoastalStock::Stage& source,const Snapshot& frame,bool opted_in)
{
    if(!opted_in)return {};
    if(!source.matchesFrame(frame)||source.ranges().empty()||source.ranges().size()>ForMeWorldCoastalDraw::Stage::MAX_DRAWS)
    {Result report;report.status=Status::InvalidSource;return report;}
    return runImpl(&source,source.ranges().size(),[&](std::size_t s){return source.packet(s);},true);
}
}

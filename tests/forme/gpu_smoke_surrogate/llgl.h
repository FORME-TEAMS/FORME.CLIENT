#pragma once
#include <cstdint>
#include <cstddef>
#include <array>
#include <map>
#include <set>
#include <vector>
#include <new>
#include <cassert>
using GLenum=std::uint32_t;using GLuint=std::uint32_t;using GLint=int;using GLsizei=int;using GLsizeiptr=std::ptrdiff_t;
constexpr GLenum GL_NO_ERROR=0,GL_INVALID_OPERATION=0x0502,GL_OUT_OF_MEMORY=0x0505,GL_VERSION=0x1F02,GL_MAX_TEXTURE_SIZE=0x0D33;
constexpr GLenum GL_ACTIVE_TEXTURE=0x84E0,GL_TEXTURE_BINDING_2D=0x8069,GL_TEXTURE_2D=0x0DE1,GL_PIXEL_UNPACK_BUFFER=0x88EC,GL_PIXEL_UNPACK_BUFFER_BINDING=0x88EF,GL_COPY_WRITE_BUFFER=0x8F37,GL_COPY_WRITE_BUFFER_BINDING=0x8F37;
constexpr GLenum GL_UNPACK_ALIGNMENT=0x0CF5,GL_UNPACK_ROW_LENGTH=0x0CF2,GL_UNPACK_SKIP_ROWS=0x0CF3,GL_UNPACK_SKIP_PIXELS=0x0CF4,GL_UNPACK_IMAGE_HEIGHT=0x806E,GL_UNPACK_SKIP_IMAGES=0x806D,GL_UNPACK_SWAP_BYTES=0x0CF0,GL_UNPACK_LSB_FIRST=0x0CF1;
constexpr GLenum GL_SRGB8=0x8C41,GL_SRGB8_ALPHA8=0x8C43,GL_RGB8=0x8051,GL_R8=0x8229,GL_RED=0x1903,GL_RGBA8=0x8058,GL_RGB=0x1907,GL_RGBA=0x1908,GL_UNSIGNED_BYTE=0x1401;
constexpr GLenum GL_TEXTURE_BASE_LEVEL=0x813C,GL_TEXTURE_MAX_LEVEL=0x813D,GL_TEXTURE_MIN_FILTER=0x2801,GL_TEXTURE_MAG_FILTER=0x2800,GL_TEXTURE_WRAP_S=0x2802,GL_TEXTURE_WRAP_T=0x2803,GL_LINEAR_MIPMAP_LINEAR=0x2703,GL_LINEAR=0x2601,GL_REPEAT=0x2901;
constexpr GLenum GL_TEXTURE_WIDTH=0x1000,GL_TEXTURE_HEIGHT=0x1001,GL_TEXTURE_INTERNAL_FORMAT=0x1003,GL_STATIC_DRAW=0x88E4,GL_BUFFER_SIZE=0x8764;
struct FakeGLManager {bool mInited=true,mIsDisabled=false;float mGLVersion=3.3f;std::uint64_t epoch=1; std::uint64_t renderContextGeneration() const noexcept {return epoch;}};
inline FakeGLManager gGLManager;
namespace FakeGL
{
enum class Fault {None,PartialTextures,PartialBuffers,WrongFormat,WrongDimensions,WrongBufferSize,UploadError,Restore,ThrowBuffer,RetireDuringTexture,ReplaceDuringTexture,LateThrowBuffer,LateWrongBufferSize,RetireDuringBuffer,ReplaceDuringBuffer};
struct Texture {GLuint id;GLint level,internal,w,h;GLenum external;std::uint64_t digest;};
struct Buffer {GLuint id;std::size_t size;std::uint64_t digest;};
inline std::map<GLenum,GLint> state;
inline std::set<GLuint> textures,buffers;
inline std::vector<Texture> textureUploads;
inline std::vector<Buffer> bufferUploads;
inline std::vector<GLsizei> generatedTextureCounts,deletedTextureCounts,generatedBufferCounts,deletedBufferCounts;
inline std::map<std::pair<GLuint,GLenum>,GLint> params;
inline std::size_t calls=0;
inline std::size_t retiredAt=0;
inline GLuint next=1000;
inline GLenum error=GL_NO_ERROR;
inline Fault fault=Fault::None;
inline bool context=true,mainThread=true;
inline std::uint64_t digest(const void* data,std::size_t n)
{
    const auto* p=static_cast<const std::uint8_t*>(data);std::uint64_t h=14695981039346656037ull;
    for (std::size_t i=0;i<n;++i) {h^=p[i];h*=1099511628211ull;}return h;
}
inline void reset()
{
    state={{GL_ACTIVE_TEXTURE,0x84E3},{GL_TEXTURE_BINDING_2D,71},{GL_PIXEL_UNPACK_BUFFER_BINDING,72},{GL_COPY_WRITE_BUFFER_BINDING,73},
        {GL_UNPACK_ALIGNMENT,8},{GL_UNPACK_ROW_LENGTH,17},{GL_UNPACK_SKIP_ROWS,3},{GL_UNPACK_SKIP_PIXELS,4},{GL_UNPACK_IMAGE_HEIGHT,29},
        {GL_UNPACK_SKIP_IMAGES,2},{GL_UNPACK_SWAP_BYTES,1},{GL_UNPACK_LSB_FIRST,1},{GL_MAX_TEXTURE_SIZE,4096}};
    textures.clear();buffers.clear();textureUploads.clear();bufferUploads.clear();generatedTextureCounts.clear();deletedTextureCounts.clear();generatedBufferCounts.clear();deletedBufferCounts.clear();params.clear();calls=0;retiredAt=0;next=1000;error=GL_NO_ERROR;fault=Fault::None;
    context=true;mainThread=true;gGLManager=FakeGLManager{};
}
inline bool clean() {return textures.empty() && buffers.empty();}
}
inline GLenum glGetError(){++FakeGL::calls;const auto e=FakeGL::error;FakeGL::error=GL_NO_ERROR;return e;}
inline const unsigned char* glGetString(GLenum p){++FakeGL::calls;assert(p==GL_VERSION);return FakeGL::context?reinterpret_cast<const unsigned char*>("test-only GL 3.3"):nullptr;}
inline void glGetIntegerv(GLenum p,GLint* v){++FakeGL::calls;assert(FakeGL::state.count(p));*v=FakeGL::state.at(p);}
inline void glBindTexture(GLenum target,GLuint id){++FakeGL::calls;assert(target==GL_TEXTURE_2D);FakeGL::state[GL_TEXTURE_BINDING_2D]=static_cast<GLint>(id);}
inline void glBindBuffer(GLenum target,GLuint id)
{
    ++FakeGL::calls;assert(target==GL_PIXEL_UNPACK_BUFFER || target==GL_COPY_WRITE_BUFFER);
    FakeGL::state[target==GL_PIXEL_UNPACK_BUFFER?GL_PIXEL_UNPACK_BUFFER_BINDING:GL_COPY_WRITE_BUFFER_BINDING]=static_cast<GLint>(id);
}
inline void glPixelStorei(GLenum p,GLint v)
{
    ++FakeGL::calls;
    if(FakeGL::fault==FakeGL::Fault::Restore && p==GL_UNPACK_ALIGNMENT && v==8) {FakeGL::error=GL_INVALID_OPERATION;return;}
    FakeGL::state[p]=v;
}
inline void glGenTextures(GLsizei n,GLuint* names)
{
    ++FakeGL::calls;FakeGL::generatedTextureCounts.push_back(n);
    for(GLsizei i=0;i<n;++i) {if(FakeGL::fault==FakeGL::Fault::PartialTextures && i>=3){names[i]=0;FakeGL::error=GL_OUT_OF_MEMORY;continue;}
        names[i]=FakeGL::next++;FakeGL::textures.insert(names[i]);}
}
inline void glDeleteTextures(GLsizei n,const GLuint* names)
{++FakeGL::calls;FakeGL::deletedTextureCounts.push_back(n);for(GLsizei i=0;i<n;++i) if(names[i]) assert(FakeGL::textures.erase(names[i])==1);}
inline void glGenBuffers(GLsizei n,GLuint* names)
{
    ++FakeGL::calls;FakeGL::generatedBufferCounts.push_back(n);
    for(GLsizei i=0;i<n;++i) {if(FakeGL::fault==FakeGL::Fault::PartialBuffers && i>=2){names[i]=0;FakeGL::error=GL_OUT_OF_MEMORY;continue;}
        names[i]=FakeGL::next++;FakeGL::buffers.insert(names[i]);}
}
inline void glDeleteBuffers(GLsizei n,const GLuint* names)
{++FakeGL::calls;FakeGL::deletedBufferCounts.push_back(n);for(GLsizei i=0;i<n;++i) if(names[i]) assert(FakeGL::buffers.erase(names[i])==1);}
inline void glTexParameteri(GLenum target,GLenum p,GLint v)
{++FakeGL::calls;assert(target==GL_TEXTURE_2D);const auto id=static_cast<GLuint>(FakeGL::state.at(GL_TEXTURE_BINDING_2D));assert(FakeGL::textures.count(id));FakeGL::params[{id,p}]=v;}
inline void glTexImage2D(GLenum target,GLint level,GLint internal,GLsizei w,GLsizei h,GLint border,GLenum external,GLenum type,const void* bytes)
{
    ++FakeGL::calls;const auto id=static_cast<GLuint>(FakeGL::state.at(GL_TEXTURE_BINDING_2D));
    assert(target==GL_TEXTURE_2D && FakeGL::textures.count(id) && border==0 && type==GL_UNSIGNED_BYTE && bytes && w>0 && h>0 && (external==GL_RGB || external==GL_RGBA || external==GL_RED));
    assert(FakeGL::state.at(GL_PIXEL_UNPACK_BUFFER_BINDING)==0 && FakeGL::state.at(GL_UNPACK_ALIGNMENT)==1);
    for(auto p:{GL_UNPACK_ROW_LENGTH,GL_UNPACK_SKIP_ROWS,GL_UNPACK_SKIP_PIXELS,GL_UNPACK_IMAGE_HEIGHT,GL_UNPACK_SKIP_IMAGES,GL_UNPACK_SWAP_BYTES,GL_UNPACK_LSB_FIRST}) assert(FakeGL::state.at(p)==0);
    if(FakeGL::fault==FakeGL::Fault::UploadError && FakeGL::textureUploads.size()==3){FakeGL::error=GL_OUT_OF_MEMORY;return;}
    FakeGL::textureUploads.push_back({id,level,internal,w,h,external,FakeGL::digest(bytes,std::size_t(w)*h*(external==GL_RED?1:(external==GL_RGB?3:4)))});
    if ((FakeGL::fault==FakeGL::Fault::RetireDuringTexture || FakeGL::fault==FakeGL::Fault::ReplaceDuringTexture) && FakeGL::textureUploads.size()==3) {gGLManager.epoch=FakeGL::fault==FakeGL::Fault::RetireDuringTexture?0:2;FakeGL::retiredAt=FakeGL::calls;}
}
inline void glGetTexLevelParameteriv(GLenum target,GLint level,GLenum p,GLint* v)
{
    ++FakeGL::calls;assert(target==GL_TEXTURE_2D);
    const auto& t=FakeGL::textureUploads.back();assert(t.id==static_cast<GLuint>(FakeGL::state.at(GL_TEXTURE_BINDING_2D)) && t.level==level);
    if(p==GL_TEXTURE_WIDTH) *v=t.w+(FakeGL::fault==FakeGL::Fault::WrongDimensions?1:0);
    else if(p==GL_TEXTURE_HEIGHT) *v=t.h;
    else {assert(p==GL_TEXTURE_INTERNAL_FORMAT);*v=t.internal+(FakeGL::fault==FakeGL::Fault::WrongFormat?1:0);}
}
inline void glBufferData(GLenum target,GLsizeiptr n,const void* bytes,GLenum usage)
{
    ++FakeGL::calls;const auto id=static_cast<GLuint>(FakeGL::state.at(GL_COPY_WRITE_BUFFER_BINDING));
    assert(target==GL_COPY_WRITE_BUFFER && FakeGL::buffers.count(id) && n>0 && bytes && usage==GL_STATIC_DRAW);
    if((FakeGL::fault==FakeGL::Fault::ThrowBuffer && FakeGL::bufferUploads.size()==1) ||
        (FakeGL::fault==FakeGL::Fault::LateThrowBuffer && FakeGL::bufferUploads.size()==7)) throw std::bad_alloc();
    FakeGL::bufferUploads.push_back({id,static_cast<std::size_t>(n),FakeGL::digest(bytes,static_cast<std::size_t>(n))});
    if ((FakeGL::fault==FakeGL::Fault::RetireDuringBuffer || FakeGL::fault==FakeGL::Fault::ReplaceDuringBuffer) && FakeGL::bufferUploads.size()==7)
    {gGLManager.epoch=FakeGL::fault==FakeGL::Fault::RetireDuringBuffer?0:2;FakeGL::retiredAt=FakeGL::calls;}
}
inline void glGetBufferParameteriv(GLenum target,GLenum p,GLint* v)
{
    ++FakeGL::calls;assert(target==GL_COPY_WRITE_BUFFER && p==GL_BUFFER_SIZE);
    const auto& b=FakeGL::bufferUploads.back();assert(b.id==static_cast<GLuint>(FakeGL::state.at(GL_COPY_WRITE_BUFFER_BINDING)));
    *v=static_cast<GLint>(b.size)+((FakeGL::fault==FakeGL::Fault::WrongBufferSize ||
        (FakeGL::fault==FakeGL::Fault::LateWrongBufferSize && FakeGL::bufferUploads.size()==8))?1:0);
}

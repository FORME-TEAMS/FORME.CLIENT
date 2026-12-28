#pragma once
#include "linden_common.h"
#include <array>
#include <vector>
#include <memory>
#include <fstream>
#include <string>
#include <new>
#include <cassert>
#include <cstddef>
namespace FakeCodec
{
enum class Fault {None,AllocateNull,AllocateThrow,HeaderWrong,HeaderError,DecodeFalse,DecodeTrueError,RawShape};
inline Fault fault=Fault::None;
inline std::size_t calls=0;
inline std::string error;
struct Record {std::uint64_t digest=0;std::size_t size=0;std::string bottomUpPath;};
inline std::array<Record,7> records{};
inline std::uint64_t digest(const void* data,std::size_t n)
{
    const auto* p=static_cast<const std::uint8_t*>(data);std::uint64_t h=14695981039346656037ull;
    for (std::size_t i=0;i<n;++i) {h^=p[i];h*=1099511628211ull;}return h;
}
inline void registerMap(std::size_t i,const void* bytes,std::size_t size,const char* path)
{assert(i<records.size());records[i]={digest(bytes,size),size,path};}
}
template<class T> class LLPointer
{
    std::shared_ptr<T> value;
public:
    LLPointer()=default;
    LLPointer(T* p):value(p){}
    T* get() const{return value.get();}
    T* operator->() const{return value.get();}
    explicit operator bool() const{return bool(value);}
    T& operator*() const{return *value;}
};
class LLImage
{
public:
    static const std::string& getLastThreadError(){static const std::string noerr="No Error";return FakeCodec::error.empty()?noerr:FakeCodec::error;}
};
class LLImageBase
{
protected:
    U16 w=0,h=0;S8 c=0;std::vector<U8> bytes;
public:
    virtual ~LLImageBase()=default;
    U16 getWidth() const{return w;} U16 getHeight() const{return h;} S8 getComponents() const{return c;}
    S32 getDataSize() const{return static_cast<S32>(bytes.size());}
    bool isBufferInvalid() const{return bytes.empty();}
    U8* getData(){return bytes.data();} const U8* getData() const{return bytes.data();}
};
class LLImageDataLock
{
public:
    explicit LLImageDataLock(const LLImageBase*){}
    ~LLImageDataLock(){}
};
class LLImageRaw : public LLImageBase
{
public:
    bool load(const FakeCodec::Record& record,S8 components)
    {
        w=h=2048;c=components;bytes.resize(std::size_t(w)*h*c);
        std::ifstream f(record.bottomUpPath,std::ios::binary);
        return bool(f.read(reinterpret_cast<char*>(bytes.data()),static_cast<std::streamsize>(bytes.size()))) && f.peek()==std::char_traits<char>::eof();
    }
    void corruptShape(){w=1024;}
};
class LLImageFormatted : public LLImageBase
{
    bool png;
    std::size_t map=7;
public:
    explicit LLImageFormatted(bool isPng):png(isPng){}
    U8* allocateData(S32 size)
    {
        ++FakeCodec::calls;
        if(FakeCodec::fault==FakeCodec::Fault::AllocateThrow) throw std::bad_alloc();
        if(FakeCodec::fault==FakeCodec::Fault::AllocateNull) return nullptr;
        assert(size>0);bytes.resize(static_cast<std::size_t>(size));return bytes.data();
    }
    virtual bool updateData()
    {
        ++FakeCodec::calls;FakeCodec::error.clear();
        const auto hsh=FakeCodec::digest(bytes.data(),bytes.size());
        for(std::size_t i=0;i<FakeCodec::records.size();++i) if(FakeCodec::records[i].digest==hsh && FakeCodec::records[i].size==bytes.size()){map=i;break;}
        if(map>=7 || png!=(map==1)) {FakeCodec::error="wrong test encoded source or codec";return false;}
        w=h=2048;c=map==1?4:3;
        if(FakeCodec::fault==FakeCodec::Fault::HeaderWrong && map==2) w=1024;
        if(FakeCodec::fault==FakeCodec::Fault::HeaderError && map==2) FakeCodec::error="injected header error";
        return true;
    }
    virtual bool decode(LLImageRaw* raw,float)
    {
        ++FakeCodec::calls;FakeCodec::error.clear();assert(raw && map<7);
        if(FakeCodec::fault==FakeCodec::Fault::DecodeFalse && map==2) return false;
        if(!raw->load(FakeCodec::records[map],c)){FakeCodec::error="test row input failed";return false;}
        if(FakeCodec::fault==FakeCodec::Fault::DecodeTrueError && map==2) FakeCodec::error="injected JPEG true/error";
        if(FakeCodec::fault==FakeCodec::Fault::RawShape && map==2) raw->corruptShape();
        return true;
    }
};

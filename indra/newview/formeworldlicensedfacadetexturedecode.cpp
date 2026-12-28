/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldlicensedfacadetexturedecode.h"
#include "linden_common.h"
#include "llimage.h"
#include "llimagejpeg.h"
#include "llimagepng.h"
#include <cstring>
#include <limits>
#include <new>
#include <type_traits>
#include <utility>

namespace ForMeWorldLicensedFacadeTextureDecode
{
namespace
{
static_assert(std::is_same_v<U8,std::uint8_t> && Owner::DECODED_BYTES==92274688);
bool shape(const LLImageBase& image,std::size_t components)
{
    return image.getWidth()==Material::SIDE && image.getHeight()==Material::SIDE && image.getComponents()==static_cast<S8>(components);
}
bool noCodecError() {return LLImage::getLastThreadError()=="No Error";}
std::optional<std::vector<std::uint8_t>> decodeOne(const Source::Integrity::SuppliedFile& encoded,std::size_t map)
{
    if (map>=7 || encoded.name!=Source::FILES[4+map].path || encoded.bytes.size()!=Source::FILES[4+map].size ||
        encoded.bytes.empty() || encoded.bytes.size()>static_cast<std::size_t>(std::numeric_limits<S32>::max())) return std::nullopt;
    const auto components=Material::COMPONENTS[map];const auto size=static_cast<S32>(encoded.bytes.size());
    // Fixed approved codec only; no extension inference or external input.
    LLPointer<LLImageFormatted> formatted=map==1?static_cast<LLImageFormatted*>(new LLImagePNG()):static_cast<LLImageFormatted*>(new LLImageJPEG());
    if (!formatted || !formatted->allocateData(size)) return std::nullopt;
    {
        LLImageDataLock lock(formatted.get());
        if (formatted->isBufferInvalid() || !formatted->getData() || formatted->getDataSize()!=size) return std::nullopt;
        std::memcpy(formatted->getData(),encoded.bytes.data(),encoded.bytes.size());
    }
    // Decoder methods take their own locks; never hold an outer data lock.
    // JPEG's decode bool can mean done even after an error; check thread error
    // and shape/data independently. Exact known images were pinned first.
    if (!formatted->updateData() || !noCodecError() || !shape(*formatted,components)) return std::nullopt;
    LLPointer<LLImageRaw> raw=new LLImageRaw();
    if (!raw || !formatted->decode(raw.get(),0.f) || !noCodecError()) return std::nullopt;
    const auto row=Material::SIDE*components,total=row*Material::SIDE;
    std::vector<std::uint8_t> out(total);
    {
        LLImageDataLock lock(raw.get());
        if (!shape(*raw,components) || raw->isBufferInvalid() || !raw->getData() || raw->getDataSize()!=static_cast<S32>(total)) return std::nullopt;
        // Both existing LL decoders store first source row at the last raw row.
        // Restore top-down source order; never flip X or alter channel bytes.
        for (std::size_t y=0;y<Material::SIDE;++y)
            std::memcpy(out.data()+y*row,raw->getData()+(Material::SIDE-1-y)*row,row);
    }
    return out;
}
}
bool Owner::supported() noexcept
{
#if LL_ARM64
    // Existing LLImageJPEG ARM64 fatal callback does not use longjmp; its
    // failure path is not yet accepted. Never invoke it from this opt-in path.
    return false;
#else
    return true;
#endif
}
std::optional<Owner> Owner::decode(Source::Bundle&& source)
{
    if (!supported() || !source.verified()) return std::nullopt;
    try
    {
        Owner out;
        for (std::size_t i=0;i<out.mRows.size();++i)
        {
            const auto encoded=source.encodedTexture(i);if (!encoded) return std::nullopt;
            auto decoded=decodeOne(*encoded,i);if (!decoded) return std::nullopt;
            out.mRows[i]=std::move(*decoded);
        }
        out.mSource.emplace(std::move(source)); // only after ALL maps decoded
        return std::optional<Owner>{std::move(out)};
    }
    catch(...) {return std::nullopt;}
}
bool Owner::decoded() const
{
    if (!source()) return false;
    for (std::size_t i=0;i<mRows.size();++i) if (mRows[i].size()!=Material::PIXELS*Material::COMPONENTS[i]) return false;
    return true;
}
std::optional<Material::Input> Owner::input() const &
{
    if (!decoded()) return std::nullopt;
    Material::Input in{};in.source_manifest_sha256=Fac::MANIFEST_SHA;
    for (std::size_t i=0;i<mRows.size();++i)
        in.maps[i]={Material::PATHS[i],Material::DIGESTS[i],Material::SIDE,Material::SIDE,Material::COMPONENTS[i],mRows[i]};
    return in;
}
std::optional<Material::Stage> Owner::consumeRowsToMaterial(const Mass::City& mass,const Details::Source& details,
    const Fac::Binding& binding,const Fac::ExpectedPins& pins,const Snapshot& frame)
{
    const auto in=input();if (!in || !source()) return std::nullopt;
    try
    {
        auto stage=Material::Stage::build(*in,mSource->geometry(),mass,details,binding,pins,frame);
        if (!stage || !stage->matchesFrame(frame)) return std::nullopt;
        mRows={}; // release decoded byte owners only after successful material construction
        return stage;
    }
    catch(const std::bad_alloc&) {return std::nullopt;}
}
}

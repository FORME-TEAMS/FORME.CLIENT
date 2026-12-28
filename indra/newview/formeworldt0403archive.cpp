/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldt0403archive.h"
#include <openssl/evp.h>
#include <zlib.h>
#include <limits>

namespace ForMeWorldT0403Archive
{
namespace
{
struct Member {std::string_view name,sha;std::size_t offset,compressed,size;std::uint32_t crc;};
// ZIP local payload offsets from the exact published archive. All members
// are method8, flags0, no extra field. Never used before whole SHA succeeds.
constexpr std::array<Member,15> MEMBERS{{
    {MANIFEST,MANIFEST_SHA,42433141,3578,12281,0xd42bc48f},
    {SPATIAL,SPATIAL_SHA,42432837,249,341,0xa918ddf1},
    {MASS,Fac::MASS_SHA,49614,2046,8618,0xee927a94},
    {DETAILS,Fac::DETAILS_SHA,61,49495,829587,0x09e61184},
    {Source::FILES[0].path,Source::FILES[0].sha256,21464957,4199,14298,0xcfad6a9c},
    {Source::FILES[1].path,Source::FILES[1].sha256,42420840,1321,6401,0x7808c204},
    {Source::FILES[2].path,Source::FILES[2].sha256,42329342,91394,293392,0xa26670b3},
    {Source::FILES[3].path,Source::FILES[3].sha256,3706949,2527,25403,0x5ca81726},
    {Source::FILES[4].path,Source::FILES[4].sha256,24218761,2013238,2013153,0x8ec934cb},
    {Source::FILES[5].path,Source::FILES[5].sha256,37752666,4576573,4575178,0xeb38e5ce},
    {Source::FILES[6].path,Source::FILES[6].sha256,30648256,2236308,2238064,0xab5f8cb9},
    {Source::FILES[7].path,Source::FILES[7].sha256,26232141,2064724,2064585,0xf2970661},
    {Source::FILES[8].path,Source::FILES[8].sha256,32884706,4867846,4895944,0x527602b9},
    {Source::FILES[9].path,Source::FILES[9].sha256,21469295,2749326,2748860,0x242e1b0a},
    {Source::FILES[10].path,Source::FILES[10].sha256,28297004,2351112,2352206,0x1ae59f6d}}};
bool digest(std::span<const std::byte> bytes,std::string_view expected)
{
    if (expected.size()!=64 || bytes.empty()) return false;
    std::array<unsigned char,EVP_MAX_MD_SIZE> hash{};unsigned int length=0;
    if (EVP_Digest(bytes.data(),bytes.size(),hash.data(),&length,EVP_sha256(),nullptr)!=1 || length!=32) return false;
    constexpr std::string_view hex="0123456789abcdef";
    for (std::size_t i=0;i<32;++i) if (expected[2*i]!=hex[hash[i]>>4] || expected[2*i+1]!=hex[hash[i]&15]) return false;
    return true;
}
std::optional<std::vector<std::byte>> payload(std::span<const std::byte> archive,const Member& m)
{
    if (!m.size || !m.compressed || m.offset>archive.size() || m.compressed>archive.size()-m.offset ||
        m.compressed>std::numeric_limits<uInt>::max() || m.size>=std::numeric_limits<uInt>::max() || m.size>Source::Integrity::MAX_FILE_BYTES) return std::nullopt;
    // One sentinel byte permits end-of-stream detection with exact full output.
    std::vector<std::byte> result(m.size+1);
    z_stream stream{};
    stream.next_in=const_cast<Bytef*>(reinterpret_cast<const Bytef*>(archive.data()+m.offset));
    stream.avail_in=static_cast<uInt>(m.compressed);
    stream.next_out=reinterpret_cast<Bytef*>(result.data());stream.avail_out=static_cast<uInt>(result.size());
    if (inflateInit2(&stream,-MAX_WBITS)!=Z_OK) return std::nullopt;
    const auto status=inflate(&stream,Z_FINISH);
    const bool exact=status==Z_STREAM_END && stream.total_in==m.compressed && stream.avail_in==0 && stream.total_out==m.size && stream.avail_out==1;
    const auto ended=inflateEnd(&stream);
    if (!exact || ended!=Z_OK) return std::nullopt;
    result.resize(m.size);
    const auto crc=crc32(0,reinterpret_cast<const Bytef*>(result.data()),static_cast<uInt>(result.size()));
    if (crc!=m.crc || !digest(result,m.sha)) return std::nullopt;
    return result;
}
std::string_view text(const std::vector<std::byte>& v)
{return {reinterpret_cast<const char*>(v.data()),v.size()};}
}
std::optional<Owner> Owner::decode(std::span<const std::byte> archive)
{
    if (archive.size()!=ARCHIVE_BYTES) return std::nullopt;
    try
    {
        std::array<std::vector<std::byte>,MEMBERS.size()> bytes;
        {
            const std::vector<std::byte> owned(archive.begin(),archive.end());
            if (!digest(owned,ARCHIVE_SHA)) return std::nullopt;
            for (std::size_t i=0;i<MEMBERS.size();++i)
            {
                auto member=payload(owned,MEMBERS[i]);if (!member) return std::nullopt;
                bytes[i]=std::move(*member);
            }
        } // release 42MiB copy before source ownership/JSON decode
        std::array<Source::Integrity::DeclaredFile,MEMBERS.size()-1> declared{};
        for (std::size_t i=1;i<MEMBERS.size();++i) declared[i-1]={MEMBERS[i].name,MEMBERS[i].sha};
        auto index=Detail::decodeIndex(text(bytes[0]),text(bytes[1]),declared);
        if (!index) return std::nullopt;
        std::array<Source::Integrity::SuppliedFile,Source::FILES.size()> supplied{};
        for (std::size_t i=0;i<supplied.size();++i) supplied[i]={MEMBERS[4+i].name,bytes[4+i]};
        auto bundle=Source::Bundle::decode(supplied);if (!bundle) return std::nullopt;
        auto storage=std::make_unique<Storage>(Storage{std::move(*index),std::move(*bundle),std::string(text(bytes[2])),std::string(text(bytes[3]))});
        return std::optional<Owner>{Owner(std::move(storage))};
    }
    catch (const std::bad_alloc&) {return std::nullopt;}
}
std::optional<Prepared> Owner::prepare(const Snapshot& frame)
{
    if (!mStorage) return std::nullopt;
    try
    {
        if (frame.identity!=mStorage->index.identity()) return std::nullopt;
        auto mass=City::decodeMass(mStorage->mass,Fac::MASS_SHA);if (!mass) return std::nullopt;
        auto details=City::decodeDetails(mStorage->details,*mass,Fac::DETAILS_SHA,frame);if (!details) return std::nullopt;
        auto binding=Json::decode(mStorage->source,*mass,*details,frame);if (!binding) return std::nullopt;
        Prepared result(std::move(mStorage->source),std::move(*mass),std::move(*details),std::move(*binding));
        mStorage.reset();
        return std::optional<Prepared>{std::move(result)};
    }
    catch (const std::bad_alloc&) {return std::nullopt;}
}
}

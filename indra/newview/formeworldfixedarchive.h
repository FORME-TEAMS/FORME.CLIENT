/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldpackageintegrity.h"
#include <openssl/evp.h>
#include <zlib.h>
#include <limits>

namespace ForMeWorldFixedArchiveDetail
{
struct Member {std::string_view name,sha;std::size_t offset,compressed,size;std::uint32_t crc;};
inline bool digest(std::span<const std::byte> bytes,std::string_view expected)
{
    if (expected.size()!=64 || bytes.empty()) return false;
    std::array<unsigned char,EVP_MAX_MD_SIZE> hash{};unsigned int length=0;
    if (EVP_Digest(bytes.data(),bytes.size(),hash.data(),&length,EVP_sha256(),nullptr)!=1 || length!=32) return false;
    constexpr std::string_view hex="0123456789abcdef";
    for (std::size_t i=0;i<32;++i) if (expected[2*i]!=hex[hash[i]>>4] || expected[2*i+1]!=hex[hash[i]&15]) return false;
    return true;
}
inline std::optional<std::vector<std::byte>> payload(std::span<const std::byte> archive,const Member& m)
{
    if (!m.size || !m.compressed || m.offset>archive.size() || m.compressed>archive.size()-m.offset ||
        m.compressed>std::numeric_limits<uInt>::max() || m.size>=std::numeric_limits<uInt>::max() || m.size>ForMeWorldPackageIntegrity::MAX_FILE_BYTES) return std::nullopt;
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
inline std::string_view text(const std::vector<std::byte>& v)
{return {reinterpret_cast<const char*>(v.data()),v.size()};}
}

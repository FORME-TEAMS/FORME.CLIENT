/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "formeworldpackageintegrity.h"
#include <openssl/evp.h>
#include <array>
#include <map>
#include <set>
#include <string>

namespace ForMeWorldPackageIntegrity
{
namespace
{
using ForMeWorldPackageIndex::relativeName;
using ForMeWorldPackageIndex::MAX_FILES;
constexpr std::string_view MANIFEST_NAME = "world/world.manifest.json";

bool shaText(std::string_view value)
{
    if (value.size()!=64) return false;
    for (char c:value)
        if (!ForMeWorldPackageIndex::asciiDigit(c) && !(c>='a' && c<='f')) return false;
    return true;
}
bool contentName(std::string_view name)
{
    return relativeName(name) && name != MANIFEST_NAME;
}
bool digestMatches(std::span<const std::byte> bytes, std::string_view expected)
{
    std::array<unsigned char,EVP_MAX_MD_SIZE> digest{};
    unsigned int length=0;
    const unsigned char empty=0;
    const void* data=bytes.empty() ? static_cast<const void*>(&empty) : static_cast<const void*>(bytes.data());
    if (EVP_Digest(data,bytes.size(),digest.data(),&length,EVP_sha256(),nullptr)!=1 || length!=32)
        return false;
    constexpr std::string_view hex="0123456789abcdef";
    for (std::size_t i=0;i<32;++i)
        if (expected[2*i]!=hex[digest[i]>>4] || expected[2*i+1]!=hex[digest[i]&15]) return false;
    return true;
}
}

bool contentsMatch(std::span<const DeclaredFile> expected, std::span<const SuppliedFile> supplied)
{
    if (expected.empty() || expected.size()>MAX_FILES || supplied.size()!=expected.size()) return false;
    std::map<std::string_view,std::string_view> hashes;
    for (const auto& file:expected)
        if (!contentName(file.name) || !shaText(file.sha256) || !hashes.emplace(file.name,file.sha256).second)
            return false;
    // Validate the entire inventory and byte budget before hashing anything.
    std::set<std::string_view> seen;
    std::size_t total=0;
    for (const auto& file:supplied)
    {
        if (!contentName(file.name) || !hashes.contains(file.name) || !seen.insert(file.name).second ||
            file.bytes.size()>MAX_FILE_BYTES || file.bytes.size()>MAX_TOTAL_BYTES-total) return false;
        total+=file.bytes.size();
    }
    for (const auto& file:supplied)
        if (!digestMatches(file.bytes,hashes.at(file.name))) return false;
    return true;
}

bool pointerMetadataMatches(const PackageIdentity& expected, const InstallPointer& pointer)
{
    if (!ForMeWorldPackageIndex::packageId(expected.package_id) ||
        !ForMeWorldPackageIndex::versionId(expected.version) || expected.scope!="source-bootstrap" ||
        !shaText(expected.claimed_manifest_hash) || pointer.package_id!=expected.package_id ||
        pointer.version!=expected.version || pointer.scope!=expected.scope ||
        pointer.claimed_manifest_hash!=expected.claimed_manifest_hash) return false;
    std::string layout="packages/";
    layout+=expected.package_id;
    layout+='/';
    layout+=expected.version;
    return pointer.install_path==layout;
}
}

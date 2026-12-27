/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldpackageindex.h"
#include <span>
#include <string_view>

namespace ForMeWorldPackageIntegrity
{
constexpr std::size_t MAX_FILE_BYTES = 32u * 1024u * 1024u;
constexpr std::size_t MAX_TOTAL_BYTES = 256u * 1024u * 1024u;
struct DeclaredFile
{
    std::string_view name, sha256;
};
struct SuppliedFile
{
    std::string_view name;
    std::span<const std::byte> bytes;
};
struct PackageIdentity
{
    std::string_view package_id, version, scope, claimed_manifest_hash;
};
struct InstallPointer
{
    std::string_view package_id, version, scope, claimed_manifest_hash, install_path;
};
// Compare supplied content bytes against declared SHA-256 claims. Manifest
// itself is excluded, as in OAR inventory. No IO, trust or manifest proof.
bool contentsMatch(std::span<const DeclaredFile> expected,
                   std::span<const SuppliedFile> supplied);
// Compare only metadata against the canonical relative install layout.
// This neither resolves nor opens any path and never activates a package.
bool pointerMetadataMatches(const PackageIdentity& expected, const InstallPointer& pointer);
}

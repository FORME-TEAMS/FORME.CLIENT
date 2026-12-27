/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldpackageintegrity.h"

namespace ForMeWorldPackageDirectory
{
constexpr std::size_t MAX_DEPTH = 16;
constexpr std::size_t MAX_ENTRIES = 32768;
// POSIX only: borrowed, already-open caller-owned exclusive directory.
// This compares observed file bytes with supplied declarations, not the
// manifest hash/signature or runtime readiness. Unsupported platforms fail.
// The caller must prevent concurrent mutation by the same UID/administrator.
bool contentsMatchDirectory(int root_fd,
    std::span<const ForMeWorldPackageIntegrity::DeclaredFile> expected);
}

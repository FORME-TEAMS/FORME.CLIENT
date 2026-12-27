/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldpackageindex.h"
#include <string_view>

namespace ForMeWorldPackageJson
{
constexpr std::size_t MAX_DOCUMENT_BYTES = 32u * 1024u * 1024u;
// Supplied UTF-8 JSON text only. Success is typed metadata consistency,
// never package integrity, installation, authority or runtime readiness.
std::optional<ForMeWorldPackageIndex::Index> decode(std::string_view manifest,
                                                    std::string_view spatial);
}

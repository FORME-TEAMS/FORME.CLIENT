/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include <algorithm>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace ForMeInventoryFolder
{
constexpr int MAX_DEPTH = 32;

template<class Id> struct Category
{
    Id parent;
    std::string name;
};

template<class Id> struct Path
{
    Id parent;
    std::vector<std::string> names; // root excluded, root-to-leaf
};

// A path is displayable only after reaching the supplied, available root.
// Lookup performs no fetch; a missing category makes the complete path unavailable.
template<class Id, class Lookup>
std::optional<Path<Id>> trace(const Id& root, const Id& folder,
                              bool root_available, Lookup lookup)
{
    if (!root_available || root == Id{} || folder == Id{}) return std::nullopt;
    Path<Id> path{Id{}, {}};
    Id current = folder;
    std::set<Id> visited;
    for (int depth = 0; depth <= MAX_DEPTH; ++depth)
    {
        if (current == root)
        {
            std::reverse(path.names.begin(), path.names.end());
            return path;
        }
        if (depth == MAX_DEPTH || current == Id{} || !visited.insert(current).second)
            return std::nullopt;
        auto category = lookup(current);
        if (!category) return std::nullopt;
        if (depth == 0) path.parent = category->parent;
        path.names.push_back(std::move(category->name));
        current = category->parent;
    }
    return std::nullopt;
}
}

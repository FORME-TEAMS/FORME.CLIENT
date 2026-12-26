/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include <ctime>
#include <optional>
#include <string>
#include <string_view>

namespace ForMeInventorySort
{
enum class Order { NameAscending, NameDescending, Newest, Oldest };

inline std::optional<Order> parse(std::string_view value)
{
    if (value == "name_asc") return Order::NameAscending;
    if (value == "name_desc") return Order::NameDescending;
    if (value == "newest") return Order::Newest;
    if (value == "oldest") return Order::Oldest;
    return std::nullopt;
}

inline const char* value(Order order)
{
    switch (order)
    {
        case Order::NameDescending: return "name_desc";
        case Order::Newest: return "newest";
        case Order::Oldest: return "oldest";
        default: return "name_asc";
    }
}

template<class Id> struct Key
{
    Id id;
    std::string folded_name;
    std::time_t created;
};

template<class Id>
bool before(const Key<Id>& a, const Key<Id>& b, Order order)
{
    if (order == Order::Newest || order == Order::Oldest)
    {
        const bool a_known = a.created > 0, b_known = b.created > 0;
        if (a_known != b_known) return a_known; // Unknown dates always last.
        if (a_known && a.created != b.created)
            return order == Order::Newest ? a.created > b.created : a.created < b.created;
    }
    if (a.folded_name != b.folded_name)
        return order == Order::NameDescending ? a.folded_name > b.folded_name : a.folded_name < b.folded_name;
    return a.id < b.id;
}
}

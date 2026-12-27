// Copyright (C) 2026 ForMe.World contributors.
// SPDX-License-Identifier: LGPL-2.1-only
#ifndef LL_FORMEUI_TEXT_H
#define LL_FORMEUI_TEXT_H

#include <cstddef>
#include <string>
#include <string_view>
#include <algorithm>

namespace FORMEUI::Text
{
inline bool isValidUtf8(std::string_view value)
{
    std::size_t i = 0;
    while (i < value.size())
    {
        const auto first = static_cast<unsigned char>(value[i]);
        if (first <= 0x7f)
        {
            ++i;
            continue;
        }

        std::size_t length = 0;
        if (first >= 0xc2 && first <= 0xdf)
            length = 2;
        else if (first >= 0xe0 && first <= 0xef)
            length = 3;
        else if (first >= 0xf0 && first <= 0xf4)
            length = 4;
        else
            return false;

        if (i + length > value.size())
            return false;

        for (std::size_t offset = 1; offset < length; ++offset)
        {
            const auto next = static_cast<unsigned char>(value[i + offset]);
            if ((next & 0xc0) != 0x80)
                return false;
        }

        const auto second = static_cast<unsigned char>(value[i + 1]);
        if ((first == 0xe0 && second < 0xa0) ||
            (first == 0xed && second > 0x9f) ||
            (first == 0xf0 && second < 0x90) ||
            (first == 0xf4 && second > 0x8f))
            return false;

        i += length;
    }
    return true;
}

inline std::size_t previousBoundary(std::string_view value, std::size_t position)
{
    position = position < value.size() ? position : value.size();
    if (position == 0)
        return 0;
    --position;
    while (position > 0 &&
        (static_cast<unsigned char>(value[position]) & 0xc0) == 0x80)
        --position;
    return position;
}

inline std::size_t nextBoundary(std::string_view value, std::size_t position)
{
    position = position < value.size() ? position : value.size();
    if (position >= value.size())
        return value.size();
    ++position;
    while (position < value.size() &&
        (static_cast<unsigned char>(value[position]) & 0xc0) == 0x80)
        ++position;
    return position;
}

inline std::size_t characterCount(std::string_view value)
{
    std::size_t count = 0;
    for (unsigned char ch : value)
        if ((ch & 0xc0) != 0x80)
            ++count;
    return count;
}

struct SelectionRange
{
    std::size_t start{0};
    std::size_t end{0};
};

inline std::size_t clampBoundary(std::string_view value, std::size_t position)
{
    position = position < value.size() ? position : value.size();
    while (position > 0 && position < value.size() &&
        (static_cast<unsigned char>(value[position]) & 0xc0) == 0x80)
        --position;
    return position;
}

inline SelectionRange selectionRange(std::string_view value,
                                     std::size_t anchor,
                                     std::size_t caret)
{
    anchor = clampBoundary(value, anchor);
    caret = clampBoundary(value, caret);
    return {std::min(anchor, caret), std::max(anchor, caret)};
}
} // namespace FORMEUI::Text

#endif // LL_FORMEUI_TEXT_H

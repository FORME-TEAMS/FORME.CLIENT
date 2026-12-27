// Copyright (C) 2026 ForMe.World contributors.
// SPDX-License-Identifier: LGPL-2.1-only
#ifndef LL_FORMEUI_LAYOUT_H
#define LL_FORMEUI_LAYOUT_H

#include <algorithm>
#include <cmath>
#include <vector>

namespace FORMEUI
{
struct FlexItem
{
    float preferred{0.f};
    float minimum{0.f};
    float maximum{0.f};
    float grow{0.f};
    float shrink{0.f};
};

// Distribute one linear layout axis. Growth and shrink are opt-in; fixed-size
// controls therefore retain their preferred dimensions unless explicitly made
// flexible. Remaining space is redistributed when an item reaches a bound.
inline std::vector<float> distributeFlexSizes(
    const std::vector<FlexItem>& items,
    float available)
{
    std::vector<float> sizes;
    std::vector<float> preferred;
    sizes.reserve(items.size());
    preferred.reserve(items.size());

    for (const FlexItem& item : items)
    {
        const float minimum = std::max(0.f, item.minimum);
        const float maximum = std::max(minimum, item.maximum);
        const float size = std::max(minimum, std::min(maximum, item.preferred));
        sizes.push_back(size);
        preferred.push_back(size);
    }

    if (items.empty())
        return sizes;

    float used = 0.f;
    for (float size : sizes)
        used += size;

    float remaining = std::max(0.f, available) - used;
    for (std::size_t pass = 0;
         pass < items.size() && std::fabs(remaining) > 0.01f;
         ++pass)
    {
        float totalWeight = 0.f;
        for (std::size_t i = 0; i < items.size(); ++i)
        {
            const float minimum = std::max(0.f, items[i].minimum);
            const float maximum = std::max(minimum, items[i].maximum);
            if (remaining > 0.f)
            {
                if (sizes[i] + 0.01f < maximum)
                    totalWeight += std::max(0.f, items[i].grow);
            }
            else if (sizes[i] - 0.01f > minimum)
            {
                totalWeight += std::max(0.f, items[i].shrink) *
                    std::max(1.f, preferred[i]);
            }
        }

        if (totalWeight <= 0.f)
            break;

        const float before = remaining;
        float consumed = 0.f;
        for (std::size_t i = 0; i < items.size(); ++i)
        {
            const float minimum = std::max(0.f, items[i].minimum);
            const float maximum = std::max(minimum, items[i].maximum);
            // Keep the distribution pass and the application pass on the
            // same eligible set; saturated items must not dilute other shares.
            if (remaining > 0.f && sizes[i] + 0.01f >= maximum)
                continue;
            if (remaining < 0.f && sizes[i] - 0.01f <= minimum)
                continue;

            const float weight = remaining > 0.f
                ? std::max(0.f, items[i].grow)
                : std::max(0.f, items[i].shrink) * std::max(1.f, preferred[i]);
            if (weight <= 0.f)
                continue;

            const float share = before * weight / totalWeight;
            const float adjusted = std::max(minimum,
                std::min(maximum, sizes[i] + share));
            consumed += adjusted - sizes[i];
            sizes[i] = adjusted;
        }

        if (std::fabs(consumed) < 0.01f)
            break;
        remaining -= consumed;
    }

    return sizes;
}
} // namespace FORMEUI

#endif // LL_FORMEUI_LAYOUT_H

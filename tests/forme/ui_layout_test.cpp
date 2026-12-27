// Copyright (C) 2026 ForMe.World contributors.
// SPDX-License-Identifier: LGPL-2.1-only
#include "formeui_layout.h"

#include <cassert>
#include <cmath>
#include <iostream>
#include <vector>

namespace
{
bool near(float actual, float expected)
{
    return std::fabs(actual - expected) < 0.02f;
}
}

int main()
{
    using FORMEUI::FlexItem;
    using FORMEUI::distributeFlexSizes;

    {
        const auto sizes = distributeFlexSizes({
            {20.f, 0.f, 100.f, 1.f, 0.f},
            {30.f, 0.f, 100.f, 2.f, 0.f}}, 90.f);
        assert(sizes.size() == 2);
        assert(near(sizes[0], 33.333f));
        assert(near(sizes[1], 56.667f));
    }

    {
        // The first item saturates at max; its unused share goes to the second.
        const auto sizes = distributeFlexSizes({
            {20.f, 0.f, 25.f, 1.f, 0.f},
            {20.f, 0.f, 100.f, 1.f, 0.f}}, 70.f);
        assert(near(sizes[0], 25.f));
        assert(near(sizes[1], 45.f));
    }

    {
        const auto sizes = distributeFlexSizes({
            {60.f, 0.f, 100.f, 0.f, 1.f},
            {40.f, 0.f, 100.f, 0.f, 1.f}}, 50.f);
        assert(near(sizes[0], 30.f));
        assert(near(sizes[1], 20.f));
    }

    {
        // Minimum bounds prevent further shrink; overflow is not hidden.
        const auto sizes = distributeFlexSizes({
            {60.f, 50.f, 100.f, 0.f, 1.f},
            {40.f, 35.f, 100.f, 0.f, 1.f}}, 70.f);
        assert(near(sizes[0], 50.f));
        assert(near(sizes[1], 35.f));
    }

    {
        // Non-flexible controls retain their preferred size.
        const auto sizes = distributeFlexSizes({
            {44.f, 0.f, 100.f, 0.f, 0.f},
            {48.f, 0.f, 100.f, 0.f, 0.f}}, 60.f);
        assert(near(sizes[0], 44.f));
        assert(near(sizes[1], 48.f));
    }

    {
        const auto sizes = distributeFlexSizes({}, 100.f);
        assert(sizes.empty());
    }

    std::cout << "FORME UI flex layout: 6 scenarios passed\n";
    return 0;
}

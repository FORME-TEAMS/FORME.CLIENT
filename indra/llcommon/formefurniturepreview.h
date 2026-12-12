/** Copyright (c) 2026 ForMe.World contributors. LGPL-2.1-or-later. */
#ifndef FORME_FURNITURE_PREVIEW_H
#define FORME_FURNITURE_PREVIEW_H

#include <algorithm>
#include <cmath>

namespace ForMeFurniturePreview
{
struct Compression
{
    float factor = 1.f;
    float offset = 0.f;
    double appliedMeters = 0.;

    bool active() const { return factor < 1.f; }
};

inline Compression compression(float bottom, float top, float scale, double meters)
{
    const double height = (static_cast<double>(top) - bottom) * scale;
    if (!std::isfinite(bottom) || !std::isfinite(top) || !std::isfinite(height) ||
        scale <= 0.f || height <= 0 || !std::isfinite(meters) || meters <= 0)
        return {};

    // Leave at least 5% of the height so the normal transform remains invertible.
    const float factor = static_cast<float>(std::max(0.05, 1.0 - meters / height));
    return {factor, bottom * (1.f - factor), height * (1.0 - factor)};
}
}
#endif

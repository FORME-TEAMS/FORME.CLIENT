/** Copyright (c) 2026 ForMe.World contributors. LGPL-2.1-or-later. */
#ifndef FORME_FURNITURE_PREVIEW_H
#define FORME_FURNITURE_PREVIEW_H

#include <algorithm>
#include <array>
#include <cmath>

namespace ForMeFurniturePreview
{
// Front-left, front-right, back-left, back-right in the normalized local XY footprint.
using CornerDepths = std::array<double, 4>;
inline CornerDepths uniform(double meters) { return {meters, meters, meters, meters}; }

inline bool valid(const CornerDepths& depths)
{
    return std::all_of(depths.begin(), depths.end(), [](double value) { return std::isfinite(value) && value >= 0.; });
}

inline bool active(const CornerDepths& depths)
{
    return std::any_of(depths.begin(), depths.end(), [](double value) { return value > 0.; });
}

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

struct LocalTransform
{
    float factor = 1.f;
    float offset = 0.f;
    float gradientX = 0.f;
    float gradientY = 0.f;
};

struct Surface
{
    float bottom = 0.f;
    double heightMeters = 0.;
    std::array<float, 4> factors{1.f, 1.f, 1.f, 1.f};

    bool localized() const
    {
        return factors[0] != factors[1] || factors[0] != factors[2] || factors[0] != factors[3];
    }

    Compression compressionAt(float x, float y) const
    {
        const float factor = transform(x, y, bottom).factor;
        return {factor, bottom * (1.f - factor), heightMeters * (1.0 - factor)};
    }

    LocalTransform transform(float x, float y, float z) const
    {
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
            return {};

        const float u = std::clamp(x + 0.5f, 0.f, 1.f);
        const float v = std::clamp(y + 0.5f, 0.f, 1.f);
        const float front = std::lerp(factors[0], factors[1], u);
        const float back = std::lerp(factors[2], factors[3], u);
        const float factor = std::lerp(front, back, v);
        const float height = z - bottom;
        const float dx = x >= -0.5f && x <= 0.5f
            ? height * std::lerp(factors[1] - factors[0], factors[3] - factors[2], v) : 0.f;
        const float dy = y >= -0.5f && y <= 0.5f ? height * (back - front) : 0.f;
        return {factor, bottom * (1.f - factor), dx, dy};
    }
};

inline Surface surface(float bottom, float top, float scale, const CornerDepths& depths)
{
    const double height = (static_cast<double>(top) - bottom) * scale;
    if (!std::isfinite(bottom) || !std::isfinite(top) || !std::isfinite(height) ||
        scale <= 0.f || height <= 0. || !valid(depths))
        return {};

    Surface result;
    result.bottom = bottom;
    result.heightMeters = height;
    for (std::size_t i = 0; i < depths.size(); ++i)
        result.factors[i] = compression(bottom, top, scale, depths[i]).factor;
    return result;
}
}
#endif

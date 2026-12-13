/** Copyright (c) 2026 ForMe.World contributors. LGPL-2.1-or-later. */
#ifndef FORME_FURNITURE_PREVIEW_H
#define FORME_FURNITURE_PREVIEW_H

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace ForMeFurniturePreview
{
// Front-left, front-right, back-left, back-right in the normalized local XY footprint.
using CornerDepths = std::array<double, 4>;
using MiddleDepths = std::array<double, 2>;
struct SurfaceDepths
{
    CornerDepths corners{};
    std::optional<MiddleDepths> middle;
    float middleBlend = 1.f;

    bool operator==(const SurfaceDepths&) const = default;
};

inline SurfaceDepths uniform(double meters) { return {{meters, meters, meters, meters}, std::nullopt}; }

inline bool valid(const SurfaceDepths& depths)
{
    const auto sample = [](double value) { return std::isfinite(value) && value >= 0.; };
    return std::all_of(depths.corners.begin(), depths.corners.end(), sample) &&
        (!depths.middle || (std::all_of(depths.middle->begin(), depths.middle->end(), sample) &&
            depths.middleBlend >= 0.f && depths.middleBlend <= 1.f));
}

inline bool active(const SurfaceDepths& depths)
{
    const auto compressed = [](double value) { return value > 0.; };
    return std::any_of(depths.corners.begin(), depths.corners.end(), compressed) ||
        (depths.middle && std::any_of(depths.middle->begin(), depths.middle->end(), compressed));
}

inline double clearanceLift(double gap, double radius, double limit)
{
    if (!std::isfinite(gap) || !std::isfinite(radius) || !std::isfinite(limit) || radius <= 0. || limit <= 0.)
        return 0.;
    return std::clamp(radius - gap, 0., limit);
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

struct SurfaceVertex
{
    float x, y, z;
};

struct Surface
{
    float bottom = 0.f;
    double heightMeters = 0.;
    std::array<float, 4> factors{1.f, 1.f, 1.f, 1.f};
    std::optional<std::array<float, 2>> middle;

    bool localized() const
    {
        return factors[0] != factors[1] || factors[0] != factors[2] || factors[0] != factors[3] ||
            (middle && (factors[0] != (*middle)[0] || factors[0] != (*middle)[1]));
    }

    Compression compressionAt(float x, float y) const
    {
        const float factor = transform(x, y, bottom).factor;
        return {factor, bottom * (1.f - factor), heightMeters * (1.0 - factor)};
    }

    float deformedHeight(float x, float y, float z) const
    {
        const auto local = transform(x, y, z);
        return z * local.factor + local.offset;
    }

    std::optional<float> triangleHeight(float x, float y, SurfaceVertex a, SurfaceVertex b, SurfaceVertex c) const
    {
        const double abx = static_cast<double>(b.x) - a.x;
        const double aby = static_cast<double>(b.y) - a.y;
        const double acx = static_cast<double>(c.x) - a.x;
        const double acy = static_cast<double>(c.y) - a.y;
        const double px = static_cast<double>(x) - a.x;
        const double py = static_cast<double>(y) - a.y;
        const double determinant = abx * acy - aby * acx;
        if (!std::isfinite(determinant) || determinant == 0.)
            return std::nullopt;

        const double wb = (px * acy - py * acx) / determinant;
        const double wc = (abx * py - aby * px) / determinant;
        const double wa = 1. - wb - wc;
        constexpr double edgeTolerance = 1e-8;
        if (!(wa >= -edgeTolerance && wb >= -edgeTolerance && wc >= -edgeTolerance))
            return std::nullopt;

        // The renderer moves vertices first, then interpolates the height within the triangle.
        const double height = wa * deformedHeight(a.x, a.y, a.z) + wb * deformedHeight(b.x, b.y, b.z) +
            wc * deformedHeight(c.x, c.y, c.z);
        return std::isfinite(height) ? std::optional<float>(static_cast<float>(height)) : std::nullopt;
    }

    LocalTransform transform(float x, float y, float z) const
    {
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z))
            return {};

        const float u = std::clamp(x + 0.5f, 0.f, 1.f);
        float v = std::clamp(y + 0.5f, 0.f, 1.f);
        std::array<float, 2> front{factors[0], factors[1]};
        std::array<float, 2> back{factors[2], factors[3]};
        float slopeY = 1.f;
        if (middle)
        {
            if (v < 0.5f)
            {
                back = *middle;
                v *= 2.f;
            }
            else
            {
                front = *middle;
                v = 2.f * v - 1.f;
            }
            slopeY = 2.f;
        }

        const float frontFactor = std::lerp(front[0], front[1], u);
        const float backFactor = std::lerp(back[0], back[1], u);
        const float factor = std::lerp(frontFactor, backFactor, v);
        const float height = z - bottom;
        const float dx = x >= -0.5f && x <= 0.5f
            ? height * std::lerp(front[1] - front[0], back[1] - back[0], v) : 0.f;
        float dy = 0.f;
        if (y >= -0.5f && y <= 0.5f)
        {
            const float gradient = middle && y == 0.f
                ? std::lerp(factors[2] - factors[0], factors[3] - factors[1], u)
                : slopeY * (backFactor - frontFactor);
            dy = height * gradient;
        }
        return {factor, bottom * (1.f - factor), dx, dy};
    }
};

inline Surface surface(float bottom, float top, float scale, const SurfaceDepths& depths)
{
    const double height = (static_cast<double>(top) - bottom) * scale;
    if (!std::isfinite(bottom) || !std::isfinite(top) || !std::isfinite(height) ||
        scale <= 0.f || height <= 0. || !valid(depths))
        return {};

    Surface result;
    result.bottom = bottom;
    result.heightMeters = height;
    for (std::size_t i = 0; i < depths.corners.size(); ++i)
        result.factors[i] = compression(bottom, top, scale, depths.corners[i]).factor;
    if (depths.middle && depths.middleBlend > 0.f)
    {
        std::array<float, 2> middle;
        for (std::size_t i = 0; i < middle.size(); ++i)
        {
            const float legacy = std::lerp(result.factors[i], result.factors[i + 2], 0.5f);
            const float mattress = compression(bottom, top, scale, (*depths.middle)[i]).factor;
            middle[i] = std::lerp(legacy, mattress, depths.middleBlend);
        }
        result.middle = middle;
    }
    return result;
}
}
#endif

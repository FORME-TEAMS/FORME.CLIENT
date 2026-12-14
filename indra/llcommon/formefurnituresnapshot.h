/** Copyright (c) 2026 ForMe.World contributors. LGPL-2.1-or-later. */
#ifndef FORME_FURNITURE_SNAPSHOT_H
#define FORME_FURNITURE_SNAPSHOT_H

#include "formefurniturepreview.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <string>

namespace ForMeFurnitureSnapshot
{
using ForMeFurniturePreview::MiddleDepths;
using ForMeFurniturePreview::SurfaceDepths;
using Compression = std::map<std::string, SurfaceDepths>;
inline bool validCompressionMeters(double meters) { return std::isfinite(meters) && meters >= 0.; }
struct PillowPose
{
    std::string part;
    double headOffsetMeters;
};

struct Seat
{
    std::string part;
    std::string linkset;
    std::optional<PillowPose> pillow;
};
using Seats = std::map<std::string, Seat>;

inline const Seat* findSeat(const Seats& seats, const std::string& avatar, const std::string& linkset)
{
    const auto it = seats.find(avatar);
    return it != seats.end() && it->second.linkset == linkset ? &it->second : nullptr;
}

inline double mattressPitch(double headOffsetMeters, double mattressDepth, double pillowDepthAlongMattressNormal)
{
    if (!std::isfinite(headOffsetMeters) || headOffsetMeters == 0. || !std::isfinite(mattressDepth) ||
        !std::isfinite(pillowDepthAlongMattressNormal))
        return 0.;

    const double heightDifference = mattressDepth - pillowDepthAlongMattressNormal;
    return std::atan2(headOffsetMeters > 0. ? heightDifference : -heightDifference, std::abs(headOffsetMeters));
}

class VisualTransition
{
public:
    bool moving() const { return mStart != mTarget; }
    void reset(double meters) { mStart = mTarget = meters; }

    void retarget(double meters, double now)
    {
        if (meters == mTarget)
            return;
        mStart = valueAt(now);
        mTarget = meters;
        mStartedAt = now;
    }

    double advance(double now)
    {
        double value = valueAt(now);
        if (now - mStartedAt >= duration)
            mStart = mTarget;
        return value;
    }

private:
    static constexpr double duration = 0.25;
    double mStart = 0.0, mTarget = 0.0, mStartedAt = 0.0;

    double valueAt(double now) const
    {
        const double t = std::clamp((now - mStartedAt) / duration, 0.0, 1.0);
        return std::lerp(mStart, mTarget, t * t * (3.0 - 2.0 * t));
    }
};

class SurfaceTransition
{
public:
    bool moving() const
    {
        const auto moving = [](const auto& sample) { return sample.moving(); };
        return mMiddleBlend.moving() || std::any_of(mCorners.begin(), mCorners.end(), moving) ||
            std::any_of(mMiddle.begin(), mMiddle.end(), moving);
    }

    void retarget(const SurfaceDepths& depths, double now)
    {
        for (std::size_t i = 0; i < depths.corners.size(); ++i)
            mCorners[i].retarget(depths.corners[i], now);

        const bool middleVisible = mMiddleBlend.advance(now) > 0.;
        if (depths.middle)
        {
            for (std::size_t i = 0; i < mMiddle.size(); ++i)
            {
                if (middleVisible)
                    mMiddle[i].retarget((*depths.middle)[i], now);
                else
                    mMiddle[i].reset((*depths.middle)[i]);
            }
        }
        mMiddleBlend.retarget(depths.middle ? 1. : 0., now);
    }

    SurfaceDepths advance(double now)
    {
        SurfaceDepths sample;
        for (std::size_t i = 0; i < sample.corners.size(); ++i)
            sample.corners[i] = mCorners[i].advance(now);
        const auto middle = MiddleDepths{mMiddle[0].advance(now), mMiddle[1].advance(now)};
        const double blend = mMiddleBlend.advance(now);
        if (blend > 0.)
        {
            sample.middle = middle;
            sample.middleBlend = static_cast<float>(blend);
        }
        return sample;
    }

private:
    std::array<VisualTransition, 4> mCorners;
    std::array<VisualTransition, 2> mMiddle;
    VisualTransition mMiddleBlend;
};

template<typename Apply>
void replace(Compression& current, Compression next, Apply apply)
{
    for (const auto& pair : current)
        if (!next.contains(pair.first))
            apply(pair.first, static_cast<const SurfaceDepths*>(nullptr));

    // Reapply known entries: their viewer objects may have loaded since the previous snapshot.
    for (const auto& [id, meters] : next)
        apply(id, &meters);
    current.swap(next);
}
}
#endif

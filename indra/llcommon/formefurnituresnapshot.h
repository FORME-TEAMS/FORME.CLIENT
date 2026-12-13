/** Copyright (c) 2026 ForMe.World contributors. LGPL-2.1-or-later. */
#ifndef FORME_FURNITURE_SNAPSHOT_H
#define FORME_FURNITURE_SNAPSHOT_H

#include "formefurniturepreview.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>

namespace ForMeFurnitureSnapshot
{
using ForMeFurniturePreview::CornerDepths;
using Compression = std::map<std::string, CornerDepths>;
struct Seat
{
    std::string part;
    std::string linkset;
};
using Seats = std::map<std::string, Seat>;

inline std::string seatPart(const Seats& seats, const std::string& avatar, const std::string& linkset)
{
    const auto it = seats.find(avatar);
    return it != seats.end() && it->second.linkset == linkset ? it->second.part : std::string();
}

class VisualTransition
{
public:
    bool moving() const { return mStart != mTarget; }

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
        return std::any_of(mCorners.begin(), mCorners.end(), [](const auto& corner) { return corner.moving(); });
    }

    void retarget(const CornerDepths& depths, double now)
    {
        for (std::size_t i = 0; i < depths.size(); ++i)
            mCorners[i].retarget(depths[i], now);
    }

    CornerDepths advance(double now)
    {
        return {mCorners[0].advance(now), mCorners[1].advance(now),
                mCorners[2].advance(now), mCorners[3].advance(now)};
    }

private:
    std::array<VisualTransition, 4> mCorners;
};

template<typename Apply>
void replace(Compression& current, Compression next, Apply apply)
{
    for (const auto& pair : current)
        if (!next.contains(pair.first))
            apply(pair.first, static_cast<const CornerDepths*>(nullptr));

    // Reapply known entries: their viewer objects may have loaded since the previous snapshot.
    for (const auto& [id, meters] : next)
        apply(id, &meters);
    current.swap(next);
}
}
#endif

/** Copyright (c) 2026 ForMe.World contributors. LGPL-2.1-or-later. */
#ifndef FORME_FURNITURE_SNAPSHOT_H
#define FORME_FURNITURE_SNAPSHOT_H

#include <map>
#include <string>

namespace ForMeFurnitureSnapshot
{
using Compression = std::map<std::string, double>;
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

template<typename Apply>
void replace(Compression& current, Compression next, Apply apply)
{
    for (const auto& pair : current)
        if (!next.contains(pair.first))
            apply(pair.first, 0.0);

    // Reapply known entries: their viewer objects may have loaded since the previous snapshot.
    for (const auto& [id, meters] : next)
        apply(id, meters);
    current.swap(next);
}
}
#endif

/** Copyright (c) 2026 ForMe.World contributors. LGPL-2.1-or-later. */
#ifndef FORME_FURNITURE_SNAPSHOT_H
#define FORME_FURNITURE_SNAPSHOT_H

#include <map>
#include <string>

namespace ForMeFurnitureSnapshot
{
using Compression = std::map<std::string, double>;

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

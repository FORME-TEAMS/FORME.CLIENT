/** Copyright (c) 2026 ForMe.World contributors. LGPL-2.1-or-later. */
#include "formefurnituresnapshot.h"

#include <cassert>
#include <utility>
#include <vector>

int main()
{
    using ForMeFurnitureSnapshot::Compression;
    using ForMeFurnitureSnapshot::replace;
    Compression snapshot{{"near", 0.02}, {"leaving", 0.03}};
    std::vector<std::pair<std::string, double>> effects;
    const auto apply = [&](const std::string& id, double meters) { effects.emplace_back(id, meters); };

    replace(snapshot, {{"near", 0.02}, {"arriving", 0.04}}, apply);
    assert(snapshot.size() == 2 && !snapshot.contains("leaving"));
    assert((effects == decltype(effects){{"leaving", 0}, {"arriving", 0.04}, {"near", 0.02}}));

    effects.clear();
    replace(snapshot, {}, apply);
    assert(snapshot.empty());
    assert((effects == decltype(effects){{"arriving", 0}, {"near", 0}}));

    ForMeFurnitureSnapshot::Seats seats{{"rider", {"cushion", "sofa"}}};
    assert(ForMeFurnitureSnapshot::seatPart(seats, "rider", "sofa") == "cushion");
    assert(ForMeFurnitureSnapshot::seatPart(seats, "rider", "other-sofa").empty());
    assert(ForMeFurnitureSnapshot::seatPart(seats, "other-rider", "sofa").empty());
    seats.clear();
    assert(ForMeFurnitureSnapshot::seatPart(seats, "rider", "sofa").empty());
}

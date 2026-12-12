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

    ForMeFurnitureSnapshot::VisualTransition transition;
    transition.retarget(0.10, 4.0);
    assert(transition.moving() && transition.advance(4.0) == 0);
    assert(std::abs(transition.advance(4.125) - 0.05) < 1e-12);
    transition.retarget(0.10, 4.125); // An unchanged sample must not restart the curve.
    assert(transition.advance(4.25) == 0.10 && !transition.moving());

    transition.retarget(0.02, 5.0);
    const double intermediate = transition.advance(5.125);
    assert(std::abs(intermediate - 0.06) < 1e-12);
    transition.retarget(0.08, 5.125);
    assert(transition.advance(5.125) == intermediate);
    assert(std::abs(transition.advance(5.25) - 0.07) < 1e-12);
    assert(transition.advance(5.375) == 0.08 && !transition.moving());

    ForMeFurnitureSnapshot::Seats seats{{"rider", {"cushion", "sofa"}}};
    assert(ForMeFurnitureSnapshot::seatPart(seats, "rider", "sofa") == "cushion");
    assert(ForMeFurnitureSnapshot::seatPart(seats, "rider", "other-sofa").empty());
    assert(ForMeFurnitureSnapshot::seatPart(seats, "other-rider", "sofa").empty());
    seats.clear();
    assert(ForMeFurnitureSnapshot::seatPart(seats, "rider", "sofa").empty());
}

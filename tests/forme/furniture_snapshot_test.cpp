/** Copyright (c) 2026 ForMe.World contributors. LGPL-2.1-or-later. */
#include "formefurnituresnapshot.h"

#include <cassert>
#include <optional>
#include <utility>
#include <vector>

int main()
{
    using ForMeFurnitureSnapshot::Compression;
    using ForMeFurnitureSnapshot::CornerDepths;
    using ForMeFurnitureSnapshot::replace;
    using ForMeFurniturePreview::uniform;
    Compression snapshot{{"near", uniform(0.02)}, {"leaving", uniform(0.03)}};
    std::vector<std::pair<std::string, std::optional<CornerDepths>>> effects;
    const auto apply = [&](const std::string& id, const CornerDepths* depths) {
        effects.emplace_back(id, depths ? std::optional<CornerDepths>(*depths) : std::nullopt);
    };
    const CornerDepths uneven{0.04, 0.01, 0.02, 0.0};

    replace(snapshot, {{"near", uniform(0.02)}, {"arriving", uneven}, {"unloaded", {}}}, apply);
    assert(snapshot.size() == 3 && !snapshot.contains("leaving"));
    assert((effects == decltype(effects){{"leaving", std::nullopt}, {"arriving", uneven},
        {"near", uniform(0.02)}, {"unloaded", CornerDepths{}}}));

    effects.clear();
    replace(snapshot, {}, apply);
    assert(snapshot.empty());
    assert((effects == decltype(effects){{"arriving", std::nullopt}, {"near", std::nullopt}, {"unloaded", std::nullopt}}));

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

    ForMeFurnitureSnapshot::SurfaceTransition surface;
    surface.retarget(uneven, 3.0);
    const auto half = surface.advance(3.125);
    for (std::size_t corner = 0; corner < half.size(); ++corner)
        assert(std::abs(half[corner] - uneven[corner] / 2.) < 1e-12);
    surface.retarget(uniform(0.06), 3.125);
    assert(surface.advance(3.125) == half);
    assert(surface.advance(3.375) == uniform(0.06) && !surface.moving());

    ForMeFurnitureSnapshot::Seats seats{{"rider", {"cushion", "sofa"}}};
    assert(ForMeFurnitureSnapshot::seatPart(seats, "rider", "sofa") == "cushion");
    assert(ForMeFurnitureSnapshot::seatPart(seats, "rider", "other-sofa").empty());
    assert(ForMeFurnitureSnapshot::seatPart(seats, "other-rider", "sofa").empty());
    seats.clear();
    assert(ForMeFurnitureSnapshot::seatPart(seats, "rider", "sofa").empty());
}

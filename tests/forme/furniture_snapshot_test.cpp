/** Copyright (c) 2026 ForMe.World contributors. LGPL-2.1-or-later. */
#include "formefurnituresnapshot.h"

#include <cassert>
#include <optional>
#include <utility>
#include <vector>

int main()
{
    using ForMeFurnitureSnapshot::Compression;
    using ForMeFurnitureSnapshot::SurfaceDepths;
    using ForMeFurnitureSnapshot::replace;
    using ForMeFurniturePreview::uniform;
    Compression snapshot{{"near", uniform(0.02)}, {"leaving", uniform(0.03)}};
    std::vector<std::pair<std::string, std::optional<SurfaceDepths>>> effects;
    const auto apply = [&](const std::string& id, const SurfaceDepths* depths) {
        effects.emplace_back(id, depths ? std::optional<SurfaceDepths>(*depths) : std::nullopt);
    };
    const SurfaceDepths uneven{{0.04, 0.01, 0.02, 0.0}, std::nullopt};

    replace(snapshot, {{"near", uniform(0.02)}, {"arriving", uneven}, {"unloaded", {}}}, apply);
    assert(snapshot.size() == 3 && !snapshot.contains("leaving"));
    assert((effects == decltype(effects){{"leaving", std::nullopt}, {"arriving", uneven},
        {"near", uniform(0.02)}, {"unloaded", SurfaceDepths{}}}));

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
    for (std::size_t corner = 0; corner < half.corners.size(); ++corner)
        assert(std::abs(half.corners[corner] - uneven.corners[corner] / 2.) < 1e-12);
    surface.retarget(uniform(0.06), 3.125);
    assert(surface.advance(3.125) == half);
    assert(surface.advance(3.375) == uniform(0.06) && !surface.moving());

    const SurfaceDepths mattress{{}, ForMeFurniturePreview::MiddleDepths{0.08, 0.12}};
    surface.retarget(mattress, 4.0);
    assert(!surface.advance(4.0).middle);
    const auto rising = surface.advance(4.125);
    assert(rising.middle == mattress.middle && rising.middleBlend == 0.5f);
    assert(surface.advance(4.25) == mattress);
    surface.retarget({}, 5.0);
    assert(surface.advance(5.0) == mattress);
    const auto falling = surface.advance(5.125);
    assert(falling.middle == mattress.middle && falling.middleBlend == 0.5f);
    assert(surface.advance(5.25) == SurfaceDepths{} && !surface.moving());

    ForMeFurnitureSnapshot::Seats seats{{"rider", {"cushion", "sofa"}}};
    assert(ForMeFurnitureSnapshot::seatPart(seats, "rider", "sofa") == "cushion");
    assert(ForMeFurnitureSnapshot::seatPart(seats, "rider", "other-sofa").empty());
    assert(ForMeFurnitureSnapshot::seatPart(seats, "other-rider", "sofa").empty());
    seats.clear();
    assert(ForMeFurnitureSnapshot::seatPart(seats, "rider", "sofa").empty());
}

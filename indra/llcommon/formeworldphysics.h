/** Copyright (c) 2026 ForMe.World contributors. LGPL-2.1-or-later. */
#ifndef FORME_WORLD_PHYSICS_H
#define FORME_WORLD_PHYSICS_H
#include "formeworldreplica.h"
#include <algorithm>
#include <array>
#include <optional>
#include <cmath>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
namespace ForMeWorldPhysics
{
inline constexpr int MaximumFurnitureSeats = 16;

inline std::optional<std::vector<std::string>> parseFurnitureSeats(
    std::string_view input, std::string_view support, std::size_t limit)
{
    constexpr auto separators = ", \t\r\n";
    std::vector<std::string> seats;
    for (auto start = input.find_first_not_of(separators); start != std::string_view::npos;
        start = input.find_first_not_of(separators, start))
    {
        const auto end = input.find_first_of(separators, start);
        std::string seat(input.substr(start, end - start));
        for (char& digit : seat)
            if (digit >= 'A' && digit <= 'F')
                digit += 'a' - 'A';
        if (seats.size() >= limit || !ForMeWorldProtocol::uuid(seat) || seat == support ||
            std::find(seats.begin(), seats.end(), seat) != seats.end())
            return std::nullopt;
        seats.push_back(std::move(seat));
        start = end;
    }
    return seats;
}

enum class FurnitureSeatChange { Added, Removed, Limit };

inline FurnitureSeatChange toggleFurnitureSeat(std::vector<std::string>& seats, const std::string& part, std::size_t limit)
{
    const auto existing = std::find(seats.begin(), seats.end(), part);
    if (existing != seats.end())
    {
        seats.erase(existing);
        return FurnitureSeatChange::Removed;
    }
    if (seats.size() >= limit)
        return FurnitureSeatChange::Limit;

    seats.push_back(part);
    return FurnitureSeatChange::Added;
}

struct Profile
{
    std::string_view mode, shape;
    double density=1000,friction=.6,restitution=.1,gravity=1;
    bool phantom=false;
    bool valid() const
    {
        return (mode=="static"||mode=="dynamic")&&(shape=="primitive"||shape=="convex")
            &&std::isfinite(density)&&density>=1&&density<=22587&&std::isfinite(friction)&&friction>=0&&friction<=255
            &&std::isfinite(restitution)&&restitution>=0&&restitution<=1&&std::isfinite(gravity)&&gravity>=-1&&gravity<=28;
    }
};
struct Preset { std::string_view id;double density,friction,restitution; };
inline constexpr std::array<Preset,5> Presets={{{"wood",700,.6,.1},{"metal",7850,.3,.05},{"rubber",1100,.9,.8},{"stone",2600,.8,.05},{"ice",920,.02,.05}}};
inline const Preset* preset(std::string_view id)
{for(const auto& item:Presets)if(item.id==id)return &item;return nullptr;}
}
#endif

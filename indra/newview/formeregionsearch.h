// Author: For Me Team (LifeGold)
#pragma once
#include <chrono>
#include <cstdint>
#include <string>

struct ForMeRegionSearch
{
    using Clock = std::chrono::steady_clock;
    std::string query, status;
    Clock::time_point expires{};
    std::uint64_t origin = 0, target = 0;
    bool pending = false, ambiguous = false;

    void start(std::string name, std::uint64_t region)
    {
        *this = {};
        query = name;
        origin = region;
        pending = true;
        expires = Clock::now() + std::chrono::seconds(15);
        status = "Ищем регион…";
    }

    void block(const std::string& name, std::uint64_t handle, bool missing)
    {
        if (!pending || query != name || Clock::now() >= expires) return;
        if (missing && !handle)
        {
            pending = false;
            if (ambiguous) target = 0;
            status = ambiguous ? "Несколько совпадений" :
                target ? query : "Точного совпадения нет";
            expires = Clock::now() + std::chrono::seconds(60);
        }
        else if (!missing && handle)
        {
            ambiguous |= target && target != handle;
            target = handle;
        }
    }

    bool ready(const std::string& name, std::uint64_t region)
    {
        if (query != name || origin != region) *this = {};
        if ((pending || target) && Clock::now() >= expires)
        {
            status = pending ? "Нет ответа. Повторите поиск" : "Повторите поиск";
            pending = false;
            target = 0;
        }
        return !pending && target != 0;
    }
};

inline ForMeRegionSearch& formeRegionSearch()
{
    static ForMeRegionSearch search;
    return search;
}

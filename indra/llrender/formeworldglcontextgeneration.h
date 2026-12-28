/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include <atomic>
#include <cstdint>
#include <limits>

namespace ForMeGLContextGeneration
{
// Process-local lifecycle metadata, not an OS context handle or permission to
// call GL. Native render/context operations still require the owning thread.
using Ticket=std::uint64_t;
constexpr Ticket MAX_SERIAL=std::numeric_limits<Ticket>::max()>>2;
template<Ticket Limit=MAX_SERIAL> class BasicGeneration final
{
    static_assert(Limit>0 && Limit<=MAX_SERIAL);
    static constexpr Ticket PHASE_MASK=3,STARTING=1,ACTIVE=2;
public:
    Ticket beginInitialization() noexcept
    {
        Ticket old=mState.load();
        for (;;)
        {
            if ((old&PHASE_MASK)!=0 || (old>>2)>=Limit) return 0;
            const Ticket serial=(old>>2)+1;
            if (mState.compare_exchange_weak(old,(serial<<2)|STARTING)) return serial;
        }
    }
    bool publish(Ticket ticket) noexcept
    {
        if (!ticket || ticket>Limit) return false;
        Ticket expected=(ticket<<2)|STARTING;
        return mState.compare_exchange_strong(expected,(ticket<<2)|ACTIVE);
    }
    bool cancel(Ticket ticket) noexcept
    {
        if (!ticket || ticket>Limit) return false;
        Ticket expected=(ticket<<2)|STARTING;
        return mState.compare_exchange_strong(expected,ticket<<2);
    }
    void retire() noexcept {mState.fetch_and(~PHASE_MASK);}
    Ticket active() const noexcept
    {
        const Ticket state=mState.load();return (state&PHASE_MASK)==ACTIVE?state>>2:0;
    }
    bool current(Ticket ticket) const noexcept {return ticket!=0 && active()==ticket;}
private:
    std::atomic<Ticket> mState{0};
};
using Generation=BasicGeneration<>;
// Exact-ticket scope: a failed/exceptional init cancels only its own pending
// phase, never a later initialization or already-published generation.
template<class G=Generation> class Initialization final
{
public:
    explicit Initialization(G* generation) noexcept :mGeneration(generation),mTicket(generation?generation->beginInitialization():0) {}
    Initialization(const Initialization&)=delete;
    Initialization& operator=(const Initialization&)=delete;
    ~Initialization() {if (mGeneration && mTicket) mGeneration->cancel(mTicket);}
    bool publish() noexcept
    {
        if (!mGeneration || !mTicket) return false;
        const auto ticket=mTicket;mTicket=0;return mGeneration->publish(ticket);
    }
private:
    G* mGeneration;
    Ticket mTicket;
};
}

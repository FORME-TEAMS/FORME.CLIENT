/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#pragma once
#include "formeworldcoordinates.h"
#include <cstdint>
#include <memory>
#include <set>
#include <span>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

namespace ForMeWorldOrigin
{
using ForMeWorldCoordinates::GlobalPosition;
using ForMeWorldCoordinates::RenderPosition;
constexpr std::size_t MAX_PROXIES=65536;
constexpr std::size_t MAX_ID_BYTES=128;

// Opaque owner-supplied context, not a world/region ID mapping or authority.
struct Attachment
{
    std::string context;
    std::uint64_t incarnation=0;
    std::shared_ptr<const int> owner{};
    bool operator==(const Attachment&) const = default;
};
struct ProxyInput
{
    std::string_view id;
    GlobalPosition global{};
};
struct ProxyRender
{
    std::string id;
    RenderPosition local{};
};
struct Snapshot
{
    Attachment attachment;
    std::uint64_t frame_sequence=0, origin_generation=0;
    GlobalPosition render_origin{};
    RenderPosition camera_local{};
    std::vector<ProxyRender> proxies;
    static constexpr bool runtimeReady() { return false; }
};
inline bool validId(std::string_view value)
{
    if (value.empty() || value.size()>MAX_ID_BYTES) return false;
    for (unsigned char c:value) if (c<0x21 || c>0x7e) return false;
    return true;
}

// Single owner/thread. The caller supplies the complete render-only proxy set
// for each frame and owns all global/simulation state. No legacy scene access.
class Service
{
    std::uint64_t mIncarnation=0;
    const std::shared_ptr<const int> mOwner=std::make_shared<const int>(0);
    std::optional<Attachment> mAttachment;
    std::optional<Snapshot> mCurrent;
public:
    Service()=default;
    Service(const Service&)=delete;
    Service& operator=(const Service&)=delete;
    Service(Service&&)=delete;
    Service& operator=(Service&&)=delete;

    std::optional<Attachment> attach(std::string_view context)
    {
        if (mAttachment || !validId(context) || mIncarnation==std::numeric_limits<std::uint64_t>::max())
            return std::nullopt;
        Attachment next{std::string(context),mIncarnation+1,mOwner};
        std::optional<Attachment> result=next; // prepare return before publishing
        mAttachment.emplace(std::move(next));
        ++mIncarnation;
        return result;
    }
    bool detach(const Attachment& attachment)
    {
        if (!mAttachment || *mAttachment!=attachment) return false;
        mCurrent.reset();
        mAttachment.reset();
        return true;
    }
    // Value capture remains independent of subsequent service updates/detach.
    std::optional<Snapshot> snapshot() const { return mCurrent; }

    bool update(const Attachment& attachment,std::uint64_t sequence,const GlobalPosition& camera,
                std::span<const ProxyInput> proxies)
    {
        if (!mAttachment || *mAttachment!=attachment || sequence==0 || proxies.size()>MAX_PROXIES ||
            (mCurrent && sequence<=mCurrent->frame_sequence)) return false;
        Snapshot next;
        next.attachment=*mAttachment;
        next.frame_sequence=sequence;
        next.origin_generation=mCurrent ? mCurrent->origin_generation : 1;
        next.render_origin=mCurrent ? mCurrent->render_origin : camera;
        if (mCurrent)
        {
            const auto rebase=ForMeWorldCoordinates::needsRebase(camera,next.render_origin);
            if (!rebase) return false;
            if (*rebase)
            {
                if (next.origin_generation==std::numeric_limits<std::uint64_t>::max()) return false;
                next.render_origin=camera;
                ++next.origin_generation;
            }
        }
        const auto local_camera=ForMeWorldCoordinates::toRenderLocal(camera,next.render_origin);
        if (!local_camera) return false;
        next.camera_local=*local_camera;
        std::set<std::string_view> ids;
        next.proxies.reserve(proxies.size());
        for (const auto& proxy:proxies)
        {
            if (!validId(proxy.id) || !ids.insert(proxy.id).second) return false;
            const auto local=ForMeWorldCoordinates::toRenderLocal(proxy.global,next.render_origin);
            if (!local) return false;
            next.proxies.push_back({std::string(proxy.id),*local});
        }
        // Every calculation succeeded. Move the entire value without throwing;
        // readers cannot observe mixed generations in this single-owner model.
        static_assert(std::is_nothrow_move_constructible_v<Snapshot>);
        mCurrent.emplace(std::move(next));
        return true;
    }
};
}

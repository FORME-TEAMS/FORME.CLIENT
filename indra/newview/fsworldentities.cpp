/** Copyright (c) 2026 ForMe.World contributors. LGPL-2.1-or-later. */
#include "llviewerprecompiledheaders.h"
#include "fsworldentities.h"
#include "formeworldreplica.h"
#include "formeworldcontext.h"
#include "formefurnituresnapshot.h"
#include "fsfloaterworldphysics.h"
#include "llfloaterreg.h"
#include "formegridpolicy.h"
#include "fscreatoraccess.h"
#include "llagent.h"
#include "llcoros.h"
#include "llcorehttputil.h"
#include "llstartup.h"
#include "llviewerregion.h"
#include "llviewerobjectlist.h"
#include "llvovolume.h"
#include <chrono>
#include <cmath>
#include <utility>

namespace ForMeWorldEntities
{
namespace
{
using Clock = std::chrono::steady_clock;
ForMeWorldProtocol::Replica<LLSD> cache;
LLUUID agent, session, region;
std::string uri;
ForMeWorldProtocol::RequestContext context;
bool pending = false, editing = false;
std::map<std::string,std::uint64_t> minimumRevisions;
Clock::time_point next, fresh;
ForMeWorldProtocol::RequestContext furnitureContext;
ForMeFurnitureSnapshot::Compression furnitureCompression;
std::map<std::string, ForMeFurnitureSnapshot::SurfaceTransition> furnitureTransitions;
Clock::time_point nextFurnitureVisual;
ForMeFurnitureSnapshot::Seats furnitureSeats;
bool furniturePending = false;
Clock::time_point nextFurniture, furnitureExpires;
ForMeWorldProtocol::Binding regionBinding(const std::string& cap)
{
    auto* current = gAgent.getRegion();
    return {gAgent.getID().asString(), gAgent.getSessionID().asString(), current ? current->getRegionID().asString() : "", cap};
}
ForMeWorldProtocol::Binding liveBinding()
{
    return regionBinding(capability());
}
void setVisibleFurnitureCompression(const std::string& id, const ForMeFurniturePreview::SurfaceDepths& depths)
{
    auto* volume = dynamic_cast<LLVOVolume*>(gObjectList.findObject(LLUUID(id)));
    if (volume && !volume->isDead() &&
        (!ForMeFurniturePreview::active(depths) || volume->getRegion() == gAgent.getRegion()))
        volume->setFurnitureCompression(depths);
}
double furnitureTime(Clock::time_point now)
{
    return std::chrono::duration<double>(now.time_since_epoch()).count();
}
void clearVisibleFurniture()
{
    ForMeFurnitureSnapshot::replace(furnitureCompression, {},
        [](const std::string& id, const ForMeFurniturePreview::SurfaceDepths*) {
            setVisibleFurnitureCompression(id, {});
        });
    furnitureTransitions.clear();
    nextFurnitureVisual = {};
    furnitureSeats.clear();
}
void clearProjection()
{
    furnitureContext.invalidate(); furniturePending = false; nextFurniture = {}; furnitureExpires = {};
    clearVisibleFurniture();
    cache.clear(); minimumRevisions.clear(); pending = editing = false; next = {}; fresh = {};
    if (auto* editor = LLFloaterReg::findTypedInstance<FSFloaterWorldPhysics>("forme_world_physics")) editor->resetRegionContext();
}
bool validEntity(const LLSD& value, ForMeWorldProtocol::Entity<LLSD>& entity)
{
    entity.id = value["entityId"].asString();
    if (!value.isMap() || value["schemaVersion"].asInteger() != 1 || !ForMeWorldProtocol::uuid(entity.id) || value["regionId"].asString() != region.asString()
        || !ForMeWorldProtocol::uuid(value["authorityNodeId"].asString()) || !value["revision"].isString() || !value["authorityEpoch"].isString()
        || !ForMeWorldProtocol::revision(value["revision"].asString(), entity.revision) || !ForMeWorldProtocol::revision(value["authorityEpoch"].asString(), entity.authority)
        || !value["components"].isMap() || value["components"].size() > 64) return false;
    const LLSD& transform = value["components"]["transform"];
    if (transform["schemaVersion"].asInteger() != 1 || !transform["data"].isMap()) return false;
    for (const char* axis : {"x", "y", "z"})
        if (!transform["data"]["position"][axis].isReal() && !transform["data"]["position"][axis].isInteger()) return false;
        else if (!std::isfinite(transform["data"]["position"][axis].asReal()) || std::abs(transform["data"]["position"][axis].asReal()) > 1e7) return false;
    entity.data = value; return true;
}
bool accept(const LLSD& value)
{
    if (value["protocolVersion"].asInteger() != 1 || !value["cursor"].isString() || !value["changes"].isArray()
        || value["changes"].size() > 512 || value["hasMore"].asBoolean() || !value["reset"].isBoolean()) return false;
    ForMeWorldProtocol::Page<LLSD> page;
    page.region = value["regionId"].asString(); page.epoch = value["epoch"].asString(); page.reset = value["reset"].asBoolean();
    if (!ForMeWorldProtocol::revision(value["cursor"].asString(), page.cursor)) return false;
    for (auto it = value["changes"].beginArray(); it != value["changes"].endArray(); ++it)
    {
        ForMeWorldProtocol::Change<LLSD> change;
        change.id = (*it)["entityId"].asString();
        if (!(*it)["deleted"].isBoolean() || (*it)["cursor"].asString() != value["cursor"].asString()) return false;
        change.deleted = (*it)["deleted"].asBoolean();
        if (!change.deleted && !validEntity((*it)["entity"], change.entity)) return false;
        page.changes.push_back(std::move(change));
    }
    return cache.apply(page, region.asString());
}
void poll(U64 requestGeneration, std::string cap)
{
    auto adapter = std::make_shared<LLCoreHttpUtil::HttpCoroutineAdapter>("ForMeWorldEntities", LLCore::HttpRequest::DEFAULT_POLICY_ID);
    auto request = std::make_shared<LLCore::HttpRequest>();
    LLSD body; body["action"] = "poll"; body["epoch"] = cache.epoch(); body["after"] = std::to_string(cache.cursor());
    LLSD result;
    try { result = adapter->postJsonAndSuspend(request, cap, body); } catch (...) { result = LLSD(); }
    if (!context.matches(requestGeneration, liveBinding())) return;
    pending = false;
    auto status = LLCoreHttpUtil::HttpCoroutineAdapter::getStatusFromLLSD(result[LLCoreHttpUtil::HttpCoroutineAdapter::HTTP_RESULTS]);
    if (status && accept(result))
    {
        fresh = Clock::now();
        for (auto it = minimumRevisions.begin(); it != minimumRevisions.end();)
        {
            auto current = cache.entities().find(it->first);
            if (current != cache.entities().end() && current->second.revision >= it->second) it = minimumRevisions.erase(it);
            else ++it;
        }
    }
    else { next = Clock::now() + std::chrono::seconds(5); if (status) cache.clear(); }
}
}
namespace
{
std::string regionCapability(const std::string& name)
{
    LLViewerRegion* current = gAgent.getRegion();
    if (gDisconnected || LLStartUp::getStartupState() != STATE_STARTED || gAgent.getTeleportState() != LLAgent::TELEPORT_NONE || !current || gAgent.getID().isNull()) return {};
    std::string cap = current->getCapability(name);
    return ForMeGrid::allowedServiceURI(cap) ? cap : "";
}
}
std::string capability() { return regionCapability("ForMeWorld"); }
std::string furnitureCapability() { return regionCapability("ForMeFurnitureSupport"); }

namespace
{
template<std::size_t N>
std::optional<std::array<double, N>> readDepths(const LLSD& sample, const std::array<const char*, N>& fields)
{
    if (!sample.isMap())
        return std::nullopt;

    std::array<double, N> depths{};
    for (std::size_t i = 0; i < fields.size(); ++i)
    {
        const LLSD& value = sample[fields[i]];
        if (!value.isReal() && !value.isInteger())
            return std::nullopt;
        depths[i] = value.asReal();
        if (!std::isfinite(depths[i]) || depths[i] < 0.)
            return std::nullopt;
    }
    return depths;
}
}

std::optional<FurnitureZoneSample> readFurnitureZones(const LLSD& support)
{
    const LLSD& zones = support["zones"];
    if (!zones.isMap())
        return std::nullopt;

    constexpr std::array<const char*, 4> corners{
        "frontLeftMeters", "frontRightMeters", "backLeftMeters", "backRightMeters"};
    constexpr std::array<const char*, 6> grid{
        "frontLeftMeters", "frontRightMeters", "middleLeftMeters", "middleRightMeters", "backLeftMeters", "backRightMeters"};
    const LLSD& measured = zones["loadMeasured"];
    const bool loadMeasured = measured.isBoolean() && measured.asBoolean();
    if (const auto mattress = readDepths(zones["mattress"], grid))
    {
        const auto& [fl, fr, ml, mr, bl, br] = *mattress;
        return FurnitureZoneSample{{{fl, fr, bl, br}, ForMeFurniturePreview::MiddleDepths{ml, mr}}, loadMeasured};
    }
    if (const auto legacy = readDepths(zones, corners))
        return FurnitureZoneSample{{*legacy, std::nullopt}, loadMeasured};
    return std::nullopt;
}

void invalidate()
{
    context.invalidate(); uri.clear(); clearProjection();
}
namespace
{
void pollVisibleFurniture(ForMeWorldProtocol::Binding binding, std::uint64_t token)
{
    auto adapter = std::make_shared<LLCoreHttpUtil::HttpCoroutineAdapter>("ForMeVisibleFurniture", LLCore::HttpRequest::DEFAULT_POLICY_ID);
    auto request = std::make_shared<LLCore::HttpRequest>();
    LLSD body, result;
    body["action"] = "nearby";
    body["includeUncompressedPillows"] = true;
    body["includeUncompressedMattresses"] = true;
    try { result = adapter->postJsonAndSuspend(request, binding.capability, body); } catch (...) { result = LLSD(); }
    if (!furnitureContext.matches(token, regionBinding(furnitureCapability())))
        return;

    furniturePending = false;
    const auto status = LLCoreHttpUtil::HttpCoroutineAdapter::getStatusFromLLSD(result[LLCoreHttpUtil::HttpCoroutineAdapter::HTTP_RESULTS]);
    const LLSD& supports = result["supports"];
    if (!status || result["regionId"].asString() != binding.region ||
        !supports.isArray() || supports.size() > 128)
        return;

    ForMeFurnitureSnapshot::Compression nextCompression;
    for (auto it = supports.beginArray(); it != supports.endArray(); ++it)
    {
        const LLSD& support = *it;
        const std::string id = support["partId"].asString();
        const LLSD& compression = support["compressionMeters"];
        if (!support.isMap() || !ForMeWorldProtocol::uuid(id) ||
            (!compression.isReal() && !compression.isInteger()))
            return;

        const double meters = compression.asReal();
        if (!ForMeFurnitureSnapshot::validCompressionMeters(meters))
            return;

        const auto zones = readFurnitureZones(support);
        // Unmeasured server samples can contain the last confirmed depths.
        const auto depths = zones ? zones->depths : ForMeFurniturePreview::uniform(meters);
        if (!nextCompression.emplace(id, depths).second)
            return;
    }

    ForMeFurnitureSnapshot::Seats nextSeats;
    const LLSD& seated = result["seated"];
    if (seated.isDefined())
    {
        if (!seated.isArray() || seated.size() > 128)
            return;
        for (auto it = seated.beginArray(); it != seated.endArray(); ++it)
        {
            const LLSD& seat = *it;
            const std::string avatar = seat["avatarId"].asString();
            const std::string part = seat["partId"].asString();
            const std::string linkset = seat["linksetId"].asString();
            if (!seat.isMap() || !ForMeWorldProtocol::uuid(avatar) || !ForMeWorldProtocol::uuid(linkset) ||
                !nextCompression.contains(part))
                return;

            ForMeFurnitureSnapshot::Seat pose{part, linkset, std::nullopt};
            const LLSD& pillow = seat["pillow"];
            if (pillow.isMap())
            {
                const std::string pillowId = pillow["partId"].asString();
                const LLSD& distance = pillow["headOffsetMeters"];
                if (pillowId != part && nextCompression.contains(pillowId) && (distance.isReal() || distance.isInteger()))
                {
                    const double offset = distance.asReal();
                    if (std::isfinite(offset) && offset != 0.)
                        pose.pillow = ForMeFurnitureSnapshot::PillowPose{pillowId, offset};
                }
            }
            if (!nextSeats.emplace(avatar, std::move(pose)).second)
                return;
        }
    }

    // A validated response is a full snapshot of the nearby render set.
    const double sampledAt = furnitureTime(Clock::now());
    ForMeFurnitureSnapshot::replace(furnitureCompression, std::move(nextCompression),
        [sampledAt](const std::string& id, const ForMeFurniturePreview::SurfaceDepths* depths) {
            if (!depths)
            {
                // A missing entry no longer has a trusted support or sitter binding.
                furnitureTransitions.erase(id);
                setVisibleFurnitureCompression(id, {});
                return;
            }

            auto& transition = furnitureTransitions[id];
            transition.retarget(*depths, sampledAt);
            setVisibleFurnitureCompression(id, transition.advance(sampledAt));
        });
    furnitureSeats.swap(nextSeats);
    furnitureExpires = Clock::now() + std::chrono::seconds(5);
}

void updateVisibleFurniture()
{
    const auto binding = regionBinding(furnitureCapability());
    if (furnitureContext.bind(binding))
    {
        clearVisibleFurniture();
        furniturePending = false;
        nextFurniture = {};
    }

    const auto now = Clock::now();
    if (!furnitureCompression.empty() && now >= furnitureExpires)
        clearVisibleFurniture();
    if (!furnitureTransitions.empty() && now >= nextFurnitureVisual)
    {
        nextFurnitureVisual = now + std::chrono::milliseconds(33);
        const double sampledAt = furnitureTime(now);
        for (auto& [id, transition] : furnitureTransitions)
            if (transition.moving())
                setVisibleFurnitureCompression(id, transition.advance(sampledAt));
    }
    if (!binding.valid() || furniturePending || now < nextFurniture)
        return;

    furniturePending = true;
    nextFurniture = now + std::chrono::seconds(1);
    LLCoros::instance().launch("ForMeVisibleFurniture", [binding, token = furnitureContext.token()]() {
        pollVisibleFurniture(binding, token);
    });
}
}
void update()
{
    const auto binding = liveBinding();
    if (context.bind(binding))
    { agent = gAgent.getID(); session = gAgent.getSessionID(); region = gAgent.getRegion() ? gAgent.getRegion()->getRegionID() : LLUUID::null; uri = binding.capability; clearProjection(); }
    updateVisibleFurniture();
    if (!context.matches(context.token(), binding) || pending || editing || Clock::now() < next) return;
    pending = true; next = Clock::now() + std::chrono::seconds(2);
    LLCoros::instance().launch("ForMeWorldEntities", [cap = uri, version = context.token()]() { poll(version, cap); });
}
FurnitureSeatPose furnitureSeatPose(const LLUUID& avatar, const LLUUID& linkset)
{
    const auto* seat = ForMeFurnitureSnapshot::findSeat(furnitureSeats, avatar.asString(), linkset.asString());
    if (!seat)
        return {};
    const auto depths = furnitureCompression.find(seat->part);
    const bool mattress = depths != furnitureCompression.end() && depths->second.middle.has_value();
    if (!seat->pillow)
        return {LLUUID(seat->part), LLUUID::null, 0., mattress};
    return {LLUUID(seat->part), LLUUID(seat->pillow->part), seat->pillow->headOffsetMeters, mattress};
}
LLSD entity(const LLUUID& id)
{
    if (!context.matches(context.token(), liveBinding()) || minimumRevisions.contains(id.asString()) || Clock::now() - fresh > std::chrono::seconds(10)) return LLSD();
    const auto& entities = cache.entities(); auto it = entities.find(id.asString()); return it == entities.end() ? LLSD() : it->second.data;
}
namespace
{
void physicalRequest(const LLUUID& id, LLSD body, bool mutation, EntityCallback done)
{
    const std::string cap = capability();
    if (!context.matches(context.token(), liveBinding()) || editing || (mutation && !ForMeCreatorAccess::allowed())) { LLSD error; error["code"]="unavailable";done(false,error);return; }
    if (mutation) editing = true;
    body["entityId"] = id.asString();
    LLCoros::instance().launch("ForMeWorldPhysicalObject", [id,body,mutation,done,cap,version=context.token()]() {
        auto adapter = std::make_shared<LLCoreHttpUtil::HttpCoroutineAdapter>("ForMeWorldPhysicalObject", LLCore::HttpRequest::DEFAULT_POLICY_ID);
        auto request = std::make_shared<LLCore::HttpRequest>();LLSD result;
        try { result = adapter->postJsonAndSuspend(request,cap,body); } catch (...) { result = LLSD(); }
        if (!context.matches(version, liveBinding())) { LLSD error;error["code"]="session";done(false,error);return; }
        if (mutation) editing = false;
        auto status = LLCoreHttpUtil::HttpCoroutineAdapter::getStatusFromLLSD(result[LLCoreHttpUtil::HttpCoroutineAdapter::HTTP_RESULTS]);
        ForMeWorldProtocol::Entity<LLSD> validated;
        bool success = status && result["entityId"].asString()==id.asString() && validEntity(result,validated);
        if (success && mutation) { if (minimumRevisions.size()>=256) minimumRevisions.clear(); minimumRevisions[id.asString()]=validated.revision; }
        next = Clock::now()+std::chrono::seconds(1);
        done(success,result);
    });
}
}
void readPhysicalObject(const LLUUID& id, EntityCallback done)
{ LLSD request;request["action"]="physics_read";physicalRequest(id,request,false,done); }
namespace
{
void furnitureRequest(const LLUUID& part, LLSD body, EntityCallback done)
{
    const auto binding = regionBinding(furnitureCapability());
    if (!binding.valid() || part.isNull())
    {
        done(false, LLSD());
        return;
    }

    body["partId"] = part.asString();
    LLCoros::instance().launch("ForMeFurnitureSupport", [part, body, binding, done, version = context.token()]() {
        auto adapter = std::make_shared<LLCoreHttpUtil::HttpCoroutineAdapter>("ForMeFurnitureSupport", LLCore::HttpRequest::DEFAULT_POLICY_ID);
        auto request = std::make_shared<LLCore::HttpRequest>();
        LLSD result;
        try { result = adapter->postJsonAndSuspend(request, binding.capability, body); } catch (...) { result = LLSD(); }

        if (version != context.token() || !(binding == regionBinding(furnitureCapability())))
        {
            done(false, LLSD());
            return;
        }

        const auto status = LLCoreHttpUtil::HttpCoroutineAdapter::getStatusFromLLSD(result[LLCoreHttpUtil::HttpCoroutineAdapter::HTTP_RESULTS]);
        const LLSD& support = result["support"];
        const LLSD& compression = support["compressionMeters"];
        const bool validSupport = support.isMap() && support["loadMeasured"].isBoolean() &&
            (compression.isReal() || compression.isInteger()) && std::isfinite(compression.asReal()) &&
            compression.asReal() >= 0;
        const bool success = status && result["partId"].asString() == part.asString() &&
            result["regionId"].asString() == binding.region && result["registered"].isBoolean() &&
            (!result["registered"].asBoolean() || validSupport);
        done(success, result);
    });
}

}

void readFurnitureSupport(const LLUUID& part, EntityCallback done)
{
    furnitureRequest(part, LLSD(), done);
}
void setFurnitureSupport(const LLUUID& part, const std::string& revision, const LLSD& definition, EntityCallback done)
{
    LLSD body;
    body["action"] = definition.isMap() ? "save" : "forget";
    body["expectedRevision"] = revision;
    if (definition.isMap())
        body["definition"] = definition;
    furnitureRequest(part, body, done);
}
void setPhysicsProfile(const LLUUID& id,const std::string& revision,const LLSD& profile,EntityCallback done)
{
    LLSD request;request["action"]="physics_profile";request["expectedRevision"]=revision;request["profile"]=profile;physicalRequest(id,request,true,done);
}
void setMaterial(const LLUUID& id, const LLSD& material, std::function<void(bool,const std::string&)> done)
{
    const LLSD target = entity(id); const std::string cap = capability();
    if (!ForMeCreatorAccess::allowed() || !target.isMap() || !context.matches(context.token(), liveBinding()) || editing) { done(false, "unavailable"); return; }
    editing = true;
    LLCoros::instance().launch("ForMeWorldMaterial", [id, material, done, cap, target, version = context.token()]() {
        auto adapter = std::make_shared<LLCoreHttpUtil::HttpCoroutineAdapter>("ForMeWorldMaterial", LLCore::HttpRequest::DEFAULT_POLICY_ID);
        auto request = std::make_shared<LLCore::HttpRequest>();
        LLSD body; body["action"] = "material"; body["entityId"] = id.asString(); body["expectedRevision"] = target["revision"]; body["material"] = material;
        LLSD result;
        try { result = adapter->postJsonAndSuspend(request, cap, body); } catch (...) { result = LLSD(); }
        if (!context.matches(version, liveBinding())) { done(false, "session"); return; }
        editing = false; next = Clock::now() + std::chrono::seconds(1);
        auto status = LLCoreHttpUtil::HttpCoroutineAdapter::getStatusFromLLSD(result[LLCoreHttpUtil::HttpCoroutineAdapter::HTTP_RESULTS]);
        // The next ordinary poll obtains the changed revision; a mutation response cannot advance the subscription cursor.
        std::uint64_t updatedRevision = 0;
        bool saved = status && result["entityId"].asString() == id.asString() && result["regionId"].asString() == region.asString()
            && result["revision"].isString() && ForMeWorldProtocol::revision(result["revision"].asString(), updatedRevision);
        if (saved) { if (minimumRevisions.size() >= 256) minimumRevisions.clear(); minimumRevisions[id.asString()] = updatedRevision; }
        done(saved, result["code"].asString());
    });
}
}

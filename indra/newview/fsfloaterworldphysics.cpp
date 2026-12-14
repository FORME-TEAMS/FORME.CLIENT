/** Copyright (c) 2026 ForMe.World contributors. LGPL-2.1-or-later. */
#include "llviewerprecompiledheaders.h"
#include "fsfloaterworldphysics.h"
#include "fsworldentities.h"
#include "formeworldphysics.h"
#include "fscreatoraccess.h"
#include "llselectmgr.h"
#include "llbutton.h"
#include "llcombobox.h"
#include "llcheckboxctrl.h"
#include "llspinctrl.h"
#include "lltextbox.h"
#include "llstring.h"
#include "lllineeditor.h"
#include <algorithm>
#include <cmath>
#include <locale>
#include <set>
#include <sstream>
#include "llviewerobject.h"
#include "llviewerobjectlist.h"
#include "llvovolume.h"
#include "rlvhandler.h"

namespace
{
bool supportsMattressProfile(const LLSD& response)
{
    const LLSD& version = response["mattressProfileVersion"];
    return version.isInteger() && version.asInteger() == 1;
}

int furnitureSeatLimit(const LLSD& response)
{
    const LLSD& limit = response["seatBindingLimit"];
    return limit.isInteger() ? std::clamp(limit.asInteger(), 0, ForMeWorldPhysics::MaximumFurnitureSeats) : 0;
}
}

bool FSFloaterWorldPhysics::postBuild()
{
    getChild<LLButton>("refresh")->setClickedCallback([this](LLUICtrl*,const LLSD&) { refresh(); });
    getChild<LLButton>("apply")->setClickedCallback([this](LLUICtrl*,const LLSD&) { apply(); });
    getChild<LLComboBox>("preset")->setCommitCallback([this](LLUICtrl*,const LLSD&) { preset(); });
    getChild<LLButton>("furniture_save")->setClickedCallback([this](LLUICtrl*,const LLSD&) { editFurniture(false); });
    getChild<LLButton>("furniture_forget")->setClickedCallback([this](LLUICtrl*,const LLSD&) { editFurniture(true); });
    getChild<LLComboBox>("support_seat_picker")->setCommitCallback([this](LLUICtrl*, const LLSD&) {
        auto* picker = getChild<LLComboBox>("support_seat_picker");
        const std::string id = picker->getValue().asString();
        LLStringUtil::format_map_t values;
        values["[PART]"] = picker->getSelectedItemLabel();
        picker->selectFirstItem();
        auto* current = LLSelectMgr::getInstance()->getSelection()->getFirstObject();
        const int limit = furnitureSeatLimit(mFurniture);
        if (!ForMeWorldProtocol::uuid(id) || mFurniturePending || limit <= 0 ||
            !current || current->getID() != mFurniturePart || !current->permModify() ||
            !ForMeCreatorAccess::allowed() || gRlvHandler.hasBehaviour(RLV_BHVR_EDIT))
            return;

        auto* input = getChild<LLLineEditor>("support_seats");
        auto* status = getChild<LLTextBox>("furniture_status");
        auto seats = ForMeWorldPhysics::parseFurnitureSeats(input->getText(), mFurniturePart.asString(), limit);
        values["[LIMIT]"] = std::to_string(limit);
        if (!seats)
        {
            status->setText(getString("furniture_invalid_seats", values));
            return;
        }

        using ForMeWorldPhysics::FurnitureSeatChange;
        const auto change = ForMeWorldPhysics::toggleFurnitureSeat(*seats, id, limit);
        if (change == FurnitureSeatChange::Limit)
        {
            status->setText(getString("furniture_seat_limit", values));
            return;
        }
        std::string text;
        for (const auto& seat : *seats)
        {
            if (!text.empty())
                text += ", ";
            text += seat;
        }
        input->setText(text);
        status->setText(getString(change == FurnitureSeatChange::Added ? "furniture_seat_added" : "furniture_seat_removed", values));
    });
    getChild<LLCheckBoxCtrl>("furniture_preview")->setCommitCallback([this](LLUICtrl*,const LLSD&) { updateFurniturePreview(); });
    furnitureControls(false, false);
    return true;
}
void FSFloaterWorldPhysics::onOpen(const LLSD& key) { refresh(); }
void FSFloaterWorldPhysics::onClose(bool app_quitting)
{
    if (!app_quitting)
        resetRegionContext();
    LLFloater::onClose(app_quitting);
}

void FSFloaterWorldPhysics::draw()
{
    if (mFurniturePart.notNull())
    {
        auto* selected = LLSelectMgr::getInstance()->getSelection()->getFirstObject();
        if (!selected || selected->getID() != mFurniturePart || !ForMeCreatorAccess::allowed() ||
            gRlvHandler.hasBehaviour(RLV_BHVR_EDIT))
        {
            clearFurniturePreview();
            mFurniturePart.setNull();
            mFurniture = LLSD();
            getChild<LLCheckBoxCtrl>("furniture_preview")->setValue(false);
            getChild<LLCheckBoxCtrl>("furniture_preview")->setEnabled(false);
            getChild<LLTextBox>("furniture_status")->setText(std::string());
            getChild<LLTextBox>("furniture_zones")->setText(std::string());
            furnitureControls(false, false);
        }
    }
    LLFloater::draw();
}

void FSFloaterWorldPhysics::resetRegionContext()
{
    clearFurniturePreview();
    getChild<LLCheckBoxCtrl>("furniture_preview")->setValue(false);
    getChild<LLCheckBoxCtrl>("furniture_preview")->setEnabled(false);
    ++mRequest; ++mFurnitureRequest; mPending = false; mTarget.setNull(); mEntity = LLSD(); controls(false);
    mFurniturePending = false; mFurniturePart.setNull(); mFurniture = LLSD();
    furnitureControls(false, false);
    getChild<LLTextBox>("entity_id")->setText(std::string()); getChild<LLTextBox>("revision")->setText(std::string());
    getChild<LLTextBox>("furniture_status")->setText(std::string());
    getChild<LLTextBox>("furniture_zones")->setText(std::string());
    getChild<LLTextBox>("status")->setText(getString("select_object"));
}
void FSFloaterWorldPhysics::controls(bool enabled)
{
    for (const char* field : {"density", "friction", "restitution", "gravity"}) getChild<LLSpinCtrl>(field)->setEnabled(enabled);
    for (const char* field : {"mode", "shape", "preset"}) getChild<LLComboBox>(field)->setEnabled(enabled);
    getChild<LLCheckBoxCtrl>("collidable")->setEnabled(enabled);
    getChild<LLButton>("apply")->setEnabled(enabled);
}
void FSFloaterWorldPhysics::populate(const LLSD& entity)
{
    const LLSD& profile = entity["components"]["custom.rigid_profile"]["data"];
    mEntity = entity;
    controls(profile.isMap() && ForMeCreatorAccess::allowed());
    if (!profile.isMap()) { getChild<LLTextBox>("status")->setText(getString("await_entity")); return; }
    getChild<LLTextBox>("entity_id")->setText(entity["entityId"].asString());
    getChild<LLTextBox>("revision")->setText(entity["revision"].asString());
    getChild<LLComboBox>("mode")->setValue(profile["mode"]);
    getChild<LLComboBox>("shape")->setValue(profile["shape"]);
    getChild<LLComboBox>("preset")->setValue("custom");
    getChild<LLSpinCtrl>("density")->setValue(profile["density"]);
    getChild<LLSpinCtrl>("friction")->setValue(profile["friction"]);
    getChild<LLSpinCtrl>("restitution")->setValue(profile["restitution"]);
    getChild<LLSpinCtrl>("gravity")->setValue(profile["gravityModifier"]);
    getChild<LLCheckBoxCtrl>("collidable")->setValue(!profile["phantom"].asBoolean());
}
void FSFloaterWorldPhysics::refresh()
{
    if (mPending || mFurniturePending) return;
    clearFurniturePreview();
    getChild<LLCheckBoxCtrl>("furniture_preview")->setEnabled(false);
    controls(false); mEntity = LLSD(); mTarget.setNull();
    mFurniturePart.setNull(); mFurniture = LLSD(); furnitureControls(false, false);
    const U64 furnitureRequest = ++mFurnitureRequest;
    getChild<LLTextBox>("entity_id")->setText(std::string()); getChild<LLTextBox>("revision")->setText(std::string());
    getChild<LLTextBox>("furniture_status")->setText(std::string());
    getChild<LLTextBox>("furniture_zones")->setText(std::string());
    if (!ForMeCreatorAccess::allowed() || gRlvHandler.hasBehaviour(RLV_BHVR_EDIT)) { closeFloater(); return; }
    LLViewerObject* selected = LLSelectMgr::getInstance()->getSelection()->getFirstObject();
    LLViewerObject* object = selected ? selected->getRootEdit() : nullptr;
    if (!object || object->isAvatar() || object->isAttachment() || !object->permModify())
    { getChild<LLTextBox>("status")->setText(getString("select_object")); return; }
    mTarget = object->getID();
    LLHandle<LLFloater> handle = getHandle(); LLUUID target = mTarget; const U64 request = ++mRequest;
    if (!ForMeWorldEntities::furnitureCapability().empty())
    {
        const LLUUID part = selected->getID();
        getChild<LLTextBox>("furniture_status")->setText(getString("furniture_loading"));
        ForMeWorldEntities::readFurnitureSupport(part, [handle, part, furnitureRequest](bool success, const LLSD& response) {
            auto* self = dynamic_cast<FSFloaterWorldPhysics*>(handle.get());
            if (!self || self->mFurnitureRequest != furnitureRequest) return;
            self->showFurniture(part, success, response);
        });
    }
    if (ForMeWorldEntities::capability().empty())
    {
        getChild<LLTextBox>("status")->setText(getString("await_entity"));
        return;
    }
    mPending = true;
    getChild<LLTextBox>("status")->setText(getString("loading"));
    ForMeWorldEntities::readPhysicalObject(target, [handle,target,request](bool success,const LLSD& entity) {
        auto* self = dynamic_cast<FSFloaterWorldPhysics*>(handle.get()); if (!self || self->mTarget != target || self->mRequest != request) return;
        self->mPending = false;
        if (success) self->populate(entity);
        self->getChild<LLTextBox>("status")->setText(self->getString(success ? "ready" : "failed"));
    });
}
void FSFloaterWorldPhysics::furnitureControls(bool enabled, bool canForget)
{
    for (const char* field : {"support_stiffness", "support_maximum", "support_half_life"})
        getChild<LLLineEditor>(field)->setEnabled(enabled);
    auto* seats = getChild<LLLineEditor>("support_seats");
    seats->setEnabled(enabled && furnitureSeatLimit(mFurniture) > 0);
    auto* seatPicker = getChild<LLComboBox>("support_seat_picker");
    if (mFurniture.isUndefined())
    {
        seats->setText(std::string());
        seatPicker->removeall();
        seatPicker->setLabel(getString("furniture_pick_seat"));
    }
    seatPicker->setEnabled(enabled && furnitureSeatLimit(mFurniture) > 0 && seatPicker->getItemCount() > 1);
    const bool mattress = supportsMattressProfile(mFurniture);
    for (const char* field : {"support_span", "support_pillow_fraction"})
    {
        auto* editor = getChild<LLLineEditor>(field);
        editor->setEnabled(enabled && mattress);
        if (!mattress)
            editor->setText(std::string());
    }
    auto* pillow = getChild<LLComboBox>("support_pillow");
    pillow->setEnabled(enabled && mattress);
    if (!mattress)
    {
        pillow->removeall();
        pillow->setTextEntry(std::string());
    }
    getChild<LLButton>("furniture_save")->setEnabled(enabled);
    getChild<LLButton>("furniture_forget")->setEnabled(enabled && canForget);
}

void FSFloaterWorldPhysics::showFurniture(const LLUUID& part, bool success, const LLSD& response)
{
    auto* line = getChild<LLTextBox>("furniture_status");
    auto* zoneLine = getChild<LLTextBox>("furniture_zones");
    zoneLine->setText(std::string());
    auto* current = LLSelectMgr::getInstance()->getSelection()->getFirstObject();
    mFurniture = LLSD(); mFurniturePart.setNull();
    clearFurniturePreview();
    getChild<LLCheckBoxCtrl>("furniture_preview")->setEnabled(false);
    furnitureControls(false, false);
    if (!current || current->getID() != part)
    {
        line->setText(std::string());
        return;
    }
    if (!success)
    {
        line->setText(getString(response["code"].asString() == "furniture_revision"
            ? "furniture_conflict" : "furniture_unavailable"));
        return;
    }

    mFurniture = response; mFurniturePart = part;
    updateFurniturePreview();
    const LLSD& savedProfile = response["savedProfile"];
    const LLSD& profile = savedProfile["profile"];
    const auto showValue = [this, &profile](const char* field, const char* key, double fallback) {
        double value = profile.has(key) ? profile[key].asReal() : fallback;
        getChild<LLLineEditor>(field)->setText(llformat("%.17g", value));
    };
    showValue("support_stiffness", "stiffnessNewtonsPerMeter", 10000);
    showValue("support_maximum", "maximumCompressionMeters", 0.12);
    showValue("support_half_life", "responseHalfLifeSeconds", 0.25);
    std::string seatText;
    const LLSD& seats = savedProfile["seatPartIds"];
    if (seats.isArray())
    {
        for (auto seat = seats.beginArray(); seat != seats.endArray(); ++seat)
        {
            if (!seatText.empty())
                seatText += ", ";
            seatText += seat->asString();
        }
    }
    getChild<LLLineEditor>("support_seats")->setText(seatText);
    const auto addPartChoices = [this, &part](LLComboBox& selector, const LLSD& candidates) {
        if (!candidates.isArray() || candidates.size() > 64)
            return;

        std::set<std::string> seen;
        for (auto item = candidates.beginArray(); item != candidates.endArray(); ++item)
        {
            const std::string id = (*item)["partId"].asString();
            if (id == part.asString() || !ForMeWorldProtocol::uuid(id) || !seen.insert(id).second)
                continue;
            const std::string name = (*item)["name"].asString();
            LLStringUtil::format_map_t values;
            values["[LINK]"] = std::to_string((*item)["linkNumber"].asInteger());
            values["[NAME]"] = name;
            selector.add(getString(name.empty() ? "furniture_part_unnamed" : "furniture_part_named", values), LLSD(id));
        }
    };
    auto* seatPicker = getChild<LLComboBox>("support_seat_picker");
    seatPicker->add(getString("furniture_pick_seat"), LLSD(std::string()));
    addPartChoices(*seatPicker, response["seatCandidates"]);
    seatPicker->selectFirstItem();
    if (supportsMattressProfile(response))
    {
        getChild<LLLineEditor>("support_span")->setText(llformat("%.17g", savedProfile["seatedLoadSpanMeters"].asReal()));
        const LLSD& pillow = savedProfile["pillow"];
        auto* selector = getChild<LLComboBox>("support_pillow");
        selector->removeall();
        selector->add(getString("furniture_no_pillow"), LLSD(std::string()));
        addPartChoices(*selector, response["pillowCandidates"]);
        const std::string savedPillow = pillow["partId"].asString();
        if (!savedPillow.empty() && !selector->getItemByValue(LLSD(savedPillow)))
            selector->add(savedPillow, LLSD(savedPillow));
        selector->setValue(LLSD(savedPillow));
        getChild<LLLineEditor>("support_pillow_fraction")->setText(
            pillow.isMap() ? llformat("%.17g", pillow["loadFraction"].asReal()) : std::string());
    }
    const LLSD& revision = response["profileRevision"];
    furnitureControls(revision.isString() && ForMeCreatorAccess::allowed(), !revision.asString().empty());

    if (!response["registered"].asBoolean())
        line->setText(getString("furniture_unregistered"));
    else
    {
        const LLSD& support = response["support"];
        LLStringUtil::format_map_t args;
        args["[METERS]"] = llformat("%.4g", support["compressionMeters"].asReal());
        line->setText(getString(support["loadMeasured"].asBoolean()
            ? "furniture_compression" : "furniture_load_unknown", args));
        if (const auto zones = ForMeWorldEntities::readFurnitureZones(support))
        {
            LLStringUtil::format_map_t values;
            const auto& [fl, fr, bl, br] = zones->depths.corners;
            values["[FL]"] = llformat("%.4g", fl);
            values["[FR]"] = llformat("%.4g", fr);
            values["[BL]"] = llformat("%.4g", bl);
            values["[BR]"] = llformat("%.4g", br);
            if (const auto& middle = zones->depths.middle)
            {
                values["[ML]"] = llformat("%.4g", (*middle)[0]);
                values["[MR]"] = llformat("%.4g", (*middle)[1]);
                zoneLine->setText(getString(zones->loadMeasured ? "furniture_mattress" : "furniture_mattress_unknown", values));
            }
            else
                zoneLine->setText(getString(zones->loadMeasured ? "furniture_zones" : "furniture_zones_unknown", values));
        }
    }
}

void FSFloaterWorldPhysics::clearFurniturePreview()
{
    if (mPreviewedPart.isNull())
        return;

    if (auto* volume = dynamic_cast<LLVOVolume*>(gObjectList.findObject(mPreviewedPart)))
        volume->clearFurniturePreview();
    mPreviewedPart.setNull();
}

void FSFloaterWorldPhysics::updateFurniturePreview()
{
    const LLSD& current = mFurniture;
    const LLSD& support = current["support"];
    const LLSD& normal = support["localOutwardNormal"];
    auto* volume = dynamic_cast<LLVOVolume*>(LLSelectMgr::getInstance()->getSelection()->getFirstObject());
    const bool eligible = volume && !volume->isDead() && volume->getID() == mFurniturePart && volume->canPreviewFurniture() &&
        ForMeCreatorAccess::allowed() && !gRlvHandler.hasBehaviour(RLV_BHVR_EDIT) &&
        normal.isMap() && std::abs(normal["x"].asReal()) <= 0.0001 &&
        std::abs(normal["y"].asReal()) <= 0.0001 && std::abs(normal["z"].asReal() - 1.0) <= 0.0001;

    auto* checkbox = getChild<LLCheckBoxCtrl>("furniture_preview");
    checkbox->setEnabled(eligible);
    if (!eligible || !checkbox->getValue().asBoolean())
    {
        clearFurniturePreview();
        return;
    }

    mPreviewedPart = mFurniturePart;
    const auto zones = ForMeWorldEntities::readFurnitureZones(support);
    volume->setFurniturePreview(zones ? zones->depths :
        ForMeFurniturePreview::uniform(support["compressionMeters"].asReal()));
}

void FSFloaterWorldPhysics::editFurniture(bool forget)
{
    if (mFurniturePending || mFurniturePart.isNull() || !mFurniture["profileRevision"].isString() ||
        !ForMeCreatorAccess::allowed() || gRlvHandler.hasBehaviour(RLV_BHVR_EDIT))
        return;
    auto* selected = LLSelectMgr::getInstance()->getSelection()->getFirstObject();
    if (!selected || selected->getID() != mFurniturePart || !selected->permModify())
    {
        refresh();
        return;
    }

    auto* line = getChild<LLTextBox>("furniture_status");
    LLSD definition;
    if (!forget)
    {
        const auto readNumber = [this](const char* field, double& value) {
            std::istringstream input(getChild<LLLineEditor>(field)->getText());
            input.imbue(std::locale::classic());
            return (input >> value) && (input >> std::ws).eof() && std::isfinite(value);
        };
        double stiffness, maximum, halfLife;
        if (!readNumber("support_stiffness", stiffness) || stiffness <= 0 ||
            !readNumber("support_maximum", maximum) || maximum < 0 ||
            !readNumber("support_half_life", halfLife) || halfLife <= 0)
        {
            line->setText(getString("furniture_invalid"));
            return;
        }

        definition["profile"]["stiffnessNewtonsPerMeter"] = stiffness;
        definition["profile"]["maximumCompressionMeters"] = maximum;
        definition["profile"]["responseHalfLifeSeconds"] = halfLife;
        if (const int limit = furnitureSeatLimit(mFurniture); limit > 0)
        {
            const auto seats = ForMeWorldPhysics::parseFurnitureSeats(
                getChild<LLLineEditor>("support_seats")->getText(), mFurniturePart.asString(), limit);
            if (!seats)
            {
                LLStringUtil::format_map_t values;
                values["[LIMIT]"] = std::to_string(limit);
                line->setText(getString("furniture_invalid_seats", values));
                return;
            }

            LLSD bindings = LLSD::emptyArray();
            for (const auto& seat : *seats)
                bindings.append(seat);
            definition["seatPartIds"] = bindings;
        }
        if (supportsMattressProfile(mFurniture))
        {
            double span = 0.;
            if (!readNumber("support_span", span) || span < 0.)
            {
                line->setText(getString("furniture_invalid_span"));
                return;
            }

            const auto part = ForMeWorldPhysics::parseFurnitureSeats(
                getChild<LLComboBox>("support_pillow")->getValue().asString(), mFurniturePart.asString(), 1);
            if (!part)
            {
                line->setText(getString("furniture_invalid_pillow_id"));
                return;
            }

            double fraction = 0.;
            if (!part->empty() && (!(span > 0.) ||
                !readNumber("support_pillow_fraction", fraction) || !(fraction > 0. && fraction < 1.)))
            {
                line->setText(getString("furniture_invalid_pillow_load"));
                return;
            }

            definition["seatedLoadSpanMeters"] = span;
            definition["pillow"]["partId"] = part->empty() ? LLUUID::null.asString() : part->front();
            definition["pillow"]["loadFraction"] = fraction;
        }
        const LLSD& normal = mFurniture["savedProfile"]["localOutwardNormal"];
        if (normal.isMap())
            definition["localOutwardNormal"] = normal;
        else
        {
            definition["localOutwardNormal"]["x"] = 0.0;
            definition["localOutwardNormal"]["y"] = 0.0;
            definition["localOutwardNormal"]["z"] = 1.0;
        }
    }

    mFurniturePending = true;
    furnitureControls(false, false);
    line->setText(getString("saving"));
    const auto handle = getHandle();
    const LLUUID part = mFurniturePart;
    const U64 request = ++mFurnitureRequest;
    ForMeWorldEntities::setFurnitureSupport(part, mFurniture["profileRevision"].asString(), definition,
        [handle, part, request](bool success, const LLSD& response) {
            auto* self = dynamic_cast<FSFloaterWorldPhysics*>(handle.get());
            if (!self || self->mFurnitureRequest != request) return;
            self->mFurniturePending = false;
            const std::string code = response["code"].asString();
            const char* rejection = code == "furniture_seats" ? "furniture_seats_rejected" :
                code == "furniture_mattress" ? "furniture_mattress_rejected" :
                code == "furniture_pillow" ? "furniture_pillow_rejected" : nullptr;
            if (!success && rejection && self->mFurniturePart == part)
            {
                auto* selected = LLSelectMgr::getInstance()->getSelection()->getFirstObject();
                if (selected && selected->getID() == part && selected->permModify() &&
                    ForMeCreatorAccess::allowed() && !gRlvHandler.hasBehaviour(RLV_BHVR_EDIT))
                {
                    self->furnitureControls(true, !self->mFurniture["profileRevision"].asString().empty());
                    self->getChild<LLTextBox>("furniture_status")->setText(self->getString(rejection));
                    return;
                }
            }
            self->showFurniture(part, success, response);
        });
}

void FSFloaterWorldPhysics::preset()
{
    const std::string id = getChild<LLComboBox>("preset")->getValue().asString();
    const auto* material=ForMeWorldPhysics::preset(id);if(!material)return;
    getChild<LLSpinCtrl>("density")->setValue(material->density);getChild<LLSpinCtrl>("friction")->setValue(material->friction);getChild<LLSpinCtrl>("restitution")->setValue(material->restitution);
}
void FSFloaterWorldPhysics::apply()
{
    if (mPending || mTarget.isNull() || !mEntity.isMap() || !ForMeCreatorAccess::allowed() || gRlvHandler.hasBehaviour(RLV_BHVR_EDIT)) return;
    LLViewerObject* selected = LLSelectMgr::getInstance()->getSelection()->getFirstObject();
    LLViewerObject* object = selected ? selected->getRootEdit() : nullptr;
    if (!object || object->getID() != mTarget || !object->permModify()) { refresh(); return; }
    LLSD profile;
    profile["mode"] = getChild<LLComboBox>("mode")->getValue();
    profile["shape"] = getChild<LLComboBox>("shape")->getValue();
    profile["density"] = getChild<LLSpinCtrl>("density")->getValue().asReal();
    profile["friction"] = getChild<LLSpinCtrl>("friction")->getValue().asReal();
    profile["restitution"] = getChild<LLSpinCtrl>("restitution")->getValue().asReal();
    profile["gravityModifier"] = getChild<LLSpinCtrl>("gravity")->getValue().asReal();
    profile["phantom"] = !getChild<LLCheckBoxCtrl>("collidable")->getValue().asBoolean();
    const std::string mode=profile["mode"].asString(),shape=profile["shape"].asString();
    const ForMeWorldPhysics::Profile validated{mode,shape,profile["density"].asReal(),profile["friction"].asReal(),profile["restitution"].asReal(),profile["gravityModifier"].asReal(),profile["phantom"].asBoolean()};
    if(!validated.valid()){getChild<LLTextBox>("status")->setText(getString("failed"));return;}
    mPending = true; controls(false);getChild<LLTextBox>("status")->setText(getString("saving"));
    LLHandle<LLFloater> handle = getHandle(); LLUUID target = mTarget; const U64 request = ++mRequest;
    ForMeWorldEntities::setPhysicsProfile(target,mEntity["revision"].asString(),profile,[handle,target,request](bool success,const LLSD& response) {
        auto* self = dynamic_cast<FSFloaterWorldPhysics*>(handle.get()); if (!self || self->mTarget != target || self->mRequest != request) return;
        self->mPending = false;
        if (success) self->populate(response);
        const std::string code = response["code"].asString();
        const char* message = success ? "saved" : code == "revision_conflict" ? "conflict" : code == "physics_limits" ? "limits"
            : code == "physics_backend" || code == "physics_unavailable" || code == "physics_rejected" ? "unsupported"
            : code == "temporary_object" ? "temporary" : code == "volume_detect" ? "volume" : "failed";
        self->getChild<LLTextBox>("status")->setText(self->getString(message));
    });
}

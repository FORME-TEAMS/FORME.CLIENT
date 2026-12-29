/** Copyright (C) 2026, ForMe.World contributors.
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */
#include "llviewerprecompiledheaders.h"
#include "fsforme_fittingroom.h"
#include "formehudlayout.h"
#include "llagent.h"
#include "llapp.h"
#include "llappearancemgr.h"
#include "lldynamictexture.h"
#include "llviewercamera.h"
#include "llvoavatar.h"
#include "llvoavatarself.h"
#include "llfocusmgr.h"
#include "llrender.h"
#include "pipeline.h"
#include "llbutton.h"
#include "llcombobox.h"
#include "llfloaterreg.h"
#include "llfloatersnapshot.h"
#include "llimagepng.h"
#include "llviewerwindow.h"
#include "llviewertexture.h"
#include "llfile.h"
#include "lldate.h"
#include "lldir.h"
#include "llsdserialize.h"
#include <sstream>
#include <cstdio>
#include <cerrno>

#include "llinventorymodel.h"
#include "llinventoryfunctions.h"
#include "llinventorytype.h"
#include "llwearabletype.h"
#include "lllineeditor.h"
#include "llpanel.h"
#include "lltextbox.h"
#include "llthumbnailctrl.h"
#include "llinventoryicon.h"
#include "llviewerinventory.h"
#include "llstring.h"
#include <set>
#include <algorithm>
class FSForMeAvatarPreview final : public LLViewerDynamicTexture
{
public:
    explicit FSForMeAvatarPreview(const FSForMeFittingRoom& owner)
        : LLViewerDynamicTexture(512, 307, 3, ORDER_MIDDLE, false), mOwner(owner)
    {
    }

    ~FSForMeAvatarPreview() override = default;

    bool needsRender() override
    {
        return ForMeHUD::avatarPreviewShouldRender(mActive, mOwner.isInVisibleChain(), mOwner.isMinimized(),
            mOwner.mLookbookPreviewMode, mOwner.mLookbookCompareMode, mOwner.mLookbookFullscreenMode,
            mCaptureRequested);
    }
    void setPreviewActive(bool active) { mActive = active; }
    void setYaw(F32 yaw) { mYaw = yaw; }
    void rotate(F32 delta) { mYaw += delta; }
    void tilt(F32 delta) { mElevation = llclamp(mElevation + delta, -0.35f, 0.65f); }
    void adjustDistance(F32 delta) { mDistance = llclamp(mDistance + delta, 1.8f, 7.0f); }
    void resetView() { mYaw = 0.f; mDistance = 2.7f; mElevation = 0.18f; }
    void requestCapture() { mCaptureRequested = true; }
    F32 getYaw() const { return mYaw; }
    F32 getDistance() const { return mDistance; }
    F32 getElevation() const { return mElevation; }
    LLPointer<LLImageRaw> takeCapturedImage()
    {
        LLPointer<LLImageRaw> image = mCapturedImage;
        mCapturedImage = nullptr;
        return image;
    }

    bool render() override
    {
        LLVOAvatar* avatar = gAgentAvatarp;
        if (!needsRender() || !avatar || avatar->isDead() || avatar->mDrawable.isNull())
            return false;

        LLViewerCamera* camera = LLViewerCamera::getInstance();
        camera->setAspect(static_cast<F32>(getWidth()) / static_cast<F32>(getHeight()));
        camera->setViewNoBroadcast(0.78539816f); // 45-degree preview FOV keeps the full avatar legible.

        const LLVector3 focus = avatar->getPositionAgent() + LLVector3(0.f, 0.f, 1.0f);
        const LLQuaternion orbit = avatar->getRotation() * LLQuaternion(mYaw, LLVector3::z_axis);
        const LLVector3 offset = LLVector3(-mDistance, 0.f, mDistance * mElevation) * orbit;
        camera->setOriginAndLookAt(focus + offset, LLVector3::z_axis, focus);
        camera->setPerspective(false, 0, 0, getWidth(), getHeight(), false, 0.1f, 64.f);

        glClearColor(0.035f, 0.025f, 0.05f, 1.f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        LLGLSUIDefault state;
        LLGLDepthTest depth(GL_TRUE);
        LLGLEnable cull(GL_CULL_FACE);
        // Use the viewer's dedicated avatar-preview pipeline. It marks the
        // avatar and its attachment bridges visible, hides unrelated world
        // geometry, and renders attached objects supported by the preview into the currently bound
        // dynamic-texture target. The dynamic-texture lifecycle restores the
        // world camera and viewport after this call.
        gPipeline.generateImpostor(avatar, true, false);
        gGL.flush();

        // Capture the exact framebuffer used by the isolated ForMe preview.
        // This runs inside the dynamic-texture render target, before it is unbound.
        if (mCaptureRequested)
        {
            LLPointer<LLImageRaw> image = new LLImageRaw(getWidth(), getHeight(), 4);
            GLint previous_pack_alignment = 4;
            glGetIntegerv(GL_PACK_ALIGNMENT, &previous_pack_alignment);
            glPixelStorei(GL_PACK_ALIGNMENT, 1);
            glReadPixels(0, 0, getWidth(), getHeight(), GL_RGBA, GL_UNSIGNED_BYTE, image->getData());
            glPixelStorei(GL_PACK_ALIGNMENT, previous_pack_alignment);
            image->verticalFlip();
            mCapturedImage = image;
            mCaptureRequested = false;
        }
        return true;
    }

private:
    // The owning floater deletes this dynamic texture before its own base is destroyed.
    const FSForMeFittingRoom& mOwner;
    bool mActive = false;
    bool mCaptureRequested = false;
    LLPointer<LLImageRaw> mCapturedImage;
    F32 mYaw = 0.f;
    F32 mDistance = 2.7f;
    F32 mElevation = 0.18f;
};

namespace
{
constexpr S32 WORN_ITEM_SLOTS = 16;
constexpr S32 LOOKBOOK_THUMBNAIL_SLOTS = 4;

LLUUID findMyOutfits()
{
    if (!gInventory.isInventoryUsable()) return LLUUID::null;
    const LLUUID id = gInventory.findExistingCategoryUUIDForTypeInRoot(
        LLFolderType::FT_MY_OUTFITS, gInventory.getRootFolderID());
    const auto* folder = gInventory.getCategory(id);
    return folder && folder->getOwnerID() == gAgent.getID() ? id : LLUUID::null;
}

LLViewerInventoryCategory* findSavedOutfit(const LLUUID& outfit_id)
{
    const LLUUID outfits_root = findMyOutfits();
    auto* outfit = gInventory.getCategory(outfit_id);
    if (outfits_root.isNull() || !outfit || outfit->getParentUUID() != outfits_root
        || outfit->getOwnerID() != gAgent.getID()) return nullptr;
    return outfit;
}

bool isSavedOutfitComplete(const LLUUID& outfit_id)
{
    std::vector<LLUUID> pending{outfit_id};
    std::set<LLUUID> visited;
    while (!pending.empty())
    {
        const LLUUID id = pending.back();
        pending.pop_back();
        if (!visited.insert(id).second || !gInventory.isCategoryComplete(id)) return false;

        LLInventoryModel::cat_array_t* categories = nullptr;
        LLInventoryModel::item_array_t* items = nullptr;
        gInventory.getDirectDescendentsOf(id, categories, items);
        if (!categories || !items) return false;

        for (const auto& item : *items)
        {
            if (item.isNull() || !item->isFinished()) return false;
            if (item->getActualType() != LLAssetType::AT_LINK) continue;
            const auto* linked = item->getLinkedItem();
            if (!linked || !linked->isFinished()) return false;
        }
        for (const auto& category : *categories)
        {
            if (category.isNull()) return false;
            pending.push_back(category->getUUID());
        }
    }
    return true;
}

std::string formeLookbookDirectory()
{
    return gDirUtilp->getOSUserAppDir() + gDirUtilp->getDirDelimiter() + "ForMeLookbook";
}

std::string formeLookbookMetadataPath()
{
    return formeLookbookDirectory() + gDirUtilp->getDirDelimiter() + "lookbook.xml";
}

bool readFormeLookbook(LLSD& entries)
{
    entries = LLSD::emptyArray();
    const std::string path = formeLookbookMetadataPath();
    llstat info;
    if (LLFile::stat(path, &info) != 0)
    {
        if (errno == ENOENT) return true;
        LL_WARNS("ForMeLookbook") << "Cannot inspect lookbook metadata; refusing to overwrite it." << LL_ENDL;
        return false;
    }
    const std::string contents = LLFile::getContents(path);
    std::istringstream input(contents);
    LLSD parsed;
    if (!contents.empty() && LLSDSerialize::fromXML(parsed, input) > 0 && parsed.isArray())
    {
        entries = parsed;
        return true;
    }
    LL_WARNS("ForMeLookbook") << "Cannot read lookbook metadata; refusing to overwrite it." << LL_ENDL;
    return false;
}

LLSD loadFormeLookbook()
{
    LLSD entries;
    readFormeLookbook(entries);
    return entries;
}

bool saveFormeLookbook(const LLSD& entries)
{
    // Never replace an unreadable or malformed existing catalogue.
    LLSD existing;
    if (!readFormeLookbook(existing) || LLFile::mkdir(formeLookbookDirectory()) != 0) return false;
    std::ostringstream output;
    if (LLSDSerialize::toPrettyXML(entries, output) <= 0) return false;
    const std::string serialized = output.str();
    LLUUID temporary_id;
    temporary_id.generate();
    const std::string target = formeLookbookMetadataPath();
    const std::string temporary = target + "." + temporary_id.asString() + ".tmp";
    LLFILE* file = LLFile::fopen(temporary, "wb");
    if (!file) return false;
    const size_t written = fwrite(serialized.data(), 1, serialized.size(), file);
    const bool flushed = fflush(file) == 0;
    const bool closed = LLFile::close(file) == 0;
    if (written != serialized.size() || !flushed || !closed || LLFile::rename(temporary, target) != 0)
    {
        LLFile::remove(temporary);
        return false;
    }
    return true;
}

std::string fittingItemType(const LLViewerInventoryItem* item)
{
    if (!item) return "Предмет";
    if (item->getType() == LLAssetType::AT_CLOTHING)
    {
        switch (item->getWearableType())
        {
            case LLWearableType::WT_SHIRT: return "Верхняя одежда";
            case LLWearableType::WT_PANTS: return "Брюки";
            case LLWearableType::WT_SHOES: return "Обувь";
            case LLWearableType::WT_SOCKS: return "Носки";
            case LLWearableType::WT_JACKET: return "Куртка";
            case LLWearableType::WT_GLOVES: return "Перчатки";
            case LLWearableType::WT_UNDERSHIRT: return "Нижний слой";
            case LLWearableType::WT_UNDERPANTS: return "Нижнее бельё";
            case LLWearableType::WT_SKIRT: return "Юбка";
            case LLWearableType::WT_ALPHA: return "Alpha / скрывающий слой";
            case LLWearableType::WT_TATTOO: return "Татуировка";
            case LLWearableType::WT_PHYSICS: return "Физика";
            case LLWearableType::WT_UNIVERSAL: return "Универсальная одежда";
            default: return "Одежда";
        }
    }
    if (item->getType() == LLAssetType::AT_BODYPART)
    {
        switch (item->getWearableType())
        {
            case LLWearableType::WT_SHAPE: return "Форма тела";
            case LLWearableType::WT_SKIN: return "Кожа";
            case LLWearableType::WT_HAIR: return "Волосы";
            case LLWearableType::WT_EYES: return "Глаза";
            default: return "Часть тела";
        }
    }
    if (item->getType() == LLAssetType::AT_OBJECT) return "Аксессуар / объект";
    return "Другой предмет";
}
}
FSForMeFittingRoom::FSForMeFittingRoom(const LLSD& key) : LLFloater(key) {}
FSForMeFittingRoom::~FSForMeFittingRoom() { gInventory.removeObserver(this); delete mAvatarPreview; }
bool FSForMeFittingRoom::postBuild()
{
    gInventory.addObserver(this);
    mAvatarPreview = new FSForMeAvatarPreview(*this);
    for (const auto& category : {std::make_pair("worn_filter_all", "all"),
                                 std::make_pair("worn_filter_clothing", "clothing"),
                                 std::make_pair("worn_filter_shape", "shape"),
                                 std::make_pair("worn_filter_skin", "skin"),
                                 std::make_pair("worn_filter_hair", "hair"),
                                 std::make_pair("worn_filter_eyes", "eyes"),
                                 std::make_pair("worn_filter_accessories", "accessories")})
        getChild<LLButton>(category.first)->setClickedCallback([this, value = std::string(category.second)](LLUICtrl*, const LLSD&) {
            setCategory(value);
        });
    getChild<LLButton>("fitting_refresh")->setClickedCallback([this](LLUICtrl*, const LLSD&) { mDirty = true; });
    getChild<LLLineEditor>("saved_outfit_filter")->setKeystrokeCallback(
        [this](LLLineEditor*, void*) { mDirty = true; }, nullptr);
    getChild<LLButton>("saved_outfit_filter_clear")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        getChild<LLLineEditor>("saved_outfit_filter")->setText(std::string());
        mDirty = true;
    });
    getChild<LLButton>("worn_page_previous")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        if (mWornPage > 0) { --mWornPage; mDirty = true; }
    });
    getChild<LLButton>("worn_page_next")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        const S32 page_count = (static_cast<S32>(mWornItems.size()) + WORN_ITEM_SLOTS - 1) / WORN_ITEM_SLOTS;
        if (mWornPage + 1 < page_count) { ++mWornPage; mDirty = true; }
    });
    getChild<LLButton>("fitting_camera_front")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        setCameraPreset(3.14159265f);
    });
    getChild<LLButton>("fitting_camera_rear")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        setCameraPreset(0.f);
    });
    getChild<LLButton>("fitting_camera_three_quarter")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        setCameraPreset(0.78539816f);
    });
    getChild<LLButton>("fitting_camera_reset")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        if (mAvatarPreview) mAvatarPreview->resetView();
    });
    getChild<LLButton>("fitting_camera_zoom_out")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        adjustCameraZoom(0.35f);
    });
    getChild<LLButton>("fitting_camera_zoom_in")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        adjustCameraZoom(-0.35f);
    });
    getChild<LLButton>("fitting_camera_rotate_left")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        if (mAvatarPreview) mAvatarPreview->rotate(-0.26179939f);
    });
    getChild<LLButton>("fitting_camera_rotate_right")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        if (mAvatarPreview) mAvatarPreview->rotate(0.26179939f);
    });
    for (S32 i = 0; i < LOOKBOOK_THUMBNAIL_SLOTS; ++i)
        getChild<LLButton>("lookbook_thumb_" + std::to_string(i))->setClickedCallback([this, i](LLUICtrl*, const LLSD&) {
            if (i >= static_cast<S32>(mLookbookIds.size()) || mLookbookIds[i].empty()) return;
            selectLookbookPhoto(mLookbookIds[i]);
        });
    getChild<LLButton>("lookbook_prev")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        if (mLookbookPage > 0) { --mLookbookPage; rebuildLookbook(); }
    });
    getChild<LLButton>("lookbook_next")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        const S32 pages = ForMeHUD::lookbookPageCount(
            static_cast<S32>(mFilteredLookbookEntries.size()), LOOKBOOK_THUMBNAIL_SLOTS);
        if (mLookbookPage + 1 < pages) { ++mLookbookPage; rebuildLookbook(); }
    });
    getChild<LLButton>("lookbook_view_avatar")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        mLookbookPreviewMode = false;
        mLookbookCompareMode = false;
    });
    LLComboBox* photo_category = getChild<LLComboBox>("lookbook_category");
    for (const auto& category : {std::make_pair("Everyday", "Everyday"),
                                 std::make_pair("Casual", "Casual"),
                                 std::make_pair("Formal", "Formal"),
                                 std::make_pair("Party", "Party"),
                                 std::make_pair("Fantasy", "Fantasy")})
        photo_category->add(category.first, LLSD(category.second));
    photo_category->setValue(LLSD("Everyday"));
    LLComboBox* photo_filter = getChild<LLComboBox>("lookbook_filter_category");
    photo_filter->add("Все категории", LLSD("all"));
    for (const auto& category : {std::make_pair("Everyday", "Everyday"),
                                 std::make_pair("Casual", "Casual"),
                                 std::make_pair("Formal", "Formal"),
                                 std::make_pair("Party", "Party"),
                                 std::make_pair("Fantasy", "Fantasy")})
        photo_filter->add(category.first, LLSD(category.second));
    photo_filter->setValue(LLSD("all"));
    photo_filter->setCommitCallback([this](LLUICtrl*, const LLSD&) {
        mLookbookFilterCategory = getChild<LLComboBox>("lookbook_filter_category")->getValue().asString();
        mLookbookPage = 0;
        rebuildLookbook();
    });
    getChild<LLComboBox>("lookbook_filter_day")->setCommitCallback([this](LLUICtrl*, const LLSD&) {
        mLookbookFilterDay = getChild<LLComboBox>("lookbook_filter_day")->getValue().asString();
        mLookbookPage = 0;
        rebuildLookbook();

    });
    getChild<LLButton>("lookbook_fullscreen")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        setLookbookFullscreenMode(!mLookbookFullscreenMode);
    });
    getChild<LLButton>("lookbook_sort_order")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        mLookbookOldestFirst = !mLookbookOldestFirst;
        getChild<LLButton>("lookbook_sort_order")->setLabel(
            mLookbookOldestFirst ? "Сначала новые" : "Сначала старые");
        mLookbookPage = 0;
        rebuildLookbook();
    });
    getChild<LLButton>("lookbook_favorites_only")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        mLookbookFavoritesOnly = !mLookbookFavoritesOnly;
        mLookbookPage = 0;
        getChild<LLButton>("lookbook_favorites_only")->setLabel(
            mLookbookFavoritesOnly ? "★ Избранное" : "☆ Все фото");
        rebuildLookbook();
    });
    getChild<LLButton>("lookbook_wear_outfit")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        if (mSelectedLookbookId.empty()) return;
        const LLSD entries = loadFormeLookbook();
        for (LLSD::array_const_iterator it = entries.beginArray(); it != entries.endArray(); ++it)
        {
            if ((*it)["id"].asString() != mSelectedLookbookId) continue;
            LLUUID outfit_id;
            outfit_id.set((*it)["outfit_id"].asString());
            wearSavedOutfit(outfit_id);
            return;
        }
    });
    getChild<LLButton>("lookbook_toggle_favorite")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        if (mSelectedLookbookId.empty()) return;
        LLSD entries = loadFormeLookbook();
        for (LLSD::array_iterator it = entries.beginArray(); it != entries.endArray(); ++it)
        {
            if ((*it)["id"].asString() != mSelectedLookbookId) continue;
            (*it)["favorite"] = !(*it)["favorite"].asBoolean();
            if (saveFormeLookbook(entries))
            {
                getChild<LLButton>("lookbook_toggle_favorite")->setLabel(
                    (*it)["favorite"].asBoolean() ? "★ В избранном" : "☆ В избранное");
                rebuildLookbook();
            }
            else getChild<LLTextBox>("fitting_status")->setText(std::string("Не удалось сохранить избранное."));
            return;
        }
    });
    getChild<LLButton>("lookbook_save_metadata")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        saveSelectedLookbookMetadata();
    });
    getChild<LLButton>("lookbook_compare_a")->setClickedCallback([this](LLUICtrl* ctrl, const LLSD&) {
        LLButton* button = getChild<LLButton>("lookbook_compare_a");
        if (ctrl == button && button->isInVisibleChain() && button->isInEnabledChain() && !mLookbookFullscreenMode)
            assignLookbookCompareSlot(true);
    });
    getChild<LLButton>("lookbook_compare_b")->setClickedCallback([this](LLUICtrl* ctrl, const LLSD&) {
        LLButton* button = getChild<LLButton>("lookbook_compare_b");
        if (ctrl == button && button->isInVisibleChain() && button->isInEnabledChain() && !mLookbookFullscreenMode)
            assignLookbookCompareSlot(false);
    });
    getChild<LLButton>("lookbook_compare")->setClickedCallback([this](LLUICtrl* ctrl, const LLSD&) {
        LLButton* button = getChild<LLButton>("lookbook_compare");
        if (ctrl != button || !button->isInVisibleChain() || !button->isInEnabledChain() || mLookbookFullscreenMode) return;
        if (!lookbookCompareReady())
        {
            syncLookbookCompareControls();
            getChild<LLTextBox>("fitting_status")->setText(std::string("Выберите два доступных разных снимка: назначьте A и B."));
            return;
        }
        mLookbookPreviewMode = false;
        mLookbookCompareMode = true;
        getChild<LLTextBox>("fitting_status")->setText(std::string("Сравнение фотографий A / B."));
    });
    getChild<LLButton>("lookbook_delete")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        if (mSelectedLookbookId.empty()) return;
        const std::string selected_id = mSelectedLookbookId;
        const LLSD entries = loadFormeLookbook();
        LLSD updated = LLSD::emptyArray();
        std::vector<std::string> files_to_remove;
        for (LLSD::array_const_iterator it = entries.beginArray(); it != entries.endArray(); ++it)
        {
            if ((*it)["id"].asString() == selected_id)
                files_to_remove.push_back((*it)["file"].asString());
            else updated.append(*it);
        }
        if (!files_to_remove.empty() && saveFormeLookbook(updated))
        {
            bool photo_retained = false;
            const std::string expected_path = formeLookbookDirectory() + gDirUtilp->getDirDelimiter() + selected_id + ".png";
            for (const auto& path : files_to_remove)
            {
                bool referenced = false;
                for (LLSD::array_const_iterator it = updated.beginArray(); it != updated.endArray(); ++it)
                    if ((*it)["file"].asString() == path) { referenced = true; break; }
                // Metadata is local user data, so never trust it to name an arbitrary file for deletion.
                if (!LLUUID::validate(selected_id) || path != expected_path || referenced)
                {
                    photo_retained = true;
                    LL_WARNS("ForMeLookbook") << "Retained photo with unrecognized or shared path: " << path << LL_ENDL;
                }
                else if (LLFile::remove(path) != 0)
                {
                    photo_retained = true;
                    LL_WARNS("ForMeLookbook") << "Could not remove photo after updating catalogue: " << path << LL_ENDL;
                }
            }
            mSelectedLookbookId.clear();
            mLookbookPreviewTexture = nullptr;
            mLookbookPreviewMode = false;
            getChild<LLButton>("lookbook_fullscreen")->setEnabled(false);
            getChild<LLTextBox>("lookbook_history_date")->setText(std::string("Дата снимка: —"));
            mLookbookCompareMode = false;
            if (mLookbookCompareAId == selected_id) { mLookbookCompareAId.clear(); mLookbookCompareATexture = nullptr; }
            if (mLookbookCompareBId == selected_id) { mLookbookCompareBId.clear(); mLookbookCompareBTexture = nullptr; }
            getChild<LLButton>("lookbook_save_metadata")->setEnabled(false);
            getChild<LLButton>("lookbook_compare_a")->setEnabled(false);
            getChild<LLButton>("lookbook_compare_b")->setEnabled(false);
            rebuildLookbook();
            getChild<LLTextBox>("fitting_status")->setText(std::string(photo_retained
                ? "Запись удалена из Lookbook; файл фотографии сохранён."
                : "Фотография удалена из ForMe Lookbook."));
        }
        else getChild<LLTextBox>("fitting_status")->setText(std::string("Не удалось удалить фотографию или обновить каталог."));
    });
    getChild<LLButton>("fitting_capture_preview")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        if (!mAvatarPreview || !gAgentAvatarp || gAgentAvatarp->isDead() || gAgentAvatarp->mDrawable.isNull())
        {
            getChild<LLTextBox>("fitting_status")->setText(std::string("Невозможно снять preview: аватар ещё не готов."));
            return;
        }
        mAvatarPreview->requestCapture();
        getChild<LLTextBox>("fitting_status")->setText(std::string("Подготовка снимка 3D-примерочной…"));
    });
    getChild<LLButton>("fitting_open_photo_studio")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        LLFloaterSnapshot* snapshot = LLFloaterReg::getTypedInstance<LLFloaterSnapshot>("snapshot");
        if (snapshot)
        {
            getChild<LLTextBox>("fitting_status")->setText(
                std::string("Открыта штатная фотостудия ForMe.World для дополнительных снимков сцены viewer. Для изолированного аватара используйте кнопку захвата preview."));
        }
    });
    getChild<LLButton>("fitting_open_inventory")->setClickedCallback([](LLUICtrl*, const LLSD&) {
        LLFloaterReg::showInstance("forme_inventory");
    });
    getChild<LLButton>("fitting_save_outfit")->setClickedCallback([this](LLUICtrl*, const LLSD&) { saveOutfit(); });
    getChild<LLButton>("fitting_compare_outfits")->setClickedCallback([this](LLUICtrl*, const LLSD&) { compareOutfits(); });
    getChild<LLComboBox>("compare_outfit_a")->setCommitCallback([this](LLUICtrl*, const LLSD&) { compareOutfits(); });
    getChild<LLComboBox>("compare_outfit_b")->setCommitCallback([this](LLUICtrl*, const LLSD&) { compareOutfits(); });
    getChild<LLButton>("fitting_move_saved_to_trash")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        const LLUUID outfit_id = getChild<LLComboBox>("saved_outfits")->getSelectedValue().asUUID();
        if (!findSavedOutfit(outfit_id))
        {
            getChild<LLTextBox>("fitting_status")->setText(std::string("Выбранный образ больше не находится в папке «Мои образы»."));
            mDirty = true;
            return;
        }
        if (!get_is_category_removable(&gInventory, outfit_id))
        {
            getChild<LLTextBox>("fitting_status")->setText(std::string("Этот образ нельзя переместить в Корзину."));
            return;
        }
        gInventory.removeCategory(outfit_id); // Moves the outfit to Trash; it is recoverable.
        getChild<LLTextBox>("fitting_status")->setText(std::string("Образ перемещён в Корзину. Его можно восстановить из инвентаря."));
        mDirty = true;
    });
    getChild<LLButton>("fitting_wear_saved")->setClickedCallback([this](LLUICtrl*, const LLSD&) {
        wearSavedOutfit(getChild<LLComboBox>("saved_outfits")->getSelectedValue().asUUID());
    });
    for (S32 i = 0; i < WORN_ITEM_SLOTS; ++i)
        getChild<LLButton>("worn_remove_" + std::to_string(i))->setClickedCallback([this, i](LLUICtrl*, const LLSD&) {
            removeWornItem(i);
        });
    rebuildLookbook();
    return true;
}
void FSForMeFittingRoom::onOpen(const LLSD&)
{
    if (mAvatarPreview) mAvatarPreview->setPreviewActive(true);
    mDirty = true;
}
void FSForMeFittingRoom::onClose(bool)
{
    mDraggingPreview = false;
    setLookbookFullscreenMode(false);
    if (hasMouseCapture()) gFocusMgr.setMouseCapture(nullptr);
    if (mAvatarPreview) mAvatarPreview->setPreviewActive(false);
}
void FSForMeFittingRoom::setCameraPreset(F32 preset)
{
    if (mAvatarPreview) mAvatarPreview->setYaw(preset);
}
void FSForMeFittingRoom::adjustCameraZoom(F32 delta)
{
    if (mAvatarPreview) mAvatarPreview->adjustDistance(delta);
}
LLView* FSForMeFittingRoom::avatarInputCanvas() const
{
    // Static Lookbook surfaces are not the live camera input surface.
    if (!mAvatarPreview || !isInVisibleChain() || isMinimized()
        || mLookbookPreviewMode || mLookbookCompareMode || mLookbookFullscreenMode)
        return nullptr;
    LLView* canvas = findChild<LLView>("avatar_preview_canvas");
    return canvas && canvas->isInVisibleChain() ? canvas : nullptr;
}

bool FSForMeFittingRoom::handleMouseDown(S32 x, S32 y, MASK mask)
{
    if (mLookbookFullscreenMode)
    {
        const S32 edge = getLocalRect().getWidth() / 5;
        if (x < edge)
        {
            navigateLookbookPhoto(-1);
            return true;
        }
        if (x > getLocalRect().getWidth() - edge)
        {
            navigateLookbookPhoto(1);
            return true;
        }
    }
    LLView* canvas = avatarInputCanvas();
    LLRect canvas_rect;
    if (canvas && canvas->localRectToOtherView(canvas->getLocalRect(), &canvas_rect, this)
        && canvas_rect.pointInRect(x, y))
    {
        mDraggingPreview = true;
        mLastPreviewMouseX = x;
        mLastPreviewMouseY = y;
        gFocusMgr.setMouseCapture(this);
        bringToFront(x, y);
        return true;
    }
    return LLFloater::handleMouseDown(x, y, mask);
}

bool FSForMeFittingRoom::handleMouseUp(S32 x, S32 y, MASK mask)
{
    if (mDraggingPreview)
    {
        mDraggingPreview = false;
        if (hasMouseCapture())
        {
            gFocusMgr.setMouseCapture(nullptr);
            return true;
        }
    }
    return LLFloater::handleMouseUp(x, y, mask);
}

bool FSForMeFittingRoom::handleHover(S32 x, S32 y, MASK mask)
{
    if (mDraggingPreview && (!hasMouseCapture() || !avatarInputCanvas()))
    {
        mDraggingPreview = false;
        if (hasMouseCapture()) gFocusMgr.setMouseCapture(nullptr);
    }
    if (mDraggingPreview && hasMouseCapture())
    {
        const S32 delta_x = x - mLastPreviewMouseX;
        const S32 delta_y = y - mLastPreviewMouseY;
        mLastPreviewMouseX = x;
        mLastPreviewMouseY = y;
        mAvatarPreview->rotate(-static_cast<F32>(delta_x) * 0.012f);
        mAvatarPreview->tilt(-static_cast<F32>(delta_y) * 0.008f);
        return true;
    }
    return LLFloater::handleHover(x, y, mask);
}

bool FSForMeFittingRoom::handleScrollWheel(S32 x, S32 y, S32 clicks)
{
    LLView* canvas = avatarInputCanvas();
    LLRect canvas_rect;
    if (canvas && canvas->localRectToOtherView(canvas->getLocalRect(), &canvas_rect, this)
        && canvas_rect.pointInRect(x, y))
    {
        adjustCameraZoom(-static_cast<F32>(clicks) * 0.22f);
        return true;
    }
    return LLFloater::handleScrollWheel(x, y, clicks);
}

void FSForMeFittingRoom::drawAvatarPreview()
{
    if (!mAvatarPreview || !mAvatarPreview->hasGLTexture())
        return;
    LLView* canvas = getChild<LLView>("avatar_preview_canvas");
    LLRect rect;
    if (!canvas || !canvas->isInVisibleChain()
        || !canvas->localRectToOtherView(canvas->getLocalRect(), &rect, this))
        return;
    const auto fit = ForMeHUD::lookbookInsetAspectFit(rect.getWidth(), rect.getHeight(), 1,
        mAvatarPreview->getWidth(), mAvatarPreview->getHeight());
    if (fit.width == 0 || fit.height == 0) return;
    const S32 left = rect.mLeft + fit.x, bottom = rect.mBottom + fit.y;
    const LLRect fitted(left, bottom + fit.height, left + fit.width, bottom);
    LLGLSUIDefault ui_state;
    gGL.getTexUnit(0)->bind(mAvatarPreview);
    gGL.color4f(1.f, 1.f, 1.f, 1.f);
    gGL.begin(LLRender::TRIANGLES);
    gGL.texCoord2f(0.f, 1.f); gGL.vertex2i(fitted.mLeft, fitted.mTop);
    gGL.texCoord2f(0.f, 0.f); gGL.vertex2i(fitted.mLeft, fitted.mBottom);
    gGL.texCoord2f(1.f, 0.f); gGL.vertex2i(fitted.mRight, fitted.mBottom);
    gGL.texCoord2f(1.f, 0.f); gGL.vertex2i(fitted.mRight, fitted.mBottom);
    gGL.texCoord2f(1.f, 1.f); gGL.vertex2i(fitted.mRight, fitted.mTop);
    gGL.texCoord2f(0.f, 1.f); gGL.vertex2i(fitted.mLeft, fitted.mTop);
    gGL.end();
    gGL.getTexUnit(0)->unbind(LLTexUnit::TT_TEXTURE);
}
void FSForMeFittingRoom::changed(U32) { mDetailsOutfit.setNull(); mDirty = true; }

void FSForMeFittingRoom::setCategory(const std::string& category)
{
    if (mCategory == category) return;
    mCategory = category;
    mWornPage = 0;
    mDirty = true;
}

bool FSForMeFittingRoom::matchesCategory(const LLViewerInventoryItem* item) const
{
    if (!item || mCategory == "all") return item != nullptr;
    if (mCategory == "clothing") return item->getType() == LLAssetType::AT_CLOTHING;
    if (mCategory == "shape") return item->getType() == LLAssetType::AT_BODYPART && item->getWearableType() == LLWearableType::WT_SHAPE;
    if (mCategory == "skin") return item->getType() == LLAssetType::AT_BODYPART && item->getWearableType() == LLWearableType::WT_SKIN;
    if (mCategory == "hair") return item->getType() == LLAssetType::AT_BODYPART && item->getWearableType() == LLWearableType::WT_HAIR;
    if (mCategory == "eyes") return item->getType() == LLAssetType::AT_BODYPART && item->getWearableType() == LLWearableType::WT_EYES;
    if (mCategory == "accessories")
        return item->getType() == LLAssetType::AT_OBJECT;
    return true;
}
void FSForMeFittingRoom::draw()
{
    if (mAvatarPreview)
    {
        LLPointer<LLImageRaw> captured = mAvatarPreview->takeCapturedImage();
        if (captured.notNull())
        {
            LLPointer<LLImagePNG> png = new LLImagePNG();
            LLUUID photo_id;
            photo_id.generate();
            const std::string image_path = formeLookbookDirectory() + gDirUtilp->getDirDelimiter() + photo_id.asString() + ".png";
            LLUUID outfit_id = getChild<LLComboBox>("saved_outfits")->getSelectedValue().asUUID();
            LLViewerInventoryCategory* outfit = outfit_id.isNull() ? nullptr : gInventory.getCategory(outfit_id);
            const std::string outfit_name = outfit ? outfit->getName() : "Current outfit";
            if (png->encode(captured, 0.f) && LLFile::mkdir(formeLookbookDirectory()) == 0 && png->save(image_path))
            {
                LLSD entries = loadFormeLookbook();
                LLSD entry;
                entry["id"] = photo_id.asString();
                entry["file"] = image_path;
                entry["outfit_id"] = outfit_id.asString();
                entry["outfit_name"] = outfit_name;
                entry["title"] = outfit_name;
                entry["category"] = "Everyday";
                entry["favorite"] = false;
                entry["notes"] = "";
                entry["captured_at"] = LLDate::now().asString();
                entry["width"] = captured->getWidth();
                entry["height"] = captured->getHeight();
                entry["worn_item_count"] = static_cast<S32>(mWornItems.size());
                entry["camera_yaw"] = mAvatarPreview->getYaw();
                entry["camera_distance"] = mAvatarPreview->getDistance();
                entry["camera_elevation"] = mAvatarPreview->getElevation();
                entries.append(entry);
                if (saveFormeLookbook(entries))
                {
                    rebuildLookbook();
                    getChild<LLTextBox>("fitting_status")->setText(std::string("Фото сохранено в ForMe Lookbook: ") + image_path);
                }
                else
                {
                    LLFile::remove(image_path);
                    getChild<LLTextBox>("fitting_status")->setText(std::string("PNG создан, но каталог Lookbook не удалось сохранить."));
                }
            }
            else
            {
                getChild<LLTextBox>("fitting_status")->setText(std::string("Не удалось сохранить PNG в папку ForMe Lookbook."));
            }
        }
    }
    if (mDirty) rebuild();
    updateSelectedOutfitDetails();
    if (mAvatarPreview) mAvatarPreview->setPreviewActive(!isMinimized());
    if (LLView* loading = getChild<LLView>("avatar_preview_loading"))
    {
        loading->setVisible(!mAvatarPreview || !mAvatarPreview->hasGLTexture());
    }
    LLFloater::draw();
    drawLookbookThumbnails();
    if (mLookbookCompareMode) drawLookbookComparison();
    else if (mLookbookPreviewMode) drawLookbookPhotoPreview();
    else if (mAvatarPreview && mAvatarPreview->needsRender()) drawAvatarPreview();
}
void FSForMeFittingRoom::selectLookbookPhoto(const std::string& id)
{
    const LLSD entries = loadFormeLookbook();
    for (LLSD::array_const_iterator it = entries.beginArray(); it != entries.endArray(); ++it)
    {
        if ((*it)["id"].asString() != id) continue;
        mSelectedLookbookId = id;
        mLookbookCompareMode = false;
        mLookbookPreviewWidth = (*it)["width"].asInteger();
        mLookbookPreviewHeight = (*it)["height"].asInteger();
        getChild<LLTextBox>("lookbook_history_date")->setText(std::string("Снимок: ") + (*it)["captured_at"].asString());
        getChild<LLLineEditor>("lookbook_title")->setText(
            (*it)["title"].asString().empty() ? (*it)["outfit_name"].asString() : (*it)["title"].asString());
        getChild<LLLineEditor>("lookbook_notes")->setText((*it)["notes"].asString());
        const std::string category = (*it)["category"].asString().empty() ? "Everyday" : (*it)["category"].asString();
        getChild<LLComboBox>("lookbook_category")->setValue(LLSD(category));
        getChild<LLButton>("lookbook_save_metadata")->setEnabled(true);
        getChild<LLButton>("lookbook_toggle_favorite")->setEnabled(true);
        getChild<LLButton>("lookbook_fullscreen")->setEnabled(true);
        LLUUID outfit_id;
        outfit_id.set((*it)["outfit_id"].asString());
        const LLUUID outfits_root = gInventory.findCategoryUUIDForType(LLFolderType::FT_MY_OUTFITS);
        LLViewerInventoryCategory* outfit = outfit_id.isNull() ? nullptr : gInventory.getCategory(outfit_id);
        getChild<LLButton>("lookbook_wear_outfit")->setEnabled(outfit && outfit->getParentUUID() == outfits_root);
        getChild<LLButton>("lookbook_toggle_favorite")->setLabel(
            (*it)["favorite"].asBoolean() ? "★ В избранном" : "☆ В избранное");
        getChild<LLButton>("lookbook_compare_a")->setEnabled(true);
        getChild<LLButton>("lookbook_compare_b")->setEnabled(true);
        const std::string path = (*it)["file"].asString();
        mLookbookPreviewTexture = LLViewerTextureManager::getFetchedTextureFromFile(
            path, FTT_LOCAL_FILE, true, LLGLTexture::BOOST_THUMBNAIL);
        if (mLookbookPreviewTexture)
        {
            mLookbookPreviewTexture->setKnownDrawSize(512, 307);
            mLookbookPreviewMode = true;
            getChild<LLTextBox>("fitting_status")->setText(
                (*it)["outfit_name"].asString() + " · " + (*it)["captured_at"].asString());
        }
        else
        {
            mLookbookPreviewMode = false;
            getChild<LLTextBox>("fitting_status")->setText(std::string("Не удалось загрузить выбранную фотографию."));
        }
        return;
    }
}

void FSForMeFittingRoom::setLookbookFullscreenMode(bool enabled)
{
    mLookbookFullscreenMode = enabled && mLookbookPreviewMode && mLookbookPreviewTexture.notNull();
    getChild<LLView>("avatar_stage")->setVisible(!mLookbookFullscreenMode);
    getChild<LLView>("wardrobe_surface")->setVisible(!mLookbookFullscreenMode);
    getChild<LLView>("save_surface")->setVisible(!mLookbookFullscreenMode);
    if (mLookbookFullscreenMode)
        getChild<LLTextBox>("fitting_status")->setText(std::string("Полноэкранный просмотр · ← / → — предыдущая и следующая фотография · Esc — закрыть"));
}
void FSForMeFittingRoom::navigateLookbookPhoto(S32 delta)
{
    if (mSelectedLookbookId.empty() || mFilteredLookbookEntries.size() == 0) return;
    S32 selected_index = -1;
    for (S32 i = 0; i < static_cast<S32>(mFilteredLookbookEntries.size()); ++i)
    {
        if (mFilteredLookbookEntries[i]["id"].asString() == mSelectedLookbookId)
        {
            selected_index = i;
            break;
        }
    }
    if (selected_index < 0) return;
    const S32 display_step = mLookbookOldestFirst ? delta : -delta;
    const S32 next_index = llclamp(selected_index + display_step, 0, static_cast<S32>(mFilteredLookbookEntries.size()) - 1);
    if (next_index == selected_index) return;
    selectLookbookPhoto(mFilteredLookbookEntries[next_index]["id"].asString());
}
bool FSForMeFittingRoom::handleKeyHere(KEY key, MASK mask)
{
    if (mLookbookFullscreenMode)
    {
        if (key == KEY_ESCAPE)
        {
            setLookbookFullscreenMode(false);
            return true;
        }
        if (key == KEY_LEFT)
        {
            navigateLookbookPhoto(-1);
            return true;
        }
        if (key == KEY_RIGHT)
        {
            navigateLookbookPhoto(1);
            return true;
        }
    }
    return LLFloater::handleKeyHere(key, mask);
}

void FSForMeFittingRoom::saveSelectedLookbookMetadata()
{
    if (mSelectedLookbookId.empty())
    {
        getChild<LLTextBox>("fitting_status")->setText(std::string("Сначала выберите фотографию в Lookbook."));
        return;
    }
    LLSD entries = loadFormeLookbook();
    bool updated = false;
    for (LLSD::array_iterator it = entries.beginArray(); it != entries.endArray(); ++it)
    {
        if ((*it)["id"].asString() != mSelectedLookbookId) continue;
        const std::string title = getChild<LLLineEditor>("lookbook_title")->getText();
        const std::string category = getChild<LLComboBox>("lookbook_category")->getValue().asString();
        (*it)["title"] = title.empty() ? (*it)["outfit_name"].asString() : title;
        (*it)["category"] = category.empty() ? "Everyday" : category;
        (*it)["notes"] = getChild<LLLineEditor>("lookbook_notes")->getText();
        updated = true;
        break;
    }
    if (updated && saveFormeLookbook(entries))
    {
        getChild<LLTextBox>("fitting_status")->setText(std::string("Сведения о фотографии сохранены."));
        rebuildLookbook();
    }
    else getChild<LLTextBox>("fitting_status")->setText(std::string("Не удалось сохранить сведения о фотографии."));
}

bool FSForMeFittingRoom::lookbookCompareSlotReady(bool first) const
{
    return first ? !mLookbookCompareAId.empty() && mLookbookCompareATexture.notNull()
                 : !mLookbookCompareBId.empty() && mLookbookCompareBTexture.notNull();
}

bool FSForMeFittingRoom::lookbookCompareReady() const
{
    return lookbookCompareSlotReady(true) && lookbookCompareSlotReady(false)
        && mLookbookCompareAId != mLookbookCompareBId;
}

void FSForMeFittingRoom::clearLookbookCompareSlot(bool first)
{
    if (first)
    {
        mLookbookCompareAId.clear();
        mLookbookCompareATexture = nullptr;
        mLookbookCompareAWidth = 512;
        mLookbookCompareAHeight = 307;
    }
    else
    {
        mLookbookCompareBId.clear();
        mLookbookCompareBTexture = nullptr;
        mLookbookCompareBWidth = 512;
        mLookbookCompareBHeight = 307;
    }
}

void FSForMeFittingRoom::syncLookbookCompareControls()
{
    getChild<LLButton>("lookbook_compare_a")->setLabel(lookbookCompareSlotReady(true) ? "A ✓" : "A");
    getChild<LLButton>("lookbook_compare_b")->setLabel(lookbookCompareSlotReady(false) ? "B ✓" : "B");
    const bool ready = lookbookCompareReady();
    getChild<LLButton>("lookbook_compare")->setEnabled(ready);
    if (!ready) mLookbookCompareMode = false;
}

void FSForMeFittingRoom::reconcileLookbookCompareSlots(const LLSD& entries)
{
    // Use all already loaded entries, not the current category/date/favorite page.
    bool found_a = false, found_b = false;
    for (LLSD::array_const_iterator it = entries.beginArray(); it != entries.endArray(); ++it)
    {
        const std::string id = (*it)["id"].asString();
        if (id.empty()) continue;
        if (id == mLookbookCompareAId) found_a = true;
        if (id == mLookbookCompareBId) found_b = true;
        if (found_a && found_b) break;
    }
    if (!found_a || !lookbookCompareSlotReady(true)) clearLookbookCompareSlot(true);
    if (!found_b || !lookbookCompareSlotReady(false)) clearLookbookCompareSlot(false);
    syncLookbookCompareControls();
}

void FSForMeFittingRoom::assignLookbookCompareSlot(bool first)
{
    if (mSelectedLookbookId.empty()) return;
    const LLSD entries = loadFormeLookbook();
    for (LLSD::array_const_iterator it = entries.beginArray(); it != entries.endArray(); ++it)
    {
        if ((*it)["id"].asString() != mSelectedLookbookId) continue;
        LLPointer<LLViewerFetchedTexture> texture = LLViewerTextureManager::getFetchedTextureFromFile(
            (*it)["file"].asString(), FTT_LOCAL_FILE, true, LLGLTexture::BOOST_THUMBNAIL);
        if (texture.isNull())
        {
            clearLookbookCompareSlot(first);
            reconcileLookbookCompareSlots(entries);
            getChild<LLTextBox>("fitting_status")->setText(std::string("Не удалось назначить снимок в слот сравнения."));
            return;
        }
        if (first)
        {
            mLookbookCompareAId = mSelectedLookbookId;
            mLookbookCompareATexture = texture;
            mLookbookCompareAWidth = (*it)["width"].asInteger();
            mLookbookCompareAHeight = (*it)["height"].asInteger();
        }
        else
        {
            mLookbookCompareBId = mSelectedLookbookId;
            mLookbookCompareBTexture = texture;
            mLookbookCompareBWidth = (*it)["width"].asInteger();
            mLookbookCompareBHeight = (*it)["height"].asInteger();
        }
        reconcileLookbookCompareSlots(entries);
        getChild<LLTextBox>("fitting_status")->setText(std::string(first ? "Снимок назначен в слот A." : "Снимок назначен в слот B."));
        return;
    }
    reconcileLookbookCompareSlots(entries);
}

void FSForMeFittingRoom::drawLookbookComparison()
{
    if (!mLookbookCompareMode || !mLookbookCompareATexture || !mLookbookCompareBTexture
        || !mLookbookCompareATexture->hasGLTexture() || !mLookbookCompareBTexture->hasGLTexture()) return;
    LLView* canvas = getChild<LLView>("avatar_preview_canvas");
    LLRect rect;
    if (!canvas || !canvas->localRectToOtherView(canvas->getLocalRect(), &rect, this)) return;
    if (rect.getWidth() < 4 || rect.getHeight() < 3) return;
    const S32 middle = rect.mLeft + rect.getWidth() / 2;
    const LLRect halves[] = {
        LLRect(rect.mLeft + 1, rect.mTop - 1, middle, rect.mBottom + 1),
        LLRect(middle, rect.mTop - 1, rect.mRight - 1, rect.mBottom + 1)
    };
    LLViewerFetchedTexture* textures[] = {mLookbookCompareATexture, mLookbookCompareBTexture};
    const ForMeHUD::LookbookAspectFit fits[] = {
        ForMeHUD::lookbookAspectFit(halves[0].getWidth(), halves[0].getHeight(),
                                   mLookbookCompareAWidth, mLookbookCompareAHeight),
        ForMeHUD::lookbookAspectFit(halves[1].getWidth(), halves[1].getHeight(),
                                   mLookbookCompareBWidth, mLookbookCompareBHeight)
    };
    if (fits[0].width == 0 && fits[1].width == 0) return;
    LLGLSUIDefault ui_state;
    for (S32 i = 0; i < 2; ++i)
    {
        const auto& fit = fits[i];
        if (fit.width == 0 || fit.height == 0) continue;
        const S32 left = halves[i].mLeft + fit.x;
        const S32 bottom = halves[i].mBottom + fit.y;
        const LLRect fitted(left, bottom + fit.height, left + fit.width, bottom);
        gGL.getTexUnit(0)->bind(textures[i]);
        gGL.color4f(1.f, 1.f, 1.f, 1.f);
        gGL.begin(LLRender::TRIANGLES);
        gGL.texCoord2f(0.f, 1.f); gGL.vertex2i(fitted.mLeft, fitted.mTop);
        gGL.texCoord2f(0.f, 0.f); gGL.vertex2i(fitted.mLeft, fitted.mBottom);
        gGL.texCoord2f(1.f, 0.f); gGL.vertex2i(fitted.mRight, fitted.mBottom);
        gGL.texCoord2f(1.f, 0.f); gGL.vertex2i(fitted.mRight, fitted.mBottom);
        gGL.texCoord2f(1.f, 1.f); gGL.vertex2i(fitted.mRight, fitted.mTop);
        gGL.texCoord2f(0.f, 1.f); gGL.vertex2i(fitted.mLeft, fitted.mTop);
        gGL.end();
    }
    gGL.getTexUnit(0)->unbind(LLTexUnit::TT_TEXTURE);
}

void FSForMeFittingRoom::rebuildLookbook()
{
    const LLSD entries = loadFormeLookbook();
    LLSD eligible = LLSD::emptyArray();
    std::vector<std::string> timestamps;
    for (LLSD::array_const_iterator it = entries.beginArray(); it != entries.endArray(); ++it)
    {
        const std::string category = (*it)["category"].asString().empty() ? "Everyday" : (*it)["category"].asString();
        if (mLookbookFilterCategory != "all" && category != mLookbookFilterCategory) continue;
        if (mLookbookFavoritesOnly && !(*it)["favorite"].asBoolean()) continue;
        eligible.append(*it);
        timestamps.push_back((*it)["captured_at"].asString());
    }
    const bool day_filter_active = mLookbookFilterDay != "all";
    const auto days = ForMeHUD::lookbookDaySelection(timestamps, mLookbookFilterDay, mLookbookOldestFirst);
    if (days.selected != mLookbookFilterDay) mLookbookPage = 0;
    mLookbookFilterDay = days.selected;
    LLComboBox* day_filter = getChild<LLComboBox>("lookbook_filter_day");
    day_filter->removeall();
    day_filter->add(getString("lookbook_all_days"), LLSD("all"));
    for (const auto& day : days.days)
        day_filter->add(day == "unknown" ? getString("lookbook_unknown_day") : day + " UTC", LLSD(day));
    day_filter->setValue(LLSD(mLookbookFilterDay));

    mFilteredLookbookEntries = LLSD::emptyArray();
    const LLSD& eligible_entries = eligible;
    for (const auto index : days.indices)
        mFilteredLookbookEntries.append(eligible_entries[index]);
    const S32 count = static_cast<S32>(mFilteredLookbookEntries.size());
    const S32 page_count = ForMeHUD::lookbookPageCount(count, LOOKBOOK_THUMBNAIL_SLOTS);
    mLookbookPage = llclamp(mLookbookPage, 0, page_count - 1);
    mLookbookIds.assign(LOOKBOOK_THUMBNAIL_SLOTS, std::string());
    mLookbookTextures.clear();
    mLookbookTextures.resize(LOOKBOOK_THUMBNAIL_SLOTS);
    mLookbookThumbnailWidths.assign(LOOKBOOK_THUMBNAIL_SLOTS, 512);
    mLookbookThumbnailHeights.assign(LOOKBOOK_THUMBNAIL_SLOTS, 307);
    const LLSD& filtered = mFilteredLookbookEntries;
    for (S32 slot = 0; slot < LOOKBOOK_THUMBNAIL_SLOTS; ++slot)
    {
        const S32 index = ForMeHUD::lookbookThumbnailIndex(
            count, LOOKBOOK_THUMBNAIL_SLOTS, mLookbookPage, slot, mLookbookOldestFirst);
        LLButton* button = getChild<LLButton>("lookbook_thumb_" + std::to_string(slot));
        if (index < 0 || index >= count)
        {
            button->setEnabled(false);
            continue;
        }
        const LLSD& entry = filtered[index];
        const std::string id = entry["id"].asString();
        mLookbookIds[slot] = id;
        mLookbookThumbnailWidths[slot] = entry["width"].asInteger();
        mLookbookThumbnailHeights[slot] = entry["height"].asInteger();
        button->setEnabled(true);
        mLookbookTextures[slot] = LLViewerTextureManager::getFetchedTextureFromFile(
            entry["file"].asString(), FTT_LOCAL_FILE, true, LLGLTexture::BOOST_THUMBNAIL);
        if (mLookbookTextures[slot])
            mLookbookTextures[slot]->setKnownDrawSize(128, 80);
    }
    getChild<LLButton>("lookbook_prev")->setEnabled(mLookbookPage > 0);
    getChild<LLButton>("lookbook_next")->setEnabled(mLookbookPage + 1 < page_count);
    getChild<LLTextBox>("lookbook_page_label")->setText(
        count == 0 ? "0 / 0" : std::to_string(mLookbookPage + 1) + " / " + std::to_string(page_count));
    // An active date scope must not leave actions targeting a hidden photo,
    // including after category/favorite changes or fallback to all days.
    if (day_filter_active && !mSelectedLookbookId.empty())
    {
        const LLSD& visible_entries = mFilteredLookbookEntries;
        bool selected_visible = false;
        for (auto it = visible_entries.beginArray(); it != visible_entries.endArray(); ++it)
            if ((*it)["id"].asString() == mSelectedLookbookId) { selected_visible = true; break; }
        if (!selected_visible)
        {
            mSelectedLookbookId.clear();
            mLookbookPreviewTexture = nullptr;
            mLookbookPreviewMode = false;
            setLookbookFullscreenMode(false);
            getChild<LLTextBox>("lookbook_history_date")->setText(getString("lookbook_no_selected_date"));
            for (const char* name : {"lookbook_delete", "lookbook_toggle_favorite", "lookbook_wear_outfit",
                                     "lookbook_save_metadata", "lookbook_compare_a", "lookbook_compare_b",
                                     "lookbook_fullscreen"})
                getChild<LLButton>(name)->setEnabled(false);
        }
    }
    getChild<LLButton>("lookbook_delete")->setEnabled(!mSelectedLookbookId.empty());
    getChild<LLButton>("lookbook_toggle_favorite")->setEnabled(!mSelectedLookbookId.empty());
    getChild<LLButton>("lookbook_wear_outfit")->setEnabled(false);
    if (!mSelectedLookbookId.empty())
    {
        bool found = false;
        for (LLSD::array_const_iterator it = entries.beginArray(); it != entries.endArray(); ++it)
            if ((*it)["id"].asString() == mSelectedLookbookId) { found = true; break; }
        if (!found)
        {
            mSelectedLookbookId.clear();
            mLookbookPreviewTexture = nullptr;
            mLookbookPreviewMode = false;
        }
    }
    reconcileLookbookCompareSlots(entries);
    if (count == 0)
        getChild<LLTextBox>("fitting_status")->setText(std::string("ForMe Lookbook пока пуст. Сделайте снимок 3D-примерочной."));
}

void FSForMeFittingRoom::drawLookbookThumbnails()
{
    LLRect fitted[LOOKBOOK_THUMBNAIL_SLOTS];
    bool drawable[LOOKBOOK_THUMBNAIL_SLOTS]{};
    bool any_drawable = false;
    for (S32 i = 0; i < LOOKBOOK_THUMBNAIL_SLOTS; ++i)
    {
        if (i >= static_cast<S32>(mLookbookTextures.size()) || !mLookbookTextures[i]
            || !mLookbookTextures[i]->hasGLTexture() ||
            i >= static_cast<S32>(mLookbookThumbnailWidths.size()) ||
            i >= static_cast<S32>(mLookbookThumbnailHeights.size())) continue;
        LLView* view = getChild<LLView>("lookbook_thumb_" + std::to_string(i));
        LLRect rect;
        if (!view || !view->isInVisibleChain() || !view->localRectToOtherView(view->getLocalRect(), &rect, this)) continue;
        const auto fit = ForMeHUD::lookbookInsetAspectFit(rect.getWidth(), rect.getHeight(), 2,
            mLookbookThumbnailWidths[i], mLookbookThumbnailHeights[i]);
        if (fit.width == 0 || fit.height == 0) continue;
        const S32 left = rect.mLeft + fit.x, bottom = rect.mBottom + fit.y;
        fitted[i] = LLRect(left, bottom + fit.height, left + fit.width, bottom);
        drawable[i] = true;
        any_drawable = true;
    }
    if (!any_drawable) return;
    LLGLSUIDefault ui_state;
    for (S32 i = 0; i < LOOKBOOK_THUMBNAIL_SLOTS; ++i)
    {
        if (!drawable[i]) continue;
        gGL.getTexUnit(0)->bind(mLookbookTextures[i]);
        gGL.color4f(1.f, 1.f, 1.f, 1.f);
        gGL.begin(LLRender::TRIANGLES);
        gGL.texCoord2f(0.f, 1.f); gGL.vertex2i(fitted[i].mLeft, fitted[i].mTop);
        gGL.texCoord2f(0.f, 0.f); gGL.vertex2i(fitted[i].mLeft, fitted[i].mBottom);
        gGL.texCoord2f(1.f, 0.f); gGL.vertex2i(fitted[i].mRight, fitted[i].mBottom);
        gGL.texCoord2f(1.f, 0.f); gGL.vertex2i(fitted[i].mRight, fitted[i].mBottom);
        gGL.texCoord2f(1.f, 1.f); gGL.vertex2i(fitted[i].mRight, fitted[i].mTop);
        gGL.texCoord2f(0.f, 1.f); gGL.vertex2i(fitted[i].mLeft, fitted[i].mTop);
        gGL.end();
    }
    gGL.getTexUnit(0)->unbind(LLTexUnit::TT_TEXTURE);
}

void FSForMeFittingRoom::drawLookbookPhotoPreview()
{
    if (!mLookbookPreviewMode || !mLookbookPreviewTexture || !mLookbookPreviewTexture->hasGLTexture()) return;
    LLRect rect;
    if (mLookbookFullscreenMode)
    {
        rect = getLocalRect();
        rect.mTop -= getHeaderHeight();
    }
    else
    {
        LLView* canvas = getChild<LLView>("avatar_preview_canvas");
        if (!canvas || !canvas->localRectToOtherView(canvas->getLocalRect(), &rect, this)) return;
    }
    const auto fit = ForMeHUD::lookbookInsetAspectFit(rect.getWidth(), rect.getHeight(), 1,
        mLookbookPreviewWidth, mLookbookPreviewHeight);
    if (fit.width == 0 || fit.height == 0) return;
    const S32 left = rect.mLeft + fit.x, bottom = rect.mBottom + fit.y;
    const LLRect fitted(left, bottom + fit.height, left + fit.width, bottom);
    LLGLSUIDefault ui_state;
    gGL.getTexUnit(0)->bind(mLookbookPreviewTexture);
    gGL.color4f(1.f, 1.f, 1.f, 1.f);
    gGL.begin(LLRender::TRIANGLES);
    gGL.texCoord2f(0.f, 1.f); gGL.vertex2i(fitted.mLeft, fitted.mTop);
    gGL.texCoord2f(0.f, 0.f); gGL.vertex2i(fitted.mLeft, fitted.mBottom);
    gGL.texCoord2f(1.f, 0.f); gGL.vertex2i(fitted.mRight, fitted.mBottom);
    gGL.texCoord2f(1.f, 0.f); gGL.vertex2i(fitted.mRight, fitted.mBottom);
    gGL.texCoord2f(1.f, 1.f); gGL.vertex2i(fitted.mRight, fitted.mTop);
    gGL.texCoord2f(0.f, 1.f); gGL.vertex2i(fitted.mLeft, fitted.mTop);
    gGL.end();
    gGL.getTexUnit(0)->unbind(LLTexUnit::TT_TEXTURE);
    if (mLookbookFullscreenMode)
    {
        const auto arrows = ForMeHUD::lookbookFullscreenArrows(rect.getWidth(), rect.getHeight());
        if (!arrows.visible) return;
        const S32 center_y = rect.mBottom + arrows.centerY;
        const S32 left_x = rect.mLeft + arrows.leftX;
        const S32 right_x = rect.mLeft + arrows.rightX;
        gGL.color4f(1.f, 1.f, 1.f, 0.78f);
        gGL.begin(LLRender::TRIANGLES);
        gGL.vertex2i(left_x - 12, center_y);
        gGL.vertex2i(left_x + 8, center_y + 22);
        gGL.vertex2i(left_x + 8, center_y - 22);
        gGL.vertex2i(right_x + 12, center_y);
        gGL.vertex2i(right_x - 8, center_y - 22);
        gGL.vertex2i(right_x - 8, center_y + 22);
        gGL.end();
    }
}

void FSForMeFittingRoom::rebuild()
{
    mDirty = false;
    mWornItems.clear();
    auto* outfits_combo = getChild<LLComboBox>("saved_outfits");
    auto* compare_a = getChild<LLComboBox>("compare_outfit_a");
    auto* compare_b = getChild<LLComboBox>("compare_outfit_b");
    const LLUUID previous_outfit = outfits_combo->getSelectedValue().asUUID();
    const LLUUID previous_compare_a = compare_a->getSelectedValue().asUUID();
    const LLUUID previous_compare_b = compare_b->getSelectedValue().asUUID();
    const std::string outfit_filter = utf8str_tolower(getChild<LLLineEditor>("saved_outfit_filter")->getValue().asString());
    outfits_combo->removeall();
    compare_a->removeall();
    compare_b->removeall();
    mSavedOutfitCount = 0;
    const LLUUID outfits_id = findMyOutfits();
    LLInventoryModel::cat_array_t* outfit_categories = nullptr;
    LLInventoryModel::item_array_t* outfit_items = nullptr;
    if (outfits_id.notNull()) gInventory.getDirectDescendentsOf(outfits_id, outfit_categories, outfit_items);
    if (outfit_categories)
    {
        std::vector<LLViewerInventoryCategory*> sorted_outfits;
        for (const auto& outfit : *outfit_categories)
            if (outfit.notNull() && outfit->getOwnerID() == gAgent.getID()) sorted_outfits.push_back(outfit);
        std::sort(sorted_outfits.begin(), sorted_outfits.end(),
            [](const LLViewerInventoryCategory* left, const LLViewerInventoryCategory* right)
            {
                return LLStringUtil::compareInsensitive(left->getName(), right->getName()) < 0;
            });
        for (const auto* outfit : sorted_outfits)
        {
            LLInventoryModel::cat_array_t* child_categories = nullptr;
            LLInventoryModel::item_array_t* child_items = nullptr;
            gInventory.getDirectDescendentsOf(outfit->getUUID(), child_categories, child_items);
            bool matches_filter = outfit_filter.empty()
                || utf8str_tolower(outfit->getName()).find(outfit_filter) != std::string::npos;
            if (!matches_filter && child_items)
            {
                for (const auto& item : *child_items)
                {
                    if (item.notNull()
                        && utf8str_tolower(item->getName()).find(outfit_filter) != std::string::npos)
                    {
                        matches_filter = true;
                        break;
                    }
                }
            }
            if (!matches_filter) continue;
            const S32 item_count = child_items ? static_cast<S32>(child_items->size()) : 0;
            const std::string label = outfit->getName() + " (" + std::to_string(item_count) + ")";
            outfits_combo->add(label, outfit->getUUID());
            compare_a->add(label, outfit->getUUID());
            compare_b->add(label, outfit->getUUID());
            ++mSavedOutfitCount;
        }
    }
    getChild<LLButton>("fitting_wear_saved")->setEnabled(mSavedOutfitCount > 0);
    getChild<LLButton>("fitting_move_saved_to_trash")->setEnabled(mSavedOutfitCount > 0);
    getChild<LLButton>("fitting_compare_outfits")->setEnabled(mSavedOutfitCount > 1);
    if (mSavedOutfitCount > 0)
    {
        if (!outfits_combo->setCurrentByID(previous_outfit)) outfits_combo->selectFirstItem();
        if (!compare_a->setCurrentByID(previous_compare_a)) compare_a->selectFirstItem();
        if (!compare_b->setCurrentByID(previous_compare_b))
        {
            compare_b->selectFirstItem();
            if (mSavedOutfitCount > 1) compare_b->selectNthItem(1);
        }
    }
    LLInventoryModel::cat_array_t* categories = nullptr;
    LLInventoryModel::item_array_t* items = nullptr;
    auto& appearance = LLAppearanceMgr::instance();
    if (appearance.ensureCOF()) gInventory.getDirectDescendentsOf(appearance.getCOF(), categories, items);
    if (items)
        for (const auto& item : *items)
            if (item.notNull() && item->getIsLinkType() && matchesCategory(item)) mWornItems.push_back(item->getUUID());
    const S32 page_count = std::max(1, (static_cast<S32>(mWornItems.size()) + WORN_ITEM_SLOTS - 1) / WORN_ITEM_SLOTS);
    mWornPage = llclamp(mWornPage, 0, page_count - 1);
    const S32 page_start = mWornPage * WORN_ITEM_SLOTS;
    for (S32 i = 0; i < WORN_ITEM_SLOTS; ++i)
    {
        const S32 item_index = page_start + i;
        const bool present = item_index < static_cast<S32>(mWornItems.size());
        getChild<LLPanel>("worn_card_" + std::to_string(i))->setVisible(present);
        if (!present) continue;
        const auto* item = gInventory.getItem(mWornItems[item_index]);
        if (!item) continue;
        const auto suffix = std::to_string(i);
        const auto icon_name = LLInventoryIcon::getIconName(item->getType(), item->getInventoryType(), item->getFlags());
        getChild<LLThumbnailCtrl>("worn_thumbnail_" + suffix)->setValue(
            item->getThumbnailUUID().notNull() ? LLSD(item->getThumbnailUUID()) : LLSD(icon_name));
        getChild<LLTextBox>("worn_name_" + suffix)->setText(item->getName());
        getChild<LLTextBox>("worn_type_" + std::to_string(i))->setText(fittingItemType(item));
    }
    getChild<LLTextBox>("fitting_item_count")->setText(std::to_string(mWornItems.size()) + " предметов в категории");
    getChild<LLTextBox>("worn_page_label")->setText(std::to_string(mWornPage + 1) + " / " + std::to_string(page_count));
    getChild<LLButton>("worn_page_previous")->setEnabled(mWornPage > 0);
    getChild<LLButton>("worn_page_next")->setEnabled(mWornPage + 1 < page_count);
    getChild<LLButton>("worn_filter_all")->setToggleState(mCategory == "all");
    getChild<LLButton>("worn_filter_clothing")->setToggleState(mCategory == "clothing");
    getChild<LLButton>("worn_filter_shape")->setToggleState(mCategory == "shape");
    getChild<LLButton>("worn_filter_skin")->setToggleState(mCategory == "skin");
    getChild<LLButton>("worn_filter_hair")->setToggleState(mCategory == "hair");
    getChild<LLButton>("worn_filter_eyes")->setToggleState(mCategory == "eyes");
    getChild<LLButton>("worn_filter_accessories")->setToggleState(mCategory == "accessories");
    if (!outfit_filter.empty() && mSavedOutfitCount == 0)
        getChild<LLTextBox>("fitting_status")->setText(std::string("По запросу не найдено сохранённых образов."));
    else getChild<LLTextBox>("fitting_status")->setText(std::string(mWornItems.empty()
        ? "Ожидаем данные текущего образа. Если аватар ещё загружается, обновите список позже."
        : "Список синхронизирован с текущим образом аватара."));
}

void FSForMeFittingRoom::updateSelectedOutfitDetails()
{
    const LLUUID outfit_id = getChild<LLComboBox>("saved_outfits")->getSelectedValue().asUUID();
    if (outfit_id == mDetailsOutfit) return;
    mDetailsOutfit = outfit_id;
    if (outfit_id.isNull())
    {
        getChild<LLTextBox>("saved_outfit_details")->setText(std::string("Выберите сохранённый образ, чтобы посмотреть его состав."));
        return;
    }

    const LLViewerInventoryCategory* outfit = findSavedOutfit(outfit_id);
    if (!outfit)
    {
        getChild<LLTextBox>("saved_outfit_details")->setText(std::string("Сведения об образе недоступны."));
        return;
    }

    LLInventoryModel::cat_array_t* categories = nullptr;
    LLInventoryModel::item_array_t* items = nullptr;
    gInventory.getDirectDescendentsOf(outfit_id, categories, items);
    S32 item_count = 0;
    std::vector<std::string> examples;
    if (items)
    {
        for (const auto& item : *items)
        {
            if (item.isNull()) continue;
            ++item_count;
            if (examples.size() < 2) examples.push_back(item->getName());
        }
    }

    std::string details = outfit->getName() + " · " + std::to_string(item_count) + " предметов";
    if (!examples.empty())
        details += " · " + examples.front() + (examples.size() > 1 ? ", " + examples.back() : "");
    getChild<LLTextBox>("saved_outfit_details")->setText(details);
}

void FSForMeFittingRoom::removeWornItem(S32 index)
{
    const S32 item_index = mWornPage * WORN_ITEM_SLOTS + index;
    if (index < 0 || index >= WORN_ITEM_SLOTS || item_index >= static_cast<S32>(mWornItems.size())) return;
    auto& appearance = LLAppearanceMgr::instance();
    const auto* item = gInventory.getItem(mWornItems[item_index]);
    if (isAgentAvatarValid() && appearance.ensureCOF() && item && item->getParentUUID() == appearance.getCOF())
    {
        appearance.removeItemFromAvatar(item->getUUID());
    }
    mDirty = true;
}

void FSForMeFittingRoom::wearSavedOutfit(const LLUUID& outfit_id)
{
    const auto request = ++mWearRequest;
    if (gDisconnected || !isAgentAvatarValid() || !findSavedOutfit(outfit_id))
    {
        getChild<LLTextBox>("fitting_status")->setText(std::string("Выбранный образ недоступен в папке «Мои образы»."));
        return;
    }

    const auto handle = getHandle();
    const LLUUID session = gAgent.getSessionID();
    getChild<LLTextBox>("fitting_status")->setText(std::string("Загружаем выбранный образ…"));
    callAfterCategoryLinksFetch(outfit_id, [handle, session, request, outfit_id]
    {
        auto* room = static_cast<FSForMeFittingRoom*>(handle.get());
        if (!room || room->mWearRequest != request || session != gAgent.getSessionID()
            || gDisconnected || !isAgentAvatarValid()) return;
        ++room->mWearRequest;

        auto* outfit = findSavedOutfit(outfit_id);
        auto& appearance = LLAppearanceMgr::instance();
        if (!outfit || !isSavedOutfitComplete(outfit_id) || !appearance.ensureCOF())
        {
            room->getChild<LLTextBox>("fitting_status")->setText(std::string("Не удалось загрузить выбранный образ."));
            return;
        }
        room->getChild<LLTextBox>("fitting_status")->setText(std::string("Применяем образ «") + outfit->getName() + "»…");
        appearance.wearInventoryCategoryOnAvatar(outfit, false);
    }, /*fetch_legacy_targets=*/ true);
}

void FSForMeFittingRoom::compareOutfits()
{
    const LLUUID first_id = getChild<LLComboBox>("compare_outfit_a")->getSelectedValue().asUUID();
    const LLUUID second_id = getChild<LLComboBox>("compare_outfit_b")->getSelectedValue().asUUID();
    const auto* first = findSavedOutfit(first_id);
    const auto* second = findSavedOutfit(second_id);
    if (!first || !second || first_id == second_id)
    {
        getChild<LLTextBox>("compare_summary")->setText(std::string("Выберите два разных сохранённых образа."));
        getChild<LLTextBox>("compare_only_a")->setText(std::string(""));
        getChild<LLTextBox>("compare_only_b")->setText(std::string(""));
        getChild<LLTextBox>("fitting_status")->setText(std::string("Сравнение не выполнено."));
        return;
    }
    auto collect_items = [](const LLUUID& outfit_id, std::set<LLUUID>& item_ids)
    {
        LLInventoryModel::cat_array_t* categories = nullptr;
        LLInventoryModel::item_array_t* items = nullptr;
        gInventory.getDirectDescendentsOf(outfit_id, categories, items);
        if (!items) return;
        for (const auto& item : *items)
        {
            if (item.isNull()) continue;
            const LLUUID linked_id = item->getIsLinkType() ? item->getLinkedUUID() : item->getUUID();
            if (linked_id.notNull()) item_ids.insert(linked_id);
        }
    };
    std::set<LLUUID> first_items, second_items;
    collect_items(first_id, first_items);
    collect_items(second_id, second_items);
    if (first_items.empty() && second_items.empty())
    {
        getChild<LLTextBox>("compare_summary")->setText(std::string("В выбранных образах пока нет предметов для сравнения."));
        getChild<LLTextBox>("compare_only_a")->setText(std::string(""));
        getChild<LLTextBox>("compare_only_b")->setText(std::string(""));
        getChild<LLTextBox>("fitting_status")->setText(std::string("Сравнение не выполнено."));
        return;
    }
    S32 shared = 0;
    std::vector<std::string> only_first_names;
    std::vector<std::string> only_second_names;
    auto collect_names = [](const LLUUID& outfit_id, const std::set<LLUUID>& other_items,
                            std::vector<std::string>& names)
    {
        LLInventoryModel::cat_array_t* categories = nullptr;
        LLInventoryModel::item_array_t* items = nullptr;
        gInventory.getDirectDescendentsOf(outfit_id, categories, items);
        if (!items) return;
        for (const auto& item : *items)
        {
            if (item.isNull()) continue;
            const LLUUID linked_id = item->getIsLinkType() ? item->getLinkedUUID() : item->getUUID();
            if (linked_id.notNull() && !other_items.count(linked_id) && names.size() < 4)
                names.push_back(item->getName());
        }
    };
    for (const auto& item_id : first_items)
        if (second_items.count(item_id)) ++shared;
    collect_names(first_id, second_items, only_first_names);
    collect_names(second_id, first_items, only_second_names);
    const S32 only_first = static_cast<S32>(first_items.size()) - shared;
    const S32 only_second = static_cast<S32>(second_items.size()) - shared;
    const std::string first_name = first->getName();
    const std::string second_name = second->getName();
    auto format_names = [](const std::vector<std::string>& names, S32 total)
    {
        if (total == 0) return std::string("Нет уникальных предметов");
        std::string result;
        for (const auto& name : names)
        {
            if (!result.empty()) result += ", ";
            result += name;
        }
        const S32 omitted = total - static_cast<S32>(names.size());
        if (omitted > 0) result += " и ещё " + std::to_string(omitted);
        return result;
    };
    getChild<LLTextBox>("compare_summary")->setText(
        first_name + " / " + second_name + " · общих: " + std::to_string(shared)
        + " · уникальных в A: " + std::to_string(only_first)
        + " · уникальных в B: " + std::to_string(only_second));
    getChild<LLTextBox>("compare_only_a")->setText(std::string("Только в A: ") + format_names(only_first_names, only_first));
    getChild<LLTextBox>("compare_only_b")->setText(std::string("Только в B: ") + format_names(only_second_names, only_second));
    getChild<LLTextBox>("fitting_status")->setText(std::string("Сравнение готово: ") + first_name + " и " + second_name + ".");
}

void FSForMeFittingRoom::saveOutfit()
{
    std::string name = getChild<LLLineEditor>("outfit_name")->getValue().asString();
    const auto first = name.find_first_not_of(" \t\r\n");
    if (first == std::string::npos)
    {
        getChild<LLTextBox>("fitting_status")->setText(std::string("Введите название комплекта перед сохранением."));
        return;
    }
    const auto last = name.find_last_not_of(" \t\r\n");
    name = name.substr(first, last - first + 1);
    const LLUUID outfits_root = findMyOutfits();
    if (outfits_root.isNull() || !isAgentAvatarValid() || !LLAppearanceMgr::instance().ensureCOF())
    {
        getChild<LLTextBox>("fitting_status")->setText(std::string("Текущий образ или папка «Мои образы» ещё не готовы."));
        return;
    }
    LLInventoryModel::cat_array_t* outfit_categories = nullptr;
    LLInventoryModel::item_array_t* outfit_items = nullptr;
    gInventory.getDirectDescendentsOf(outfits_root, outfit_categories, outfit_items);
    if (outfit_categories)
    {
        for (const auto& outfit : *outfit_categories)
        {
            if (outfit.notNull() && LLStringUtil::compareInsensitive(outfit->getName(), name) == 0)
            {
                getChild<LLTextBox>("fitting_status")->setText(std::string("Образ с таким названием уже существует. Выберите другое название."));
                return;
            }
        }
    }
    LLAppearanceMgr::instance().makeNewOutfitLinks(name, false);
    getChild<LLTextBox>("fitting_status")->setText(std::string("Создаём комплект «") + name + "» в папке «Мои образы»…");
}

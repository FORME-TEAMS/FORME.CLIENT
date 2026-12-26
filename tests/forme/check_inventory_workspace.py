#!/usr/bin/env python3
"""Guard the independent ForMe inventory workspace and its live-model adapter."""
from pathlib import Path
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
XUI = ROOT / "indra/newview/skins/default/xui"
en = ET.parse(XUI / "en/floater_forme_inventory.xml").getroot()
ru = ET.parse(XUI / "ru/floater_forme_inventory.xml").getroot()
assert en.tag == "floater" and en.get("name") == "forme_inventory"
assert ru.tag == "floater" and ru.get("name") == "forme_inventory"

def child(root, name):
    node = root.find(".//*[@name='%s']" % name)
    assert node is not None, name
    return node

def rect(node):
    x, y, w, h = (int(node.get(key)) for key in ("left", "top", "width", "height"))
    assert w > 0 and h > 0, node.get("name")
    return x, y, x + w, y + h


def check_rects(parent, nodes, allowed_overlap=()):
    width, height = int(parent.get("width")), int(parent.get("height"))
    boxes = []
    for node in nodes:
        if node.get("visible") == "false":
            continue
        name = node.get("name")
        x1, y1, x2, y2 = rect(node)
        assert 0 <= x1 < x2 <= width and 0 <= y1 < y2 <= height, (parent.get("name"), name)
        for other, a1, b1, a2, b2 in boxes:
            if frozenset((name, other)) in allowed_overlap:
                continue
            assert x2 <= a1 or a2 <= x1 or y2 <= b1 or b2 <= y1, (parent.get("name"), name, other)
        boxes.append((name, x1, y1, x2, y2))
    return len(boxes)


# Inventory keeps the native scrolling surface; the live avatar is on the right.
for root in (en, ru):
    assert root.get("width") == "1220" and root.get("height") == "720"
    assert root.get("min_width") == "580" and root.get("min_height") == "420"
    viewport = root.find("./scroll_container[@name='workspace_viewport']")
    assert viewport.get("follows") == "all"
    desktop = viewport.find("./panel[@name='workspace_desktop']")
    assert desktop.get("width") == "1192" and desktop.get("height") == "650"
    for name, target in (("top_nav_0", "forme_home"), ("top_nav_1", "world_map"),
                         ("top_nav_2", ""), ("top_nav_4", "people"),
                         ("top_nav_5", "fs_nearby_chat")):
        nav = child(root, name)
        callback = nav.find("button.commit_callback")
        assert callback is not None, name
        if target:
            assert callback.get("parameter") == target, name
    assert child(root, "top_nav_3").tag == "button"
    assert child(root, "top_nav_active_glow").get("top") == "49"

    assert child(root, "items_surface").get("left") == "124"
    assert child(root, "all_items_tab").get("top") == "82"
    assert child(root, "items_scroll").get("top") == "122"
    assert child(root, "items_scroll").get("height") == "384"
    assert child(root, "details_surface").get("left") == "652"
    assert child(root, "details_surface").get("width") == "238"
    assert child(root, "detail_thumbnail").get("width") == "214"
    assert child(root, "category_rail").get("left") == "8"
    assert child(root, "avatar_stage").get("left") == "898"
    assert child(root, "avatar_preview_canvas").get("height") == "380"
    shortcut = child(root, "open_fitting_room").find("button.commit_callback")
    assert shortcut.get("function") == "Floater.Toggle"
    assert shortcut.get("parameter") == "forme_fitting_room"
    check_rects(desktop, list(desktop))
    for panel in ("category_rail", "items_surface", "details_surface"):
        surface = child(root, panel)
        check_rects(surface, list(surface))
    stage = child(root, "avatar_stage")
    controls = child(stage, "avatar_camera_controls")
    check_rects(controls, list(controls))
    # Loading text intentionally overlays preview; accent strips are non-controls.
    check_rects(stage, [node for node in stage if not node.get("name", "").startswith("avatar_scene_accent_")],
                (frozenset(("avatar_preview_canvas", "avatar_preview_loading")),))
    grid = child(root, "items_grid")
    check_rects(grid, list(grid))
    for card in grid:
        index = card.get("name").rsplit("_", 1)[-1]
        check_rects(card, list(card),
                    (frozenset(("item_thumbnail_" + index, "item_favorite_" + index)),))

for name in ("query", "category_all", "category_clothing", "category_accessories",
             "category_objects", "category_animations", "category_favorites", "category_recent", "items_grid", "items_scroll",
             "details_surface", "detail_thumbnail", "detail_name", "detail_favorite", "apply", "open_folder",
             "previous", "next", "page", "folder_back", "status"):
    child(en, name)
    if name not in ("detail_icon", "items_scroll"):
        child(ru, name)

for index in range(20):
    child(en, "item_card_%d" % index)
    child(en, "item_thumbnail_%d" % index)
    child(en, "item_favorite_%d" % index)
    child(en, "item_name_%d" % index)
    child(en, "item_select_%d" % index)
    child(ru, "item_card_%d" % index)
    child(ru, "item_thumbnail_%d" % index)
    child(ru, "item_favorite_%d" % index)

# This is a new ForMe surface, not an embedding or mutation of the legacy inventory UI.
for node in en.iter():
    assert node.tag not in ("inventory_panel", "folder_view", "web_browser")
assert not any("panel_main_inventory" in (node.get("filename") or "") for node in en.iter())

cpp = (ROOT / "indra/newview/fsformeinventory.cpp").read_text()
assert "LLViewerDynamicTexture(516, 760" in cpp
assert "#include <cmath>" in cpp
assert "std::fmod(yaw, 6.28318530718f)" in cpp
assert "void rotate(F32 delta) { setYaw(mYaw + delta); }" in cpp
assert "void FSForMeInventoryBrowser::cancelPreviewDrag()" in cpp
assert "if (!preview_visible && mDraggingPreview) cancelPreviewDrag();" in cpp
assert "cancelPreviewDrag();" in cpp and "mAvatarPreview->setPreviewActive(false);" in cpp
assert "void cancelPreviewDrag();" in (ROOT / "indra/newview/fsformeinventory.h").read_text()
header = (ROOT / "indra/newview/fsformeinventory.h").read_text()
assert "LLInventoryObserver" in header
assert "gInventory.addObserver(this)" in cpp and "gInventory.removeObserver(this)" in cpp
assert "getDirectDescendentsOf" in cpp
assert "wearItemOnAvatar" in cpp
assert "mFolder" in cpp and 'showInstance("inventory"' not in cpp
assert "category_clothing" in cpp and "mQuery" in cpp and "mPage" in cpp
assert "getThumbnailUUID()" in cpp and "toggle_favorite" in cpp and "mRecentItems" in cpp
assert "const S32 all_count" in cpp and "favorite_count" in cpp and "recent_count" in cpp
assert "Все вещи · " in cpp and "Избранное · " in cpp and "Недавние · " in cpp

registry = (ROOT / "indra/newview/llviewerfloaterreg.cpp").read_text()
cmake = (ROOT / "indra/newview/CMakeLists.txt").read_text()
assert 'LLFloaterReg::add("forme_inventory", "floater_forme_inventory.xml"' in registry
assert "fsformeinventory.cpp" in cmake and "fsformeinventory.h" in cmake

for locale in ("en", "ru"):
    sidebar = ET.parse(XUI / locale / "panel_forme_sidebar.xml").getroot()
    home = ET.parse(XUI / locale / "panel_sidetray_home_tab.xml").getroot()
    assert child(sidebar, "forme_sidebar_inventory") is not None
    assert child(home, "forme_home_open_inventory") is not None
inventory_route = child(ET.parse(XUI / "en/panel_forme_sidebar.xml").getroot(), "forme_sidebar_inventory").find("button.commit_callback")
assert inventory_route.get("function") == "ForMe.Navigate" and inventory_route.get("parameter") == "inventory"
assert child(ET.parse(XUI / "en/panel_sidetray_home_tab.xml").getroot(), "forme_home_open_inventory").find("button.commit_callback").get("parameter") == "forme_inventory"

print("PASS independent ForMe inventory workspace: native model observer, search, categories, paging, apply, locales and navigation")

# Independent Fitting Room: live Current Outfit Folder, take-off, inventory handoff and save.
fit_en = ET.parse(XUI / "en/floater_forme_fitting_room.xml").getroot()
fit_ru = ET.parse(XUI / "ru/floater_forme_fitting_room.xml").getroot()
assert fit_en.tag == "floater" and fit_en.get("name") == "forme_fitting_room"
assert fit_ru.tag == "floater" and fit_ru.get("name") == "forme_fitting_room"
for name in ("avatar_stage", "fitting_item_count", "fitting_open_inventory", "worn_filter_all", "worn_filter_clothing", "worn_filter_shape", "worn_filter_skin", "worn_filter_hair", "worn_filter_eyes", "worn_filter_accessories",
             "wardrobe_surface", "saved_outfits", "fitting_wear_saved", "fitting_move_saved_to_trash", "compare_outfit_a", "compare_outfit_b", "fitting_compare_outfits", "outfit_name", "fitting_save_outfit", "fitting_status"):
    child(fit_en, name)
for index in range(16):
    for suffix in ("card", "name", "type", "remove", "thumbnail"):
        child(fit_en, "worn_" + suffix + "_%d" % index)
fit_cpp = (ROOT / "indra/newview/fsforme_fittingroom.cpp").read_text()
fit_header = (ROOT / "indra/newview/fsforme_fittingroom.h").read_text()
assert "LLInventoryObserver" in fit_header
assert "getDirectDescendentsOf" in fit_cpp and "getCOF()" in fit_cpp
assert "removeItemFromAvatar" in fit_cpp and "makeNewOutfitLinks" in fit_cpp
assert "wearInventoryCategoryOnAvatar" in fit_cpp and "FT_MY_OUTFITS" in fit_cpp
assert "fitting_move_saved_to_trash" in fit_cpp and "gInventory.removeCategory(outfit_id)" in fit_cpp
assert "compareInsensitive" in fit_cpp and "sorted_outfits" in fit_cpp
assert "saved_outfit_filter" in fit_cpp and "setKeystrokeCallback" in fit_cpp
assert "updateSelectedOutfitDetails" in fit_cpp
assert "saved_outfit_details" in fit_cpp
assert "mDetailsOutfit" in fit_cpp
assert "saved_outfit_filter_clear" in fit_cpp and 'setText(std::string())' in fit_cpp
assert "utf8str_tolower(outfit->getName()).find(outfit_filter)" in fit_cpp
assert "utf8str_tolower(item->getName()).find(outfit_filter)" in fit_cpp
assert "matches_filter" in fit_cpp
assert "По запросу не найдено сохранённых образов" in fit_cpp
assert "const S32 item_count" in fit_cpp and "std::to_string(item_count)" in fit_cpp
assert "Образ с таким названием уже существует" in fit_cpp
assert "Выбранный образ недоступен" in fit_cpp
assert "outfit->getParentUUID() != outfits_root" in fit_cpp
assert "compareOutfits()" in fit_cpp and "getLinkedUUID()" in fit_cpp
assert 'getChild<LLComboBox>("compare_outfit_a")->setCommitCallback' in fit_cpp
assert 'getChild<LLComboBox>("compare_outfit_b")->setCommitCallback' in fit_cpp
assert "setCurrentByID(previous_outfit)" in fit_cpp
assert "setCurrentByID(previous_compare_a)" in fit_cpp and "setCurrentByID(previous_compare_b)" in fit_cpp
assert "std::set<LLUUID>" in fit_cpp
assert "collect_names" in fit_cpp and "only_first_names" in fit_cpp and "only_second_names" in fit_cpp
assert 'getTypedInstance<LLFloaterSnapshot>("snapshot")' in fit_cpp
assert "llfloatersnapshot.h" in fit_cpp
assert "отдельный захват preview-рендера пока не подключён" not in fit_cpp
assert "requestCapture" in fit_cpp and "glReadPixels" in fit_cpp
assert "formeLookbookDirectory" in fit_cpp and "saveFormeLookbook" in fit_cpp
assert "LLSDSerialize::toPrettyXML" in fit_cpp and "LLSDSerialize::fromXML" in fit_cpp
assert "outfit_id" in fit_cpp and "camera_yaw" in fit_cpp and "captured_at" in fit_cpp
assert "lookbook_delete" in fit_cpp and "LLFile::remove" in fit_cpp
assert "getFetchedTextureFromFile" in fit_cpp and "drawLookbookThumbnails" in fit_cpp
assert "drawLookbookPhotoPreview" in fit_cpp
thumb_draw = fit_cpp[fit_cpp.index("void FSForMeFittingRoom::drawLookbookThumbnails()"):
                     fit_cpp.index("void FSForMeFittingRoom::drawLookbookPhotoPreview()")]
photo_draw = fit_cpp[fit_cpp.index("void FSForMeFittingRoom::drawLookbookPhotoPreview()"):
                     fit_cpp.index("void FSForMeFittingRoom::rebuild()")]
assert "lookbookInsetAspectFit(rect.getWidth(), rect.getHeight(), 2," in thumb_draw
assert "mLookbookThumbnailWidths[i], mLookbookThumbnailHeights[i]" in thumb_draw
assert thumb_draw.index("!view->isInVisibleChain()") < thumb_draw.index("lookbookInsetAspectFit(")
assert thumb_draw.index("if (!any_drawable) return;") < thumb_draw.index("LLGLSUIDefault ui_state;")
assert thumb_draw.index("if (!drawable[i]) continue;") < thumb_draw.index("gGL.getTexUnit(0)->bind(")
assert "lookbookInsetAspectFit(rect.getWidth(), rect.getHeight(), 1," in photo_draw
assert "mLookbookPreviewWidth, mLookbookPreviewHeight" in photo_draw
assert photo_draw.index("if (fit.width == 0 || fit.height == 0) return;") < photo_draw.index("LLGLSUIDefault ui_state;")
assert "lookbookFullscreenArrows(rect.getWidth(), rect.getHeight())" in photo_draw
assert "if (!arrows.visible) return;" in photo_draw
live_draw = fit_cpp[fit_cpp.index("void FSForMeFittingRoom::drawAvatarPreview()"):
                    fit_cpp.index("void FSForMeFittingRoom::changed(")]
assert "mAvatarPreview->hasGLTexture()" in live_draw
assert live_draw.index("!canvas->isInVisibleChain()") < live_draw.index("lookbookInsetAspectFit(")
assert "lookbookInsetAspectFit(rect.getWidth(), rect.getHeight(), 1," in live_draw
assert "mAvatarPreview->getWidth(), mAvatarPreview->getHeight()" in live_draw
assert live_draw.index("if (fit.width == 0 || fit.height == 0) return;") < live_draw.index("LLGLSUIDefault ui_state;")
assert live_draw.index("LLGLSUIDefault ui_state;") < live_draw.index("gGL.getTexUnit(0)->bind(mAvatarPreview);")
assert "const LLRect fitted(left, bottom + fit.height, left + fit.width, bottom);" in live_draw
for draw, r in ((thumb_draw, "fitted[i]"), (photo_draw, "fitted"), (live_draw, "fitted")):
    expected_uv_vertices = (
        f"gGL.texCoord2f(0.f, 1.f); gGL.vertex2i({r}.mLeft, {r}.mTop);",
        f"gGL.texCoord2f(0.f, 0.f); gGL.vertex2i({r}.mLeft, {r}.mBottom);",
        f"gGL.texCoord2f(1.f, 0.f); gGL.vertex2i({r}.mRight, {r}.mBottom);",
        f"gGL.texCoord2f(1.f, 0.f); gGL.vertex2i({r}.mRight, {r}.mBottom);",
        f"gGL.texCoord2f(1.f, 1.f); gGL.vertex2i({r}.mRight, {r}.mTop);",
        f"gGL.texCoord2f(0.f, 1.f); gGL.vertex2i({r}.mLeft, {r}.mTop);",
    )
    assert tuple(line.strip() for line in draw.splitlines() if "gGL.texCoord2f(" in line) == expected_uv_vertices
assert 'mLookbookThumbnailWidths.assign(LOOKBOOK_THUMBNAIL_SLOTS, 512);' in fit_cpp
assert 'mLookbookThumbnailHeights.assign(LOOKBOOK_THUMBNAIL_SLOTS, 307);' in fit_cpp
assert 'mLookbookThumbnailWidths[slot] = entry["width"].asInteger();' in fit_cpp
assert 'mLookbookThumbnailHeights[slot] = entry["height"].asInteger();' in fit_cpp
assert "drawLookbookComparison" in fit_cpp and "saveSelectedLookbookMetadata" in fit_cpp
assign_compare = fit_cpp[fit_cpp.index("void FSForMeFittingRoom::assignLookbookCompareSlot("):
                         fit_cpp.index("void FSForMeFittingRoom::drawLookbookComparison()")]
compare_draw = fit_cpp[fit_cpp.index("void FSForMeFittingRoom::drawLookbookComparison()"):
                       fit_cpp.index("void FSForMeFittingRoom::rebuildLookbook()")]
for slot in ("A", "B"):
    assert f'mLookbookCompare{slot}Width = (*it)["width"].asInteger();' in assign_compare
    assert f'mLookbookCompare{slot}Height = (*it)["height"].asInteger();' in assign_compare
assert "rect.getWidth() < 4 || rect.getHeight() < 3" in compare_draw
assert "ForMeHUD::lookbookAspectFit(halves[0].getWidth(), halves[0].getHeight()," in compare_draw
assert "ForMeHUD::lookbookAspectFit(halves[1].getWidth(), halves[1].getHeight()," in compare_draw
assert "mLookbookCompareAWidth, mLookbookCompareAHeight)" in compare_draw
assert "mLookbookCompareBWidth, mLookbookCompareBHeight)" in compare_draw
assert compare_draw.index("if (fits[0].width == 0 && fits[1].width == 0) return;") < compare_draw.index("LLGLSUIDefault ui_state;")
assert compare_draw.index("if (fit.width == 0 || fit.height == 0) continue;") < compare_draw.index("gGL.getTexUnit(0)->bind(textures[i]);")
assert "const S32 left = halves[i].mLeft + fit.x;" in compare_draw
assert "const S32 bottom = halves[i].mBottom + fit.y;" in compare_draw
assert "const LLRect fitted(left, bottom + fit.height, left + fit.width, bottom);" in compare_draw
expected_vertices = (
    "gGL.texCoord2f(0.f, 1.f); gGL.vertex2i(fitted.mLeft, fitted.mTop);",
    "gGL.texCoord2f(0.f, 0.f); gGL.vertex2i(fitted.mLeft, fitted.mBottom);",
    "gGL.texCoord2f(1.f, 0.f); gGL.vertex2i(fitted.mRight, fitted.mBottom);",
    "gGL.texCoord2f(1.f, 0.f); gGL.vertex2i(fitted.mRight, fitted.mBottom);",
    "gGL.texCoord2f(1.f, 1.f); gGL.vertex2i(fitted.mRight, fitted.mTop);",
    "gGL.texCoord2f(0.f, 1.f); gGL.vertex2i(fitted.mLeft, fitted.mTop);",
)
actual_vertices = tuple(line.strip() for line in compare_draw.splitlines() if "gGL.vertex2i(" in line)
assert actual_vertices == expected_vertices
assert compare_draw.count("gGL.texCoord2f(") == 6
assert "gGL.getTexUnit(0)->unbind(LLTexUnit::TT_TEXTURE);" in compare_draw
assert "lookbook_filter_category" in fit_cpp and "mLookbookFilterCategory" in fit_cpp
assert "mFilteredLookbookEntries" in fit_cpp and "mLookbookFavoritesOnly" in fit_cpp
assert 'entry["favorite"] = false' in fit_cpp and '["favorite"].asBoolean()' in fit_cpp
assert "lookbook_toggle_favorite" in fit_cpp and "lookbook_favorites_only" in fit_cpp
assert "lookbook_wear_outfit" in fit_cpp and "wearInventoryCategoryOnAvatar(outfit, false)" in fit_cpp
assert "lookbook_fullscreen" in fit_cpp and "mLookbookFullscreenMode" in fit_cpp
assert "handleKeyHere(KEY key, MASK mask)" in fit_cpp and "KEY_LEFT" in fit_cpp and "KEY_RIGHT" in fit_cpp and "KEY_ESCAPE" in fit_cpp
assert "navigateLookbookPhoto" in fit_cpp and "setLookbookFullscreenMode" in fit_cpp
assert "mLookbookOldestFirst" in fit_cpp and "lookbook_sort_order" in fit_cpp
assert 'getChild<LLComboBox>("lookbook_filter_day")->setCommitCallback' in fit_cpp
assert "ForMeHUD::lookbookDaySelection(timestamps, mLookbookFilterDay, mLookbookOldestFirst)" in fit_cpp
assert 'timestamps.push_back((*it)["captured_at"].asString())' in fit_cpp
assert "mFilteredLookbookEntries.append(eligible_entries[index]);" in fit_cpp
assert 'day_filter->setValue(LLSD(mLookbookFilterDay));' in fit_cpp
rebuild_lookbook = fit_cpp[fit_cpp.index("void FSForMeFittingRoom::rebuildLookbook()"):
                           fit_cpp.index("void FSForMeFittingRoom::drawLookbookThumbnails()")]
assert "ForMeHUD::lookbookPageCount(count, LOOKBOOK_THUMBNAIL_SLOTS)" in rebuild_lookbook
assert "ForMeHUD::lookbookThumbnailIndex(" in rebuild_lookbook
assert "const LLSD& filtered = mFilteredLookbookEntries;" in rebuild_lookbook
assert "if (index < 0 || index >= count)" in rebuild_lookbook
assert rebuild_lookbook.index("button->setEnabled(false);") < rebuild_lookbook.index("const LLSD& entry = filtered[index];")
assert rebuild_lookbook.index("const LLSD& entry = filtered[index];") < rebuild_lookbook.index("getFetchedTextureFromFile(")
assert "mFilteredLookbookEntries[index]" not in rebuild_lookbook
assert rebuild_lookbook.index('const bool day_filter_active = mLookbookFilterDay != "all";') < rebuild_lookbook.index("mLookbookFilterDay = days.selected;")
date_scope = rebuild_lookbook[rebuild_lookbook.index("if (day_filter_active"):rebuild_lookbook.index('getChild<LLButton>("lookbook_delete")->setEnabled(!mSelectedLookbookId.empty());')]
assert 'day_filter_active && !mSelectedLookbookId.empty()' in date_scope
assert "const LLSD& visible_entries = mFilteredLookbookEntries;" in date_scope
assert '(*it)["id"].asString() == mSelectedLookbookId' in date_scope
assert "if (!selected_visible)" in date_scope
assert "mSelectedLookbookId.clear();" in date_scope
assert "mLookbookPreviewTexture = nullptr;" in date_scope
assert "setLookbookFullscreenMode(false);" in date_scope
for selected_action in ("lookbook_delete", "lookbook_toggle_favorite", "lookbook_wear_outfit",
                        "lookbook_save_metadata", "lookbook_compare_a", "lookbook_compare_b", "lookbook_fullscreen"):
    assert f'"{selected_action}"' in date_scope
assert "getChild<LLButton>(name)->setEnabled(false);" in date_scope
assert "mLookbookCompareAId" not in date_scope and "mLookbookCompareBId" not in date_scope

assert "lookbook_history_date" in fit_cpp and "captured_at" in fit_cpp
assert "assignLookbookCompareSlot" in fit_cpp and 'entry["category"] = "Everyday"' in fit_cpp
assert 'entry["notes"] = ""' in fit_cpp and 'entry["title"] = outfit_name' in fit_cpp
child(fit_en, "lookbook_thumb_3")
assert "lookbook_entries" not in (XUI / "en/floater_forme_fitting_room.xml").read_text()
assert "png->save(image_path)" in fit_cpp
assert "GL_PACK_ALIGNMENT" in fit_cpp and "verticalFlip" in fit_cpp
assert "LLImagePNG" in fit_cpp and "png->save(image_path)" in fit_cpp
assert "compare_summary" in fit_cpp and "compare_only_a" in fit_cpp and "compare_only_b" in fit_cpp
assert "const S32 omitted = total - static_cast<S32>(names.size())" in fit_cpp
assert "Сравнение готово" in fit_cpp
assert "names.size() < 4" in fit_cpp
assert "WORN_ITEM_SLOTS" in fit_cpp and "page_count" in fit_cpp
assert "page_start" in fit_cpp and "mWornPage" in fit_cpp
assert "mWornPage = 0" in fit_cpp and "mCategory == category" in fit_cpp
assert "worn_page_previous" in fit_cpp and "worn_page_next" in fit_cpp
assert "fitting_compare_outfits" in fit_cpp and "compare_outfit_a" in fit_cpp and "compare_outfit_b" in fit_cpp
assert "matchesCategory" in fit_cpp and "setCategory" in fit_cpp
assert "worn_filter_shape" in fit_cpp and "worn_filter_skin" in fit_cpp
assert "worn_filter_hair" in fit_cpp and "worn_filter_eyes" in fit_cpp
assert "getWearableType()" in fit_cpp and "LLWearableType::WT_SKIN" in fit_cpp
assert "LLWearableType::WT_SHIRT" in fit_cpp and "LLWearableType::WT_PANTS" in fit_cpp
assert "LLWearableType::WT_SHOES" in fit_cpp and "LLWearableType::WT_UNIVERSAL" in fit_cpp
assert 'showInstance("forme_inventory")' in fit_cpp
assert '#include "lldynamictexture.h"' in fit_cpp
assert "LLViewerDynamicTexture(512, 307" in fit_cpp
assert "setViewNoBroadcast(0.78539816f)" in fit_cpp
assert "generateImpostor(avatar, true, false)" in fit_cpp
assert "localRectToOtherView" in fit_cpp
assert "setPerspective(false, 0, 0, getWidth(), getHeight()" in fit_cpp
assert "setOriginAndLookAt" in fit_cpp and "needsRender() override" in fit_cpp
preview_class = fit_cpp[fit_cpp.index("class FSForMeAvatarPreview final"):fit_cpp.index("namespace\n{", fit_cpp.index("class FSForMeAvatarPreview final"))]
assert "friend class FSForMeAvatarPreview;" in fit_header
assert "explicit FSForMeAvatarPreview(const FSForMeFittingRoom& owner)" in preview_class
assert "mOwner(owner)" in preview_class and "const FSForMeFittingRoom& mOwner;" in preview_class
assert "new FSForMeAvatarPreview(*this)" in fit_cpp
assert "delete mAvatarPreview;" in fit_cpp
assert "ForMeHUD::avatarPreviewShouldRender(mActive, mOwner.isInVisibleChain(), mOwner.isMinimized()," in preview_class
assert "mOwner.mLookbookPreviewMode, mOwner.mLookbookCompareMode, mOwner.mLookbookFullscreenMode," in preview_class
assert "if (!needsRender() || !avatar || avatar->isDead() || avatar->mDrawable.isNull())" in preview_class
assert preview_class.index("if (!needsRender()") < preview_class.index("LLViewerCamera* camera")
assert "void requestCapture() { mCaptureRequested = true; }" in preview_class
assert "if (mCaptureRequested)" in preview_class
assert preview_class.index("mCapturedImage = image;") < preview_class.index("mCaptureRequested = false;", preview_class.index("mCapturedImage = image;"))
dynamic_cpp = (ROOT / "indra/newview/lldynamictexture.cpp").read_text()
assert dynamic_cpp.index("if (dynamicTexture->needsRender())") < dynamic_cpp.index("dynamicTexture->preRender()") < dynamic_cpp.index("if (dynamicTexture->render())")
assert "LLViewerDynamicTexture::sInstances[order].erase(this);" in dynamic_cpp
assert "avatar->mDrawable.isNull()" in fit_cpp
assert "setPreviewActive(!isMinimized())" in fit_cpp
assert fit_en.get("height") == "730" and fit_ru.get("height") == "730"
assert fit_en.get("min_width") == "980" and fit_ru.get("min_width") == "980"
assert fit_en.get("min_height") == "730" and fit_ru.get("min_height") == "730"
assert "gAgentCamera" not in fit_cpp
assert "handleMouseDown" in fit_cpp and "handleMouseUp" in fit_cpp
assert "const std::string outfit_filter =" in fit_cpp
assert "MASK_LEFT" not in fit_cpp
assert "handleHover" in fit_cpp and "handleScrollWheel" in fit_cpp
assert "mAvatarPreview->rotate" in fit_cpp and "mAvatarPreview->tilt" in fit_cpp
assert "adjustCameraZoom" in fit_cpp and "mLastPreviewMouseY" in fit_cpp
assert "FSForMeAvatarPreview* mAvatarPreview" in fit_header
assert "LLThumbnailCtrl" in fit_cpp and "getThumbnailUUID()" in fit_cpp
for locale in ("en", "ru"):
    fit_ui = ET.parse(XUI / locale / "floater_forme_fitting_room.xml").getroot()
    canvas = child(fit_ui, "avatar_preview_canvas")
    for name in ("worn_filter_all", "worn_filter_clothing", "worn_filter_shape", "worn_filter_skin", "worn_filter_hair", "worn_filter_eyes", "worn_filter_accessories"):
        child(fit_ui, name)
    child(fit_ui, "avatar_preview_loading")
    child(fit_ui, "compare_outfit_a")
    child(fit_ui, "compare_outfit_b")
    child(fit_ui, "fitting_compare_outfits")
    child(fit_ui, "fitting_open_photo_studio")
    child(fit_ui, "fitting_capture_preview")
    child(fit_ui, "lookbook_thumb_0")
    child(fit_ui, "lookbook_thumb_1")
    child(fit_ui, "lookbook_thumb_2")
    child(fit_ui, "lookbook_thumb_3")
    child(fit_ui, "lookbook_prev")
    child(fit_ui, "lookbook_next")
    child(fit_ui, "lookbook_view_avatar")
    child(fit_ui, "lookbook_page_label")
    child(fit_ui, "lookbook_delete")
    child(fit_ui, "lookbook_title")
    child(fit_ui, "lookbook_notes")
    child(fit_ui, "lookbook_category")
    child(fit_ui, "lookbook_filter_category")
    child(fit_ui, "lookbook_favorites_only")
    child(fit_ui, "lookbook_toggle_favorite")
    child(fit_ui, "lookbook_wear_outfit")
    child(fit_ui, "lookbook_fullscreen")
    child(fit_ui, "lookbook_sort_order")
    child(fit_ui, "lookbook_history_date")
    day_filter = child(fit_ui, "lookbook_filter_day")
    assert day_filter.tag == "combo_box" and day_filter.get("allow_text_entry") == "false"
    assert "UTC" in child(fit_ui, "lookbook_all_days").text
    assert child(fit_ui, "lookbook_unknown_day").text
    # Both active locales must preserve distinct clickable rectangles within
    # the fixed Lookbook surface at the floater's minimum dimensions.
    surface = child(fit_ui, "save_surface")
    rects = []
    for node in surface:
        x, y, w, h = (int(node.get(key)) for key in ("left", "top", "width", "height"))
        assert x >= 0 and y >= 0 and w > 0 and h > 0
        assert x + w <= int(surface.get("width")) and y + h <= int(surface.get("height"))
        rects.append((node.get("name"), x, y, x + w, y + h))
    for i, (name, x1, y1, x2, y2) in enumerate(rects):
        for other, a1, b1, a2, b2 in rects[i + 1:]:
            assert x2 <= a1 or a2 <= x1 or y2 <= b1 or b2 <= y1, (locale, name, other)
    assert int(surface.get("left")) + int(surface.get("width")) <= int(fit_ui.get("min_width"))
    assert int(surface.get("top")) + int(surface.get("height")) <= int(fit_ui.get("min_height"))
    child(fit_ui, "lookbook_save_metadata")
    child(fit_ui, "lookbook_compare_a")
    child(fit_ui, "lookbook_compare_b")
    child(fit_ui, "lookbook_compare")
    assert child(fit_ui, "lookbook_title").get("width") == "130"
    assert child(fit_ui, "lookbook_filter_category").get("top") == "34"
    assert child(fit_ui, "lookbook_favorites_only").get("top") == "34"
    assert child(fit_ui, "lookbook_toggle_favorite").get("width") == "72"
    assert child(fit_ui, "fitting_capture_preview").get("top") == "350"
    assert child(fit_ui, "avatar_stage").get("height") == "536"
    # Root panels must not occlude one another at the minimum client size.
    # The loading hint intentionally overlays the 3D canvas, never a button.
    check_rects(fit_ui, [node for node in fit_ui if node.tag != "floater.string"])
    for panel in ("avatar_stage", "wardrobe_surface"):
        surface = child(fit_ui, panel)
        check_rects(surface, list(surface), (frozenset(("avatar_preview_canvas", "avatar_preview_loading")),))
    assert child(fit_ui, "wardrobe_surface").get("left") == "18"
    assert child(fit_ui, "avatar_stage").get("left") == "562"
    child(fit_ui, "fitting_capture_preview")
    child(fit_ui, "compare_summary")
    child(fit_ui, "compare_only_a")
    child(fit_ui, "compare_only_b")
    child(fit_ui, "fitting_move_saved_to_trash")
    child(fit_ui, "saved_outfit_filter")
    child(fit_ui, "saved_outfit_filter_clear")
    child(fit_ui, "saved_outfit_details")
    child(fit_ui, "worn_page_previous")
    child(fit_ui, "worn_page_next")
    child(fit_ui, "worn_page_label")
    assert canvas.get("width") == "350" and canvas.get("height") == "210"
    for name in ("fitting_camera_front", "fitting_camera_rear", "fitting_camera_three_quarter",
                 "fitting_camera_reset", "fitting_camera_zoom_out", "fitting_camera_zoom_in",
                 "fitting_camera_rotate_left", "fitting_camera_rotate_right"):
        child(fit_ui, name)
    for index in range(16):
        child(fit_ui, "worn_thumbnail_%d" % index)
assert 'LLFloaterReg::add("forme_fitting_room", "floater_forme_fitting_room.xml"' in registry
assert "fsforme_fittingroom.cpp" in cmake and "fsforme_fittingroom.h" in cmake
for locale in ("en", "ru"):
    sidebar = ET.parse(XUI / locale / "panel_forme_sidebar.xml").getroot()
    home = ET.parse(XUI / locale / "panel_sidetray_home_tab.xml").getroot()
    assert child(sidebar, "forme_sidebar_fitting_room") is not None
    assert child(home, "forme_home_open_fitting_room") is not None
fitting_route = child(ET.parse(XUI / "en/panel_forme_sidebar.xml").getroot(), "forme_sidebar_fitting_room").find("button.commit_callback")
assert fitting_route.get("function") == "ForMe.Navigate" and fitting_route.get("parameter") == "style"
assert child(ET.parse(XUI / "en/panel_sidetray_home_tab.xml").getroot(), "forme_home_open_fitting_room").find("button.commit_callback").get("parameter") == "forme_fitting_room"
print("PASS independent ForMe fitting room: live COF observer, take-off, inventory handoff, outfit save, locales and navigation")

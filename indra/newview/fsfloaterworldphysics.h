/** Copyright (c) 2026 ForMe.World contributors. LGPL-2.1-or-later. */
#ifndef FS_FLOATER_WORLD_PHYSICS_H
#define FS_FLOATER_WORLD_PHYSICS_H
#include "llfloater.h"
class FSFloaterWorldPhysics final : public LLFloater
{
public:
    explicit FSFloaterWorldPhysics(const LLSD& key) : LLFloater(key) {}
    bool postBuild() override;
    void onOpen(const LLSD& key) override;
    void onClose(bool app_quitting) override;
    void draw() override;
    void resetRegionContext();
private:
    void refresh() override;
    void apply();
    void preset();
    void populate(const LLSD& entity);
    void showFurniture(const LLUUID& part, bool success, const LLSD& response);
    void editFurniture(bool forget);
    void updateFurniturePreview();
    void clearFurniturePreview();
    void furnitureControls(bool enabled, bool canForget);
    void controls(bool enabled);
    LLUUID mTarget;
    LLSD mEntity;
    bool mPending = false;
    U64 mRequest = 0;
    U64 mFurnitureRequest = 0;
    LLUUID mFurniturePart;
    LLUUID mPreviewedPart;
    LLSD mFurniture;
    bool mFurniturePending = false;
};
#endif

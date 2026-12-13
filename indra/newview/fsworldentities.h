/** Copyright (c) 2026 ForMe.World contributors. LGPL-2.1-or-later. */
#ifndef FS_WORLD_ENTITIES_H
#define FS_WORLD_ENTITIES_H
#include "llsd.h"
#include "lluuid.h"
#include "formefurniturepreview.h"
#include <functional>
#include <optional>
namespace ForMeWorldEntities
{
using EntityCallback = std::function<void(bool,const LLSD&)>;
void readPhysicalObject(const LLUUID& id, EntityCallback done);
struct FurnitureZoneSample
{
    ForMeFurniturePreview::SurfaceDepths depths;
    bool loadMeasured;
};
std::optional<FurnitureZoneSample> readFurnitureZones(const LLSD& support);
void readFurnitureSupport(const LLUUID& part, EntityCallback done);
void setFurnitureSupport(const LLUUID& part, const std::string& revision, const LLSD& definition, EntityCallback done);
std::string furnitureCapability();
struct FurnitureSeatPose
{
    LLUUID part;
    LLUUID pillow;
    double headOffsetMeters = 0.;
    bool mattress = false;
};
FurnitureSeatPose furnitureSeatPose(const LLUUID& avatar, const LLUUID& linkset);
void setPhysicsProfile(const LLUUID& id, const std::string& revision, const LLSD& profile, EntityCallback done);
void update();
void invalidate();
LLSD entity(const LLUUID& id);
std::string capability();
void setMaterial(const LLUUID& id, const LLSD& material, std::function<void(bool,const std::string&)> done);
}
#endif

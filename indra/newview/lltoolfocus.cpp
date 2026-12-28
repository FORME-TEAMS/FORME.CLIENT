/**
 * @file lltoolfocus.cpp
 * @brief A tool to set the build focus point.
 *
 * $LicenseInfo:firstyear=2001&license=viewerlgpl$
 * Second Life Viewer Source Code
 * Copyright (C) 2010, Linden Research, Inc.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation;
 * version 2.1 of the License only.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
 *
 * Linden Research, Inc., 945 Battery Street, San Francisco, CA  94111  USA
 * $/LicenseInfo$
 */

#include "llviewerprecompiledheaders.h"

// File includes
#include "lltoolfocus.h"
#include <cmath>

// Library includes
#include "v3math.h"
#include "llfontgl.h"
#include "llui.h"

// Viewer includes
#include "llagent.h"
#include "llagentcamera.h"
#include "llbutton.h"
#include "llviewercontrol.h"
#include "llviewerinput.h"//<FS:JL> Mouse movement by Singularity
#include "lldrawable.h"
#include "lltooltip.h"
#include "llhudmanager.h"
#include "llfloatertools.h"
#include "llselectmgr.h"
#include "llstatusbar.h"
#include "lltoolmgr.h"
#include "llviewercamera.h"
#include "llviewerobject.h"
#include "llviewerwindow.h"
#include "llvoavatarself.h"
#include "llmorphview.h"
#include "llfloaterreg.h"
#include "llfloatercamera.h"
#include "llmenugl.h"
#include "llapp.h"
#include "llfocusmgr.h"
#include "llmodaldialog.h"
#include "llstartup.h"
#include "lltoolpie.h"
#include "llviewerjoystick.h"
#include "llwindow.h"
#include "pipeline.h"
#include "rlvactions.h"
#include "rlvhandler.h"

LLToolGameLook::LLToolGameLook() : LLTool("ForMeGameLook") {}

bool LLToolGameLook::permitted() const
{
    if (!gViewerWindow || !gViewerWindow->getWindow() || gDisconnected ||
        LLStartUp::getStartupState() != STATE_STARTED || !gAgent.isInitialized() ||
        gAgent.getTeleportState() != LLAgent::TELEPORT_NONE ||
        !isAgentAvatarValid() || gAgentAvatarp->isSitting() ||
        !gAgentCamera.isInitialized() || !gAgentCamera.cameraThirdPerson() || !gAgentCamera.getFocusOnAvatar() ||
        !gPipeline.hasRenderDebugFeatureMask(LLPipeline::RENDER_DEBUG_FEATURE_UI) ||
        (gMorphView && gMorphView->getVisible()) || gSavedSettings.getBOOL("FreezeTime") ||
        !gFocusMgr.getAppHasFocus() || gFocusMgr.getKeyboardFocus() || gFocusMgr.getTopCtrl() ||
        gFocusMgr.focusLocked() || LLModalDialog::activeCount() ||
        LLViewerJoystick::getInstance()->getOverrideCamera() || LLFloaterCamera::inFreeCameraMode() ||
        RlvActions::isCameraPresetLocked() || RlvActions::isCameraDistanceClamped() ||
        RlvActions::isCameraFOVClamped() || gRlvHandler.hasBehaviour(RLV_BHVR_SETCAM_UNLOCK))
        return false;
    const auto* hud = gViewerWindow->getMainView() ?
        gViewerWindow->getMainView()->findChildView("forme_inworld_hud", false) : nullptr;
    auto* window = gViewerWindow->getWindow();
    const S32 warp = gSavedSettings.getS32("MouseWarpMode");
    return hud && hud->isInVisibleChain() && window->getVisible() && !window->getMinimized() &&
        (warp == 1 || (warp == 0 && window->isWrapMouse())) &&
        gViewerWindow->getWorldViewWidthScaled() > 0 && gViewerWindow->getWorldViewHeightScaled() > 0 &&
        LLToolMgr::getInstance()->getBaseTool() == LLToolPie::getInstance() &&
        LLToolMgr::getInstance()->getCurrentTool() == LLToolPie::getInstance();
}

bool LLToolGameLook::activeAndPermitted()
{
    return mOwnCursor && hasMouseCapture() && permitted() &&
        gViewerWindow->getCursorHidden() && gViewerWindow->getWindow()->isCursorHidden();
}

bool LLToolGameLook::refreshViewport()
{
    const LLRect scaled = gViewerWindow->getWorldViewRectScaled();
    const LLRect raw = gViewerWindow->getWorldViewRectRaw();
    const LLVector2 scale = gViewerWindow->getDisplayScale();
    const bool changed = scaled != mCaptureWorldScaled || raw != mCaptureWorldRaw ||
        scale != mCaptureScale;
    mCaptureWorldScaled = scaled;
    mCaptureWorldRaw = raw;
    mCaptureScale = scale;
    return changed;
}

bool LLToolGameLook::start()
{
    if (!permitted() || gFocusMgr.getMouseCapture() || gViewerWindow->getCursorHidden() ||
        gViewerWindow->getWindow()->isCursorHidden() || gViewerWindow->getLeftMouseDown() ||
        gViewerWindow->getMiddleMouseDown() || gViewerWindow->getRightMouseDown())
        return false;
    setMouseCapture(true);
    if (!hasMouseCapture()) return false;
    mOwnCursor = true;
    gViewerWindow->hideCursor();
    if (!activeAndPermitted())
    {
        cancel();
        return false;
    }
    refreshViewport();
    gViewerWindow->moveCursorToCenter();
    return true;
}

bool LLToolGameLook::toggle()
{
    if (cancel()) return true;
    return getInstance()->start();
}

bool LLToolGameLook::cancel()
{
    if (!instanceExists() || !getInstance()->hasMouseCapture()) return false;
    // Native capture loss calls onMouseCaptureLost; never clear another owner.
    getInstance()->setMouseCapture(false);
    return true;
}

void LLToolGameLook::validateActive(bool ui_enabled)
{
    // A swallowed down still owns its matching up after a disconnect or
    // teleport. Only a new physical down, focus loss or teardown retires it.
    if (instanceExists() && getInstance()->hasMouseCapture() &&
        (!ui_enabled || !getInstance()->activeAndPermitted()))
        cancel();
}

void LLToolGameLook::onMouseCaptureLost()
{
    if (!mOwnCursor) return;
    mOwnCursor = false;
    // Mouselook and the native camera tool have their own cursor lifecycle.
    // Do not show their cursor if either has taken over the input.
    if (gViewerWindow && !gAgentCamera.cameraMouselook() &&
        (!LLToolCamera::instanceExists() || gFocusMgr.getMouseCapture() != LLToolCamera::getInstance()))
        gViewerWindow->showCursor();
}

bool LLToolGameLook::handleHover(S32, S32, MASK)
{
    if (!activeAndPermitted())
    {
        cancel();
        return false;
    }
    // updateUI updates the viewport before hover. Old-origin motion is not
    // valid for a resized/repositioned or newly scaled viewport.
    if (refreshViewport())
    {
        gViewerWindow->moveCursorToCenter();
        return true;
    }
    const S32 dx = gViewerWindow->getCurrentMouseDX(), dy = gViewerWindow->getCurrentMouseDY();
    static LLCachedControl<F32> sensitivity_setting(gSavedSettings, "ForMeGameLookSensitivity");
    static LLCachedControl<F32> vertical_setting(gSavedSettings, "ForMeGameLookVerticalScale");
    static LLCachedControl<bool> invert_vertical(gSavedSettings, "ForMeGameLookInvertVertical");
    const F32 raw_sensitivity = sensitivity_setting, raw_vertical = vertical_setting;
    const F32 sensitivity = std::isfinite(raw_sensitivity) ? llclamp(raw_sensitivity, 0.25f, 3.f) : 1.f;
    const F32 vertical = std::isfinite(raw_vertical) ? llclamp(raw_vertical, 0.25f, 2.f) : 1.f;
    const F32 radians_per_pixel = (360.f * DEG_TO_RAD / gViewerWindow->getWorldViewWidthScaled()) * sensitivity;
    // Reuse the native orbit factor at 1.0 and native orientation operations.
    // A malformed saved value is bounded for this calculation, not rewritten.
    if (dx) gAgentCamera.cameraOrbitAround(-static_cast<F32>(dx) * radians_per_pixel);
    if (dy)
    {
        const F32 pitch_pixels = invert_vertical ? static_cast<F32>(dy) : -static_cast<F32>(dy);
        gAgentCamera.cameraOrbitOver(pitch_pixels * (radians_per_pixel * vertical));
    }
    gViewerWindow->moveCursorToCenter();
    return true;
}

void LLToolGameLook::clearPendingExitClicks()
{
    if (!instanceExists()) return;
    getInstance()->mPendingLeft = false;
    getInstance()->mPendingMiddle = false;
    getInstance()->mPendingRight = false;
    getInstance()->mSuppressNextDoubleLeft = false;
}

bool LLToolGameLook::consumeExitClick(EMouseClickType clicktype, bool down)
{
    if (!instanceExists()) return false;
    auto* look = getInstance();
    // Native double-click events are followed by a normal left-button release.
    bool* pending = (clicktype == CLICK_LEFT || clicktype == CLICK_DOUBLELEFT) ?
        &look->mPendingLeft : clicktype == CLICK_MIDDLE ? &look->mPendingMiddle :
        clicktype == CLICK_RIGHT ? &look->mPendingRight : nullptr;
    if (!pending) return false;
    if (down)
    {
        // A new physical down retires an unmatched previous sequence.
        // An eligible RMB down follows the native pie-menu path. If state
        // becomes invalid before the captor is dispatched, the captor rechecks.
        const bool suppressed_double = clicktype == CLICK_DOUBLELEFT && look->mSuppressNextDoubleLeft;
        *pending = suppressed_double || (look->hasMouseCapture() &&
            (clicktype != CLICK_RIGHT || !look->activeAndPermitted()));
        // A platform double-click may follow a swallowed left down/up even
        // after capture has ended. Retire that click sequence once; a real
        // new left down starts a fresh sequence and removes this suppression.
        if (clicktype == CLICK_LEFT) look->mSuppressNextDoubleLeft = *pending;
        else if (clicktype == CLICK_DOUBLELEFT) look->mSuppressNextDoubleLeft = false;
        if (*pending) cancel();
        return *pending;
    }
    const bool consume = *pending;
    *pending = false;
    return consume;
}

bool LLToolGameLook::handleAnyMouseClick(S32, S32, MASK, EMouseClickType clicktype, bool down)
{
    // ViewerWindow normally consumes the matching exit-click pair before
    // dispatch. Recheck RMB eligibility in case state changed since that gate.
    if (consumeExitClick(clicktype, down)) return true;
    const bool allowed = activeAndPermitted();
    cancel();
    if (down && clicktype == CLICK_RIGHT)
    {
        if (allowed && !gFocusMgr.getMouseCapture()) return false;
        mPendingRight = true;
        return true;
    }
    return !down;
}

bool LLToolGameLook::handleScrollWheel(S32, S32, S32 clicks)
{
    if (!activeAndPermitted() || !gKeyboard)
    {
        cancel();
        return true;
    }
    if (!clicks) return true;

    // Counting selected objects also removes stale nodes.
    LLObjectSelectionHandle selection = LLSelectMgr::getInstance()->getSelection();
    if (gKeyboard->currentMask(true) != MASK_NONE ||
        (selection->getObjectCount() && selection->getSelectType() == SELECT_TYPE_HUD))
    {
        // Modified wheel and HUD selections retain the prior visible-cursor
        // routing. They are not hidden world-camera zooms.
        cancel();
        if (!gFocusMgr.getMouseCapture()) gViewerWindow->handleScrollWheel(clicks);
        return true;
    }

    // The existing camera wheel implementation owns zoom limits/preferences.
    // Its accepted mouselook transition releases our cursor before changing mode.
    // No UI redispatch: the hidden cursor must not scroll an underlying panel.
    gAgentCamera.handleScrollWheel(clicks);
    if (hasMouseCapture() && !activeAndPermitted()) cancel();
    return true;
}

// Globals
bool gCameraBtnZoom = true;
bool gCameraBtnOrbit = false;
bool gCameraBtnPan = false;

const S32 SLOP_RANGE = 4;

//
// Camera - shared functionality
//

LLToolCamera::LLToolCamera()
:   LLTool(std::string("Camera")),
    mAccumX(0),
    mAccumY(0),
    mMouseDownX(0),
    mMouseDownY(0),
    mOutsideSlopX(false),
    mOutsideSlopY(false),
    mValidClickPoint(false),
    mClickPickPending(false),
    mValidSelection(false),
    mMouseSteering(false),
    mMouseUpX(0),
    mMouseUpY(0),
    mMouseUpMask(MASK_NONE)
{ }


LLToolCamera::~LLToolCamera()
{ }

// virtual
void LLToolCamera::handleSelect()
{
    if (gFloaterTools)
    {
        gFloaterTools->setStatusText("camera");
        // in case we start from tools floater, we count any selection as valid
        mValidSelection = gFloaterTools->getVisible();
    }
}

// virtual
void LLToolCamera::handleDeselect()
{
//  gAgent.setLookingAtAvatar(false);

    // Make sure that temporary selection won't pass anywhere except pie tool.
    MASK override_mask = gKeyboard ? gKeyboard->currentMask(true) : 0;
    if (!mValidSelection && (override_mask != MASK_NONE || (gFloaterTools && gFloaterTools->getVisible())))
    {
        LLMenuGL::sMenuContainer->hideMenus();
        LLSelectMgr::getInstance()->validateSelection();
    }
}

bool LLToolCamera::handleMouseDown(S32 x, S32 y, MASK mask)
{
    // Ensure a mouseup
    setMouseCapture(true);

    // call the base class to propogate info to sim
    LLTool::handleMouseDown(x, y, mask);

    mAccumX = 0;
    mAccumY = 0;

    mOutsideSlopX = false;
    mOutsideSlopY = false;

    mValidClickPoint = false;

    // Sometimes Windows issues down and up events near simultaneously
    // without giving async pick a chance to trigged
    // Ex: mouse from numlock emulation
    mClickPickPending = true;

    // If mouse capture gets ripped away, claim we moused up
    // at the point we moused down. JC
    mMouseUpX = x;
    mMouseUpY = y;
    mMouseUpMask = mask;

    gViewerWindow->hideCursor();

    gViewerWindow->pickAsync(x, y, mask, pickCallback, /*bool pick_transparent*/ false, /*bool pick_rigged*/ false, /*bool pick_unselectable*/ true);

    return true;
}

void LLToolCamera::pickCallback(const LLPickInfo& pick_info)
{
    LLToolCamera* camera = LLToolCamera::getInstance();
    if (!camera->mClickPickPending)
    {
        return;
    }
    camera->mClickPickPending = false;

    camera->mMouseDownX = pick_info.mMousePt.mX;
    camera->mMouseDownY = pick_info.mMousePt.mY;

    gViewerWindow->moveCursorToCenter();

    // Potentially recenter if click outside rectangle
    LLViewerObject* hit_obj = pick_info.getObject();

    // Check for hit the sky, or some other invalid point
    if (!hit_obj && pick_info.mPosGlobal.isExactlyZero())
    {
        camera->mValidClickPoint = false;
        return;
    }

    // check for hud attachments
    if (hit_obj && hit_obj->isHUDAttachment())
    {
        LLObjectSelectionHandle selection = LLSelectMgr::getInstance()->getSelection();
        if (!selection->getObjectCount() || selection->getSelectType() != SELECT_TYPE_HUD)
        {
            camera->mValidClickPoint = false;
            return;
        }
    }

    if( CAMERA_MODE_CUSTOMIZE_AVATAR == gAgentCamera.getCameraMode() )
    {
        bool good_customize_avatar_hit = false;
        if( hit_obj )
        {
            if (isAgentAvatarValid() && (hit_obj == gAgentAvatarp))
            {
                // It's you
                good_customize_avatar_hit = true;
            }
            else if (hit_obj->isAttachment() && hit_obj->permYouOwner())
            {
                // It's an attachment that you're wearing
                good_customize_avatar_hit = true;
            }
        }

        if( !good_customize_avatar_hit )
        {
            camera->mValidClickPoint = false;
            return;
        }

        if( gMorphView )
        {
            gMorphView->setCameraDrivenByKeys( false );
        }
    }
    //RN: check to see if this is mouse-driving as opposed to ALT-zoom or Focus tool
    else if (pick_info.mKeyMask & MASK_ALT ||
            (LLToolMgr::getInstance()->getCurrentTool()->getName() == "Camera"))
    {
        LLViewerObject* hit_obj = pick_info.getObject();
        if (hit_obj)
        {
            // ...clicked on a world object, so focus at its position
            if (!hit_obj->isHUDAttachment())
            {
                gAgentCamera.setFocusOnAvatar(false, ANIMATE);
                gAgentCamera.setFocusGlobal(pick_info);
            }
        }
        else if (!pick_info.mPosGlobal.isExactlyZero())
        {
            // Hit the ground
            gAgentCamera.setFocusOnAvatar(false, ANIMATE);
            gAgentCamera.setFocusGlobal(pick_info);
        }

        bool zoom_tool = gCameraBtnZoom && (LLToolMgr::getInstance()->getBaseTool() == LLToolCamera::getInstance());
        // <FS:Ansariel> Replace frequently called gSavedSettings
        static LLCachedControl<bool> sFreezeTime(gSavedSettings, "FreezeTime");
        // </FS:Ansariel>
        if (!(pick_info.mKeyMask & MASK_ALT) &&
            !LLFloaterCamera::inFreeCameraMode() &&
            !zoom_tool &&
            gAgentCamera.cameraThirdPerson() &&
            gViewerWindow->getLeftMouseDown() &&
            // <FS:Ansariel> Replace frequently called gSavedSettings
            //!gSavedSettings.getBOOL("FreezeTime") &&
            !sFreezeTime &&
            // </FS:Ansariel>
            (hit_obj == gAgentAvatarp ||
             (hit_obj && hit_obj->isAttachment() && LLVOAvatar::findAvatarFromAttachment(hit_obj)->isSelf())))
        {
            LLToolCamera::getInstance()->mMouseSteering = true;
        }

    }

    camera->mValidClickPoint = true;

    if( CAMERA_MODE_CUSTOMIZE_AVATAR == gAgentCamera.getCameraMode() )
    {
        gAgentCamera.setFocusOnAvatar(false, false);

        LLVector3d cam_pos = gAgentCamera.getCameraPositionGlobal();

        gAgentCamera.setCameraPosAndFocusGlobal( cam_pos, pick_info.mPosGlobal, pick_info.mObjectID);
    }
}


// "Let go" of the mouse, for example on mouse up or when
// we lose mouse capture.  This ensures that cursor becomes visible
// if a modal dialog pops up during Alt-Zoom. JC
void LLToolCamera::releaseMouse()
{
    // Need to tell the sim that the mouse button is up, since this
    // tool is no longer working and cursor is visible (despite actual
    // mouse button status).
    LLTool::handleMouseUp(mMouseUpX, mMouseUpY, mMouseUpMask);

    gViewerWindow->showCursor();

    //for the situation when left click was performed on the Agent
    if (!LLFloaterCamera::inFreeCameraMode())
    {
        LLToolMgr::getInstance()->clearTransientTool();
    }

    mMouseSteering = false;
    mValidClickPoint = false;
    mOutsideSlopX = false;
    mOutsideSlopY = false;
}


bool LLToolCamera::handleMouseUp(S32 x, S32 y, MASK mask)
{
    // Claim that we're mousing up somewhere
    mMouseUpX = x;
    mMouseUpY = y;
    mMouseUpMask = mask;

    if (hasMouseCapture())
    {
        // Do not move camera if we haven't gotten a pick
        if (!mClickPickPending)
        {
            if (mValidClickPoint)
            {
                if (CAMERA_MODE_CUSTOMIZE_AVATAR == gAgentCamera.getCameraMode())
                {
                    LLCoordGL mouse_pos;
                    LLVector3 focus_pos = gAgent.getPosAgentFromGlobal(gAgentCamera.getFocusGlobal());
                    bool success = LLViewerCamera::getInstance()->projectPosAgentToScreen(focus_pos, mouse_pos);
                    if (success)
                    {
                        LLUI::getInstance()->setMousePositionScreen(mouse_pos.mX, mouse_pos.mY);
                    }
                }
                else if (mMouseSteering)
                {
                    LLUI::getInstance()->setMousePositionScreen(mMouseDownX, mMouseDownY);
                }
                else
                {
                    gViewerWindow->moveCursorToCenter();
                }
            }
            else
            {
                // not a valid zoomable object
                LLUI::getInstance()->setMousePositionScreen(mMouseDownX, mMouseDownY);
            }
        }

        // calls releaseMouse() internally
        setMouseCapture(false);
    }
    else
    {
        releaseMouse();
    }

    return true;
}

static bool right_hold_mouse_walk = false;//<FS:JL> Mouse movement by Singularity

bool LLToolCamera::handleHover(S32 x, S32 y, MASK mask)
{
    //<FS:JL> Mouse movement by Singularity
    if (right_hold_mouse_walk)
    {
        agent_push_forward(KEYSTATE_LEVEL);
    }
    //</FS:JL>

    S32 dx = gViewerWindow->getCurrentMouseDX();
    S32 dy = gViewerWindow->getCurrentMouseDY();

    if (hasMouseCapture() && mValidClickPoint)
    {
        mAccumX += llabs(dx);
        mAccumY += llabs(dy);

        if (mAccumX >= SLOP_RANGE)
        {
            mOutsideSlopX = true;
        }

        if (mAccumY >= SLOP_RANGE)
        {
            mOutsideSlopY = true;
        }
    }

    if (mOutsideSlopX || mOutsideSlopY)
    {
        if (!mValidClickPoint)
        {
            LL_DEBUGS("UserInput") << "hover handled by LLToolFocus [invalid point]" << LL_ENDL;
            gViewerWindow->setCursor(UI_CURSOR_NO);
            gViewerWindow->showCursor();
            return true;
        }

        if (gCameraBtnOrbit ||
            mask == MASK_ORBIT ||
            mask == (MASK_ALT | MASK_ORBIT))
        {
            // Orbit tool
            if (hasMouseCapture())
            {
                const F32 RADIANS_PER_PIXEL = 360.f * DEG_TO_RAD / gViewerWindow->getWorldViewWidthScaled();

                if (dx != 0)
                {
                    gAgentCamera.cameraOrbitAround( -dx * RADIANS_PER_PIXEL );
                }

                if (dy != 0)
                {
                    gAgentCamera.cameraOrbitOver( -dy * RADIANS_PER_PIXEL );
                }

                gViewerWindow->moveCursorToCenter();
            }
            LL_DEBUGS("UserInput") << "hover handled by LLToolFocus [active]" << LL_ENDL;
        }
        else if (   gCameraBtnPan ||
                    mask == MASK_PAN ||
                    mask == (MASK_PAN | MASK_ALT) )
        {
            // Pan tool
            if (hasMouseCapture())
            {
                LLVector3d camera_to_focus = gAgentCamera.getCameraPositionGlobal();
                camera_to_focus -= gAgentCamera.getFocusGlobal();
                F32 dist = (F32) camera_to_focus.normVec();

                // Fudge factor for pan
                F32 meters_per_pixel = 3.f * dist / gViewerWindow->getWorldViewWidthScaled();

                if (dx != 0)
                {
                    gAgentCamera.cameraPanLeft( dx * meters_per_pixel );
                }

                if (dy != 0)
                {
                    gAgentCamera.cameraPanUp( -dy * meters_per_pixel );
                }

                gViewerWindow->moveCursorToCenter();
            }
            LL_DEBUGS("UserInput") << "hover handled by LLToolPan" << LL_ENDL;
        }
        else if (gCameraBtnZoom)
        {
            // Zoom tool
            if (hasMouseCapture())
            {

                const F32 RADIANS_PER_PIXEL = 360.f * DEG_TO_RAD / gViewerWindow->getWorldViewWidthScaled();

                if (dx != 0)
                {
                    gAgentCamera.cameraOrbitAround( -dx * RADIANS_PER_PIXEL );
                }

                const F32 IN_FACTOR = 0.99f;

                if (dy != 0 && mOutsideSlopY )
                {
                    if (mMouseSteering)
                    {
                        gAgentCamera.cameraOrbitOver( -dy * RADIANS_PER_PIXEL );
                    }
                    else
                    {
                        gAgentCamera.cameraZoomIn((F32)pow( IN_FACTOR, dy ) );
                    }
                }

                gViewerWindow->moveCursorToCenter();
            }

            LL_DEBUGS("UserInput") << "hover handled by LLToolZoom" << LL_ENDL;
        }
    }

    if (gCameraBtnOrbit ||
        mask == MASK_ORBIT ||
        mask == (MASK_ALT | MASK_ORBIT))
    {
        gViewerWindow->setCursor(UI_CURSOR_TOOLCAMERA);
    }
    else if (   gCameraBtnPan ||
                mask == MASK_PAN ||
                mask == (MASK_PAN | MASK_ALT) )
    {
        gViewerWindow->setCursor(UI_CURSOR_TOOLPAN);
    }
    else
    {
        gViewerWindow->setCursor(UI_CURSOR_TOOLZOOMIN);
    }

    return true;
}

//<FS:JL> Mouse movement by Singularity
bool LLToolCamera::handleRightMouseDown(S32 x, S32 y, MASK mask)
{
    if (mMouseSteering)
    {
        agent_push_forward(KEYSTATE_DOWN);
        right_hold_mouse_walk = true;
        return true;
    }
    else
    {
        return false;
    }
}

bool LLToolCamera::handleRightMouseUp(S32 x, S32 y, MASK mask)
{
    if (mMouseSteering || right_hold_mouse_walk)
    {
        agent_push_forward(KEYSTATE_UP);
        right_hold_mouse_walk = false;
        return true;
    }
    else
    {
        return false;
    }
}
//</FS:JL>

void LLToolCamera::onMouseCaptureLost()
{
    releaseMouse();
    // <FS:Ansariel> Mouse movement by Singularity
    handleRightMouseUp(0,0,0);
}

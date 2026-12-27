/**
 * @file llpanelland.cpp
 * @brief Land information in the tool floater, NOT the "About Land" floater
 *
 * $LicenseInfo:firstyear=2002&license=viewerlgpl$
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

#include "llpanelland.h"

#include "llparcel.h"

#include "llagent.h"
#include "llbutton.h"
#include "llcheckboxctrl.h"
#include "llfloaterland.h"
#include "llfloaterreg.h"
#include "lltextbox.h"
#include "llviewercontrol.h"
#include "llviewerparcelmgr.h"
#include "llviewerregion.h"
#include "llviewerwindow.h"
#include "roles_constants.h"

#include "lluictrlfactory.h"

LLPanelLandSelectObserver* LLPanelLandInfo::sObserver = NULL;
LLPanelLandInfo* LLPanelLandInfo::sInstance = NULL;

class LLPanelLandSelectObserver : public LLParcelObserver
{
public:
    LLPanelLandSelectObserver() {}
    virtual ~LLPanelLandSelectObserver() {}
    virtual void changed() { LLPanelLandInfo::refreshAll(); }
};


bool    LLPanelLandInfo::postBuild()
{
    mButtonSubdivLand = getChild<LLButton>("button subdivide land");
    mButtonSubdivLand->setCommitCallback(boost::bind(&LLPanelLandInfo::onClickDivide, this));

    mButtonJoinLand = getChild<LLButton>("button join land");
    mButtonJoinLand->setCommitCallback(boost::bind(&LLPanelLandInfo::onClickJoin, this));

    mButtonAboutLand = getChild<LLButton>("button about land");
    mButtonAboutLand->setCommitCallback(boost::bind(&LLPanelLandInfo::onClickAbout, this));

    mCheckShowOwners = getChild<LLCheckBoxCtrl>("checkbox show owners");
    mCheckShowOwners->setValue(gSavedSettings.getBOOL("ShowParcelOwners"));

    mTextArea = getChild<LLTextBox>("label_area");

    return true;
}
//
// Methods
//
LLPanelLandInfo::LLPanelLandInfo()
:   LLPanel(),
    mCheckShowOwners(NULL)
{
    if (!sInstance)
    {
        sInstance = this;
    }
    if (!sObserver)
    {
        sObserver = new LLPanelLandSelectObserver();
        LLViewerParcelMgr::getInstance()->addObserver( sObserver );
    }

}


// virtual
LLPanelLandInfo::~LLPanelLandInfo()
{
    LLViewerParcelMgr::getInstance()->removeObserver( sObserver );
    delete sObserver;
    sObserver = NULL;

    sInstance = NULL;
}


// static
void LLPanelLandInfo::refreshAll()
{
    if (sInstance)
    {
        sInstance->refresh();
    }
}


// public
void LLPanelLandInfo::refresh()
{
    LLParcel* parcel = LLViewerParcelMgr::getInstance()->getParcelSelection()->getParcel();
    LLViewerRegion* regionp = LLViewerParcelMgr::getInstance()->getSelectionRegion();

    if (!parcel || !regionp)
    {
        mTextArea->setVisible(false);
        mButtonSubdivLand->setEnabled(false);
        mButtonJoinLand->setEnabled(false);
        mButtonAboutLand->setEnabled(false);
        return;
    }

    const bool owner_divide = LLViewerParcelMgr::isParcelOwnedByAgent(parcel, GP_LAND_DIVIDE_JOIN);
    const bool manager_divideable = gAgent.canManageEstate()
        && ((parcel->getOwnerID() == regionp->getOwner()) || owner_divide);

    if (regionp->getRegionFlag(REGION_FLAGS_ALLOW_PARCEL_CHANGES))
    {
        mButtonSubdivLand->setEnabled(owner_divide || manager_divideable || gAgent.isGodlike());
    }
    else
    {
        mButtonSubdivLand->setEnabled(manager_divideable || gAgent.isGodlike());
    }

    if (LLViewerParcelMgr::getInstance()->getSelectedArea() > PARCEL_UNIT_AREA
        && !LLViewerParcelMgr::getInstance()->getParcelSelection()->getWholeParcelSelected())
    {
        mButtonJoinLand->setEnabled(true);
    }
    else
    {
        LL_DEBUGS() << "Invalid selection for joining land" << LL_ENDL;
        mButtonJoinLand->setEnabled(false);
    }

    mButtonAboutLand->setEnabled(true);
    S32 area = 0;
    F32 dwell = DWELL_NAN;
    LLViewerParcelMgr::getInstance()->getDisplayInfo(&area, &dwell);
    mTextArea->setTextArg("[AREA]", llformat("%d", area));
    mTextArea->setVisible(true);
}


void LLPanelLandInfo::onClickDivide()
{
    LLViewerParcelMgr::getInstance()->startDivideLand();
}

void LLPanelLandInfo::onClickJoin()
{
    LLViewerParcelMgr::getInstance()->startJoinLand();
}

void LLPanelLandInfo::onClickAbout()
{
    // Promote the rectangle selection to a parcel selection
    if (!LLViewerParcelMgr::getInstance()->getParcelSelection()->getWholeParcelSelected())
    {
        LLViewerParcelMgr::getInstance()->selectParcelInRectangle();
    }

    LLFloaterReg::showInstance("about_land");
}

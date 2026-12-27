/**
 * @file llpanelgrouplandmoney.cpp
 * @brief Panel for group land and L$.
 *
 * $LicenseInfo:firstyear=2006&license=viewerlgpl$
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

#include "llpanelgrouplandmoney.h"

#include "lluiconstants.h"
#include "roles_constants.h"

#include "llparcel.h"
#include "llqueryflags.h"

#include "llagent.h"
#include "lliconctrl.h"
#include "llfloaterreg.h"
#include "lllineeditor.h"
#include "llproductinforequest.h"
#include "llscrolllistctrl.h"
#include "llscrolllistitem.h"
#include "llscrolllistcell.h"
#include "lltextbox.h"
#include "lltrans.h"
#include "lltrans.h"
#include "lluictrlfactory.h"

#include "llstatusbar.h"
#include "llfloaterworldmap.h"
#include "llviewermessage.h"

static LLPanelInjector<LLPanelGroupLandMoney> t_panel_group_money("panel_group_land_money");



class LLPanelGroupLandMoney::impl
{
public:
    impl(LLPanelGroupLandMoney& panel); //constructor
    virtual ~impl();

    void requestGroupLandInfo();

    int getStoredContribution();
    void setYourContributionTextField(int contrib);
    void setYourMaxContributionTextBox(int max);

    virtual void onMapButton();
    virtual bool applyContribution();
    virtual void processGroupLand(LLMessageSystem* msg);

    static void mapCallback(void* data);
    static void contributionCommitCallback(LLUICtrl* ctrl, void* userdata);
    static void contributionKeystrokeCallback(LLLineEditor* caller, void* userdata);

//member variables
public:
    LLPanelGroupLandMoney& mPanel;

    LLTextBox* mGroupOverLimitTextp;
    LLIconCtrl* mGroupOverLimitIconp;

    LLLineEditor* mYourContributionEditorp;

    LLButton* mMapButtonp;


    LLScrollListCtrl* mGroupParcelsp;

    LLUUID mTransID;

    bool mBeenActivated;
    bool mNeedsSendGroupLandRequest;
    bool mNeedsApply;

    std::string mCantViewParcelsText;
    std::string mEmptyParcelsText;
};

//*******************************************
//** LLPanelGroupLandMoney::impl Functions **
//*******************************************
LLPanelGroupLandMoney::impl::impl(LLPanelGroupLandMoney& panel)
    : mPanel(panel)
{
    mTransID = LLUUID::null;

    mBeenActivated = false;
    mNeedsSendGroupLandRequest = true;
    mNeedsApply = false;

    mYourContributionEditorp = NULL;
    mMapButtonp = NULL;
    mGroupParcelsp = NULL;
    mGroupOverLimitTextp = NULL;
    mGroupOverLimitIconp = NULL;

}

LLPanelGroupLandMoney::impl::~impl()
{
}

void LLPanelGroupLandMoney::impl::requestGroupLandInfo()
{
    U32 query_flags = DFQ_GROUP_OWNED;

    mTransID.generate();
    mGroupParcelsp->deleteAllItems();

    send_places_query(mPanel.mGroupID, mTransID, "", query_flags, LLParcel::C_ANY, "");
}

void LLPanelGroupLandMoney::impl::onMapButton()
{
    LLScrollListItem* itemp;
    itemp = mGroupParcelsp->getFirstSelected();
    if (!itemp) return;

    const LLScrollListCell* cellp;
    cellp = itemp->getColumn(itemp->getNumColumns() - 1);   // hidden column is last

    F32 global_x = 0.f;
    F32 global_y = 0.f;
    sscanf(cellp->getValue().asString().c_str(), "%f %f", &global_x, &global_y);

    // Hack: Use the agent's z-height
    F64 global_z = gAgent.getPositionGlobal().mdV[VZ];

    LLVector3d pos_global(global_x, global_y, global_z);
    LLFloaterWorldMap* worldmap_instance = LLFloaterWorldMap::getInstance();
    if(worldmap_instance)
    {
        worldmap_instance->trackLocation(pos_global);
        LLFloaterReg::showInstance("world_map", "center");
    }
}

bool LLPanelGroupLandMoney::impl::applyContribution()
{
    // calculate max donation, which is sum of available and current.
    S32 your_contribution = 0;
    S32 sqm_avail;

    your_contribution = getStoredContribution();
    sqm_avail = your_contribution;

    if(gStatusBar)
    {
        sqm_avail += gStatusBar->getSquareMetersLeft();
    }

    // get new contribution and compare to available
    S32 new_contribution = atoi(mYourContributionEditorp->getText().c_str());

    if( new_contribution != your_contribution &&
        new_contribution >= 0 &&
        new_contribution <= sqm_avail )
    {
        // update group info and server
        if(!gAgent.setGroupContribution(mPanel.mGroupID, new_contribution))
        {
            // should never happen...
            LL_WARNS() << "Unable to set contribution." << LL_ENDL;
            return false;
        }
    }
    else
    {
        //TODO: throw up some error message here and return?  right now we just
        //fail silently and force the previous value  -jwolk
        new_contribution =  your_contribution;
    }

    //set your contribution
    setYourContributionTextField(new_contribution);

    return true;
}

// Retrieves the land contribution for this agent that is currently
// stored in the database, NOT what is currently entered in the text field
int LLPanelGroupLandMoney::impl::getStoredContribution()
{
    LLGroupData group_data;

    group_data.mContribution = 0;
    gAgent.getGroupData(mPanel.mGroupID, group_data);

    return group_data.mContribution;
}

// Fills in the text field with the contribution, contrib
void LLPanelGroupLandMoney::impl::setYourContributionTextField(int contrib)
{
    std::string buffer = llformat("%d", contrib);

    if ( mYourContributionEditorp )
    {
        mYourContributionEditorp->setText(buffer);
    }
}

void LLPanelGroupLandMoney::impl::setYourMaxContributionTextBox(int max)
{
    mPanel.getChild<LLUICtrl>("your_contribution_max_value")->setTextArg("[AMOUNT]", llformat("%d", max));
}

//static
void LLPanelGroupLandMoney::impl::mapCallback(void* data)
{
    LLPanelGroupLandMoney::impl* selfp = (LLPanelGroupLandMoney::impl*) data;

    if ( selfp ) selfp->onMapButton();
}

void LLPanelGroupLandMoney::impl::contributionCommitCallback(LLUICtrl* ctrl,
                                                             void* userdata)
{
    LLPanelGroupLandMoney* tabp    = (LLPanelGroupLandMoney*) userdata;
    LLLineEditor*          editorp = (LLLineEditor*) ctrl;

    if ( tabp && editorp )
    {
        impl* self = tabp->mImplementationp;
        int your_contribution = 0;
        int new_contribution = 0;

        new_contribution= atoi(editorp->getText().c_str());
        your_contribution = self->getStoredContribution();

        //reset their junk data to be "good" data to us
        self->setYourContributionTextField(new_contribution);

        //check to see if they're contribution text has changed
        self->mNeedsApply = new_contribution != your_contribution;
        tabp->notifyObservers();
    }
}

void LLPanelGroupLandMoney::impl::contributionKeystrokeCallback(LLLineEditor* caller,
                                                                void* userdata)
{
    impl::contributionCommitCallback(caller, userdata);
}

//static
void LLPanelGroupLandMoney::impl::processGroupLand(LLMessageSystem* msg)
{
    S32 count = msg->getNumberOfBlocks("QueryData");
    if(count > 0)
    {
        S32 first_block = 0;

        LLUUID owner_id;
        LLUUID trans_id;

        msg->getUUID("QueryData", "OwnerID", owner_id, 0);
        msg->getUUID("TransactionData", "TransactionID", trans_id);

        if(owner_id.isNull())
        {
            // special block which has total contribution
            ++first_block;

            S32 committed = 0;
            S32 billable_area = 0;

            if(count == 1)
            {
                msg->getS32("QueryData", "BillableArea", committed, 0);
            }
            else
            {
                for(S32 i = first_block; i < count; ++i)
                {
                    msg->getS32("QueryData", "BillableArea", billable_area, i);
                    committed+=billable_area;
                }
            }

            S32 total_contribution;
            msg->getS32("QueryData", "ActualArea", total_contribution, 0);
            mPanel.getChild<LLUICtrl>("total_contributed_land_value")->setTextArg("[AREA]", llformat("%d", total_contribution));

            mPanel.getChild<LLUICtrl>("total_land_in_use_value")->setTextArg("[AREA]", llformat("%d", committed));
            S32 available = total_contribution - committed;
            mPanel.getChild<LLUICtrl>("land_available_value")->setTextArg("[AREA]", llformat("%d", available));


            if ( mGroupOverLimitTextp && mGroupOverLimitIconp )

            {
                mGroupOverLimitIconp->setVisible(available < 0);
                mGroupOverLimitTextp->setVisible(available < 0);
            }

        }

        if ( trans_id != mTransID ) return;

        // This power was removed to make group roles simpler
        //if ( !gAgent.hasPowerInGroup(mGroupID, GP_LAND_VIEW_OWNED) ) return;
        if (!gAgent.isInGroup(mPanel.mGroupID)) return;

        mGroupParcelsp->setCommentText(mEmptyParcelsText);

        std::string name;
        std::string desc;
        S32 actual_area;
        S32 billable_area;
        U8 flags;
        F32 global_x;
        F32 global_y;
        std::string sim_name;
        std::string land_sku;
        std::string land_type;

        for(S32 i = first_block; i < count; ++i)
        {
            msg->getUUID("QueryData", "OwnerID", owner_id, i);
            msg->getString("QueryData", "Name", name, i);
            msg->getString("QueryData", "Desc", desc, i);
            msg->getS32("QueryData", "ActualArea", actual_area, i);
            msg->getS32("QueryData", "BillableArea", billable_area, i);
            msg->getU8("QueryData", "Flags", flags, i);
            msg->getF32("QueryData", "GlobalX", global_x, i);
            msg->getF32("QueryData", "GlobalY", global_y, i);
            msg->getString("QueryData", "SimName", sim_name, i);

            if ( msg->getSizeFast(_PREHASH_QueryData, i, _PREHASH_ProductSKU) > 0 )
            {
                msg->getStringFast( _PREHASH_QueryData, _PREHASH_ProductSKU, land_sku, i);
                LL_INFOS() << "Land sku: " << land_sku << LL_ENDL;
                land_type = LLProductInfoRequestManager::instance().getDescriptionForSku(land_sku);
            }
            else
            {
                land_sku.clear();
                land_type = LLTrans::getString("land_type_unknown");
            }

            S32 region_x = ll_round(global_x) % REGION_WIDTH_UNITS;
            S32 region_y = ll_round(global_y) % REGION_WIDTH_UNITS;
            std::string location = sim_name + llformat(" (%d, %d)", region_x, region_y);
            std::string area;


            if(billable_area == actual_area)
            {
                area = llformat("%d", billable_area);
            }
            else
            {
                area = llformat("%d / %d", billable_area, actual_area);
            }

            std::string hidden;
            hidden = llformat("%f %f", global_x, global_y);

            LLSD row;

            row["columns"][0]["column"] = "name";
            row["columns"][0]["value"] = name;
            row["columns"][0]["font"] = "SANSSERIF";

            row["columns"][1]["column"] = "location";
            row["columns"][1]["value"] = location;
            row["columns"][1]["font"] = "SANSSERIF";

            row["columns"][2]["column"] = "area";
            row["columns"][2]["value"] = area;
            row["columns"][2]["font"] = "SANSSERIF";

            row["columns"][3]["column"] = "type";
            row["columns"][3]["value"] = land_type;
            row["columns"][3]["font"] = "SANSSERIF";

            // hidden is always last column
            row["columns"][4]["column"] = "hidden";
            row["columns"][4]["value"] = hidden;

            mGroupParcelsp->addElement(row);
        }
    }
}

//*************************************
//** LLPanelGroupLandMoney Functions **
//*************************************


//static
std::map<LLUUID, LLPanelGroupLandMoney*> LLPanelGroupLandMoney::sGroupIDs;

LLPanelGroupLandMoney::LLPanelGroupLandMoney() :
    LLPanelGroupTab()
{
    //FIXME - add setGroupID();
    mImplementationp = new impl(*this);

    //problem what if someone has both the group floater open and the finder
    //open to the same group?  Some maps that map group ids to panels
    //will then only be working for the last panel for a given group id :(

    //FIXME - add to setGroupID()
    //LLPanelGroupLandMoney::sGroupIDs.insert(group_id, this);
}

LLPanelGroupLandMoney::~LLPanelGroupLandMoney()
{
    delete mImplementationp;
    LLPanelGroupLandMoney::sGroupIDs.erase(mGroupID);
}

void LLPanelGroupLandMoney::activate()
{
    if ( !mImplementationp->mBeenActivated )
    {
        //fill in the max contribution

        //This calculation is unfortunately based on
        //the status bar's concept of how much land the user has
        //which can change dynamically if the user buys new land, gives
        //more land to a group, etc.
        //A race condition can occur if we want to update the UI's
        //concept of the user's max contribution before the status
        //bar has been updated from a change in the user's group contribution.

        //Since the max contribution should not change solely on changing
        //a user's group contribution, (it would only change through
        //purchasing of new land) this code is placed here
        //and only updated once to prevent the race condition
        //at the price of having stale data.
        //We need to have the status bar have observers
        //or find better way of distributing up to date land data. - jwolk
        S32 max_avail = mImplementationp->getStoredContribution();
        if(gStatusBar)
        {
            max_avail += gStatusBar->getSquareMetersLeft();
        }
        mImplementationp->setYourMaxContributionTextBox(max_avail);
        mImplementationp->mBeenActivated = true;
    }

    mImplementationp->mMapButtonp->setEnabled(false);
    update(GC_ALL);
}

void LLPanelGroupLandMoney::update(LLGroupChange gc)
{
    if (gc != GC_ALL) return;  //Don't update if it's the wrong panel!

    mImplementationp->requestGroupLandInfo();
    mImplementationp->setYourContributionTextField(mImplementationp->getStoredContribution());
}

bool LLPanelGroupLandMoney::needsApply(std::string& mesg)
{
    return mImplementationp->mNeedsApply;
}

bool LLPanelGroupLandMoney::apply(std::string& mesg)
{
    if (!mImplementationp->applyContribution() )
    {
        mesg = getString("land_contrib_error");
        return false;
    }

    mImplementationp->mNeedsApply = false;
    notifyObservers();

    return true;
}

void LLPanelGroupLandMoney::cancel()
{
    //set the contribution back to the "stored value"
    mImplementationp->setYourContributionTextField(mImplementationp->getStoredContribution());

    mImplementationp->mNeedsApply = false;
    notifyObservers();
}


bool LLPanelGroupLandMoney::postBuild()
{
    /* This power was removed to make group roles simpler
    bool has_parcel_view     = gAgent.hasPowerInGroup(mGroupID,
                                                      GP_LAND_VIEW_OWNED);
    bool has_accounting_view = gAgent.hasPowerInGroup(mGroupID,
                                                      GP_ACCOUNTING_VIEW);
    */

    bool can_view = gAgent.isInGroup(mGroupID);

    mImplementationp->mGroupOverLimitIconp =
        getChild<LLIconCtrl>("group_over_limit_icon");
    mImplementationp->mGroupOverLimitTextp =
        getChild<LLTextBox>("group_over_limit_text");

    mImplementationp->mYourContributionEditorp
        = getChild<LLLineEditor>("your_contribution_line_editor");
    if ( mImplementationp->mYourContributionEditorp )
    {
        LLLineEditor* editor = mImplementationp->mYourContributionEditorp;

        editor->setCommitCallback(mImplementationp->contributionCommitCallback, this);
        editor->setKeystrokeCallback(mImplementationp->contributionKeystrokeCallback, this);
    }

    mImplementationp->mMapButtonp = getChild<LLButton>("map_button");

    mImplementationp->mGroupParcelsp =
        getChild<LLScrollListCtrl>("group_parcel_list");

    if ( mImplementationp->mGroupParcelsp )
    {
        mImplementationp->mGroupParcelsp->setCommitCallback(boost::bind(&LLPanelGroupLandMoney::onLandSelectionChanged, this));
        mImplementationp->mGroupParcelsp->setCommitOnSelectionChange(true);
    }

    mImplementationp->mCantViewParcelsText = getString("cant_view_group_land_text");
    mImplementationp->mEmptyParcelsText = getString("epmty_view_group_land_text");

    if ( mImplementationp->mMapButtonp )
    {
        mImplementationp->mMapButtonp->setClickedCallback(LLPanelGroupLandMoney::impl::mapCallback, mImplementationp);
    }

    if ( mImplementationp->mGroupOverLimitTextp )
    {
        mImplementationp->mGroupOverLimitTextp->setVisible(false);
    }

    if ( mImplementationp->mGroupOverLimitIconp )
    {
        mImplementationp->mGroupOverLimitIconp->setVisible(false);
    }

    if ( !can_view )
    {
        if ( mImplementationp->mGroupParcelsp )
        {
            mImplementationp->mGroupParcelsp->setCommentText(
                            mImplementationp->mCantViewParcelsText);
            mImplementationp->mGroupParcelsp->setEnabled(false);
        }
    }



    return LLPanelGroupTab::postBuild();
}

void LLPanelGroupLandMoney::onLandSelectionChanged()
{
    mImplementationp->mMapButtonp->setEnabled( mImplementationp->mGroupParcelsp->getItemCount() > 0 );
}

bool LLPanelGroupLandMoney::isVisibleByAgent(LLAgent* agentp)
{
    return mAllowEdit && agentp->isInGroup(mGroupID);
}

void LLPanelGroupLandMoney::processPlacesReply(LLMessageSystem* msg, void**)
{
    LLUUID group_id;
    msg->getUUID("AgentData", "QueryID", group_id);

    group_id_map_t::iterator found_it = sGroupIDs.find(group_id);
    if(found_it == sGroupIDs.end())
    {
// <FS:AW opensim currency support>
        //LL_INFOS() << "Group Panel Land L$ " << group_id << " no longer in existence."
        LL_INFOS() << "Group land panel " << group_id << " no longer in existence."
// </FS:AW opensim currency support>
                << LL_ENDL;
        return;
    }

    found_it->second->mImplementationp->processGroupLand(msg);
}


void LLPanelGroupLandMoney::setGroupID(const LLUUID& id)
{
    LLPanelGroupLandMoney::sGroupIDs.erase(mGroupID);
    LLPanelGroupTab::setGroupID(id);
    LLPanelGroupLandMoney::sGroupIDs.insert(std::make_pair(mGroupID, this));


    bool can_view = gAgent.isInGroup(mGroupID);

    mImplementationp->mGroupOverLimitIconp =
        getChild<LLIconCtrl>("group_over_limit_icon");
    mImplementationp->mGroupOverLimitTextp =
        getChild<LLTextBox>("group_over_limit_text");

    mImplementationp->mYourContributionEditorp
        = getChild<LLLineEditor>("your_contribution_line_editor");
    if ( mImplementationp->mYourContributionEditorp )
    {
        LLLineEditor* editor = mImplementationp->mYourContributionEditorp;

        editor->setCommitCallback(mImplementationp->contributionCommitCallback, this);
        editor->setKeystrokeCallback(mImplementationp->contributionKeystrokeCallback, this);
    }

    mImplementationp->mMapButtonp = getChild<LLButton>("map_button");

    mImplementationp->mGroupParcelsp =
        getChild<LLScrollListCtrl>("group_parcel_list");

    if ( mImplementationp->mGroupParcelsp )
    {
        mImplementationp->mGroupParcelsp->setCommitCallback(boost::bind(&LLPanelGroupLandMoney::onLandSelectionChanged, this));
        mImplementationp->mGroupParcelsp->setCommitOnSelectionChange(true);
    }

    mImplementationp->mCantViewParcelsText = getString("cant_view_group_land_text");

    if ( mImplementationp->mMapButtonp )
    {
        mImplementationp->mMapButtonp->setClickedCallback(LLPanelGroupLandMoney::impl::mapCallback, mImplementationp);
    }

    if ( mImplementationp->mGroupOverLimitTextp )
    {
        mImplementationp->mGroupOverLimitTextp->setVisible(false);
    }

    if ( mImplementationp->mGroupOverLimitIconp )
    {
        mImplementationp->mGroupOverLimitIconp->setVisible(false);
    }

    if ( mImplementationp->mGroupParcelsp )
    {
        mImplementationp->mGroupParcelsp->setEnabled(can_view);
    }

    if ( !can_view && mImplementationp->mGroupParcelsp )
    {
        mImplementationp->mGroupParcelsp->setEnabled(false);
    }


    mImplementationp->mBeenActivated = false;

    activate();
}


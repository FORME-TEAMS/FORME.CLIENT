/**
 * @file fspanellogin.cpp
 * @brief Login dialog and logo display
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

// Original file: llpanellogin.cpp

#include "llviewerprecompiledheaders.h"
#include "formegridpolicy.h" // <FS:ForMe> Fixed-grid policy.

#include <algorithm>

#include "fspanellogin.h"
#include "lllayoutstack.h"

#include "indra_constants.h"        // for key and mask constants
#include "llfloaterreg.h"
#include "llfontgl.h"
#include "llmd5.h"
#include "v4color.h"

#include "llappviewer.h"
#include "llcorehttputil.h"
#include "llcoros.h"
#include "llvvmquery.h"
#include "llbutton.h"
#if LL_VELOPACK
#include "llvelopack.h"
#endif
#include "llcheckboxctrl.h"
#include "llcommandhandler.h"       // for fmw:///app/login/
#include "llcombobox.h"
#include "llviewercontrol.h"
#include "llfloaterpreference.h"
#include "llfocusmgr.h"
#include "lllineeditor.h"
#include "llnotificationsutil.h"
#include "llsecapi.h"
#include "llstartup.h"
#include "lltextbox.h"
#include "llui.h"
#include "lluiconstants.h"
#include "llslurl.h"
#include "llversioninfo.h"
#include "llviewertexturelist.h"
#include "llviewermenu.h"           // for handle_preferences()
#include "llviewernetwork.h"
#include "llviewerwindow.h"         // to link into child list
#include "lluictrlfactory.h"
#include "llweb.h"
#include "llmediactrl.h"
#include "llrootview.h"

#include "llfloatertos.h"
#include "lltrans.h"
#include "llglheaders.h"
#include "llpanelloginlistener.h"

#include "fsdata.h"

#if LL_WINDOWS
#pragma warning(disable: 4355)      // 'this' used in initializer list
#endif  // LL_WINDOWS

#include "llsdserialize.h"

const S32 MAX_PASSWORD_SL = 16;
const S32 MAX_PASSWORD_OPENSIM = 255;

FSPanelLogin *FSPanelLogin::sInstance = NULL;
bool FSPanelLogin::sCapslockDidNotification = false;
bool FSPanelLogin::sCredentialSet = false;
std::string FSPanelLogin::sPassword = "";
std::string FSPanelLogin::sPendingNewGridURI{};

// Helper for converting a user name into the canonical "Firstname Lastname" form.
// For new accounts without a last name "Resident" is added as a last name.
static std::string canonicalize_username(const std::string& name);

class LLLoginLocationAutoHandler : public LLCommandHandler
{
public:
    // don't allow from external browsers
    LLLoginLocationAutoHandler() : LLCommandHandler("location_login", UNTRUSTED_BLOCK) { }
    bool handle(const LLSD& tokens, const LLSD& query_map, const std::string& grid, LLMediaCtrl* web)
    {
        if (LLStartUp::getStartupState() < STATE_LOGIN_CLEANUP)
        {
            if ( tokens.size() == 0 || tokens.size() > 4 )
                return false;

            // unescape is important - uris with spaces are escaped in this code path
            // (e.g. space -> %20) and the code to log into a region doesn't support that.
            const std::string region = LLURI::unescape( tokens[0].asString() );

            // just region name as payload
            if ( tokens.size() == 1 )
            {
                // region name only - slurl will end up as center of region
                LLSLURL slurl(region);
                FSPanelLogin::autologinToLocation(slurl);
            }
            else
            // region name and x coord as payload
            if ( tokens.size() == 2 )
            {
                // invalid to only specify region and x coordinate
                // slurl code will revert to same as region only, so do this anyway
                LLSLURL slurl(region);
                FSPanelLogin::autologinToLocation(slurl);
            }
            else
            // region name and x/y coord as payload
            if ( tokens.size() == 3 )
            {
                // region and x/y specified - default z to 0
                F32 xpos;
                std::istringstream codec(tokens[1].asString());
                codec >> xpos;

                F32 ypos;
                codec.clear();
                codec.str(tokens[2].asString());
                codec >> ypos;

                const LLVector3 location(xpos, ypos, 0.0f);
                LLSLURL slurl(region, location);

                FSPanelLogin::autologinToLocation(slurl);
            }
            else
            // region name and x/y/z coord as payload
            if ( tokens.size() == 4 )
            {
                // region and x/y/z specified - ok
                F32 xpos;
                std::istringstream codec(tokens[1].asString());
                codec >> xpos;

                F32 ypos;
                codec.clear();
                codec.str(tokens[2].asString());
                codec >> ypos;

                F32 zpos;
                codec.clear();
                codec.str(tokens[3].asString());
                codec >> zpos;

                const LLVector3 location(xpos, ypos, zpos);
                LLSLURL slurl(region, location);

                FSPanelLogin::autologinToLocation(slurl);
            };
        }
        return true;
    }
};
LLLoginLocationAutoHandler gLoginLocationAutoHandler;

//---------------------------------------------------------------------------
// Public methods
//---------------------------------------------------------------------------
FSPanelLogin::FSPanelLogin(const LLRect &rect,
                         void (*callback)(S32 option, void* user_data),
                         void *cb_data)
:   LLPanel(),
    mCallback(callback),
    mCallbackData(cb_data),
    mUsernameLength(0),
    mPasswordLength(0),
    mLocationLength(0),
    mShowFavorites(false),
    mInitialized(false),
    mGridListChangedCallbackConnection()
{
    setBackgroundVisible(false);
    setBackgroundOpaque(true);

    mPasswordModified = false;
    mShowPassword     = false;

    sInstance = this;

    LLView* login_holder = gViewerWindow->getLoginPanelHolder();
    if (login_holder)
    {
        login_holder->addChild(this);
    }

    buildFromFile("panel_forme_login.xml");

    // Present the immersive ForMe launcher first; keep native login controls
    // and saved credentials loaded, but reveal them only after the Play action.
    getChildView("login_widgets")->setVisible(false);
    getChildView("forme_launcher")->setVisible(true);
    getChildView("forme_coast_background")->setVisible(false);
    getChildView("forme_login_portrait")->setVisible(false);
    getChildView("forme_login_back")->setVisible(false);
    getChild<LLButton>("forme_launch_play")->setClickedCallback(onClickLaunch, this);
    getChild<LLButton>("forme_launch_server")->setClickedCallback(onClickCheckUpdates, this);
    getChild<LLButton>("forme_login_back")->setClickedCallback(onClickLoginBack, this);

#if LL_VELOPACK
    velopack_set_progress_callback([](int progress)
    {
        if (LLAppViewer::instance())
        {
            LLAppViewer::instance()->postToMainCoro([progress]()
            {
                if (!FSPanelLogin::sInstance)
                    return;
                if (LLTextBox* status = FSPanelLogin::sInstance->getChild<LLTextBox>("forme_launcher_update_status"))
                    status->setText(std::string("Загрузка обновления: ") + std::to_string(progress) + "%");
            });
        }
    });
#endif

    reshape(rect.getWidth(), rect.getHeight());

    LLUICtrl& mode_combo = getChildRef<LLUICtrl>("mode_combo");
    mode_combo.setValue(gSavedSettings.getString("SessionSettingsFile"));
    mode_combo.setCommitCallback(boost::bind(&FSPanelLogin::onModeChange, this, getChild<LLUICtrl>("mode_combo")->getValue(), _2));

    LLLineEditor* password_edit(getChild<LLLineEditor>("password_edit"));
    password_edit->setKeystrokeCallback(onPassKey, this);
    // STEAM-14: When user presses Enter with this field in focus, initiate login
    password_edit->setCommitCallback(boost::bind(&FSPanelLogin::onClickConnect, this));

    LLComboBox* favorites_combo = getChild<LLComboBox>("start_location_combo");
    updateLocationSelectorsVisibility(); // separate so that it can be called from preferences
    favorites_combo->setFocusLostCallback(boost::bind(&FSPanelLogin::onLocationSLURL, this));

    LLComboBox* server_choice_combo = getChild<LLComboBox>("server_combo");
    server_choice_combo->setCommitCallback(boost::bind(&FSPanelLogin::onSelectServer, this));
#ifdef OPENSIM
    server_choice_combo->setToolTip(getString("ServerComboTooltip"));
#endif
#ifdef SINGLEGRID
    server_choice_combo->setEnabled(false);
#endif

    std::string current_grid = LLGridManager::getInstance()->getGrid();
    updateServer();
    refreshLauncherContent();
    if (LLTextBox* update_status = getChild<LLTextBox>("forme_launcher_update_status"))
    {
        if (LLGridManager::getInstance()->getUpdateServiceURL().empty())
        {
            update_status->setText(std::string("Автообновления ещё не настроены для этого сервера."));
        }
#if LL_RELEASE_FOR_DOWNLOAD
        else
        {
            update_status->setText(std::string("Проверка обновлений выполняется автоматически при запуске."));
        }
#else
        else
        {
            update_status->setText(std::string("Сервер обновлений подключён. Нажмите «Проверить обновления» для теста."));
        }
#endif
    }
    if(LLStartUp::getStartSLURL().getType() != LLSLURL::LOCATION)
    {
        LLSLURL slurl(gSavedSettings.getString("LoginLocation"));
        LLStartUp::setStartSLURL(slurl);
    }

    LLTextBox* create_new_account_text = getChild<LLTextBox>("create_new_account_text");
    create_new_account_text->setClickedCallback(onClickNewAccount, NULL);


#ifdef OPENSIM
    LLTextBox* grid_builder_text = getChild<LLTextBox>("grid_builder_text");
    grid_builder_text->setClickedCallback(onClickGridBuilder, NULL);
    grid_builder_text->setVisible(true);
#endif

    LLSLURL start_slurl(LLStartUp::getStartSLURL());
    // The StartSLURL might have been set either by an explicit command-line
    // argument (CmdLineLoginLocation) or by default.
    // current_grid might have been set either by an explicit command-line
    // argument (CmdLineGridChoice) or by default.
    // If the grid specified by StartSLURL is the same as current_grid, the
    // distinction is moot.
    // If we have an explicit command-line SLURL, use that.
    // If we DON'T have an explicit command-line SLURL but we DO have an
    // explicit command-line grid, which is different from the default SLURL's
    // -- do NOT override the explicit command-line grid with the grid from
    // the default SLURL!
    bool force_grid{ start_slurl.getGrid() != current_grid &&
                     gSavedSettings.getString("CmdLineLoginLocation").empty() &&
                   ! gSavedSettings.getString("CmdLineGridChoice").empty() };
    if ( !start_slurl.isSpatial() ) // has a start been established by the command line or NextLoginLocation ?
    {
        // no, so get the preference setting
        std::string defaultStartLocation = gSavedSettings.getString("LoginLocation");
        LL_INFOS("AppInit")<<"default LoginLocation '"<<defaultStartLocation<<"'"<<LL_ENDL;
        LLSLURL defaultStart(defaultStartLocation);
        if ( defaultStart.isSpatial() && ! force_grid )
        {
            LLStartUp::setStartSLURL(defaultStart);
        }
        else
        {
            LL_INFOS("AppInit") << (force_grid? "--grid specified" : "no valid LoginLocation")
                                << ", using home" << LL_ENDL;
            LLSLURL homeStart(LLSLURL::SIM_LOCATION_HOME);
            LLStartUp::setStartSLURL(homeStart);
        }
    }
    else if (! force_grid)
    {
        onUpdateStartSLURL(start_slurl); // updates grid if needed
    }

    childSetAction("remove_user_btn", onClickRemove, this);
    childSetAction("connect_btn", onClickConnect, this);

    getChild<LLPanel>("login")->setDefaultBtn(findChild<LLButton>("connect_btn"));
    getChild<LLPanel>("start_location_panel")->setDefaultBtn(findChild<LLButton>("connect_btn"));

    std::string channel = LLVersionInfo::getInstance()->getChannel();
    std::string version = llformat("%s (%d)",
                                   LLVersionInfo::getInstance()->getShortVersion().c_str(),
                                   LLVersionInfo::getInstance()->getBuild());

    LLComboBox* username_combo(getChild<LLComboBox>("username_combo"));
    username_combo->setTextChangedCallback(boost::bind(&FSPanelLogin::onUsernameTextChanged, this));
    username_combo->setCommitCallback(boost::bind(&FSPanelLogin::onSelectUser, this));
    username_combo->setFocusLostCallback(boost::bind(&FSPanelLogin::onSelectUser, this));
    mPreviousUsername = username_combo->getValue().asString();

    childSetAction("password_show_btn", onShowHidePasswordClick, this);
    childSetAction("password_hide_btn", onShowHidePasswordClick, this);
    syncShowHidePasswordButton();

    mInitialized = true;
}

void FSPanelLogin::addFavoritesToStartLocation()
{
    mShowFavorites = false;
    // Clear the combo.
    LLComboBox* combo = getChild<LLComboBox>("start_location_combo");
    if (!combo) return;
    int num_items = combo->getItemCount();
    for (int i = num_items - 1; i > 2; i--)
    {
        combo->remove(i);
    }

    // Load favorites into the combo.
    std::string user_defined_name = getChild<LLComboBox>("username_combo")->getSimple();
    std::string canonical_user_name = canonicalize_username(user_defined_name);
    auto resident_pos = canonical_user_name.find("Resident");
    if (resident_pos != std::string::npos)
    {
        canonical_user_name = canonical_user_name.substr(0, resident_pos - 1);
    }
    std::string current_grid = getChild<LLComboBox>("server_combo")->getSimple();
    std::string current_user = canonical_user_name + " @ " + current_grid;
    LL_DEBUGS("Favorites") << "Current user: \"" << current_user << "\"" << LL_ENDL;
    std::string filename = gDirUtilp->getExpandedFilename(LL_PATH_USER_SETTINGS, "stored_favorites.xml");
    mUsernameLength = current_user.length();
    updateLoginButtons();

    LLSD fav_llsd;
    llifstream file;
    file.open(filename.c_str());
    if (!file.is_open())
    {
        return;
    }
    LLSDSerialize::fromXML(fav_llsd, file);

    for (LLSD::map_const_iterator iter = fav_llsd.beginMap();
        iter != fav_llsd.endMap(); ++iter)
    {
        // The account name in stored_favorites.xml has Resident last name even if user has
        // a single word account name, so it can be compared case-insensitive with the
        // user defined "firstname lastname".
        S32 res = LLStringUtil::compareInsensitive(current_user, iter->first);
        if (res != 0)
        {
            LL_DEBUGS() << "Skipping favorites for " << iter->first << LL_ENDL;
            continue;
        }

        combo->addSeparator();
        LL_DEBUGS() << "Loading favorites for " << iter->first << LL_ENDL;
        LLSD user_llsd = iter->second;
        for (LLSD::array_const_iterator iter1 = user_llsd.beginArray();
            iter1 != user_llsd.endArray(); ++iter1)
        {
            std::string label = (*iter1)["name"].asString();
            std::string value = (*iter1)["slurl"].asString();
            if(label != "" && value != "")
            {
                mShowFavorites = true;
                combo->add(label, value);
            }
        }
        break;
    }
    if (combo->getValue().asString().empty())
    {
        combo->selectFirstItem();
    }

    LLFloaterPreference::updateShowFavoritesCheckbox(mShowFavorites);
}

FSPanelLogin::~FSPanelLogin()
{
    if (mGridListChangedCallbackConnection.connected())
    {
        mGridListChangedCallbackConnection.disconnect();
    }

    FSPanelLogin::sInstance = NULL;

    // Controls having keyboard focus by default
    // must reset it on destroy. (EXT-2748)
    gFocusMgr.setDefaultKeyboardFocus(NULL);
}

// virtual
void FSPanelLogin::setFocus(bool b)
{
    if(b != hasFocus())
    {
        if(b)
        {
            giveFocus();
        }
        else
        {
            LLPanel::setFocus(b);
        }
    }
}

// static
void FSPanelLogin::giveFocus()
{
    if( sInstance )
    {
        // Grab focus and move cursor to first blank input field
        std::string username = sInstance->getChild<LLUICtrl>("username_combo")->getValue().asString();
        std::string pass = sInstance->getChild<LLUICtrl>("password_edit")->getValue().asString();

        bool have_username = !username.empty();
        bool have_pass = !pass.empty();

        LLLineEditor* edit = NULL;
        LLComboBox* combo = NULL;
        if (have_username && !have_pass)
        {
            // User saved his name but not his password.  Move
            // focus to password field.
            edit = sInstance->getChild<LLLineEditor>("password_edit");
        }
        else
        {
            // User doesn't have a name, so start there.
            combo = sInstance->getChild<LLComboBox>("username_combo");
        }

        if (edit)
        {
            edit->setFocus(true);
            edit->selectAll();
        }
        else if (combo)
        {
            combo->setFocus(true);
            combo->focusEditor();
        }
    }
}

// static
void FSPanelLogin::showLoginWidgets()
{
    if (sInstance)
    {
        sInstance->getChildView("forme_launcher")->setVisible(false);
        sInstance->getChildView("forme_coast_background")->setVisible(true);
        sInstance->getChildView("forme_login_portrait")->setVisible(true);
        sInstance->getChildView("login_widgets")->setVisible(true);
        sInstance->getChildView("forme_login_back")->setVisible(true);
        LLRect rect = sInstance->getLocalRect();
        sInstance->reshape(rect.getWidth(), rect.getHeight());
        LLUICtrl* username_combo = sInstance->getChild<LLUICtrl>("username_combo");
        username_combo->setFocus(true);
    }
}

void FSPanelLogin::showLauncher()
{
    if (sInstance)
    {
        sInstance->getChildView("login_widgets")->setVisible(false);
        sInstance->getChildView("forme_coast_background")->setVisible(false);
        sInstance->getChildView("forme_login_portrait")->setVisible(false);
        sInstance->getChildView("forme_login_back")->setVisible(false);
        sInstance->getChildView("forme_launcher")->setVisible(true);
        LLRect rect = sInstance->getLocalRect();
        sInstance->reshape(rect.getWidth(), rect.getHeight());
        sInstance->getChildView("forme_launch_play")->setFocus(true);
    }
}

void FSPanelLogin::onClickLaunch(void*)
{
    showLoginWidgets();
}

void FSPanelLogin::onClickLoginBack(void*)
{
    showLauncher();
}

void FSPanelLogin::onClickCheckUpdates(void*)
{
    if (!sInstance)
        return;

    LLTextBox* status = sInstance->getChild<LLTextBox>("forme_launcher_update_status");
    if (LLGridManager::getInstance()->getUpdateServiceURL().empty())
    {
        if (status)
            status->setText(std::string("Сервер обновлений не настроен. Обратитесь к администратору ForMe World."));
        return;
    }

    if (status)
        status->setText(std::string("Проверка запущена. Если доступно обновление, появится окно установки."));
    initVVMUpdateCheck();
}

void FSPanelLogin::refreshLauncherContent()
{
    std::string login_page = LLGridManager::getInstance()->getLoginPage();
    const size_t scheme_end = login_page.find("://");
    if (scheme_end == std::string::npos)
        return;

    const size_t path_start = login_page.find('/', scheme_end + 3);
    if (path_start != std::string::npos)
        login_page.erase(path_start);

    const std::string url = login_page + "/api/web/launcher/content";
    LLCoros::instance().launch("ForMeLauncherContent", [url]()
    {
        LLCore::HttpRequest::policy_t http_policy(LLCore::HttpRequest::DEFAULT_POLICY_ID);
        auto adapter = std::make_shared<LLCoreHttpUtil::HttpCoroutineAdapter>("ForMeLauncherContent", http_policy);
        auto request = std::make_shared<LLCore::HttpRequest>();
        LLSD response = adapter->getAndSuspend(request, url);
        LLSD http_results = response[LLCoreHttpUtil::HttpCoroutineAdapter::HTTP_RESULTS];
        LLCore::HttpStatus status = LLCoreHttpUtil::HttpCoroutineAdapter::getStatusFromLLSD(http_results);

        if (!status || !response["ok"].asBoolean())
        {
            if (sInstance)
            {
                sInstance->getChild<LLTextBox>("forme_launcher_event_title")->setText(std::string("События ForMe World"));
                sInstance->getChild<LLTextBox>("forme_launcher_event_copy")->setText(std::string("Актуальные события появятся здесь после публикации."));
                sInstance->getChild<LLTextBox>("forme_launcher_news_title")->setText(std::string("Новости скоро появятся"));
                sInstance->getChild<LLTextBox>("forme_launcher_news_copy")->setText(std::string("Следи за новостями и обновлениями ForMe World."));
                sInstance->getChild<LLTextBox>("forme_launcher_news_title_housing")->setText(std::string("Новости сообщества"));
                sInstance->getChild<LLTextBox>("forme_launcher_news_copy_housing")->setText(std::string("Новые объявления появятся здесь."));
            }
            return;
        }

        LLSD events = response["events"];
        LLSD news = response["news"];
        if (!sInstance)
            return;

        if (events.isArray() && events.size() > 0)
        {
            const LLSD& event = events[0];
            std::string title = event["title"].asString();
            std::string summary = event["summary"].asString();
            std::string region = event["region_name"].asString();
            if (!region.empty())
                summary += " · " + region;
            sInstance->getChild<LLTextBox>("forme_launcher_event_title")->setText(
                title.empty() ? "События ForMe World" : title);
            sInstance->getChild<LLTextBox>("forme_launcher_event_copy")->setText(
                summary.empty() ? "Открывай новые активности и встречи." : summary);
        }
        else
        {
            sInstance->getChild<LLTextBox>("forme_launcher_event_title")->setText(std::string("Актуальных событий пока нет"));
            sInstance->getChild<LLTextBox>("forme_launcher_event_copy")->setText(std::string("Новые события появятся здесь после публикации."));
        }

        if (news.isArray() && news.size() > 0)
        {
            const LLSD& item = news[0];
            std::string category = item["category"].asString();
            sInstance->getChild<LLTextBox>("forme_launcher_news_meta")->setText(
                category.empty() ? "Новости мира" : category);
            sInstance->getChild<LLTextBox>("forme_launcher_news_title")->setText(item["title"].asString());
            sInstance->getChild<LLTextBox>("forme_launcher_news_copy")->setText(item["summary"].asString());
        }
        else
        {
            sInstance->getChild<LLTextBox>("forme_launcher_news_meta")->setText(std::string("Новости мира"));
            sInstance->getChild<LLTextBox>("forme_launcher_news_title")->setText(std::string("Новости скоро появятся"));
            sInstance->getChild<LLTextBox>("forme_launcher_news_copy")->setText(std::string("Следи за новостями и обновлениями ForMe World."));
        }

        if (news.isArray() && news.size() > 1)
        {
            const LLSD& item = news[1];
            sInstance->getChild<LLTextBox>("forme_launcher_news_meta_housing")->setText(
                item["category"].asString().empty() ? "Сообщество" : item["category"].asString());
            sInstance->getChild<LLTextBox>("forme_launcher_news_title_housing")->setText(item["title"].asString());
            sInstance->getChild<LLTextBox>("forme_launcher_news_copy_housing")->setText(item["summary"].asString());
        }
        else
        {
            sInstance->getChild<LLTextBox>("forme_launcher_news_meta_housing")->setText(std::string("Сообщество"));
            sInstance->getChild<LLTextBox>("forme_launcher_news_title_housing")->setText(std::string("Новости сообщества"));
            sInstance->getChild<LLTextBox>("forme_launcher_news_copy_housing")->setText(std::string("Новые объявления появятся здесь."));
        }
    });
}

// static
void FSPanelLogin::show(const LLRect &rect,
                        void (*callback)(S32 option, void* user_data),
                        void* callback_data)
{
    if (!FSPanelLogin::sInstance)
    {
        new FSPanelLogin(rect, callback, callback_data);
    }

    if( !gFocusMgr.getKeyboardFocus() )
    {
        // Grab focus and move cursor to first enabled control
        sInstance->setFocus(true);
    }

    // Make sure that focus always goes here (and use the latest sInstance that was just created)
    gFocusMgr.setDefaultKeyboardFocus(sInstance);
}

void FSPanelLogin::reshape(S32 width, S32 height, bool called_from_parent)
{
    LLPanel::reshape(width, height, called_from_parent);

    if (width <= 0 || height <= 0)
    {
        return;
    }

    auto place = [](LLView* parent, const char* name, S32 parent_height,
                    S32 x, S32 top, S32 w, S32 h)
    {
        LLView* view = parent ? parent->getChildView(name, false) : nullptr;
        if (view)
        {
            view->setShape(LLRect(x, parent_height - top, x + w, parent_height - top - h));
        }
    };

    // The root always follows the real login viewport. Artwork is fitted by
    // its own aspect ratio; UI controls are reflowed rather than scaled.
    LLPanel* launcher = getChild<LLPanel>("forme_launcher", false);
    LLPanel* login_widgets = getChild<LLPanel>("login_widgets", false);
    if (launcher)
    {
        launcher->setShape(LLRect(0, height, width, 0));
        const bool wide = width >= 1120;
        const bool compact = width < 720;
        const S32 margin = compact ? 16 : 28;
        const S32 hero_left = wide ? std::min<S32>(310, width / 3) : margin;
        const S32 hero_width = std::max<S32>(220, width - hero_left - margin);
        const S32 hero_top = std::max<S32>(24, height / 24);

        LLView* portrait = launcher->findChildView("forme_launcher_portrait", false);
        if (portrait)
        {
            const bool show_portrait = wide;
            portrait->setVisible(show_portrait);
            if (show_portrait)
            {
                const S32 portrait_height = std::min<S32>(height, 808);
                const S32 portrait_width = std::min<S32>(width / 3, portrait_height * 310 / 808);
                place(launcher, "forme_launcher_portrait", height, 0,
                      height - portrait_height, portrait_width, portrait_height);
            }
        }

        S32 city_width = std::min<S32>(width - margin * 2, std::max<S32>(280, width * 48 / 100));
        S32 city_height = city_width * 278 / 696;
        if (city_height > height / 2)
        {
            city_height = height / 2;
            city_width = city_height * 696 / 278;
        }
        place(launcher, "forme_launcher_city", height, width - city_width, 0,
              city_width, city_height);

        place(launcher, "forme_launcher_brand", height, hero_left, hero_top,
              hero_width, 24);
        place(launcher, "forme_launcher_title", height, hero_left, hero_top + 30,
              hero_width, compact ? 38 : 52);
        place(launcher, "forme_launcher_copy", height, hero_left, hero_top + (compact ? 72 : 88),
              hero_width, compact ? 42 : 48);
        const S32 action_top = hero_top + (compact ? 126 : 148);
        const S32 action_height = compact ? 40 : 48;
        const S32 action_width = std::min<S32>(202, (hero_width - 12) / 2);
        place(launcher, "forme_launch_play", height, hero_left, action_top,
              action_width, action_height);
        place(launcher, "forme_launch_server", height, hero_left + action_width + 12,
              action_top, std::min<S32>(226, hero_width - action_width - 12), action_height);
        place(launcher, "forme_launcher_update_status", height, hero_left,
              action_top + action_height + 2, hero_width, 18);

        const S32 feature_top = action_top + action_height + (compact ? 26 : 36);
        LLPanel* features = launcher->getChild<LLPanel>("forme_launcher_features", false);
        if (features)
        {
            const S32 feature_columns = width >= 1280 ? 5 : (width >= 440 ? 2 : 1);
            const S32 feature_gap = 12;
            const S32 feature_width = (width - margin * 2 - feature_gap * (feature_columns - 1)) / feature_columns;
            const S32 feature_rows = (5 + feature_columns - 1) / feature_columns;
            const S32 feature_gaps_height = (feature_rows - 1) * feature_gap;
            const S32 feature_available_height = height - feature_top - margin - feature_gaps_height;
            const S32 fitted_feature_height = feature_available_height > 0
                ? feature_available_height / feature_rows : 0;
            const S32 feature_height = std::min<S32>(compact ? 84 : 142, fitted_feature_height);
            const bool show_features = feature_height >= (compact ? 56 : 80);
            const S32 features_height = feature_rows * feature_height + feature_gaps_height;
            features->setVisible(show_features);
            place(launcher, "forme_launcher_features", height, margin, feature_top,
                  width - margin * 2, features_height);

            const char* feature_names[] = {"explore", "connect", "create", "progress", "earn"};
            for (S32 i = 0; i < 5; ++i)
            {
                const S32 row = i / feature_columns;
                const S32 column = i % feature_columns;
                const S32 x = column * (feature_width + feature_gap);
                const S32 top = row * (feature_height + feature_gap);
                const std::string base = std::string("forme_launcher_") + feature_names[i];
                LLPanel* card = features->getChild<LLPanel>(base, false);
                if (card)
                {
                    card->setVisible(show_features);
                    if (!show_features) continue;
                    card->setShape(LLRect(x, features_height - top,
                                          x + feature_width, features_height - top - feature_height));
                    const bool dense_card = feature_height < 128;
                    const S32 art_height = feature_height;
                    const S32 art_width = std::min<S32>(feature_width, art_height * 242 / 156);
                    const S32 fitted_art_height = art_width * 156 / 242;
                    const S32 art_left = (feature_width - art_width) / 2;
                    const S32 art_top = (feature_height - fitted_art_height) / 2;
                    place(card, (base + "_art").c_str(), feature_height, art_left, art_top,
                          art_width, fitted_art_height);
                    place(card, (base + "_icon_bg").c_str(), feature_height,
                          16, 20, 36, 36);
                    place(card, (base + "_icon").c_str(), feature_height,
                          24, 28, 20, 20);
                    place(card, (base + "_title").c_str(), feature_height,
                          16, dense_card ? 12 : 64,
                          feature_width - 28, 24);
                    if (LLView* copy = card->getChildView((base + "_copy").c_str(), false))
                    {
                        copy->setVisible(!dense_card);
                        if (!dense_card)
                            place(card, (base + "_copy").c_str(), feature_height, 16, 90,
                                  feature_width - 28, 34);
                    }
                    if (LLView* icon_bg = card->getChildView((base + "_icon_bg").c_str(), false)) icon_bg->setVisible(!dense_card);
                    if (LLView* icon = card->getChildView((base + "_icon").c_str(), false)) icon->setVisible(!dense_card);
                }
            }

            // The three editorial panels need a minimum readable width. On
            // smaller windows they are intentionally withheld instead of
            // being clipped; a scrollable launcher surface is a separate task.
            const S32 lower_top = feature_top + features_height + 16;
            const bool show_lower = show_features && width >= 1280 && height >= lower_top + margin + 252;
            const S32 lower_height = std::min<S32>(280, height - lower_top - margin);
            const S32 lower_gap = 12;
            const S32 lower_width = (width - margin * 2 - lower_gap * 2) / 3;
            const char* lower_names[] = {"forme_launcher_event", "forme_launcher_news", "forme_launcher_quick"};
            for (S32 i = 0; i < 3; ++i)
            {
                LLPanel* panel = launcher->getChild<LLPanel>(lower_names[i], false);
                if (panel)
                {
                    panel->setVisible(show_lower);
                    if (show_lower)
                    {
                        const S32 x = margin + i * (lower_width + lower_gap);
                        panel->setShape(LLRect(x, height - lower_top,
                                               x + lower_width, height - lower_top - lower_height));
                        if (i == 0)
                        {
                            const S32 art_width = std::min<S32>(lower_width - 30, (lower_height - 54) * 488 / 186);
                            const S32 art_height = art_width * 186 / 488;
                            place(panel, "forme_launcher_event_heading", lower_height, 16, 10,
                                  lower_width - 32, 26);
                            place(panel, "forme_launcher_event_art", lower_height, (lower_width - art_width) / 2, 42,
                                  art_width, art_height);
                            place(panel, "forme_launcher_event_tag", lower_height, 36,
                                  std::max<S32>(48, art_height / 2), lower_width - 72, 18);
                            place(panel, "forme_launcher_event_title", lower_height, 36,
                                  std::max<S32>(72, art_height / 2 + 24), lower_width - 72, 24);
                            place(panel, "forme_launcher_event_copy", lower_height, 36,
                                  std::max<S32>(100, art_height / 2 + 52), lower_width - 72, 30);
                        }
                        else if (i == 1)
                        {
                            const S32 text_width = lower_width - 164;
                            place(panel, "forme_launcher_news_tag", lower_height, 16, 10,
                                  lower_width - 32, 26);
                            place(panel, "forme_launcher_news_all", lower_height,
                                  lower_width - 82, 14, 66, 18);
                            place(panel, "forme_launcher_news_art_riverside", lower_height, 15, 48, 117, 87);
                            place(panel, "forme_launcher_news_meta", lower_height, 140, 50, text_width, 16);
                            place(panel, "forme_launcher_news_title", lower_height, 140, 72, text_width, 22);
                            place(panel, "forme_launcher_news_copy", lower_height, 140, 96, text_width, 34);
                            place(panel, "forme_launcher_news_art_housing", lower_height, 15, 154, 117, 87);
                            place(panel, "forme_launcher_news_meta_housing", lower_height, 140, 156, text_width, 16);
                            place(panel, "forme_launcher_news_title_housing", lower_height, 140, 178, text_width, 22);
                            place(panel, "forme_launcher_news_copy_housing", lower_height, 140, 202, text_width, 34);
                        }
                    }
                }
            }
        }
    }

    // The login-stage portrait is a separate image from the launcher art.
    // Keep its source aspect ratio and give narrow windows the full-width form.
    if (LLView* login_portrait = getChildView("forme_login_portrait", false))
    {
        const bool show_portrait = width >= 900 && login_widgets && login_widgets->getVisible();
        login_portrait->setVisible(show_portrait);
        if (show_portrait)
        {
            const S32 portrait_width = std::min<S32>(width / 2, height * 900 / 941);
            const S32 portrait_height = portrait_width * 941 / 900;
            place(this, "forme_login_portrait", height, 0, height - portrait_height,
                  portrait_width, portrait_height);
        }
    }

    if (login_widgets)
    {
        const S32 outer_margin = 16;
        const S32 card_width = std::min<S32>(444, std::max<S32>(300, width - outer_margin * 2));
        const S32 card_height = std::min<S32>(584, std::max<S32>(420, height - 32));
        const S32 card_left = width >= 900
            ? std::max<S32>(outer_margin, width - card_width - outer_margin)
            : std::max<S32>(outer_margin, (width - card_width) / 2);
        const S32 card_top = std::max<S32>(outer_margin, (height - card_height) / 2);
        login_widgets->setShape(LLRect(card_left, height - card_top,
                                       card_left + card_width, height - card_top - card_height));

        const S32 pad = card_width < 390 ? 16 : 26;
        const S32 inner_width = card_width - pad * 2;
        const bool short_card = card_height < 560;
        const S32 field_height = short_card ? 32 : 36;
        const S32 label_height = 20;
        const S32 login_top = short_card ? 12 : 18;
        const S32 login_height = short_card ? 202 : 264;
        place(login_widgets, "login", card_height, pad, login_top, inner_width, login_height);

        LLPanel* login = login_widgets->getChild<LLPanel>("login", false);
        if (login)
        {
            place(login, "forme_login_brand", login_height, 0, 0, inner_width, 20);
            place(login, "forme_login_title", login_height, 0, short_card ? 20 : 24, inner_width, 32);
            if (LLView* lead = login->findChildView("forme_login_lead", false))
                lead->setVisible(!short_card);
            place(login, "forme_login_lead", login_height, 0, 58, inner_width, 38);
            const S32 user_label_top = short_card ? 54 : 100;
            const S32 user_field_top = user_label_top + label_height + 2;
            const S32 pass_label_top = user_field_top + field_height + 6;
            const S32 pass_field_top = pass_label_top + label_height + 2;
            const S32 check_top = pass_field_top + field_height + 8;
            place(login, "username_text", login_height, 0, user_label_top, inner_width, label_height);
            place(login, "username_combo", login_height, 0, user_field_top,
                  inner_width - 34, field_height);
            place(login, "remove_user_btn", login_height, inner_width - 28, user_field_top + (field_height - 24) / 2, 24, 24);
            place(login, "password_text", login_height, 0, pass_label_top, inner_width, label_height);
            place(login, "password_edit", login_height, 0, pass_field_top,
                  inner_width - 34, field_height);
            place(login, "password_show_btn", login_height, inner_width - 28, pass_field_top + (field_height - 24) / 2, 24, 24);
            place(login, "password_hide_btn", login_height, inner_width - 28, pass_field_top + (field_height - 20) / 2, 20, 20);
            place(login, "remember_username_check", login_height, 0, check_top,
                  inner_width / 2 - 4, 22);
            place(login, "remember_check", login_height, inner_width / 2 + 4, check_top,
                  inner_width / 2 - 4, 22);
        }

        const S32 location_top = login_top + login_height + (short_card ? 10 : 12);
        const S32 location_height = short_card ? 54 : 60;
        place(login_widgets, "forme_start_stack", card_height, pad, location_top,
              inner_width, location_height);
        LLLayoutStack* start_stack = login_widgets->findChild<LLLayoutStack>("forme_start_stack", false);
        LLPanel* start_panel = start_stack ? start_stack->getChild<LLPanel>("start_location_panel", false) : nullptr;
        if (start_panel)
        {
            start_panel->setShape(LLRect(0, location_height, inner_width, 0));
            place(start_panel, "start_location_text", location_height, 0, 0, inner_width, 20);
            place(start_panel, "start_location_combo", location_height, 0, 22, inner_width,
                  field_height);
        }

        const S32 server_top = location_top + location_height + (short_card ? 6 : 8);
        const S32 server_height = short_card ? 54 : 60;
        place(login_widgets, "forme_hidden_grid", card_height, pad, server_top,
              inner_width, server_height);
        LLLayoutStack* server_stack = login_widgets->findChild<LLLayoutStack>("forme_hidden_grid", false);
        LLPanel* server_panel = server_stack ? server_stack->getChild<LLPanel>("grid_panel", false) : nullptr;
        if (server_panel)
        {
            server_panel->setShape(LLRect(0, server_height, inner_width, 0));
            place(server_panel, "forme_login_server_label", server_height, 0, 0, inner_width / 2, 20);
            place(server_panel, "server_combo", server_height, 0, 22, inner_width,
                  field_height);
            place(server_panel, "grid_builder_text", server_height, inner_width / 2, 0, inner_width / 2, 20);
        }

        const S32 connect_top = server_top + server_height + (short_card ? 6 : 8);
        place(login_widgets, "connect_btn", card_height, pad, connect_top,
              inner_width, short_card ? 34 : 40);
        place(login_widgets, "create_new_account_text", card_height, pad,
              connect_top + (short_card ? 38 : 46), inner_width, 22);
        if (LLView* support = login_widgets->getChildView("forme_login_support", false))
        {
            support->setVisible(!short_card);
            if (!short_card)
                place(login_widgets, "forme_login_support", card_height, pad,
                      card_height - 34, inner_width, 20);
        }
        place(login_widgets, "mode_combo", card_height, 0, 0, 1, 1);
    }

    LLView* login_back = getChildView("forme_login_back", false);
    if (login_back)
    {
        const S32 back_width = std::min<S32>(494, width - 32);
        const S32 back_left = std::max<S32>(16, (width - back_width) / 2);
        place(this, "forme_login_back", height, back_left, height - 54, back_width, 42);
    }
}

//static
void FSPanelLogin::reshapePanel()
{
    if (sInstance)
    {
        LLRect rect = sInstance->getRect();
        sInstance->reshape(rect.getWidth(), rect.getHeight());
    }
}

// static
void FSPanelLogin::setFields(LLPointer<LLCredential> credential, bool from_startup /* = false*/)
{
    if (!sInstance)
    {
        LL_WARNS() << "Attempted setFields with no login view shown" << LL_ENDL;
        return;
    }
    if (sInstance->mInitialized)
    {
        sCredentialSet = true;
    }
    LL_INFOS("Credentials") << "Setting login fields to " << *credential << LL_ENDL;

    std::string login_id;
    LLSD identifier = credential->getIdentifier();
    if (identifier["type"].asString() == "agent")
    {
        std::string firstname = identifier["first_name"].asString();
        std::string lastname = identifier["last_name"].asString();
        login_id = firstname;
        if (!lastname.empty() && lastname != "Resident")
        {
            // support traditional First Last name SLURLs
            login_id += " ";
            login_id += lastname;
        }
    }

    const std::string cred_name = credential->getCredentialName();
    LLComboBox* username_combo = sInstance->getChild<LLComboBox>("username_combo");
    if (!username_combo->selectByValue(cred_name))
    {
        username_combo->setTextEntry(login_id);
        sInstance->mPasswordModified = true;
        sInstance->getChild<LLButton>("remove_user_btn")->setEnabled(false);
    }
    sInstance->mPreviousUsername = username_combo->getValue().asString();
    sInstance->addFavoritesToStartLocation();
    // if the password exists in the credential, set the password field with
    // a filler to get some stars
    LLSD authenticator = credential->getAuthenticator();
    LL_INFOS("Credentials") << "Setting authenticator field " << authenticator["type"].asString() << LL_ENDL;
    bool remember;
    if(authenticator.isMap() &&
       authenticator.has("secret") &&
       (authenticator["secret"].asString().size() > 0))
    {

        // This is a MD5 hex digest of a password.
        // We don't actually use the password input field,
        // fill it with MAX_PASSWORD_SL characters so we get a
        // nice row of asterisks.
        const std::string filler("Enter a password");
        sInstance->getChild<LLLineEditor>("password_edit")->setText(filler);
        sInstance->mPasswordLength = filler.length();
        sInstance->updateLoginButtons();
        remember = true;

        // We run into this case, if a user tries to login with a newly entered password
        // and the login fails with some error (except wrong credentials). In that case,
        // LLStartUp will bring us back here and provide us with the credentials that were
        // used for the login. In case we don't have credentials already saved for this
        // username OR the password hash is different, we have to set the password back
        // to the one the user entered or we will end up trying to login with the filler
        // as password!
        if (from_startup)
        {
            LLPointer<LLCredential> stored_credential = gSecAPIHandler->loadCredential(cred_name);
            if (stored_credential->getAuthenticator().size() == 0 ||
                (stored_credential->getAuthenticator().has("secret") && stored_credential->getAuthenticator()["secret"].asString() != authenticator["secret"].asString()))
            {
                sInstance->getChild<LLLineEditor>("password_edit")->setText(sPassword);
                sInstance->mPasswordLength = sPassword.length();
                sInstance->updateLoginButtons();
                sInstance->mPasswordModified = true;
            }
        }
    }
    else
    {
        sInstance->getChild<LLLineEditor>("password_edit")->clear();
        sInstance->mPasswordLength = 0;
        sInstance->updateLoginButtons();
        remember = false;
    }
    if (from_startup)
    {
        remember = gSavedSettings.getBOOL("RememberPassword");
    }
    sInstance->getChild<LLUICtrl>("remember_check")->setValue(remember);
}


// static
void FSPanelLogin::getFields(LLPointer<LLCredential>& credential,
                             bool& remember)
{
    if (!sInstance)
    {
        LL_WARNS() << "Attempted getFields with no login view shown" << LL_ENDL;
        return;
    }

    // load the credential so we can pass back the stored password or hash if the user did
    // not modify the password field.
    credential = gSecAPIHandler->loadCredential(credentialName());

    LLSD identifier = LLSD::emptyMap();
    LLSD authenticator = LLSD::emptyMap();

    if(credential.notNull())
    {
        authenticator = credential->getAuthenticator();
    }

    std::string username = sInstance->getChild<LLUICtrl>("username_combo")->getValue().asString();
    LLStringUtil::trim(username);
    size_t arobase = username.find("@");
    if (arobase != std::string::npos)
    {
        username = username.substr(0, arobase);
    }
    std::string password = sInstance->getChild<LLUICtrl>("password_edit")->getValue().asString();
    sPassword = password;

    LL_INFOS("Credentials", "Authentication") << "retrieving username:" << username << LL_ENDL;
    // determine if the username is a first/last form or not.
    size_t separator_index = username.find_first_of(' ');
    if (separator_index == username.npos
        && !LLGridManager::getInstance()->isSystemGrid())
    {
        LL_INFOS("Credentials", "Authentication") << "account: " << username << LL_ENDL;
        // single username, so this is a 'clear' identifier
        identifier["type"] = CRED_IDENTIFIER_TYPE_ACCOUNT;
        identifier["account_name"] = username;

        if (FSPanelLogin::sInstance->mPasswordModified)
        {
            authenticator = LLSD::emptyMap();
            // password is plaintext
            authenticator["type"] = CRED_AUTHENTICATOR_TYPE_CLEAR;
            authenticator["secret"] = password;
        }
    }
    else
    {
        // Be lenient in terms of what separators we allow for two-word names
        // and allow legacy users to login with firstname.lastname
#ifdef OPENSIM
        if (LLGridManager::getInstance()->isInSecondLife())
        {
            separator_index = username.find_first_of(" ._");
        }
        else
        {
            separator_index = username.find_first_of(" .");
        }
#else
        separator_index = username.find_first_of(" ._");
#endif
        std::string first = username.substr(0, separator_index);
        std::string last;
        if (separator_index != username.npos)
        {
            last = username.substr(separator_index+1, username.npos);
        LLStringUtil::trim(last);
        }
        else
        {
            // ...on Linden grids, single username users as considered to have
            // last name "Resident"
            // *TODO: Make login.cgi support "account_name" like above
            last = "Resident";
        }

        if (last.find_first_of(' ') == last.npos)
        {
            LL_INFOS("Credentials", "Authentication") << "agent: " << username << LL_ENDL;
            // traditional firstname / lastname
            identifier["type"] = CRED_IDENTIFIER_TYPE_AGENT;
            identifier["first_name"] = first;
            identifier["last_name"] = last;

            if (FSPanelLogin::sInstance->mPasswordModified)
            {
                authenticator = LLSD::emptyMap();
                authenticator["type"] = CRED_AUTHENTICATOR_TYPE_HASH;
                authenticator["algorithm"] = "md5";
                LLMD5 pass((const U8 *)password.c_str());
                char md5pass[33];               /* Flawfinder: ignore */
                pass.hex_digest(md5pass);
                authenticator["secret"] = md5pass;
            }
        }
    }
    credential = gSecAPIHandler->createCredential(credentialName(), identifier, authenticator);
    remember = sInstance->getChild<LLUICtrl>("remember_check")->getValue();
}


// static
bool FSPanelLogin::areCredentialFieldsDirty()
{
    if (!sInstance)
    {
        LL_WARNS() << "Attempted getServer with no login view shown" << LL_ENDL;
    }
    else
    {
        LLComboBox* combo = sInstance->getChild<LLComboBox>("username_combo");
        if(combo && combo->isDirty())
        {
            return true;
        }
        LLLineEditor* ctrl = sInstance->getChild<LLLineEditor>("password_edit");
        if(ctrl && ctrl->isDirty())
        {
            return true;
        }
    }
    return false;
}


// static
void FSPanelLogin::updateLocationSelectorsVisibility()
{
    if (sInstance)
    {
        bool show_start = gSavedSettings.getBOOL("ShowStartLocation");
        sInstance->getChild<LLLayoutPanel>("start_location_panel")->setVisible(show_start);

        bool show_server = false; // <FS:ForMe> Cannot be re-enabled through debug settings.
        sInstance->getChild<LLLayoutPanel>("grid_panel")->setVisible(false);
        sInstance->getChild<LLComboBox>("server_combo")->setEnabled(false);
        sInstance->addUsersToCombo(show_server);
    }
}

// static - called from LLStartUp::setStartSLURL
void FSPanelLogin::onUpdateStartSLURL(const LLSLURL& new_start_slurl)
{
    if (!sInstance) return;

    LL_DEBUGS("AppInit")<<new_start_slurl.asString()<<LL_ENDL;

    LLComboBox* location_combo = sInstance->getChild<LLComboBox>("start_location_combo");
    /*
     * Determine whether or not the new_start_slurl modifies the grid.
     *
     * Note that some forms that could be in the slurl are grid-agnostic.,
     * such as "home".  Other forms, such as
     * https://grid.example.com/region/Party%20Town/20/30/5
     * specify a particular grid; in those cases we want to change the grid
     * and the grid selector to match the new value.
     */
    enum LLSLURL::SLURL_TYPE new_slurl_type = new_start_slurl.getType();
    switch ( new_slurl_type )
    {
    case LLSLURL::LOCATION:
      {
        std::string slurl_grid = LLGridManager::getInstance()->getGrid(new_start_slurl.getGrid());
        if ( ! slurl_grid.empty() ) // is that a valid grid?
        {
            if ( slurl_grid != LLGridManager::getInstance()->getGrid() ) // new grid?
            {
                // the slurl changes the grid, so update everything to match
                LLGridManager::getInstance()->setGridChoice(slurl_grid);

                // update the grid selector to match the slurl
                LLComboBox* server_combo = sInstance->getChild<LLComboBox>("server_combo");
                std::string server_label(LLGridManager::getInstance()->getGridLabel(slurl_grid));
                server_combo->setSimple(server_label);

                updateServer(); // to change the links and splash screen
            }
            if ( new_start_slurl.getLocationString().length() )
            {
                location_combo->setTextEntry(new_start_slurl.getLocationString());
                sInstance->mLocationLength = new_start_slurl.getLocationString().length();
                sInstance->updateLoginButtons();
            }
        }
        else
        {
            // the grid specified by the slurl is not known
            LLNotificationsUtil::add("InvalidLocationSLURL");
            LL_WARNS("AppInit")<<"invalid LoginLocation:"<<new_start_slurl.asString()<<LL_ENDL;
            location_combo->setTextEntry(LLStringUtil::null);
        }
      }
    break;

    case LLSLURL::HOME_LOCATION:
        location_combo->setCurrentByIndex(1); // home location
        break;

    case LLSLURL::LAST_LOCATION:
        location_combo->setCurrentByIndex(0); // last location
        break;

    default:
        LL_WARNS("AppInit")<<"invalid login slurl, using home"<<LL_ENDL;
        location_combo->setCurrentByIndex(1); // home location
        break;
    }
}

void FSPanelLogin::setLocation(const LLSLURL& slurl)
{
    LL_DEBUGS("AppInit")<<"setting Location "<<slurl.asString()<<LL_ENDL;
    LLStartUp::setStartSLURL(slurl); // calls onUpdateStartSLURL, above
}

void FSPanelLogin::autologinToLocation(const LLSLURL& slurl)
{
    LL_DEBUGS("AppInit")<<"automatically logging into Location "<<slurl.asString()<<LL_ENDL;
    LLStartUp::setStartSLURL(slurl); // calls onUpdateStartSLURL, above

    if ( FSPanelLogin::sInstance != NULL )
    {
        void* unused_parameter = 0;
        FSPanelLogin::sInstance->onClickConnect(unused_parameter);
    }
}

// static
void FSPanelLogin::closePanel()
{
    if (sInstance)
    {
        if (FSPanelLogin::sInstance->getParent())
        {
            FSPanelLogin::sInstance->getParent()->removeChild( FSPanelLogin::sInstance );
        }

        delete sInstance;
        sInstance = NULL;
    }
}

// static
//---------------------------------------------------------------------------
// Protected methods
//---------------------------------------------------------------------------

// static
void FSPanelLogin::onClickConnect(void *)
{
#if LL_VELOPACK
    // In theory, you should never be able to get here.
    // If there's a required update, try as you might you're not supposed to actually close the downloading update dialog.
    // But just in case...
    if (velopack_is_required_update_in_progress())
    {
        LLSD args;
        args["VERSION"] = velopack_get_required_update_version();
        LLNotificationsUtil::add("DownloadingUpdate", args);
        return;
    }
#endif

    if (sInstance && sInstance->mCallback)
    {
        // JC - Make sure the fields all get committed.
        sInstance->setFocus(false);

        LLComboBox* combo = sInstance->getChild<LLComboBox>("server_combo");
        LLSD combo_val = combo->getSelectedValue();

        // the grid definitions may come from a user-supplied grids.xml, so they may not be good
        LL_DEBUGS("AppInit")<<"grid "<<combo_val.asString()<<LL_ENDL;
        try
        {
            LLGridManager::getInstance()->setGridChoice(combo_val.asString());
        }
        catch (LLInvalidGridName ex)
        {
            LLSD args;
            args["GRID"] = ex.name();
            LLNotificationsUtil::add("InvalidGrid", args);
            return;
        }

        // The start location SLURL has already been sent to LLStartUp::setStartSLURL

        std::string username = sInstance->getChild<LLUICtrl>("username_combo")->getValue().asString();
        std::string password = sInstance->getChild<LLUICtrl>("password_edit")->getValue().asString();
        gSavedSettings.setString("UserLoginInfo", credentialName());

        if(username.empty())
        {
            // user must type in something into the username field
            LLNotificationsUtil::add("MustHaveAccountToLogIn");
        }
        else if(password.empty())
        {
            LLNotificationsUtil::add("MustEnterPasswordToLogIn");
        }
        else
        {
            sCredentialSet = false;
            LLPointer<LLCredential> cred;
            bool remember;
            getFields(cred, remember);
            std::string identifier_type;
            cred->identifierType(identifier_type);
            LLSD allowed_credential_types;
            LLGridManager::getInstance()->getLoginIdentifierTypes(allowed_credential_types);

            // check the typed in credential type against the credential types expected by the server.
            for(LLSD::array_iterator i = allowed_credential_types.beginArray();
                i != allowed_credential_types.endArray();
                i++)
            {

                if(i->asString() == identifier_type)
                {
                    // yay correct credential type
                    sInstance->mCallback(0, sInstance->mCallbackData);
                    return;
                }
            }

            // Right now, maingrid is the only thing that is picky about
            // credential format, as it doesn't yet allow account (single username)
            // format creds.  - Rox.  James, we wanna fix the message when we change
            // this.
            LLNotificationsUtil::add("InvalidCredentialFormat");
        }
    }
}

// static
void FSPanelLogin::onClickNewAccount(void*)
{
    if (sInstance) LLWeb::loadURLExternal(std::string(ForMeGrid::LoginURI) + "web/register.html"); // <FS:ForMe> No upstream account registration.
}


// static
void FSPanelLogin::onClickVersion(void*)
{
    LLFloaterReg::showInstance("sl_about");
}

//static
void FSPanelLogin::onClickForgotPassword(void*)
{
    if (!sInstance) return;
    LLSD grid_info;
    LLGridManager::getInstance()->getGridData(grid_info);
    const std::string url = grid_info[GRID_FORGOT_PASSWORD].asString();
    if (ForMeGrid::allowedServiceURI(url)) LLWeb::loadURLInternal(url);
    // <FS:ForMe> No Second Life password-reset fallback.
}

// static
void FSPanelLogin::onShowHidePasswordClick(void*)
{
    if (sInstance)
    {  // mShowPassword is not saved between sessions, it's just for short-term use
        sInstance->mShowPassword = !sInstance->mShowPassword;
        LL_INFOS("AppInit") << "Showing password text now " << (sInstance->mShowPassword ? "on" : "off") << LL_ENDL;

        sInstance->syncShowHidePasswordButton();
    }
}


void FSPanelLogin::syncShowHidePasswordButton()
{   // Show or hide the two 'eye' buttons for password visibility
    LLButton* show_password_btn = sInstance->findChild<LLButton>("password_show_btn");
    if (show_password_btn)
    {
        show_password_btn->setVisible(!mShowPassword);
    }
    LLButton* hide_password_btn = sInstance->findChild<LLButton>("password_hide_btn");
    if (hide_password_btn)
    {
        hide_password_btn->setVisible(mShowPassword);
    }

    // Update the edit field to replace password text with dots ... or not.  Will redraw
    sInstance->getChild<LLLineEditor>("password_edit")->setDrawAsterixes(!mShowPassword);
}


//static


// static
void FSPanelLogin::onPassKey(LLLineEditor* caller, void* user_data)
{
    FSPanelLogin *self = (FSPanelLogin *)user_data;
    self->mPasswordModified = true;
    if (gKeyboard->getKeyDown(KEY_CAPSLOCK) && sCapslockDidNotification == false)
    {
        // *TODO: use another way to notify user about enabled caps lock, see EXT-6858
        sCapslockDidNotification = true;
    }

    LLLineEditor* password_edit(self->getChild<LLLineEditor>("password_edit"));
    self->mPasswordLength = password_edit->getText().length();
    self->updateLoginButtons();
}


void FSPanelLogin::updateServer()
{
    if (sInstance)
    {
        try
        {
            // if they've selected another grid, we should load the credentials
            // for that grid and set them to the UI.
            if(!sInstance->areCredentialFieldsDirty())
            {
                LLPointer<LLCredential> credential = gSecAPIHandler->loadCredential(credentialName());
                sInstance->setFields(credential);
            }

            updateServerCombo();

#ifdef OPENSIM
            sInstance->getChild<LLLineEditor>("password_edit")->setMaxTextChars(LLGridManager::getInstance()->isInSecondLife() ? MAX_PASSWORD_SL : MAX_PASSWORD_OPENSIM);
#endif
        }
        catch (LLInvalidGridName ex)
        {
            LL_WARNS("AppInit")<<"server '"<<ex.name()<<"' selection failed"<<LL_ENDL;
            LLSD args;
            args["GRID"] = ex.name();
            LLNotificationsUtil::add("InvalidGrid", args);
            return;
        }
    }
}

void FSPanelLogin::updateLoginButtons()
{
    LLButton* login_btn = getChild<LLButton>("connect_btn");

    login_btn->setEnabled(mUsernameLength != 0 && mPasswordLength != 0);
}

void FSPanelLogin::onSelectServer()
{
    // The user twiddled with the grid choice ui.
    // apply the selection to the grid setting.
    LLPointer<LLCredential> credential;

    LLComboBox* server_combo = getChild<LLComboBox>("server_combo");
    LLSD server_combo_val = server_combo->getSelectedValue();
#if OPENSIM && !SINGLEGRID
    LL_INFOS("AppInit") << "grid " << (!server_combo_val.isUndefined() ? server_combo_val.asString() : server_combo->getValue().asString()) << LL_ENDL;
    if (server_combo_val.isUndefined() && sPendingNewGridURI.empty())
    {
        sPendingNewGridURI = server_combo->getValue().asString();
        LLStringUtil::trim(sPendingNewGridURI);
        LL_INFOS("AppInit") << "requesting unknown grid " << sPendingNewGridURI << LL_ENDL;
        // Previously unknown gridname was entered
        if (mGridListChangedCallbackConnection.connected())
        {
            mGridListChangedCallbackConnection.disconnect();
        }
        mGridListChangedCallbackConnection = LLGridManager::getInstance()->addGridListChangedCallback(boost::bind(&FSPanelLogin::gridListChanged, this, _1));
        LLGridManager::getInstance()->addGrid(sPendingNewGridURI);
    }
    else
#endif
    {
        LLGridManager::getInstance()->setGridChoice(server_combo_val.asString());
    }

    /*
     * Determine whether or not the value in the start_location_combo makes sense
     * with the new grid value.
     *
     * Note that some forms that could be in the location combo are grid-agnostic,
     * such as "MyRegion/128/128/0".  There could be regions with that name on any
     * number of grids, so leave them alone.  Other forms, such as
     * https://grid.example.com/region/Party%20Town/20/30/5 specify a particular
     * grid; in those cases we want to clear the location.
     */
    LLComboBox* location_combo = getChild<LLComboBox>("start_location_combo");
    S32 index = location_combo->getCurrentIndex();
    switch (index)
    {
    case 0: // last location
    case 1: // home location
        // do nothing - these are grid-agnostic locations
        break;

    default:
        {
            std::string location = location_combo->getValue().asString();
            LLSLURL slurl(location); // generata a slurl from the location combo contents
            if (location.empty()
                || (slurl.getType() == LLSLURL::LOCATION
                    && slurl.getGrid() != LLGridManager::getInstance()->getGrid())
                   )
            {
                // the grid specified by the location is not this one, so clear the combo
                location_combo->setCurrentByIndex(0); // last location on the new grid
            }
        }
        break;
    }

    updateServer();
}

void FSPanelLogin::onLocationSLURL()
{
    LLComboBox* location_combo = getChild<LLComboBox>("start_location_combo");
    std::string location = location_combo->getValue().asString();
    LL_DEBUGS("AppInit")<<location<<LL_ENDL;

    LLStartUp::setStartSLURL(location); // calls onUpdateStartSLURL, above
}

/////////////////////////////
//   Firestorm functions   //
/////////////////////////////

std::string canonicalize_username(const std::string& name)
{
    std::string cname = name;

    size_t arobase = cname.find("@");
    if (arobase > 0)
    {
        cname = cname.substr(0, arobase - 1);
    }

    // determine if the username is a first/last form or not.
    size_t separator_index = cname.find_first_of(" ._");
    std::string first = cname.substr(0, separator_index);
    std::string last;
    if (separator_index != cname.npos)
    {
        last = cname.substr(separator_index + 1, cname.npos);
        LLStringUtil::trim(last);
    }
    else
    {
        // ...on Linden grids, single username users as considered to have
        // last name "Resident"
        last = "Resident";
    }

    // Username in traditional "firstname lastname" form.
    return first + ' ' + last;
}

void FSPanelLogin::addUsersToCombo(bool show_server)
{
    LLComboBox* combo = getChild<LLComboBox>("username_combo");
    if (!combo) return;

    combo->removeall();
    std::string current_creds=credentialName();
    if(current_creds.find("@") < 1)
    {
        current_creds = gSavedSettings.getString("UserLoginInfo");
    }

    std::vector<std::string> logins = gSecAPIHandler->listCredentials();
    LLUUID selectid;
    LLStringUtil::trim(current_creds);
    for (std::vector<std::string>::iterator login_choice = logins.begin();
         login_choice != logins.end();
         login_choice++)
    {
        std::string name = *login_choice;
        LLStringUtil::trim(name);

        std::string credname = name;
        std::string gridname = name;
        size_t arobase = gridname.find("@");
        if (arobase != std::string::npos && arobase + 1 < gridname.length() && arobase > 1)
        {
            gridname = gridname.substr(arobase + 1, gridname.length() - arobase - 1);
            name = name.substr(0,arobase);

            const std::string grid_label = LLGridManager::getInstance()->getGridLabel(gridname);

            if (!ForMeGrid::allowedGrid(gridname)) continue; // <FS:ForMe> Never import other-grid credentials.
            bool add_grid = true;
            /// We only want to append a grid label when the user has enabled logging into other grids, or
            /// they are using the OpenSim build. That way users who only want Second Life Agni can remain
            /// blissfully ignorant. We will also not show them any saved credential that isn't Agni because
            /// they don't want them.
            if (SECOND_LIFE_MAIN_LABEL == grid_label)
            {
                if (show_server)
                    name.append( " @ " + grid_label);
                add_grid = true;
            }
#ifdef OPENSIM
            else if (!grid_label.empty())
            {
                name.append(" @ " + grid_label);
                add_grid = true;
            }
#else  // OPENSIM
            else if (SECOND_LIFE_BETA_LABEL == grid_label && show_server)
            {
                name.append(" @ " + grid_label);
                add_grid = true;
            }
#endif // OPENSIM
            if (add_grid)
            {
                combo->add(name,LLSD(credname));
            }
        }
    }
    combo->sortByName();
    combo->selectByValue(LLSD(current_creds));
}

// static
void FSPanelLogin::onClickRemove(void*)
{
    if (sInstance)
    {
        LLComboBox* combo = sInstance->getChild<LLComboBox>("username_combo");
        std::string credName = combo->getValue().asString();
        LLNotificationsUtil::add("ConfirmRemoveCredential", LLSD().with("NAME", combo->getSelectedItemLabel()), LLSD().with("CredName", credName), boost::bind(&FSPanelLogin::onRemoveCallback, _1, _2));
    }
}

// static
void FSPanelLogin::onRemoveCallback(const LLSD& notification, const LLSD& response)
{
    if (sInstance)
    {
        S32 option = LLNotificationsUtil::getSelectedOption(notification, response);
        if (option == 0)
        {
            std::string credName = notification["payload"]["CredName"].asString();
            if (credName == gSavedSettings.getString("UserLoginInfo"))
            {
                gSavedSettings.getControl("UserLoginInfo")->resetToDefault();
            }

            LLPointer<LLCredential> credential = gSecAPIHandler->loadCredential(credName);

            if (size_t arobase = credName.find("@"); arobase != std::string::npos && arobase + 1 < credName.length() && arobase > 1)
            {
                auto gridname = credName.substr(arobase + 1, credName.length() - arobase - 1);
                std::string grid_id = LLGridManager::getInstance()->getGridId(gridname);
                if (grid_id.empty())
                {
                    grid_id = gridname;
                }
                gSecAPIHandler->removeFromProtectedMap("mfa_hash", grid_id, credential->userID()); // doesn't write
                gSecAPIHandler->syncProtectedMap();
            }

            gSecAPIHandler->deleteCredential(credential);
            sInstance->addUsersToCombo(gSavedSettings.getBOOL("ForceShowGrid"));

            if (!sInstance->getChild<LLComboBox>("username_combo")->selectFirstItem())
            {
                sInstance->getChild<LLUICtrl>("username_combo")->clear();
                sInstance->getChild<LLUICtrl>("password_edit")->clear();
            }
        }
    }
}

//static


//static
void FSPanelLogin::onClickGridBuilder(void*)
{
    LLWeb::loadURLInternal(gSavedSettings.getString("FSGridBuilderURL"));
}

void FSPanelLogin::onSelectUser()
{
    LL_INFOS("AppInit") << "onSelectUser()" << LL_ENDL;

    if (!sInstance)
    {
        return;
    }

    LLComboBox* combo = sInstance->getChild<LLComboBox>("username_combo");

    if (combo->getValue().asString() == sInstance->mPreviousUsername)
    {
        return;
    }

    LLSD combo_val = combo->getSelectedValue();
    if (combo_val.isUndefined())
    {
        // Previously unknown username was entered
        if (!sInstance->mPasswordModified)
        {
            // Clear password unless manually entered
            sInstance->getChild<LLLineEditor>("password_edit")->clear();
        }
        sInstance->addFavoritesToStartLocation();
        sInstance->mPreviousUsername = combo->getValue().asString();
        sInstance->mUsernameLength = combo->getValue().asString().length();
        sInstance->updateLoginButtons();
        sInstance->getChild<LLButton>("remove_user_btn")->setEnabled(false);
        return;
    }

    // Saved username was either selected or entered; continue...
    const std::string cred_name = combo_val.asString();
    if (!ForMeGrid::allowedCredential(cred_name)) return; // <FS:ForMe>

    LLPointer<LLCredential> credential = gSecAPIHandler->loadCredential(cred_name);
    sInstance->setFields(credential);
    sInstance->mPasswordModified = false;
    sInstance->getChild<LLButton>("remove_user_btn")->setEnabled(true);

    size_t arobase = cred_name.find("@");
    if (arobase != std::string::npos && arobase + 1 < cred_name.length())
    {
        const std::string grid_name = cred_name.substr(arobase + 1, cred_name.length() - arobase - 1);

        // Grid has changed - set new grid and update server combo
        if (LLGridManager::getInstance()->getGrid() != grid_name)
        {
            try
            {
                LLGridManager::getInstance()->setGridChoice(grid_name);
            }
            catch (LLInvalidGridName ex)
            {
                LL_WARNS("AppInit") << "Could not set grid '" << ex.name() << "'" << LL_ENDL;
            }
            updateServer();
        }
    }

    sInstance->addFavoritesToStartLocation();
}

// static
void FSPanelLogin::updateServerCombo()
{
    if (!sInstance) return;

    // We add all of the possible values, sorted, and then add a bar and the current value at the top
    LLComboBox* server_choice_combo = sInstance->getChild<LLComboBox>("server_combo");
    server_choice_combo->removeall();

#if OPENSIM && !SINGLEGRID
    if (!sPendingNewGridURI.empty())
    {
        LLSD grid_name = LLGridManager::getInstance()->getGridByAttribute(GRID_LOGIN_URI_VALUE, sPendingNewGridURI, false);
        LL_INFOS("AppInit") << "new grid for ["<<sPendingNewGridURI<<"]=["<< ((grid_name.isUndefined() || grid_name.asString().length()==0)?"FAILED TO ADD":grid_name.asString())<< "]"<<LL_ENDL;
        if(!grid_name.isUndefined() && grid_name.asString().length()!=0)
        {
            server_choice_combo->setSelectedByValue(grid_name, true);
            LLGridManager::getInstance()->setGridChoice(grid_name.asString());
        }
    }
#endif

    std::string current_grid = LLGridManager::getInstance()->getGrid();
    std::map<std::string, std::string> known_grids = LLGridManager::getInstance()->getKnownGrids();

    for (std::map<std::string, std::string>::iterator grid_choice = known_grids.begin();
         grid_choice != known_grids.end();
         grid_choice++)
    {
        if (!grid_choice->first.empty() && current_grid != grid_choice->first)
        {
            LL_DEBUGS("AppInit") << "adding " << grid_choice->first << LL_ENDL;
            server_choice_combo->add(grid_choice->second, grid_choice->first);
        }
    }
    server_choice_combo->sortByName();
    server_choice_combo->addSeparator(ADD_TOP);

    LL_DEBUGS("AppInit") << "adding current " << current_grid << LL_ENDL;
    server_choice_combo->add(LLGridManager::getInstance()->getGridLabel(current_grid),
                             current_grid,
                             ADD_TOP);
    server_choice_combo->selectFirstItem();
}

// static
std::string FSPanelLogin::credentialName()
{
    std::string username = sInstance->getChild<LLUICtrl>("username_combo")->getValue().asString();
    LLStringUtil::trim(username);

    size_t arobase = username.find("@");
    if (arobase != std::string::npos && arobase + 1 < username.length())
    {
        username = username.substr(0, arobase);
    }
    LLStringUtil::trim(username);

    return username + "@" + LLGridManager::getInstance()->getGrid();
}


void FSPanelLogin::gridListChanged(bool success)
{
    if (mGridListChangedCallbackConnection.connected())
    {
        mGridListChangedCallbackConnection.disconnect();
    }

    updateServer();
    sPendingNewGridURI.clear(); // success or fail we clear the pending URI as we will not get another callback.
}

// static
bool FSPanelLogin::getShowFavorites()
{
    if (sInstance)
    {
        return sInstance->mShowFavorites;
    }
    else
    {
        return gSavedPerAccountSettings.getBOOL("ShowFavoritesOnLogin");
    }
}

void FSPanelLogin::onUsernameTextChanged()
{
    mUsernameLength = getChild<LLUICtrl>("username_combo")->getValue().asString().length();
    updateLoginButtons();
}

/////////////////////////
//    Mode selector    //
/////////////////////////

void FSPanelLogin::onModeChange(const LLSD& original_value, const LLSD& new_value)
{
    // <FS:AO> make sure toolbar settings are reset on mode change
    if (gSavedSettings.getBOOL("FSToolbarsResetOnModeChange"))
    {
        LL_INFOS() << "Clearing toolbar settings." << LL_ENDL;
        gSavedSettings.setBOOL("ResetToolbarSettings", true);
    }

    if (original_value.asString() != new_value.asString())
    {
        LLNotificationsUtil::add("ModeChange", LLSD(), LLSD(), boost::bind(&FSPanelLogin::onModeChangeConfirm, this, original_value, new_value, _1, _2));
    }
}

void FSPanelLogin::onModeChangeConfirm(const LLSD& original_value, const LLSD& new_value, const LLSD& notification, const LLSD& response)
{
    S32 option = LLNotificationsUtil::getSelectedOption(notification, response);
    switch (option)
    {
        case 0:
            gSavedSettings.getControl("SessionSettingsFile")->set(new_value);
            LLAppViewer::instance()->requestQuit();
            break;
        case 1:
            // revert to original value
            getChild<LLUICtrl>("mode_combo")->setValue(original_value);
            break;
        default:
            break;
    }
}

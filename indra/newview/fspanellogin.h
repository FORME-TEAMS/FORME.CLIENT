/**
 * @file fspanellogin.h
 * @brief Login username entry fields.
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

// Original file: llpanellogin.h

#ifndef FS_PANELLOGIN_H
#define FS_PANELLOGIN_H

#include "llpanel.h"
#include "llpointer.h"          // LLPointer<>
#include <memory>

namespace FORMEUI { class LoginScreen; }

class LLLineEditor;
class LLSLURL;
class LLCredential;

class FSPanelLogin:
    public LLPanel
{
    LOG_CLASS(FSPanelLogin);
public:
    FSPanelLogin(const LLRect &rect,
                void (*callback)(S32 option, void* user_data),
                void *callback_data);
    ~FSPanelLogin();

    void setFocus(bool b) override;
    void draw() override;
    bool handleHover(S32 x, S32 y, MASK mask) override;
    bool handleMouseDown(S32 x, S32 y, MASK mask) override;
    bool handleMouseUp(S32 x, S32 y, MASK mask) override;
    bool handleKeyHere(KEY key, MASK mask) override;
    bool handleUnicodeCharHere(llwchar uni_char) override;

    static void show(const LLRect &rect,
        void (*callback)(S32 option, void* user_data),
        void* callback_data);
    static void reshapePanel();
    void reshape(S32 width, S32 height, bool called_from_parent = true) override;

    static void setFields(LLPointer<LLCredential> credential, bool from_startup = false);

    static void getFields(LLPointer<LLCredential>& credential, bool& remember);

    static bool isCredentialSet() { return sCredentialSet; }

    static bool areCredentialFieldsDirty();
    static void setLocation(const LLSLURL& slurl);
    static void autologinToLocation(const LLSLURL& slurl);

    /// Call when preferences that control visibility may have changed
    static void updateLocationSelectorsVisibility();

    static void closePanel();

    static void showLoginWidgets();
    static void showLauncher();
    static void onClickLaunch(void*);
    static void onClickLoginBack(void*);
    static void onClickCheckUpdates(void*);

    static void giveFocus();

    static void updateServer();  // update the combo box, change the login page to the new server, clear the combo

    /// to be called from LLStartUp::setStartSLURL
    static void onUpdateStartSLURL(const LLSLURL& new_start_slurl);

    // called from prefs when initializing panel
    static bool getShowFavorites();

    static void clearPassword() { sPassword.clear(); }

    // Bridge used by the native FORME C++ login screen. It deliberately
    // forwards credentials through the existing validation and startup flow.
    static bool submitNativeCredentials(const std::string& username,
                                        const std::string& password,
                                        bool remember);
    static void openNativeRegistration();
    static void openNativePasswordRecovery();

private:
    void addFavoritesToStartLocation();
    void addUsersToCombo(bool show_server);
    void onSelectUser();
    void onModeChange(const LLSD& original_value, const LLSD& new_value);
    void onModeChangeConfirm(const LLSD& original_value, const LLSD& new_value, const LLSD& notification, const LLSD& response);
    void onLocationSLURL();
    void onUsernameTextChanged();
    void syncShowHidePasswordButton();          // Update which button is shown based on mShowPassword

    static void onClickConnect(void*);
    static void onClickNewAccount(void*);
    static void onClickVersion(void*);
    static void onClickForgotPassword(void*);
    static void onPassKey(LLLineEditor* caller, void* user_data);
    static void updateServerCombo();
    static void onClickRemove(void*);
    static void onRemoveCallback(const LLSD& notification, const LLSD& response);
    static void onShowHidePasswordClick(void*);
    static std::string credentialName();

private:

    void updateLoginButtons();

    void            (*mCallback)(S32 option, void *userdata);
    void*           mCallbackData;

    bool            mPasswordModified;
    bool            mShowPassword;  // Show password in normal text vs. hidden by dots

    bool            mShowFavorites;

    static FSPanelLogin* sInstance;
    static bool     sCapslockDidNotification;

    static bool sCredentialSet;

    size_t mUsernameLength;
    size_t mPasswordLength;
    size_t mLocationLength;

    std::string     mPreviousUsername;
    static std::string  sPassword;

    bool            mInitialized;
    std::unique_ptr<FORMEUI::LoginScreen> mNativeLoginScreen;
};

#endif //FS_PANELLOGIN_H

/**
 * @file formeui_login.cpp
 * @brief First native FORME.CLIENT login screen layout.
 *
 * The composition is based on doc/ui-concepts/02-login.jpg. This file builds
 * native controls only; authentication remains owned by the existing client.
 */
#include "llviewerprecompiledheaders.h"
#include "formeui_login.h"

#include <algorithm>
#include <memory>

namespace FORMEUI
{
namespace
{
Style panelStyle()
{
    Style style;
    style.background = {0.055f, 0.045f, 0.082f, 0.94f};
    style.border = {0.43f, 0.32f, 0.59f, 0.92f};
    style.border_width = 1.f;
    style.radius = 18.f;
    style.padding = 20.f;
    style.gap = 8.f;
    return style;
}

Style headingStyle()
{
    Style style;
    style.background.a = 0.f;
    style.border.a = 0.f;
    style.border_width = 0.f;
    style.foreground = {0.98f, 0.97f, 1.f, 1.f};
    style.padding = 2.f;
    style.large = true;
    style.bold = true;
    return style;
}

Style subtitleStyle()
{
    Style style;
    style.background.a = 0.f;
    style.border.a = 0.f;
    style.border_width = 0.f;
    style.foreground = {0.73f, 0.69f, 0.81f, 1.f};
    style.padding = 2.f;
    return style;
}

Style fieldLabelStyle()
{
    Style style = subtitleStyle();
    style.foreground = {0.86f, 0.83f, 0.92f, 1.f};
    style.bold = true;
    return style;
}

Style fieldStyle()
{
    Style style;
    style.background = {0.105f, 0.088f, 0.145f, 0.98f};
    style.border = {0.29f, 0.24f, 0.39f, 0.95f};
    style.border_width = 1.f;
    style.radius = 9.f;
    style.padding = 13.f;
    style.foreground = {0.97f, 0.95f, 1.f, 1.f};
    return style;
}

Style primaryButtonStyle()
{
    Style style;
    style.background = {0.40f, 0.25f, 0.66f, 1.f};
    style.border = {0.66f, 0.49f, 0.89f, 1.f};
    style.border_width = 1.f;
    style.radius = 10.f;
    style.padding = 12.f;
    style.foreground = {1.f, 1.f, 1.f, 1.f};
    style.bold = true;
    style.centered = true;
    return style;
}

Style linkStyle()
{
    Style style = subtitleStyle();
    style.foreground = {0.78f, 0.68f, 0.96f, 1.f};
    style.centered = true;
    return style;
}

Style quietActionStyle()
{
    Style style = subtitleStyle();
    style.foreground = {0.67f, 0.63f, 0.75f, 1.f};
    style.centered = true;
    return style;
}
}

LoginScreen::LoginScreen(LoginActions actions)
    : mActions(std::move(actions))
{
    build();
}

void LoginScreen::build()
{
    auto card = std::make_unique<Element>("login-card");
    card->setStyle(panelStyle());
    card->setLayout(LayoutMode::Vertical);

    auto brand = std::make_unique<Element>("login-brand", ElementKind::Label);
    brand->setText("FORME.3D");
    brand->setStyle(headingStyle());
    brand->setBounds({0.f, 0.f, 396.f, 34.f});
    card->addChild(std::move(brand));

    auto subtitle = std::make_unique<Element>("login-subtitle", ElementKind::Label);
    subtitle->setText("Добро пожаловать");
    subtitle->setStyle(subtitleStyle());
    subtitle->setBounds({0.f, 0.f, 396.f, 24.f});
    card->addChild(std::move(subtitle));

    auto usernameLabel = std::make_unique<Element>("login-username-label", ElementKind::Label);
    usernameLabel->setText("ЛОГИН ИЛИ E-MAIL");
    usernameLabel->setStyle(fieldLabelStyle());
    usernameLabel->setBounds({0.f, 0.f, 396.f, 18.f});
    card->addChild(std::move(usernameLabel));

    auto username = std::make_unique<Element>("login-username", ElementKind::TextInput);
    username->setPlaceholder("Введите логин или электронную почту");
    username->setBounds({0.f, 0.f, 396.f, 44.f});
    username->setStyle(fieldStyle());
    mUsername = username.get();
    card->addChild(std::move(username));

    auto passwordLabel = std::make_unique<Element>("login-password-label", ElementKind::Label);
    passwordLabel->setText("ПАРОЛЬ");
    passwordLabel->setStyle(fieldLabelStyle());
    passwordLabel->setBounds({0.f, 0.f, 396.f, 18.f});
    card->addChild(std::move(passwordLabel));

    auto password = std::make_unique<Element>("login-password", ElementKind::TextInput);
    password->setPlaceholder("Введите пароль");
    password->setSecure(true);
    password->setBounds({0.f, 0.f, 396.f, 44.f});
    password->setStyle(fieldStyle());
    mPassword = password.get();
    card->addChild(std::move(password));

    auto remember = std::make_unique<Element>("login-remember", ElementKind::Button);
    remember->setText("Запомнить меня");
    remember->setBounds({0.f, 0.f, 396.f, 26.f});
    Style rememberStyle = quietActionStyle();
    rememberStyle.centered = false;
    rememberStyle.padding = 4.f;
    rememberStyle.background = {0.105f, 0.085f, 0.15f, 0.62f};
    rememberStyle.border = {0.30f, 0.25f, 0.41f, 0.72f};
    rememberStyle.border_width = 0.8f;
    rememberStyle.radius = 7.f;
    remember->setStyle(rememberStyle);
    mRemember = remember.get();
    remember->setOnClick([this]()
    {
        mRememberMe = !mRememberMe;
        mRemember->setState(mRememberMe ? ElementState::Selected : ElementState::Normal);
    });
    card->addChild(std::move(remember));

    auto submit = std::make_unique<Element>("login-submit", ElementKind::Button);
    submit->setText("ВОЙТИ");
    submit->setBounds({0.f, 0.f, 396.f, 48.f});
    submit->setStyle(primaryButtonStyle());
    submit->setOnClick([this]()
    {
        if (mActions.onLogin)
            mActions.onLogin(mUsername->value(), mPassword->value(), mRememberMe);
    });
    card->addChild(std::move(submit));

    auto registerButton = std::make_unique<Element>("login-register", ElementKind::Button);
    registerButton->setText("Создать аккаунт");
    registerButton->setStyle(linkStyle());
    registerButton->setBounds({0.f, 0.f, 396.f, 30.f});
    registerButton->setOnClick([this]() { if (mActions.onRegister) mActions.onRegister(); });
    card->addChild(std::move(registerButton));

    auto forgot = std::make_unique<Element>("login-forgot", ElementKind::Button);
    forgot->setText("Забыли пароль?");
    forgot->setStyle(quietActionStyle());
    forgot->setBounds({0.f, 0.f, 396.f, 24.f});
    forgot->setOnClick([this]() { if (mActions.onForgotPassword) mActions.onForgotPassword(); });
    card->addChild(std::move(forgot));

    auto settings = std::make_unique<Element>("login-settings", ElementKind::Button);
    settings->setText("Настройки");
    settings->setStyle(quietActionStyle());
    settings->setBounds({0.f, 0.f, 396.f, 24.f});
    settings->setOnClick([this]() { if (mActions.onSettings) mActions.onSettings(); });
    card->addChild(std::move(settings));

    mCard = card.get();
    mManager.root().addChild(std::move(card));
    mManager.setFocus(mUsername);
}

void LoginScreen::setRememberMe(bool remember)
{
    mRememberMe = remember;
    if (mRemember)
        mRemember->setState(remember ? ElementState::Selected : ElementState::Normal);
}

void LoginScreen::setCredentials(const std::string& username,
                                 const std::string& password,
                                 bool hasSavedPassword,
                                 bool remember)
{
    if (mUsername) mUsername->setValue(username);
    if (mPassword)
    {
        mPassword->setValue(password);
        mPassword->setPlaceholder(hasSavedPassword
            ? "Сохранённый пароль — оставьте пустым"
            : "Введите пароль");
    }
    setRememberMe(remember);
}

bool LoginScreen::handleCharacter(const std::string& utf8)
{
    return mManager.insertText(utf8);
}

bool LoginScreen::handleBackspace()
{
    return mManager.backspace();
}

bool LoginScreen::handleDelete()
{
    return mManager.deleteForward();
}

bool LoginScreen::handleWordBackspace()
{
    return mManager.deleteWord(-1);
}

bool LoginScreen::handleWordDelete()
{
    return mManager.deleteWord(1);
}

bool LoginScreen::handleSelectAll()
{
    return mManager.selectAll();
}

bool LoginScreen::selectedText(std::string& text) const
{
    return mManager.copyFocusedSelection(text);
}

bool LoginScreen::handleCut()
{
    std::string ignored;
    if (!mManager.copyFocusedSelection(ignored))
        return false;
    return mManager.eraseFocusedSelection();
}

bool LoginScreen::handlePaste(const std::string& utf8)
{
    return mManager.insertText(utf8);
}

bool LoginScreen::handleArrowLeft(bool extendSelection)
{
    return mManager.moveCaret(-1, extendSelection);
}

bool LoginScreen::handleArrowRight(bool extendSelection)
{
    return mManager.moveCaret(1, extendSelection);
}

bool LoginScreen::handleWordLeft(bool extendSelection)
{
    return mManager.moveCaretByWord(-1, extendSelection);
}

bool LoginScreen::handleWordRight(bool extendSelection)
{
    return mManager.moveCaretByWord(1, extendSelection);
}

bool LoginScreen::handleHome(bool extendSelection)
{
    return mManager.moveCaretToBoundary(false, extendSelection);
}

bool LoginScreen::handleEnd(bool extendSelection)
{
    return mManager.moveCaretToBoundary(true, extendSelection);
}

bool LoginScreen::handleTab(bool reverse)
{
    return mManager.focusNext(reverse);
}

bool LoginScreen::handleEnter()
{
    if (mManager.focused() && mManager.focused()->kind() == ElementKind::Button)
        return mManager.activateFocused();

    if (mActions.onLogin)
    {
        mActions.onLogin(mUsername->value(), mPassword->value(), mRememberMe);
        return true;
    }
    return false;
}

void LoginScreen::handlePointerMove(float x, float y)
{
    mManager.setPointerPosition(x, y);
}

void LoginScreen::handlePointerDown(float x, float y)
{
    mManager.setPointerPosition(x, y);
    mManager.setPointerDown(true);
}

void LoginScreen::handlePointerUp(float x, float y)
{
    mManager.setPointerPosition(x, y);
    mManager.setPointerDown(false);
}

void LoginScreen::draw()
{
    mManager.layout();
    mRenderer.draw(mManager.root());
}

void LoginScreen::reshape(float width, float height)
{
    mManager.setViewport(width, height);

    const float margin = height < 500.f ? 12.f : 32.f;
    const float cardWidth = std::min(440.f, std::max(280.f, width - margin * 2.f));
    const float cardHeight = std::min(464.f, std::max(360.f, height - margin * 2.f));
    const float cardLeft = width >= 900.f
        ? std::max(margin, width - cardWidth - margin)
        : (width - cardWidth) * 0.5f;
    mCard->setBounds({cardLeft, (height - cardHeight) * 0.5f,
        cardWidth, cardHeight});
    mManager.layout();
}
} // namespace FORMEUI

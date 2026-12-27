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
    style.background = {0.075f, 0.065f, 0.105f, 0.94f};
    style.border = {0.38f, 0.27f, 0.52f, 0.92f};
    style.border_width = 1.f;
    style.radius = 18.f;
    style.padding = 20.f;
    style.gap = 8.f;
    return style;
}

Style textStyle()
{
    Style style;
    style.background.a = 0.f;
    style.border.a = 0.f;
    style.border_width = 0.f;
    style.foreground = {0.94f, 0.92f, 0.98f, 1.f};
    style.padding = 2.f;
    return style;
}

Style fieldStyle()
{
    Style style;
    style.background = {0.12f, 0.105f, 0.16f, 0.98f};
    style.border = {0.30f, 0.24f, 0.39f, 0.95f};
    style.border_width = 1.f;
    style.radius = 9.f;
    style.padding = 12.f;
    return style;
}

Style primaryButtonStyle()
{
    Style style;
    style.background = {0.39f, 0.24f, 0.62f, 1.f};
    style.border = {0.63f, 0.46f, 0.86f, 1.f};
    style.border_width = 1.f;
    style.radius = 10.f;
    style.padding = 12.f;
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
    brand->setText("FORME");
    Style brandStyle = textStyle();
    brandStyle.large = true;
    brandStyle.bold = true;
    brand->setStyle(brandStyle);
    brand->setBounds({0.f, 0.f, 420.f, 54.f});
    card->addChild(std::move(brand));

    auto subtitle = std::make_unique<Element>("login-subtitle", ElementKind::Label);
    subtitle->setText("Войдите в свой аккаунт");
    subtitle->setStyle(textStyle());
    subtitle->setBounds({0.f, 0.f, 420.f, 28.f});
    card->addChild(std::move(subtitle));

    auto username = std::make_unique<Element>("login-username", ElementKind::TextInput);
    username->setText("Логин или электронная почта");
    username->setPlaceholder("Введите логин или e-mail");
    username->setBounds({0.f, 0.f, 420.f, 48.f});
    username->setStyle(fieldStyle());
    mUsername = username.get();
    card->addChild(std::move(username));

    auto password = std::make_unique<Element>("login-password", ElementKind::TextInput);
    password->setText("Пароль");
    password->setPlaceholder("Введите пароль");
    password->setSecure(true);
    password->setBounds({0.f, 0.f, 420.f, 48.f});
    password->setStyle(fieldStyle());
    mPassword = password.get();
    card->addChild(std::move(password));

    auto remember = std::make_unique<Element>("login-remember", ElementKind::Button);
    remember->setText("Запомнить меня");
    remember->setBounds({0.f, 0.f, 420.f, 28.f});
    remember->setStyle(fieldStyle());
    mRemember = remember.get();
    remember->setOnClick([this]()
    {
        mRememberMe = !mRememberMe;
        mRemember->setState(mRememberMe ? ElementState::Selected : ElementState::Normal);
    });
    card->addChild(std::move(remember));

    auto submit = std::make_unique<Element>("login-submit", ElementKind::Button);
    submit->setText("ВОЙТИ");
    submit->setBounds({0.f, 0.f, 420.f, 50.f});
    submit->setStyle(primaryButtonStyle());
    submit->setOnClick([this]()
    {
        if (mActions.onLogin)
            mActions.onLogin(mUsername->value(), mPassword->value(), mRememberMe);
    });
    card->addChild(std::move(submit));

    auto registerButton = std::make_unique<Element>("login-register", ElementKind::Button);
    registerButton->setText("Создать аккаунт");
    registerButton->setStyle(textStyle());
    registerButton->setBounds({0.f, 0.f, 420.f, 36.f});
    registerButton->setOnClick([this]() { if (mActions.onRegister) mActions.onRegister(); });
    card->addChild(std::move(registerButton));

    auto forgot = std::make_unique<Element>("login-forgot", ElementKind::Button);
    forgot->setText("Забыли пароль?");
    forgot->setStyle(textStyle());
    forgot->setBounds({0.f, 0.f, 420.f, 28.f});
    forgot->setOnClick([this]() { if (mActions.onForgotPassword) mActions.onForgotPassword(); });
    card->addChild(std::move(forgot));

    auto settings = std::make_unique<Element>("login-settings", ElementKind::Button);
    settings->setText("Настройки");
    settings->setStyle(textStyle());
    settings->setBounds({0.f, 0.f, 420.f, 28.f});
    settings->setOnClick([this]() { if (mActions.onSettings) mActions.onSettings(); });
    card->addChild(std::move(settings));

    mCard = card.get();
    mManager.root().addChild(std::move(card));
    // Keyboard input is ready immediately when the login screen appears.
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

bool LoginScreen::handleArrowLeft()
{
    return mManager.moveCaret(-1);
}

bool LoginScreen::handleArrowRight()
{
    return mManager.moveCaret(1);
}

bool LoginScreen::handleHome()
{
    return mManager.moveCaretToBoundary(false);
}

bool LoginScreen::handleEnd()
{
    return mManager.moveCaretToBoundary(true);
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

    const float cardWidth = std::min(468.f, std::max(320.f, width - 40.f));
    const float cardHeight = 464.f;
    mCard->setBounds({(width - cardWidth) * 0.5f,
        (height - cardHeight) * 0.5f, cardWidth, cardHeight});
    mManager.layout();
}
} // namespace FORMEUI

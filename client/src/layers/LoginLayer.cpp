#include "layers/LoginLayer.h"

#include "auth/AuthApi.h"
#include "navigation/Navigation.h"
#include "themes/BorderStyles.h"
#include "themes/TextStyles.h"
#include "themes/Theme.h"
#include "themes/ThemeSwitcher.h"

// **********
// * PUBLIC *
// **********
LoginLayer::LoginLayer(
	const std::string& id,
	const Gui& gui,
	Navigation& navigation,
	const ThemeSwitcher& themeSwitcher,
	AuthApi& authApi,
	const Logger& logger
)
	: Layer(id, logger)
	, m_gui(gui)
	, m_navigation(navigation)
	, m_themeSwitcher(themeSwitcher)
	, m_authApi(authApi)
	, m_loggedInObserver(*this, &LoginLayer::HandleLoggedIn)
{}

void LoginLayer::OnAttach()
{
	m_authApi.GetLoggedInSubject().Subscribe(&m_loggedInObserver);
}

void LoginLayer::OnDetach()
{
	m_authApi.GetLoggedInSubject().Unsubscribe(&m_loggedInObserver);
	Reset();
}

void LoginLayer::OnSuspend()
{
	Reset();
}

void LoginLayer::OnRender()
{
	const Theme& theme = m_themeSwitcher.GetCurrentTheme();

	Gui::Border outlineBorder = {};
	outlineBorder.color = theme.borderColor;
	outlineBorder.height = OUTLINE_BORDER_STYLE.height;

	Gui::Window loginWindow = {};
	loginWindow.name = "LoginWindow";
	loginWindow.size = m_gui.GetViewportSize();
	loginWindow.bgColor = theme.windowBackgroundColor;
	loginWindow.DrawContent = [this, &theme, &outlineBorder]() {
		/**
		 * NOTES:
		 * 	- Every height is known before drawing so the form is drawn at its real size on its first frame
		 * 	- A text is exactly as tall as its font size
		 * 	- An input or a button is its font size plus its 14px padding above and below
		 * 	- formGap and formPadding must match the itemSpacing and padding set below
		 */
		const float formGap = 18.0f;
		const float formPadding = 35.0f;
		const float inputHeight = FORM_BODY_TEXT_STYLE.fontSize + 14.0f * 2.0f;
		const float buttonHeight = FORM_BUTTON_TEXT_STYLE.fontSize + 14.0f * 2.0f;
		const float titleContainerHeight = FORM_BRAND_TEXT_STYLE.fontSize + formGap + FORM_BODY_TEXT_STYLE.fontSize;
		const float inputsContainerHeight = inputHeight * 2.0f + formGap;
		const float buttonsContainerHeight = buttonHeight + formGap + FORM_LINK_TEXT_STYLE.fontSize;
		const float loginFormContainerHeight = formPadding * 2.0f + titleContainerHeight + formGap + inputsContainerHeight + formGap + buttonsContainerHeight;

		// LOGIN FORM CONTAINER
		Gui::Container loginFormContainer = {};
		loginFormContainer.id = "LoginFormContainer";
		loginFormContainer.size = Vector2(425.0f, loginFormContainerHeight);
		loginFormContainer.padding = Vector2(35.0f, 35.0f);
		loginFormContainer.itemSpacing = Vector2(Gui::UNSET, 18.0f);
		loginFormContainer.cornerRounding = 12.0f;
		loginFormContainer.bgColor = theme.surfaceColor;
		loginFormContainer.border = outlineBorder;
		loginFormContainer.DrawContent = [this, &theme, &outlineBorder, &titleContainerHeight, &inputsContainerHeight, &buttonsContainerHeight](const Gui::Container::State&) {
			const Vector2 loginFormContainerAvailableSpace = m_gui.GetAvailableSpace();

			// TITLE CONTAINER
			Gui::Container titleContainer = {};
			titleContainer.id = "TitleContainer";
			titleContainer.size = Vector2(loginFormContainerAvailableSpace.x, titleContainerHeight);
			titleContainer.bgColor = Rgba::TRANSPARENT;
			titleContainer.DrawContent = [this, &theme](const Gui::Container::State&) {
				// TITLE TEXT
				Gui::Font titleTextFont = {};
				titleTextFont.size = FORM_BRAND_TEXT_STYLE.fontSize;
				titleTextFont.weight = FORM_BRAND_TEXT_STYLE.fontWeight;

				Gui::Text titleText = {};
				titleText.value = "Chatwell";
				titleText.color = theme.brandTextColor;
				titleText.font = titleTextFont;

				const Vector2 titleTextSize = m_gui.GetTextSize(titleText);
				m_gui.AlignCenterX(titleTextSize.x);
				m_gui.DrawText(titleText);

				// SUBTITLE TEXT
				Gui::Font subtitleTextFont = {};
				subtitleTextFont.size = FORM_BODY_TEXT_STYLE.fontSize;
				subtitleTextFont.weight = FORM_BODY_TEXT_STYLE.fontWeight;

				Gui::Text subtitleText = {};
				subtitleText.value = "Sign in to continue";
				subtitleText.color = theme.mutedTextColor;
				subtitleText.font = subtitleTextFont;

				const Vector2 subtitleTextSize = m_gui.GetTextSize(subtitleText);
				m_gui.AlignCenterX(subtitleTextSize.x);
				m_gui.DrawText(subtitleText);
			};

			m_gui.DrawContainer(titleContainer);

			// INPUTS CONTAINER
			Gui::Container inputsContainer = {};
			inputsContainer.id = "InputsContainer";
			inputsContainer.size = Vector2(loginFormContainerAvailableSpace.x, inputsContainerHeight);
			inputsContainer.itemSpacing = Vector2(Gui::UNSET, 18.0f);
			inputsContainer.bgColor = Rgba::TRANSPARENT;
			inputsContainer.DrawContent = [this, &theme, &outlineBorder](const Gui::Container::State&) {
				const Vector2 inputsContainerAvailableSpace = m_gui.GetAvailableSpace();

				// EMAIL TEXT INPUT SINGLELINE
				Gui::Placeholder emailTextInputPlaceholder = {};
				emailTextInputPlaceholder.color = theme.placeholderTextColor;
				emailTextInputPlaceholder.text = "Email";

				Gui::Font emailTextInputFont = {};
				emailTextInputFont.size = FORM_BODY_TEXT_STYLE.fontSize;
				emailTextInputFont.weight = FORM_BODY_TEXT_STYLE.fontWeight;

				Gui::TextInput emailTextInput = {};
				emailTextInput.id = "EmailTextInput";
				emailTextInput.padding = Vector2(15.0f, 14.0f);
				emailTextInput.cornerRounding = 8.0f;
				emailTextInput.bgColor = theme.inputBackgroundColor;
				emailTextInput.placeholder = emailTextInputPlaceholder;
				emailTextInput.textColor = theme.textColor;
				emailTextInput.font = emailTextInputFont;
				emailTextInput.border = outlineBorder;

				Gui::TextInputSingleline emailTextInputSingleline = {};
				emailTextInputSingleline.textInput = emailTextInput;
				emailTextInputSingleline.width = inputsContainerAvailableSpace.x;

				m_gui.DrawTextInputSingleline(m_email, emailTextInputSingleline);

				// PASSWORD TEXT INPUT SINGLELINE
				Gui::Placeholder passwordTextInputPlaceholder = {};
				passwordTextInputPlaceholder.color = theme.placeholderTextColor;
				passwordTextInputPlaceholder.text = "Password";

				Gui::Font passwordTextInputFont = {};
				passwordTextInputFont.size = FORM_BODY_TEXT_STYLE.fontSize;
				passwordTextInputFont.weight = FORM_BODY_TEXT_STYLE.fontWeight;

				Gui::TextInput passwordTextInput = {};
				passwordTextInput.id = "PasswordTextInput";
				passwordTextInput.padding = Vector2(15.0f, 14.0f);
				passwordTextInput.cornerRounding = 8.0f;
				passwordTextInput.bgColor = theme.inputBackgroundColor;
				passwordTextInput.placeholder = passwordTextInputPlaceholder;
				passwordTextInput.textColor = theme.textColor;
				passwordTextInput.font = passwordTextInputFont;
				passwordTextInput.border = outlineBorder;

				Gui::TextInputSingleline passwordTextInputSingleline = {};
				passwordTextInputSingleline.textInput = passwordTextInput;
				passwordTextInputSingleline.width = inputsContainerAvailableSpace.x;

				m_gui.DrawTextInputSingleline(m_password, passwordTextInputSingleline);
			};

			m_gui.DrawContainer(inputsContainer);

			// BUTTONS CONTAINER
			Gui::Container buttonsContainer = {};
			buttonsContainer.id = "ButtonsContainer";
			buttonsContainer.size = Vector2(loginFormContainerAvailableSpace.x, buttonsContainerHeight);
			buttonsContainer.itemSpacing = Vector2(Gui::UNSET, 18.0f);
			buttonsContainer.bgColor = Rgba::TRANSPARENT;
			buttonsContainer.DrawContent = [this, &theme](const Gui::Container::State&) {
				const Vector2 buttonsContainerAvailableSpace = m_gui.GetAvailableSpace();

				// LOGIN BUTTON
				Gui::Font loginButtonFont = {};
				loginButtonFont.size = FORM_BUTTON_TEXT_STYLE.fontSize;
				loginButtonFont.weight = FORM_BUTTON_TEXT_STYLE.fontWeight;

				Gui::Button loginButton = {};
				loginButton.label = "Login";
				loginButton.size = Vector2(buttonsContainerAvailableSpace.x, 0.0f);
				loginButton.padding = Vector2(0.0f, 14.0f);
				loginButton.bgColor = theme.primaryButtonColor;
				loginButton.bgColorActive = theme.primaryButtonColorActive;
				loginButton.bgColorHovered = theme.primaryButtonColorHovered;
				loginButton.textColor = theme.primaryButtonTextColor;
				loginButton.font = loginButtonFont;
				loginButton.cornerRounding = 8.0f;
				loginButton.isDisabled = m_email.empty() || m_password.empty();
				loginButton.OnClick = [this]() {
					HandleLoginButtonClicked();
				};

				m_gui.DrawButton(loginButton);

				// REGISTER BUTTON CONTAINER
				Gui::Font registerFont = {};
				registerFont.size = FORM_LINK_TEXT_STYLE.fontSize;
				registerFont.weight = FORM_LINK_TEXT_STYLE.fontWeight;

				const std::string registerTextValue = "No account? ";
				const Vector2 registerTextValueSize = m_gui.GetTextSize(registerTextValue, registerFont);

				const std::string registerButtonLabel = "Register";
				Vector2 registerButtonLabelSize = m_gui.GetTextSize(registerButtonLabel, registerFont);

				/**
				 * NOTES:
				 * 	- The container is exactly as wide as the text and the label together
				 * 	- The trailing space in registerTextValue separates the text from the link
				 */
				Gui::Container registerButtonContainer = {};
				registerButtonContainer.id = "RegisterButtonContainer";
				registerButtonContainer.size = Vector2(registerTextValueSize.x + registerButtonLabelSize.x, registerTextValueSize.y);
				registerButtonContainer.bgColor = Rgba::TRANSPARENT;
				registerButtonContainer.DrawContent = [this, &registerFont, &registerButtonLabel, &registerButtonLabelSize, &registerTextValue, &theme](const Gui::Container::State&) {
					// REGISTER TEXT
					Gui::Text registerText = {};
					registerText.value = registerTextValue;
					registerText.color = theme.mutedTextColor;
					registerText.font = registerFont;

					m_gui.DrawText(registerText);

					// REGISTER BUTTON
					Gui::Button registerButton = {};
					registerButton.label = registerButtonLabel;
					registerButton.size = registerButtonLabelSize;
					registerButton.bgColor = Rgba::TRANSPARENT;
					registerButton.bgColorActive = Rgba::TRANSPARENT;
					registerButton.bgColorHovered = Rgba::TRANSPARENT;
					registerButton.textColor = theme.linkTextColor;
					registerButton.font = registerFont;
					registerButton.OnClick = [this]() {
						HandleRegisterButtonClicked();
					};

					// NOTE: No extra gap because the container width does not include one
					m_gui.DisplayInline(0.0f);
					m_gui.DrawButton(registerButton);
				};

				m_gui.AlignCenterX(registerButtonContainer.size.x);
				m_gui.DrawContainer(registerButtonContainer);
			};

			m_gui.DrawContainer(buttonsContainer);
		};

		m_gui.AlignCenter(loginFormContainer.size);
		m_gui.DrawContainer(loginFormContainer);
	};

	m_gui.DrawWindow(loginWindow);
}

// ***********
// * PRIVATE *
// ***********
void LoginLayer::HandleLoginButtonClicked()
{
	AuthApi::LoginParams loginParams = {};
	loginParams.email = m_email;
	loginParams.password = m_password;
	m_authApi.Login(loginParams);
}

void LoginLayer::HandleRegisterButtonClicked()
{
	m_navigation.GoToRegisterScreen();
}

void LoginLayer::HandleLoggedIn(const LoggedInEvent&)
{
	m_navigation.GoToChatScreen();
}

void LoginLayer::Reset()
{
	m_email = "";
	m_password = "";
}

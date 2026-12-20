#include "layers/RegisterLayer.h"

#include "auth/AuthApi.h"
#include "navigation/Navigation.h"
#include "themes/BorderStyles.h"
#include "themes/TextStyles.h"
#include "themes/Theme.h"
#include "themes/ThemeSwitcher.h"

#include <cmath>
#include <utility>

// **********
// * PUBLIC *
// **********
RegisterLayer::RegisterLayer(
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
	, m_registeredObserver(*this, &RegisterLayer::HandleRegistered)
{}

void RegisterLayer::OnAttach()
{
	m_authApi.GetRegisteredSubject().Subscribe(&m_registeredObserver);
}

void RegisterLayer::OnDetach()
{
	m_authApi.GetRegisteredSubject().Unsubscribe(&m_registeredObserver);
	Reset();
}

void RegisterLayer::OnRender()
{
	const Theme& theme = m_themeSwitcher.GetCurrentTheme();

	Gui::Border outlineBorder = {};
	outlineBorder.color = theme.borderColor;
	outlineBorder.height = OUTLINE_BORDER_STYLE.height;

	// REGISTER WINDOW
	Gui::Window registerWindow = {};
	registerWindow.name = "registerWindow";
	registerWindow.size = m_gui.GetViewportSize();
	registerWindow.bgColor = theme.windowBackgroundColor;
	registerWindow.DrawContent = [this, &theme, &outlineBorder]() {
		/**
		 * NOTES:
		 * 	- Every height is known before drawing so the form is drawn at its real size on its first frame
		 * 	- A text is exactly as tall as its font size
		 * 	- An input or a button is its font size plus its 14px padding above and below
		 * 	- formGap and formPadding must match the itemSpacing and padding set below
		 */
		const float formGap = 18.0f;
		const float formPadding = 35.0f;
		const float inputHeight = BODY_TEXT_STYLE.fontSize + 14.0f * 2.0f;
		const float buttonHeight = BUTTON_TEXT_STYLE.fontSize + 14.0f * 2.0f;
		const float titleContainerHeight = FORM_BRAND_TEXT_STYLE.fontSize + formGap + BODY_TEXT_STYLE.fontSize;
		const float inputsContainerHeight = inputHeight * 4.0f + formGap * 3.0f;
		const float buttonsContainerHeight = buttonHeight + formGap + LINK_TEXT_STYLE.fontSize;
		const float registerFormContainerHeight = formPadding * 2.0f + titleContainerHeight + formGap + inputsContainerHeight + formGap + buttonsContainerHeight;

		// REGISTER FORM CONTAINER
		Gui::Container registerFormContainer = {};
		registerFormContainer.id = "RegisterFormContainer";
		registerFormContainer.size = Vector2(425.0f, registerFormContainerHeight);
		registerFormContainer.padding = Vector2(35.0f, 35.0f);
		registerFormContainer.itemSpacing = Vector2(Gui::UNSET, 18.0f);
		registerFormContainer.cornerRounding = 12.0f;
		registerFormContainer.bgColor = theme.surfaceColor;
		registerFormContainer.border = outlineBorder;
		registerFormContainer.DrawContent = [this, &theme, &outlineBorder, &titleContainerHeight, &inputsContainerHeight, &buttonsContainerHeight](const Gui::Container::State&) {
			const Vector2 registerFormContainerAvailableSpace = m_gui.GetAvailableSpace();

			// TITLE CONTAINER
			Gui::Container titleContainer = {};
			titleContainer.id = "TitleContainer";
			titleContainer.size = Vector2(registerFormContainerAvailableSpace.x, titleContainerHeight);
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
				subtitleTextFont.size = BODY_TEXT_STYLE.fontSize;
				subtitleTextFont.weight = BODY_TEXT_STYLE.fontWeight;

				Gui::Text subtitleText = {};
				subtitleText.value = "Create your account";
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
			inputsContainer.size = Vector2(registerFormContainerAvailableSpace.x, inputsContainerHeight);
			inputsContainer.itemSpacing = Vector2(Gui::UNSET, 18.0f);
			inputsContainer.bgColor = Rgba::TRANSPARENT;
			inputsContainer.DrawContent = [this, &theme, &outlineBorder](const Gui::Container::State&) {
				const Vector2 inputsContainerAvailableSpace = m_gui.GetAvailableSpace();

				// FIRST NAME TEXT INPUT SINGLELINE
				Gui::Placeholder firstNameTextInputPlaceholder = {};
				firstNameTextInputPlaceholder.color = theme.placeholderTextColor;
				firstNameTextInputPlaceholder.text = "First name";

				Gui::Font firstNameTextInputFont = {};
				firstNameTextInputFont.size = BODY_TEXT_STYLE.fontSize;
				firstNameTextInputFont.weight = BODY_TEXT_STYLE.fontWeight;

				Gui::TextInput firstNameTextInput = {};
				firstNameTextInput.id = "FirstNameTextInput";
				firstNameTextInput.padding = Vector2(15.0f, 14.0f);
				firstNameTextInput.cornerRounding = 8.0f;
				firstNameTextInput.bgColor = theme.inputBackgroundColor;
				firstNameTextInput.placeholder = std::move(firstNameTextInputPlaceholder);
				firstNameTextInput.textColor = theme.textColor;
				firstNameTextInput.font = firstNameTextInputFont;
				firstNameTextInput.border = outlineBorder;

				Gui::TextInputSingleline firstNameTextInputSingleline = {};
				firstNameTextInputSingleline.textInput = std::move(firstNameTextInput);
				firstNameTextInputSingleline.width = inputsContainerAvailableSpace.x;

				m_gui.DrawTextInputSingleline(m_firstName, firstNameTextInputSingleline);

				// LAST NAME TEXT INPUT SINGLELINE
				Gui::Placeholder lastNameTextInputPlaceholder = {};
				lastNameTextInputPlaceholder.color = theme.placeholderTextColor;
				lastNameTextInputPlaceholder.text = "Last name";

				Gui::Font lastNameTextInputFont = {};
				lastNameTextInputFont.size = BODY_TEXT_STYLE.fontSize;
				lastNameTextInputFont.weight = BODY_TEXT_STYLE.fontWeight;

				Gui::TextInput lastNameTextInput = {};
				lastNameTextInput.id = "LastNameTextInput";
				lastNameTextInput.padding = Vector2(15.0f, 14.0f);
				lastNameTextInput.cornerRounding = 8.0f;
				lastNameTextInput.bgColor = theme.inputBackgroundColor;
				lastNameTextInput.placeholder = std::move(lastNameTextInputPlaceholder);
				lastNameTextInput.textColor = theme.textColor;
				lastNameTextInput.font = lastNameTextInputFont;
				lastNameTextInput.border = outlineBorder;

				Gui::TextInputSingleline lastNameTextInputSingleline = {};
				lastNameTextInputSingleline.textInput = std::move(lastNameTextInput);
				lastNameTextInputSingleline.width = inputsContainerAvailableSpace.x;

				m_gui.DrawTextInputSingleline(m_lastName, lastNameTextInputSingleline);

				// EMAIL TEXT INPUT SINGLELINE
				Gui::Placeholder emailTextInputPlaceholder = {};
				emailTextInputPlaceholder.color = theme.placeholderTextColor;
				emailTextInputPlaceholder.text = "Email";

				Gui::Font emailTextInputFont = {};
				emailTextInputFont.size = BODY_TEXT_STYLE.fontSize;
				emailTextInputFont.weight = BODY_TEXT_STYLE.fontWeight;

				Gui::TextInput emailTextInput = {};
				emailTextInput.id = "EmailTextInput";
				emailTextInput.padding = Vector2(15.0f, 14.0f);
				emailTextInput.cornerRounding = 8.0f;
				emailTextInput.bgColor = theme.inputBackgroundColor;
				emailTextInput.placeholder = std::move(emailTextInputPlaceholder);
				emailTextInput.textColor = theme.textColor;
				emailTextInput.font = emailTextInputFont;
				emailTextInput.border = outlineBorder;

				Gui::TextInputSingleline emailTextInputSingleline = {};
				emailTextInputSingleline.textInput = std::move(emailTextInput);
				emailTextInputSingleline.width = inputsContainerAvailableSpace.x;

				m_gui.DrawTextInputSingleline(m_email, emailTextInputSingleline);

				// PASSWORD TEXT INPUT SINGLELINE
				Gui::Placeholder passwordTextInputPlaceholder = {};
				passwordTextInputPlaceholder.color = theme.placeholderTextColor;
				passwordTextInputPlaceholder.text = "Password";

				Gui::Font passwordTextInputFont = {};
				passwordTextInputFont.size = BODY_TEXT_STYLE.fontSize;
				passwordTextInputFont.weight = BODY_TEXT_STYLE.fontWeight;

				Gui::TextInput passwordTextInput = {};
				passwordTextInput.id = "PasswordTextInput";
				passwordTextInput.padding = Vector2(15.0f, 14.0f);
				passwordTextInput.cornerRounding = 8.0f;
				passwordTextInput.bgColor = theme.inputBackgroundColor;
				passwordTextInput.placeholder = std::move(passwordTextInputPlaceholder);
				passwordTextInput.textColor = theme.textColor;
				passwordTextInput.font = passwordTextInputFont;
				passwordTextInput.border = outlineBorder;

				Gui::TextInputSingleline passwordTextInputSingleline = {};
				passwordTextInputSingleline.textInput = std::move(passwordTextInput);
				passwordTextInputSingleline.width = inputsContainerAvailableSpace.x;

				m_gui.DrawTextInputSingleline(m_password, passwordTextInputSingleline);
			};

			m_gui.DrawContainer(inputsContainer);

			// BUTTONS CONTAINER
			Gui::Container buttonsContainer = {};
			buttonsContainer.id = "ButtonsContainer";
			buttonsContainer.size = Vector2(registerFormContainerAvailableSpace.x, buttonsContainerHeight);
			buttonsContainer.itemSpacing = Vector2(Gui::UNSET, 18.0f);
			buttonsContainer.bgColor = Rgba::TRANSPARENT;
			buttonsContainer.DrawContent = [this, &theme](const Gui::Container::State&) {
				const Vector2 buttonsContainerAvailableSpace = m_gui.GetAvailableSpace();

				// REGISTER BUTTON
				Gui::Font registerButtonFont = {};
				registerButtonFont.size = BUTTON_TEXT_STYLE.fontSize;
				registerButtonFont.weight = BUTTON_TEXT_STYLE.fontWeight;

				Gui::Button registerButton = {};
				registerButton.label = "Register";
				registerButton.size = Vector2(buttonsContainerAvailableSpace.x, 0.0f);
				registerButton.padding = Vector2(0.0f, 14.0f);
				registerButton.bgColor = theme.primaryButtonColor;
				registerButton.bgColorActive = theme.primaryButtonColorActive;
				registerButton.bgColorHovered = theme.primaryButtonColorHovered;
				registerButton.textColor = theme.primaryButtonTextColor;
				registerButton.font = registerButtonFont;
				registerButton.cornerRounding = 8.0f;
				registerButton.isDisabled = m_firstName.empty() || m_lastName.empty() || m_email.empty() || m_password.empty();
				registerButton.OnClick = [this]() {
					HandleRegisterButtonClicked();
				};

				m_gui.DrawButton(registerButton);

				// LOGIN BUTTON
				Gui::Font loginButtonFont = {};
				loginButtonFont.size = LINK_TEXT_STYLE.fontSize;
				loginButtonFont.weight = LINK_TEXT_STYLE.fontWeight;

				Gui::Button loginButton = {};
				loginButton.label = "Have an account? Login";
				// NOTE: As wide as its label in whole pixels and as tall as its font size
				loginButton.size = Vector2(std::ceil(m_gui.GetTextSize(loginButton.label, loginButtonFont).x), LINK_TEXT_STYLE.fontSize);
				loginButton.bgColor = Rgba::TRANSPARENT;
				loginButton.bgColorActive = Rgba::TRANSPARENT;
				loginButton.bgColorHovered = Rgba::TRANSPARENT;
				loginButton.textColor = theme.linkTextColor;
				loginButton.font = loginButtonFont;
				loginButton.OnClick = [this]() {
					HandleLoginButtonClicked();
				};

				m_gui.AlignCenterX(loginButton.size.x);
				m_gui.DrawButton(loginButton);
			};

			m_gui.DrawContainer(buttonsContainer);
		};

		m_gui.AlignCenter(registerFormContainer.size);
		m_gui.DrawContainer(registerFormContainer);
	};

	m_gui.DrawWindow(registerWindow);
}

// ***********
// * PRIVATE *
// ***********
void RegisterLayer::HandleLoginButtonClicked()
{
	m_navigation.GoBack();
}

void RegisterLayer::HandleRegisterButtonClicked()
{
	AuthApi::RegisterParams registerParams = {};
	registerParams.firstName = m_firstName;
	registerParams.lastName = m_lastName;
	registerParams.email = m_email;
	registerParams.password = m_password;
	m_authApi.Register(std::move(registerParams));
}

void RegisterLayer::HandleRegistered(const RegisteredEvent&)
{
	m_navigation.GoToChatScreen();
}

void RegisterLayer::Reset()
{
	m_firstName = "";
	m_lastName = "";
	m_email = "";
	m_password = "";
}

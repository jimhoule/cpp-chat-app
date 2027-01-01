#include "layers/ChatLayer.h"

#include "auth/AuthApi.h"
#include "conversations/ConversationsApi.h"
#include "log/Logger.h"
#include "navigation/Navigation.h"
#include "messages/MessagesApi.h"
#include "presences/PresencesApi.h"
#include "themes/BorderStyles.h"
#include "themes/TextStyles.h"
#include "themes/Theme.h"
#include "themes/ThemeName.h"
#include "themes/ThemeSwitcher.h"
#include "users/UsersApi.h"
#include "utils/Strings.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <optional>
#include <utility>

// **********
// * PUBLIC *
// **********

ChatLayer::ChatLayer(
	const std::string& id,
	const Gui& gui,
	Navigation& navigation,
	ThemeSwitcher& themeSwitcher,
	AuthApi& authApi,
	ConversationsApi& conversationsApi,
	MessagesApi& messagesApi,
	PresencesApi& presencesApi,
	UsersApi& usersApi,
	const Logger& logger
)
	: Layer(id, logger)
	, m_gui(gui)
	, m_navigation(navigation)
	, m_themeSwitcher(themeSwitcher)
	, m_authApi(authApi)
	, m_loggedOutObserver(*this, &ChatLayer::HandleLoggedOut)
	, m_conversationsApi(conversationsApi)
	, m_allOpenConversationsFoundObserver(*this, &ChatLayer::HandleAllOpenConversationsFound)
	, m_conversationClosedObserver(*this, &ChatLayer::HandleConversationClosed)
	, m_conversationOpenedObserver(*this, &ChatLayer::HandleConversationOpened)
	, m_conversationReopenedObserver(*this, &ChatLayer::HandleConversationReopened)
	, m_messagesApi(messagesApi)
	, m_allOpenMessagesReadStatesFoundObserver(*this, &ChatLayer::HandleAllOpenMessagesReadStatesFound)
	, m_createMessageFailedObserver(*this, &ChatLayer::HandleCreateMessageFailed)
	, m_findMessagesPageFailedObserver(*this, &ChatLayer::HandleFindMessagesPageFailed)
	, m_messageCreatedObserver(*this, &ChatLayer::HandleMessageCreated)
	, m_messageTextTooLongObserver(*this, &ChatLayer::HandleMessageTextTooLong)
	, m_messagesPageFoundObserver(*this, &ChatLayer::HandleMessagesPageFound)
	, m_messagesMarkedReadObserver(*this, &ChatLayer::HandleMessagesMarkedRead)
	, m_messagesReadStateFoundObserver(*this, &ChatLayer::HandleMessagesReadStateFound)
	, m_presencesApi(presencesApi)
	, m_allPresencesFoundObserver(*this, &ChatLayer::HandleAllPresencesFound)
	, m_allOpenPresencesFoundObserver(*this, &ChatLayer::HandleAllOpenPresencesFound)
	, m_presencesFoundObserver(*this, &ChatLayer::HandlePresencesFound)
	, m_userOfflineObserver(*this, &ChatLayer::HandleUserOffline)
	, m_userOnlineObserver(*this, &ChatLayer::HandleUserOnline)
	, m_usersApi(usersApi)
	, m_usersSearchedObserver(*this, &ChatLayer::HandleUsersSearched)
{}

void ChatLayer::OnAttach()
{
	m_authApi.GetLoggedOutSubject().Subscribe(&m_loggedOutObserver);
	m_conversationsApi.GetAllOpenConversationsFoundSubject().Subscribe(&m_allOpenConversationsFoundObserver);
	m_conversationsApi.GetConversationClosedSubject().Subscribe(&m_conversationClosedObserver);
	m_conversationsApi.GetConversationOpenedSubject().Subscribe(&m_conversationOpenedObserver);
	m_conversationsApi.GetConversationReopenedSubject().Subscribe(&m_conversationReopenedObserver);
	m_messagesApi.GetAllOpenMessagesReadStatesFoundSubject().Subscribe(&m_allOpenMessagesReadStatesFoundObserver);
	m_messagesApi.GetCreateMessageFailedSubject().Subscribe(&m_createMessageFailedObserver);
	m_messagesApi.GetFindMessagesPageFailedSubject().Subscribe(&m_findMessagesPageFailedObserver);
	m_messagesApi.GetMessageCreatedSubject().Subscribe(&m_messageCreatedObserver);
	m_messagesApi.GetMessageTextTooLongSubject().Subscribe(&m_messageTextTooLongObserver);
	m_messagesApi.GetMessagesMarkedReadSubject().Subscribe(&m_messagesMarkedReadObserver);
	m_messagesApi.GetMessagesPageFoundSubject().Subscribe(&m_messagesPageFoundObserver);
	m_messagesApi.GetMessagesReadStateFoundSubject().Subscribe(&m_messagesReadStateFoundObserver);
	m_presencesApi.GetAllPresencesFoundSubject().Subscribe(&m_allPresencesFoundObserver);
	m_presencesApi.GetAllOpenPresencesFoundSubject().Subscribe(&m_allOpenPresencesFoundObserver);
	m_presencesApi.GetPresencesFoundSubject().Subscribe(&m_presencesFoundObserver);
	m_presencesApi.GetUserOfflineSubject().Subscribe(&m_userOfflineObserver);
	m_presencesApi.GetUserOnlineSubject().Subscribe(&m_userOnlineObserver);
	m_usersApi.GetUsersSearchedSubject().Subscribe(&m_usersSearchedObserver);

	m_conversationsApi.FindAllOpen();

	// Textures
	const Texture::LoadResult closableImageTextureLoadResult = m_closableImageTexture.Load("../../assets/Closable.png", 1);
	if (closableImageTextureLoadResult != Texture::LoadResult::OK)
	{
		m_logger.Error("Could not load texture Closable.png, " + m_closableImageTexture.ConvertLoadResultToString(closableImageTextureLoadResult));
	}
	m_closableImageTexture.Bind();
}

void ChatLayer::OnDetach()
{
	m_authApi.GetLoggedOutSubject().Unsubscribe(&m_loggedOutObserver);
	m_conversationsApi.GetAllOpenConversationsFoundSubject().Unsubscribe(&m_allOpenConversationsFoundObserver);
	m_conversationsApi.GetConversationClosedSubject().Unsubscribe(&m_conversationClosedObserver);
	m_conversationsApi.GetConversationOpenedSubject().Unsubscribe(&m_conversationOpenedObserver);
	m_conversationsApi.GetConversationReopenedSubject().Unsubscribe(&m_conversationReopenedObserver);
	m_messagesApi.GetAllOpenMessagesReadStatesFoundSubject().Unsubscribe(&m_allOpenMessagesReadStatesFoundObserver);
	m_messagesApi.GetCreateMessageFailedSubject().Unsubscribe(&m_createMessageFailedObserver);
	m_messagesApi.GetFindMessagesPageFailedSubject().Unsubscribe(&m_findMessagesPageFailedObserver);
	m_messagesApi.GetMessageCreatedSubject().Unsubscribe(&m_messageCreatedObserver);
	m_messagesApi.GetMessageTextTooLongSubject().Unsubscribe(&m_messageTextTooLongObserver);
	m_messagesApi.GetMessagesMarkedReadSubject().Unsubscribe(&m_messagesMarkedReadObserver);
	m_messagesApi.GetMessagesPageFoundSubject().Unsubscribe(&m_messagesPageFoundObserver);
	m_messagesApi.GetMessagesReadStateFoundSubject().Unsubscribe(&m_messagesReadStateFoundObserver);
	m_presencesApi.GetAllPresencesFoundSubject().Unsubscribe(&m_allPresencesFoundObserver);
	m_presencesApi.GetAllOpenPresencesFoundSubject().Unsubscribe(&m_allOpenPresencesFoundObserver);
	m_presencesApi.GetPresencesFoundSubject().Unsubscribe(&m_presencesFoundObserver);
	m_presencesApi.GetUserOfflineSubject().Unsubscribe(&m_userOfflineObserver);
	m_presencesApi.GetUserOnlineSubject().Unsubscribe(&m_userOnlineObserver);
	m_usersApi.GetUsersSearchedSubject().Unsubscribe(&m_usersSearchedObserver);

	Reset();
}

void ChatLayer::OnRender()
{
	// NOTE: No current user while logging out once navigation is queued (item 3) so nothing is drawn for that frame and everything below uses this user
	const UserView* currentUser = m_authApi.GetCurrentUser();
	if (currentUser == nullptr)
	{
		return;
	}

	const Theme& theme = m_themeSwitcher.GetCurrentTheme();

	Gui::Border outlineBorder = {};
	outlineBorder.color = theme.borderColor;
	outlineBorder.height = OUTLINE_BORDER_STYLE.height;

	Gui::Scrollbar scrollbar = {};
	scrollbar.color = theme.scrollbarColor;
	scrollbar.colorHovered = theme.scrollbarColorHovered;
	scrollbar.width = 8.0f;

	// CHAT WINDOW
	Gui::Window chatWindow = {};
	chatWindow.name = "chatWindow";
	chatWindow.size = m_gui.GetViewportSize();
	chatWindow.bgColor = theme.windowBackgroundColor;
	chatWindow.DrawContent = [this, &theme, &outlineBorder, &scrollbar, currentUser]() {
		const Vector2 chatWindowAvailableSpace = m_gui.GetAvailableSpace();

		// NAVBAR CONTAINER
		Gui::Container navbarContainer = {};
		navbarContainer.id = "navbarContainer";
		navbarContainer.size = Vector2(chatWindowAvailableSpace.x, 72.0f);
		navbarContainer.padding = Vector2(22.0f, 0.0f);
		navbarContainer.bgColor = theme.surfaceColor;
		navbarContainer.DrawContent = [this, &theme, &outlineBorder, currentUser](const Gui::Container::State&) {
			const Vector2 navbarContainerAvailableSpace = m_gui.GetAvailableSpace();

			// NAVBAR
			Gui::Container navbar = {};
			navbar.id = "navbar";
			navbar.size = navbarContainerAvailableSpace;
			navbar.bgColor = Rgba::TRANSPARENT;
			navbar.DrawContent = [this, &theme, &outlineBorder, currentUser](const Gui::Container::State&) {
				const Vector2 navbarAvailableSpace = m_gui.GetAvailableSpace();

				// NAVBAR BRAND TEXT
				Gui::Font navbarBrandTextFont = {};
				navbarBrandTextFont.size = NAVBAR_BRAND_TEXT_STYLE.fontSize;
				navbarBrandTextFont.weight = NAVBAR_BRAND_TEXT_STYLE.fontWeight;

				Gui::Text navbarBrandText = {};
				navbarBrandText.value = "Chatwell";
				navbarBrandText.color = theme.brandTextColor;
				navbarBrandText.font = navbarBrandTextFont;

				const Vector2 navbarBrandTextSize = m_gui.GetTextSize(navbarBrandText);
				m_gui.AlignCenterY(navbarBrandTextSize.y);
				m_gui.DrawText(navbarBrandText);

				// SEARCH TEXT INPUT CONTAINER
				Gui::Container searchTextInputContainer = {};
				searchTextInputContainer.id = "searchTextInputContainer";
				// NOTE: Up to 600 wide and keeps the brand and its 20px gap free on both sides so it stays centered without covering the brand
				searchTextInputContainer.size = Vector2(std::min(600.0f, navbarAvailableSpace.x - (std::ceil(navbarBrandTextSize.x) + 20.0f) * 2.0f), navbarAvailableSpace.y);
				searchTextInputContainer.bgColor = Rgba::TRANSPARENT;
				searchTextInputContainer.DrawContent = [this, &theme, &outlineBorder, currentUser](const Gui::Container::State&) {
					const Vector2 searchTextInputContainerAvailableSpace = m_gui.GetAvailableSpace();

					/**
					 * NOTES:
					 * 	- Every height is known before drawing so the modal is drawn at its real size on its first frame
					 * 	- The input is its font size plus its 14px padding above and below
					 * 	- The gap under the input is always there like the design so an empty search is a card of 94
					 * 	- The users only show once something is typed and there are results
					 * 	- searchModalGap and searchModalPadding must match the item spacing and padding set below
					 */
					const float searchModalGap = 12.0f;
					const float searchModalPadding = 18.0f;
					const float searchModalHeaderContainerHeight = BODY_TEXT_STYLE.fontSize + 14.0f * 2.0f;
					const float userContainerHeight = 58.0f;
					const bool hasSearchedUsers = !m_searchUsersValue.empty() && !m_searchedUsers.empty();
					const float searchModalBodyContainerHeight = hasSearchedUsers ? static_cast<float>(m_searchedUsers.size()) * userContainerHeight : 0.0f;
					const float searchModalHeight = searchModalPadding * 2.0f + searchModalHeaderContainerHeight + searchModalGap + searchModalBodyContainerHeight;

					// SEARCH MODAL
					Gui::Modal searchModal = {};
					searchModal.id = "searchModal";
					searchModal.size = Vector2(475.0f, searchModalHeight);
					// NOTE: An UNSET x centers the modal on the viewport
					searchModal.position = Vector2(Gui::UNSET, 75.0f);
					searchModal.padding = Vector2(18.0f, 18.0f);
					searchModal.itemSpacing = Vector2(Gui::UNSET, 12.0f);
					searchModal.border = outlineBorder;
					searchModal.cornerRounding = 12.0f;
					searchModal.bgColor = theme.windowBackgroundColor;
					searchModal.backdropColor = theme.modalBackdropColor;

					// SEARCH MODAL HEADER CONTAINER
					Gui::Container searchModalHeaderContainer = {};
					searchModalHeaderContainer.id = "searchModalHeaderContainer";
					// NOTE: The modal's width minus its padding on both sides
					searchModalHeaderContainer.size = Vector2(searchModal.size.x - searchModal.padding.x * 2.0f, searchModalHeaderContainerHeight);
					searchModalHeaderContainer.bgColor = Rgba::TRANSPARENT;
					searchModalHeaderContainer.DrawContent = [this, &theme, &outlineBorder](const Gui::Container::State&) {
						const Vector2 searchModalHeaderContainerAvailableSpace = m_gui.GetAvailableSpace();

						// NOTE: Gap between the input and the close button
						const float searchModalCloseImageButtonContainerSpacing = 12.0f;

						// SEARCH MODAL CLOSE IMAGE BUTTON CONTAINER
						// NOTE: Built before the input because the input leaves room for it
						Gui::Container searchModalCloseImageButtonContainer = {};
						searchModalCloseImageButtonContainer.id = "searchModalCloseImageButtonContainer";
						// NOTE: The design's 16px close glyph scaled like the rest of the chat
						searchModalCloseImageButtonContainer.size = Vector2(20.0f, 20.0f);
						searchModalCloseImageButtonContainer.bgColor = Rgba::TRANSPARENT;
						searchModalCloseImageButtonContainer.DrawContent = [this, &theme](const Gui::Container::State&) {
							// SEARCH MODAL CLOSE IMAGE BUTTON
							Gui::Image searchModalCloseImageButtonImage = {};
							searchModalCloseImageButtonImage.textureId = m_closableImageTexture.GetId();
							searchModalCloseImageButtonImage.size = m_gui.GetAvailableSpace();
							searchModalCloseImageButtonImage.tintColor = theme.iconColor;

							Gui::ImageButton searchModalCloseImageButton = {};
							searchModalCloseImageButton.id = "searchModalCloseImageButton";
							searchModalCloseImageButton.image = searchModalCloseImageButtonImage;
							searchModalCloseImageButton.tintColorHovered = theme.iconColorHovered;
							searchModalCloseImageButton.OnClick = [this]() {
								m_gui.CloseModal();
							};

							m_gui.DrawImageButton(searchModalCloseImageButton);
						};

						// SEARCH MODAL TEXT INPUT
						Gui::Placeholder searchModalTextInputPlaceholder = {};
						searchModalTextInputPlaceholder.color = theme.placeholderTextColor;
						searchModalTextInputPlaceholder.text = "Enter search here...";

						Gui::Font searchModalTextInputFont = {};
						searchModalTextInputFont.size = BODY_TEXT_STYLE.fontSize;
						searchModalTextInputFont.weight = BODY_TEXT_STYLE.fontWeight;

						Gui::TextInput searchModalTextInput = {};
						searchModalTextInput.id = "searchModalTextInput";
						searchModalTextInput.padding = Vector2(15.0f, 14.0f);
						searchModalTextInput.cornerRounding = 8.0f;
						searchModalTextInput.bgColor = theme.inputBackgroundColor;
						searchModalTextInput.textColor = theme.textColor;
						searchModalTextInput.border = outlineBorder;
						searchModalTextInput.font = searchModalTextInputFont;
						searchModalTextInput.placeholder = std::move(searchModalTextInputPlaceholder);

						Gui::TextInputSingleline searchModalTextInputSingleline = {};
						searchModalTextInputSingleline.textInput = std::move(searchModalTextInput);
						searchModalTextInputSingleline.width = searchModalHeaderContainerAvailableSpace.x - searchModalCloseImageButtonContainerSpacing - searchModalCloseImageButtonContainer.size.x;

						m_gui.DrawTextInputSingleline(m_searchUsersValue, searchModalTextInputSingleline);

						m_gui.DisplayInline(searchModalCloseImageButtonContainerSpacing);
						m_gui.AlignCenterY(searchModalCloseImageButtonContainer.size.y);
						m_gui.DrawContainer(searchModalCloseImageButtonContainer);
					};

					// SEARCH MODAL BODY CONTAINER
					Gui::Container searchModalBodyContainer = {};
					searchModalBodyContainer.id = "searchModalBodyContainer";
					/**
					 * NOTES:
					 * 	- As tall as its users
					 * 	- With no users ImGui keeps it at its last height (4px at least) but it is transparent, empty and clipped by the modal so nothing shows
					 */
					searchModalBodyContainer.size = Vector2(searchModalHeaderContainer.size.x, searchModalBodyContainerHeight);
					// NOTE: The users touch each other (without it they inherit the modal's 12)
					searchModalBodyContainer.itemSpacing = Vector2(Gui::UNSET, 0.0f);
					searchModalBodyContainer.bgColor = Rgba::TRANSPARENT;
					searchModalBodyContainer.DrawContent = [this, &theme, &userContainerHeight, hasSearchedUsers, currentUser](const Gui::Container::State&) {
						// NOTE: The same check as the modal's height so both agree when the input changes the search during this frame
						if (!hasSearchedUsers)
						{
							return;
						}

						const Vector2 searchModalBodyContainerAvailableSpace = m_gui.GetAvailableSpace();

						for (std::size_t index = 0; index < m_searchedUsers.size(); index++)
						{
							// NOTE: Nothing erases during the loop so using a const reference is fine here
							const UserView& user = m_searchedUsers[index];

							// USER CONTAINER
							Gui::Container userContainer = {};
							userContainer.id = "userContainer" + user.id;
							userContainer.size = Vector2(searchModalBodyContainerAvailableSpace.x, userContainerHeight);
							userContainer.padding = Vector2(10.0f, 10.0f);
							userContainer.cornerRounding = 8.0f;
							userContainer.bgColor = Rgba::TRANSPARENT;
							userContainer.bgColorHovered = theme.surfaceColorHovered;
							userContainer.OnClick = [this, &user]() {
								HandleSearchedUserButtonClicked(user.id);

								m_gui.CloseModal();
								m_searchUsersValue = "";
							};
							userContainer.DrawContent = [this, &user, &theme, currentUser](const Gui::Container::State&) {
								// USER AVATAR CONTAINER
								Gui::Container userAvatarContainer = {};
								userAvatarContainer.id = "userAvatarContainer" + user.id;
								// NOTE: Same height as the row's content so it needs no vertical centering
								userAvatarContainer.size = Vector2(38.0f, 38.0f);
								userAvatarContainer.bgColor = Rgba::TRANSPARENT;
								// NOTE: ImGui only counts a click on the row when the mouse is not over a container inside it so the avatar opens the conversation too
								userAvatarContainer.OnClick = [this, &user]() {
									HandleSearchedUserButtonClicked(user.id);

									m_gui.CloseModal();
									m_searchUsersValue = "";
								};
								userAvatarContainer.DrawContent = [this, &user, &theme, currentUser](const Gui::Container::State&) {
									const Vector2 userAvatarContainerAvailableSpace = m_gui.GetAvailableSpace();
									// NOTE: Read before drawing anything because the circle and the presence dot need the avatar's top left corner
									const Vector2 userAvatarContainerPosition = m_gui.GetPosition();

									// USER AVATAR CIRCLE
									Gui::Circle userAvatarCircle = {};
									userAvatarCircle.position = userAvatarContainerPosition;
									userAvatarCircle.diameter = userAvatarContainerAvailableSpace.x;
									userAvatarCircle.color = theme.avatarColor;

									m_gui.DrawCircle(userAvatarCircle);

									// USER AVATAR INITIALS
									DrawAvatarInitials(user, SMALL_AVATAR_INITIALS_TEXT_STYLE, theme);

									// USER PRESENCE DOT
									// NOTE: Drawn inside the avatar because ImGui draws a container on top of everything its parent draws
									DrawPresenceDot(user.id, userAvatarContainerPosition, userAvatarContainerAvailableSpace, *currentUser, theme);
								};

								m_gui.DrawContainer(userAvatarContainer);

								// USER TEXT
								Gui::Text userText = {};
								userText.value = GetUserDisplayName(user, *currentUser);
								userText.color = theme.textColor;

								m_gui.DisplayInline(12.0f);
								m_gui.AlignCenterY(m_gui.GetTextSize(userText).y);
								m_gui.DrawText(userText);
							};

							m_gui.DrawContainer(userContainer);
						}
					};

					searchModal.headerContainer = std::move(searchModalHeaderContainer);
					searchModal.bodyContainer = std::move(searchModalBodyContainer);

					m_gui.DrawModal(searchModal);

					// SEARCH TEXT INPUT
					Gui::Placeholder searchTextInputPlaceholder = {};
					searchTextInputPlaceholder.color = theme.placeholderTextColor;
					searchTextInputPlaceholder.text = "Search users";

					Gui::Font searchTextInputFont = {};
					searchTextInputFont.size = SEARCH_INPUT_TEXT_STYLE.fontSize;
					searchTextInputFont.weight = SEARCH_INPUT_TEXT_STYLE.fontWeight;

					Gui::TextInput searchTextInput = {};
					searchTextInput.id = "searchTextInput";
					searchTextInput.padding = Vector2(15.0f, 10.0f);
					searchTextInput.cornerRounding = 8.0f;
					searchTextInput.bgColor = theme.inputBackgroundColor;
					searchTextInput.textColor = theme.textColor;
					searchTextInput.border = outlineBorder;
					searchTextInput.font = searchTextInputFont;
					searchTextInput.placeholder = std::move(searchTextInputPlaceholder);
					searchTextInput.OnClick = [this, &searchModal]() {
						// NOTE: The settings menu would be drawn over the modal
						m_isSettingsDropDownMenuOpen = false;
						m_gui.OpenModal(searchModal.id);
					};

					Gui::TextInputSingleline searchTextInputSingleline = {};
					searchTextInputSingleline.textInput = std::move(searchTextInput);
					searchTextInputSingleline.width = searchTextInputContainerAvailableSpace.x;

					/**
					 * NOTES:
					 * 	- searchTextInputSingleline is only a trigger to show searchModal
					 * 	- Its height is its font size plus its 10px padding above and below
					 */
					std::string emptyValue = "";
					m_gui.AlignCenterY(SEARCH_INPUT_TEXT_STYLE.fontSize + 10.0f * 2.0f);
					m_gui.DrawTextInputSingleline(emptyValue, searchTextInputSingleline);
				};

				// NOTE: The brand left the cursor under it so the search goes back to the top before being centered
				m_gui.SetPositionY(0.0f);
				m_gui.AlignCenterX(searchTextInputContainer.size.x);
				m_gui.DrawContainer(searchTextInputContainer);

				// SETTINGS CONTAINER
				Gui::Container settingsContainer = {};
				settingsContainer.id = "settingsContainer";
				settingsContainer.size = Vector2(42.0f, navbarAvailableSpace.y);
				settingsContainer.bgColor = Rgba::TRANSPARENT;
				settingsContainer.DrawContent = [this, &theme, &outlineBorder, currentUser](const Gui::Container::State&) {
					const Vector2 settingsContainerAvailableSpace = m_gui.GetAvailableSpace();

					// CURRENT USER AVATAR CONTAINER
					Gui::Container currentUserAvatarContainer = {};
					currentUserAvatarContainer.id = "currentUserAvatarContainer";
					currentUserAvatarContainer.size = Vector2(settingsContainerAvailableSpace.x, settingsContainerAvailableSpace.x);
					currentUserAvatarContainer.bgColor = Rgba::TRANSPARENT;
					currentUserAvatarContainer.OnClick = [this]() {
						m_isSettingsDropDownMenuOpen = !m_isSettingsDropDownMenuOpen;
					};
					currentUserAvatarContainer.DrawContent = [this, &theme, currentUser](const Gui::Container::State&) {
						const Vector2 currentUserAvatarContainerAvailableSpace = m_gui.GetAvailableSpace();
						// NOTE: Read before drawing anything because the circle and presence dot need the avatar's top left corner
						const Vector2 currentUserAvatarContainerPosition = m_gui.GetPosition();

						// CURRENT USER AVATAR CIRCLE
						Gui::Border currentUserAvatarCircleBorder = {};
						currentUserAvatarCircleBorder.color = theme.iconColorHovered;
						currentUserAvatarCircleBorder.height = RING_BORDER_STYLE.height;

						Gui::Circle currentUserAvatarCircle = {};
						currentUserAvatarCircle.position = currentUserAvatarContainerPosition;
						currentUserAvatarCircle.diameter = currentUserAvatarContainerAvailableSpace.x;
						currentUserAvatarCircle.border = currentUserAvatarCircleBorder;
						currentUserAvatarCircle.color = theme.avatarColor;

						m_gui.DrawCircle(currentUserAvatarCircle);

						// CURRENT USER AVATAR INITIALS
						DrawAvatarInitials(*currentUser, AVATAR_INITIALS_TEXT_STYLE, theme);

						// CURRENT USER PRESENCE DOT
						// NOTE: Drawn inside the avatar because ImGui draws a container on top of everything its parent draws
						DrawPresenceDot(currentUser->id, currentUserAvatarContainerPosition, currentUserAvatarContainerAvailableSpace, *currentUser, theme);
					};

					m_gui.AlignCenterY(currentUserAvatarContainer.size.y);
					m_gui.DrawContainer(currentUserAvatarContainer);

					if (!m_isSettingsDropDownMenuOpen)
					{
						return;
					}

					// SETTINGS DROP DOWN MENU
					Gui::DropDownMenu::Item profileDropDownMenuItem = {};
					profileDropDownMenuItem.text = "Profile";
					profileDropDownMenuItem.textColor = theme.textColor;
					profileDropDownMenuItem.bgColorHovered = theme.surfaceColorHovered;
					profileDropDownMenuItem.OnClick = [this]() {
						m_logger.Info("Profile clicked!");
					};

					Gui::DropDownMenu::Item preferencesDropDownMenuItem = {};
					preferencesDropDownMenuItem.text = "Preferences";
					preferencesDropDownMenuItem.textColor = theme.textColor;
					preferencesDropDownMenuItem.bgColorHovered = theme.surfaceColorHovered;
					preferencesDropDownMenuItem.OnClick = [this]() {
						m_logger.Info("Preferences clicked!");
					};

					Gui::DropDownMenu::Item darkThemeDropDownMenuItem = {};
					darkThemeDropDownMenuItem.text = "Dark Theme";
					darkThemeDropDownMenuItem.textColor = theme.textColor;
					darkThemeDropDownMenuItem.bgColorHovered = theme.surfaceColorHovered;
					darkThemeDropDownMenuItem.OnClick = [this]() {
						m_themeSwitcher.SetTheme(ThemeName::DARK);
					};

					Gui::DropDownMenu::Item lightThemeDropDownMenuItem = {};
					lightThemeDropDownMenuItem.text = "Light Theme";
					lightThemeDropDownMenuItem.textColor = theme.textColor;
					lightThemeDropDownMenuItem.bgColorHovered = theme.surfaceColorHovered;
					lightThemeDropDownMenuItem.OnClick = [this]() {
						m_themeSwitcher.SetTheme(ThemeName::LIGHT);
					};

					Gui::DropDownMenu::Item neonThemeDropDownMenuItem = {};
					neonThemeDropDownMenuItem.text = "Neon Theme";
					neonThemeDropDownMenuItem.textColor = theme.textColor;
					neonThemeDropDownMenuItem.bgColorHovered = theme.surfaceColorHovered;
					neonThemeDropDownMenuItem.OnClick = [this]() {
						m_themeSwitcher.SetTheme(ThemeName::NEON);
					};

					Gui::DropDownMenu::Item logoutDropDownMenuItem = {};
					logoutDropDownMenuItem.text = "Logout";
					logoutDropDownMenuItem.textColor = theme.textColor;
					logoutDropDownMenuItem.bgColorHovered = theme.surfaceColorHovered;
					logoutDropDownMenuItem.OnClick = [this]() {
						HandleLogoutButtonClicked();
					};

					std::vector<Gui::DropDownMenu::Item> dropDownMenuItems = {
						profileDropDownMenuItem,
						preferencesDropDownMenuItem,
						darkThemeDropDownMenuItem,
						lightThemeDropDownMenuItem,
						neonThemeDropDownMenuItem,
						logoutDropDownMenuItem
					};

					// NOTE: The menu's height is the sum of its item text heights
					float dropDownMenuItemTextHeight = 0.0f;
					for (const Gui::DropDownMenu::Item& dropDownMenuItem : dropDownMenuItems)
					{
						dropDownMenuItemTextHeight += m_gui.GetTextSize(dropDownMenuItem.text).y;
					}

					// NOTE: The design's menu width
					const float settingsDropDownMenuWidth = 238.0f;

					Gui::DropDownMenu settingsDropDownMenu = {};
					settingsDropDownMenu.border = outlineBorder;
					settingsDropDownMenu.outerPadding = Vector2(8.0f, 8.0f);
					settingsDropDownMenu.itemPadding = Vector2(12.0f, 10.0f);
					// NOTE: The menu width minus the item padding and the outer padding on both sides
					settingsDropDownMenu.size = Vector2(settingsDropDownMenuWidth - (settingsDropDownMenu.itemPadding.x * 2.0f) - (settingsDropDownMenu.outerPadding.x * 2.0f), dropDownMenuItemTextHeight);
					/**
					 * NOTES:
					 * 	- Counted from the avatar's top left corner
					 * 	- The menu's right edge lines up with the avatar's right edge
					 * 	- Its top sits 8 under the navbar which ends half the leftover space below the avatar
					 */
					settingsDropDownMenu.originOffset = Vector2(currentUserAvatarContainer.size.x - settingsDropDownMenuWidth, ((settingsContainerAvailableSpace.y - currentUserAvatarContainer.size.y) * 0.5f) + 8.0f);
					settingsDropDownMenu.bgColor = theme.windowBackgroundColor;
					settingsDropDownMenu.cornerRounding = 10.0f;
					settingsDropDownMenu.itemCornerRounding = 6.0f;
					settingsDropDownMenu.items = std::move(dropDownMenuItems);

					m_gui.DrawDropDownMenu(settingsDropDownMenu);
				};

				m_gui.DisplayInline();
				m_gui.SetPositionX(navbarAvailableSpace.x - settingsContainer.size.x);
				m_gui.DrawContainer(settingsContainer);
			};

			m_gui.DrawContainer(navbar);

			// NAVBAR CONTAINER BOTTOM DIVIDER
			Gui::Divider navbarContainerBottomDivider = {};
			navbarContainerBottomDivider.color = theme.dividerColor;

			// NOTE: x set to 0 so the line also covers the left padding
			m_gui.SetPosition(Vector2(0.0f, navbarContainerAvailableSpace.y - navbarContainerBottomDivider.height));
			m_gui.DrawDivider(navbarContainerBottomDivider);
		};

		m_gui.DrawContainer(navbarContainer);

		// NOTE: DrawContainer() leaves the cursor 4px lower because of ImGui's default item spacing so the sidebar is placed right under the navbar by hand
		m_gui.SetPositionY(navbarContainer.size.y);

		// CHATS CONTAINER
		Gui::Container chatsContainer = {};
		chatsContainer.id = "chatsContainer";
		// NOTE: Asked once the cursor is under the navbar so the available space already leaves the navbar out
		chatsContainer.size = Vector2(375.0f, m_gui.GetAvailableSpace().y);
		chatsContainer.padding = Vector2(10.0f, 12.0f);
		chatsContainer.bgColor = theme.surfaceColor;
		chatsContainer.DrawContent = [this, &theme, &scrollbar, currentUser](const Gui::Container::State&) {
			const Vector2 chatsContainerAvailableSpace = m_gui.GetAvailableSpace();

			// CONVERSATIONS CONTAINER
			Gui::Container conversationsContainer = {};
			conversationsContainer.id = "conversationsContainer";
			conversationsContainer.size = chatsContainerAvailableSpace;
			// NOTE: Gap between the conversation rows
			conversationsContainer.itemSpacing = Vector2(Gui::UNSET, 2.0f);
			conversationsContainer.bgColor = Rgba::TRANSPARENT;
			conversationsContainer.scrollbar = scrollbar;
			conversationsContainer.DrawContent = [this, &theme, currentUser](const Gui::Container::State&) {
				const Vector2 conversationsContainerAvailableSpace = m_gui.GetAvailableSpace();

				// DIRECT MESSAGES LABEL CONTAINER
				Gui::Container directMessagesLabelContainer = {};
				directMessagesLabelContainer.id = "directMessagesLabelContainer";
				/**
				 * NOTES:
				 * 	- ImGui applies the padding above and below so the height is padding + text + padding
				 * 	- 9 above and below the text that is as tall as its font size
				 */
				directMessagesLabelContainer.size = Vector2(conversationsContainerAvailableSpace.x, 9.0f + SECTION_LABEL_TEXT_STYLE.fontSize + 9.0f);
				directMessagesLabelContainer.padding = Vector2(12.0f, 9.0f);
				directMessagesLabelContainer.bgColor = Rgba::TRANSPARENT;
				directMessagesLabelContainer.DrawContent = [this, &theme](const Gui::Container::State&) {
					// DIRECT MESSAGES LABEL TEXT
					Gui::Font directMessagesLabelTextFont = {};
					directMessagesLabelTextFont.size = SECTION_LABEL_TEXT_STYLE.fontSize;
					directMessagesLabelTextFont.weight = SECTION_LABEL_TEXT_STYLE.fontWeight;

					Gui::Text directMessagesLabelText = {};
					directMessagesLabelText.color = theme.mutedTextColor;
					directMessagesLabelText.font = directMessagesLabelTextFont;
					directMessagesLabelText.value = "DIRECT MESSAGES";

					m_gui.DrawText(directMessagesLabelText);
				};

				m_gui.DrawContainer(directMessagesLabelContainer);

				for (const ConversationView& conversation : m_conversations)
				{
					const bool isSelected = conversation.id == m_selectedConversationId;

					// CONVERSATION CONTAINER
					Gui::Container conversationContainer = {};

					conversationContainer.id = "conversationContainer" + conversation.id;
					conversationContainer.size = Vector2(conversationsContainerAvailableSpace.x, 58.0f);
					conversationContainer.padding = Vector2(12.0f, 10.0f);
					conversationContainer.cornerRounding = 8.0f;
					conversationContainer.bgColor = Rgba::TRANSPARENT;

					if (isSelected)
					{
						conversationContainer.bgColor = theme.surfaceColorSelected;
					}

					conversationContainer.bgColorHovered = theme.surfaceColorHovered;
					conversationContainer.OnClick = [this, &conversation]() {
						SelectConversation(conversation.id);
					};
					conversationContainer.DrawContent = [this, &conversation, isSelected, &theme, currentUser](const Gui::Container::State& state) {
						const Vector2 conversationContainerAvailableSpace = m_gui.GetAvailableSpace();
						// NOTE: Read before drawing anything because the close button and the badge are placed from the row's top left corner
						const Vector2 conversationContainerPosition = m_gui.GetPosition();

						const MessagesReadStateView* messagesReadState = m_messagesReadStates.Find(conversation.id);
						const bool hasUnreadMessages = messagesReadState != nullptr && messagesReadState->unreadCount > 0;

						const UserView* displayedConversationUser = GetDisplayedConversationUser(conversation, *currentUser);

						// CONVERSATION AVATAR CONTAINER
						Gui::Container conversationAvatarContainer = {};
						conversationAvatarContainer.id = "conversationAvatarContainer" + conversation.id;
						// NOTE: Same height as the row's content so it needs no vertical centering
						conversationAvatarContainer.size = Vector2(38.0f, 38.0f);
						conversationAvatarContainer.bgColor = Rgba::TRANSPARENT;
						// NOTE: ImGui only counts a click on the row when the mouse is not over a container inside it so the avatar selects the conversation too
						conversationAvatarContainer.OnClick = [this, &conversation]() {
							SelectConversation(conversation.id);
						};
						conversationAvatarContainer.DrawContent = [this, &conversation, &theme, displayedConversationUser, currentUser](const Gui::Container::State&) {
							const Vector2 conversationAvatarContainerAvailableSpace = m_gui.GetAvailableSpace();
							// NOTE: Read before drawing anything because the circle and the presence dot need the avatar's top left corner
							const Vector2 conversationAvatarContainerPosition = m_gui.GetPosition();

							// CONVERSATION AVATAR CIRCLE
							Gui::Circle conversationAvatarCircle = {};
							conversationAvatarCircle.position = conversationAvatarContainerPosition;
							conversationAvatarCircle.diameter = conversationAvatarContainerAvailableSpace.x;
							conversationAvatarCircle.color = theme.avatarColor;

							m_gui.DrawCircle(conversationAvatarCircle);

							// CONVERSATION AVATAR INITIALS
							DrawAvatarInitials(*displayedConversationUser, SMALL_AVATAR_INITIALS_TEXT_STYLE, theme);

							if (conversation.users.size() > 2)
							{
								return;
							}

							// CONVERSATION PRESENCE DOT
							DrawPresenceDot(displayedConversationUser->id, conversationAvatarContainerPosition, conversationAvatarContainerAvailableSpace, *currentUser, theme);
						};

						m_gui.DrawContainer(conversationAvatarContainer);

						// CONVERSATION TEXT
						Gui::Text conversationText = {};
						conversationText.color = theme.mutedTextColor;

						if (isSelected)
						{
							conversationText.color = theme.textColor;
						}

						// NOTE: Unread messages change the conversation styles
						if (hasUnreadMessages)
						{
							Gui::Font conversationTextFont = {};
							conversationTextFont.size = UNREAD_CONVERSATION_NAME_TEXT_STYLE.fontSize;
							conversationTextFont.weight = UNREAD_CONVERSATION_NAME_TEXT_STYLE.fontWeight;

							conversationText.color = theme.textColor;
							conversationText.font = conversationTextFont;
						}

						conversationText.value = GetUserDisplayName(*displayedConversationUser, *currentUser);

						m_gui.DisplayInline(12.0f);
						m_gui.AlignCenterY(m_gui.GetTextSize(conversationText).y);
						m_gui.DrawText(conversationText);

						if (state.isHovered)
						{
							// CLOSE CONVERSATION IMAGE BUTTON CONTAINER
							Gui::Container closeConversationImageButtonContainer = {};
							closeConversationImageButtonContainer.id = "closeConversationImageButtonContainer" + conversation.id;
							// NOTE: The design's 16px close glyph scaled like the rest of the chat
							closeConversationImageButtonContainer.size = Vector2(20.0f, 20.0f);
							closeConversationImageButtonContainer.bgColor = Rgba::TRANSPARENT;
							closeConversationImageButtonContainer.DrawContent = [this, &conversation, &theme](const Gui::Container::State&) {
								// CLOSE CONVERSATION IMAGE BUTTON
								Gui::Image closeConversationImageButtonImage = {};
								closeConversationImageButtonImage.textureId = m_closableImageTexture.GetId();
								closeConversationImageButtonImage.size = m_gui.GetAvailableSpace();
								closeConversationImageButtonImage.tintColor = theme.iconColor;

								Gui::ImageButton closeConversationImageButton = {};
								closeConversationImageButton.id = "closeConversationImageButton" + conversation.id;
								closeConversationImageButton.image = closeConversationImageButtonImage;
								closeConversationImageButton.tintColorHovered = theme.iconColorHovered;
								closeConversationImageButton.OnClick = [this, &conversation]() {
									HandleCloseConversationButtonClicked(conversation.id);
								};

								m_gui.DrawImageButton(closeConversationImageButton);
							};

							// NOTE: Placed from the row's top instead of DisplayInline() because DisplayInline() would line it up with the lowered name
							m_gui.SetPosition(Vector2(conversationContainerPosition.x + conversationContainerAvailableSpace.x - closeConversationImageButtonContainer.size.x, conversationContainerPosition.y));
							m_gui.AlignCenterY(closeConversationImageButtonContainer.size.y);
							m_gui.DrawContainer(closeConversationImageButtonContainer);

							return;
						}

						if (!hasUnreadMessages)
						{
							return;
						}

						// CONVERSATION UNREAD MESSAGES BADGE TEXT
						// NOTE: Built before the badge because the badge's width comes from the text's width
						Gui::Font conversationUnreadMessagesBadgeTextFont = {};
						conversationUnreadMessagesBadgeTextFont.size = UNREAD_BADGE_TEXT_STYLE.fontSize;
						conversationUnreadMessagesBadgeTextFont.weight = UNREAD_BADGE_TEXT_STYLE.fontWeight;

						Gui::Text conversationUnreadMessagesBadgeText = {};
						conversationUnreadMessagesBadgeText.color = theme.unreadTextColor;
						conversationUnreadMessagesBadgeText.font = conversationUnreadMessagesBadgeTextFont;
						conversationUnreadMessagesBadgeText.value = std::to_string(messagesReadState->unreadCount);

						// CONVERSATION UNREAD MESSAGES BADGE
						Gui::Container conversationUnreadMessagesBadge = {};
						conversationUnreadMessagesBadge.id = "conversationUnreadMessagesBadge" + conversation.id;
						/**
						 * NOTES:
						 * 	- 9 padding on each side of the text and 2 above and below it like the design
						 * 	- The text width is rounded up because ImGui cuts a container down to the whole pixels
						 */
						conversationUnreadMessagesBadge.size = Vector2(std::ceil(m_gui.GetTextSize(conversationUnreadMessagesBadgeText).x) + 18.0f, UNREAD_BADGE_TEXT_STYLE.fontSize + 4.0f);
						conversationUnreadMessagesBadge.padding = Vector2(9.0f, 2.0f);
						conversationUnreadMessagesBadge.bgColor = theme.unreadColor;
						conversationUnreadMessagesBadge.cornerRounding = conversationUnreadMessagesBadge.size.y * 0.5f;
						// NOTE: ImGui only counts a click on the row when the mouse is not over a container inside it so the badge selects the conversation too
						conversationUnreadMessagesBadge.OnClick = [this, &conversation]() {
							SelectConversation(conversation.id);
						};
						conversationUnreadMessagesBadge.DrawContent = [this, &conversationUnreadMessagesBadgeText](const Gui::Container::State&) {
							/**
							 * NOTES:
							 * 	- ImGui rounds the font's ascent up (ImCeil in imgui_draw.cpp) so text sits up to 1px low
							 * 	- Lifted to look centered
							 */
							m_gui.SetPositionY(m_gui.GetPositionY() - 1.0f);
							m_gui.DrawText(conversationUnreadMessagesBadgeText);
						};

						// NOTE: Placed from the row's top instead of DisplayInline() because DisplayInline() would line it up with the lowered name
						m_gui.SetPosition(Vector2(conversationContainerPosition.x + conversationContainerAvailableSpace.x - conversationUnreadMessagesBadge.size.x, conversationContainerPosition.y));
						m_gui.AlignCenterY(conversationUnreadMessagesBadge.size.y);
						m_gui.DrawContainer(conversationUnreadMessagesBadge);
					};

					m_gui.DrawContainer(conversationContainer);
				}
			};

			m_gui.DrawContainer(conversationsContainer);
		};

		m_gui.DrawContainer(chatsContainer);

		// CHATS CONTAINER RIGHT DIVIDER
		Gui::Divider chatsContainerRightDivider = {};
		chatsContainerRightDivider.color = theme.dividerColor;
		chatsContainerRightDivider.length = chatsContainer.size.y;
		chatsContainerRightDivider.orientation = Gui::Divider::Orientation::VERTICAL;

		m_gui.SetPosition(Vector2(chatsContainer.size.x, navbarContainer.size.y));
		m_gui.DrawDivider(chatsContainerRightDivider);

		// SELECTED CONVERSATION CONTAINER
		Gui::Container selectedConversationContainer = {};
		selectedConversationContainer.id = "selectedConversationContainer";
		// NOTE: Asked once the cursor is right of the sidebar so the available space already leaves the sidebar out
		selectedConversationContainer.size = Vector2(m_gui.GetAvailableSpace().x - chatsContainerRightDivider.height, chatsContainer.size.y);
		selectedConversationContainer.itemSpacing = Vector2(Gui::UNSET, 0.0f);
		selectedConversationContainer.bgColor = Rgba::TRANSPARENT;
		selectedConversationContainer.DrawContent = [this, &theme, &outlineBorder, &scrollbar, currentUser](const Gui::Container::State&) {
			const Vector2 selectedConversationContainerAvailableSpace = m_gui.GetAvailableSpace();

			// NOTE: Known before the messages are drawn so they leave room for the message text input container under them
			const float messageTextInputContainerHeight = 86.0f;

			// HEADER CONTAINER
			Gui::Container headerContainer = {};
			headerContainer.id = "headerContainer";
			headerContainer.size = Vector2(selectedConversationContainerAvailableSpace.x, 70.0f);
			// NOTE: 16 above and below leave exactly the avatar's 38 so the header is centered like a conversation row
			headerContainer.padding = Vector2(25.0f, 16.0f);
			headerContainer.bgColor = Rgba::TRANSPARENT;
			headerContainer.DrawContent = [this, &theme, currentUser](const Gui::Container::State&) {
				// NOTE: Read before drawing anything because the status is placed from the header's top left corner
				const Vector2 headerContainerPosition = m_gui.GetPosition();

				const ConversationView* selectedConversation = FindConversation(m_selectedConversationId);
				if (selectedConversation == nullptr)
				{
					return;
				}

				const UserView* displayedConversationUser = GetDisplayedConversationUser(*selectedConversation, *currentUser);

				// NOTE: Presence is only shown in conversations with one other user like the sidebar rows
				const bool isPresenceShown = selectedConversation->users.size() <= 2;

				// HEADER AVATAR CONTAINER
				Gui::Container headerAvatarContainer = {};
				headerAvatarContainer.id = "headerAvatarContainer";
				headerAvatarContainer.size = Vector2(38.0f, 38.0f);
				headerAvatarContainer.bgColor = Rgba::TRANSPARENT;
				headerAvatarContainer.DrawContent = [this, &theme, displayedConversationUser, isPresenceShown, currentUser](const Gui::Container::State&) {
					const Vector2 headerAvatarContainerAvailableSpace = m_gui.GetAvailableSpace();
					// NOTE: Read before drawing anything because the circle and the presence dot need the avatar's top left corner
					const Vector2 headerAvatarContainerPosition = m_gui.GetPosition();

					// HEADER AVATAR CIRCLE
					Gui::Circle headerAvatarCircle = {};
					headerAvatarCircle.position = headerAvatarContainerPosition;
					headerAvatarCircle.diameter = headerAvatarContainerAvailableSpace.x;
					headerAvatarCircle.color = theme.avatarColor;

					m_gui.DrawCircle(headerAvatarCircle);

					// HEADER AVATAR INITIALS
					DrawAvatarInitials(*displayedConversationUser, SMALL_AVATAR_INITIALS_TEXT_STYLE, theme);

					if (!isPresenceShown)
					{
						return;
					}

					// HEADER PRESENCE DOT
					DrawPresenceDot(displayedConversationUser->id, headerAvatarContainerPosition, headerAvatarContainerAvailableSpace, *currentUser, theme);
				};

				m_gui.DrawContainer(headerAvatarContainer);

				// HEADER NAME TEXT
				Gui::Font headerNameTextFont = {};
				headerNameTextFont.size = HEADER_NAME_TEXT_STYLE.fontSize;
				headerNameTextFont.weight = HEADER_NAME_TEXT_STYLE.fontWeight;

				Gui::Text headerNameText = {};
				headerNameText.color = theme.textColor;
				headerNameText.font = headerNameTextFont;
				headerNameText.value = GetUserFullName(*displayedConversationUser);

				m_gui.DisplayInline(15.0f);
				m_gui.AlignCenterY(m_gui.GetTextSize(headerNameText).y);
				m_gui.DrawText(headerNameText);

				if (!isPresenceShown)
				{
					return;
				}

				// HEADER STATUS TEXT
				Gui::Font headerStatusTextFont = {};
				headerStatusTextFont.size = HEADER_STATUS_TEXT_STYLE.fontSize;
				headerStatusTextFont.weight = HEADER_STATUS_TEXT_STYLE.fontWeight;

				Gui::Text headerStatusText = {};
				headerStatusText.color = theme.mutedTextColor;
				headerStatusText.font = headerStatusTextFont;
				headerStatusText.value = "offline";

				const PresenceViewStatus presenceStatus = FindPresenceStatusByUserId(displayedConversationUser->id, *currentUser);
				if (presenceStatus == PresenceViewStatus::ONLINE)
				{
					headerStatusText.value = "online";
				}

				m_gui.DisplayInline(15.0f);
				// NOTE: Back to the header's top before centering because DisplayInline() lines it up with the lowered name
				m_gui.SetPositionY(headerContainerPosition.y);
				m_gui.AlignCenterY(m_gui.GetTextSize(headerStatusText).y);
				m_gui.DrawText(headerStatusText);
			};

			m_gui.DrawContainer(headerContainer);

			// HEADER CONTAINER BOTTOM DIVIDER
			Gui::Divider headerContainerBottomDivider = {};
			headerContainerBottomDivider.color = theme.dividerColor;

			m_gui.DrawDivider(headerContainerBottomDivider);

			// NOTE: DrawDivider() does not move the cursor so the messages are placed right under the line by hand
			m_gui.SetPositionY(headerContainer.size.y + headerContainerBottomDivider.height);

			// MESSAGES CONTAINER
			Gui::Container messagesContainer = {};
			// NOTE: One id per conversation so ImGui keeps each conversation's scroll position
			messagesContainer.id = "messagesContainer" + m_selectedConversationId;
			// NOTE: Asked once the header is drawn so the available space already leaves the header out
			messagesContainer.size = Vector2(selectedConversationContainerAvailableSpace.x, m_gui.GetAvailableSpace().y - messageTextInputContainerHeight);
			messagesContainer.padding = Vector2(25.0f, 22.0f);
			// NOTE: Gap between the messages (the "New messages" divider is one of them)
			messagesContainer.itemSpacing = Vector2(Gui::UNSET, 20.0f);
			messagesContainer.bgColor = Rgba::TRANSPARENT;
			messagesContainer.scrollbar = scrollbar;
			// NOTE: Correction measured on the previous frame (Gui::UNSET when none)
			messagesContainer.scrollY = m_messagesScrollAnchor.ConsumeCorrectedScrollY();
			messagesContainer.DrawContent = [this, &theme, currentUser](const Gui::Container::State&) {
				const Vector2 messagesContainerAvailableSpace = m_gui.GetAvailableSpace();

				const MessageHistories::MessageHistory* messageHistory = m_messageHistories.Find(m_selectedConversationId);
				if (messageHistory == nullptr)
				{
					// NOTE: A selected conversation has no history only when its first page failed
					if (!m_selectedConversationId.empty())
					{
						DrawRetryFindMessagesPageButton(theme);
						DrawMessageFailures(*currentUser, theme);
					}

					return;
				}

				if (messageHistory->isOlderPageFailed)
				{
					DrawRetryFindMessagesPageButton(theme);
				}

				/**
				 * NOTES:
				 * 	- Cursor Y before the first message is drawn (starts below the container padding, not at 0)
				 * 	- The cursor moves down as each message is drawn so GetPositionY() - messagesTopY is how far
				 * 	  a message is from the top of the list
				 * 	- Before the merge the anchor was the first message (offset 0) and its offset after the merge is
				 * 	  how far the new page pushed it down which is how much the scroll must move to keep it in place
				 */
				const float messagesTopY = m_gui.GetPositionY();
				const std::string& currentUserId = currentUser->id;
				for (const MessageView& message : messageHistory->messages)
				{
					const bool isFirstUnread = m_messagesFirstUnreadMatcher.Match(message, currentUserId);
					if (isFirstUnread)
					{
						// MESSAGE UNREAD DIVIDER CONTAINER
						Gui::Container messageUnreadDividerContainer = {};
						messageUnreadDividerContainer.id = "messageUnreadDividerContainer";
						// NOTE: Exactly as tall as its text (no padding)
						messageUnreadDividerContainer.size = Vector2(messagesContainerAvailableSpace.x, UNREAD_DIVIDER_TEXT_STYLE.fontSize);
						messageUnreadDividerContainer.bgColor = Rgba::TRANSPARENT;
						messageUnreadDividerContainer.DrawContent = [this, &theme](const Gui::Container::State&) {
							const Vector2 messageUnreadDividerContainerAvailableSpace = m_gui.GetAvailableSpace();
							// NOTE: Read before drawing anything because the line and the text are placed from the container's top left corner
							const Vector2 messageUnreadDividerContainerPosition = m_gui.GetPosition();

							// MESSAGE UNREAD DIVIDER TEXT
							// NOTE: Built before the line because the line starts after the text
							Gui::Font messageUnreadDividerTextFont = {};
							messageUnreadDividerTextFont.size = UNREAD_DIVIDER_TEXT_STYLE.fontSize;
							messageUnreadDividerTextFont.weight = UNREAD_DIVIDER_TEXT_STYLE.fontWeight;

							Gui::Text messageUnreadDividerText = {};
							messageUnreadDividerText.value = "New messages";
							messageUnreadDividerText.color = theme.unreadColor;
							messageUnreadDividerText.font = messageUnreadDividerTextFont;

							// NOTE: Rounded up so the line starts on a whole pixel
							const float messageUnreadDividerTextWidth = std::ceil(m_gui.GetTextSize(messageUnreadDividerText).x);
							/**
							 * NOTES:
							 * 	- Gap between the text and the line
							 * 	- It places the line and is left out of its length
							 */
							const float messageUnreadDividerSpacing = 12.0f;
							// NOTE: Space before the text, also left out of the line's length
							const float messageUnreadDividerTextIndent = 12.0f;

							// MESSAGE UNREAD DIVIDER
							Gui::Divider messageUnreadDivider = {};
							messageUnreadDivider.color = theme.unreadColor;
							messageUnreadDivider.length = messageUnreadDividerContainerAvailableSpace.x - messageUnreadDividerTextIndent - messageUnreadDividerTextWidth - messageUnreadDividerSpacing;

							/**
							 * NOTES:
							 * 	- Drawn before the text because a position past everything drawn with no item after it asserts
							 * 	  when the container closes (the text is that item)
							 * 	- Centered on the container which is exactly as tall as the text
							 */
							m_gui.SetPosition(Vector2(messageUnreadDividerContainerPosition.x + messageUnreadDividerTextIndent + messageUnreadDividerTextWidth + messageUnreadDividerSpacing, messageUnreadDividerContainerPosition.y));
							m_gui.AlignCenterY(messageUnreadDivider.height);
							m_gui.DrawDivider(messageUnreadDivider);

							m_gui.SetPosition(Vector2(messageUnreadDividerContainerPosition.x + messageUnreadDividerTextIndent, messageUnreadDividerContainerPosition.y));
							m_gui.DrawText(messageUnreadDividerText);
						};

						m_gui.DrawContainer(messageUnreadDividerContainer);
					}

					const float messageOffsetY = m_gui.GetPositionY() - messagesTopY;
					// NOTE: A message's Y is only known right before it is drawn so each one is passed and ScrollAnchor keeps the anchor's Y
					m_messagesScrollAnchor.MeasureItem(message.id, messageOffsetY, m_gui.GetScrollPositionY());

					// MESSAGE CONTAINER
					Gui::Container messageContainer = {};
					// NOTE: Using message id (not index) so prepending a page does not hand each message another message's ImGui state
					messageContainer.id = "messageContainer" + message.id;
					messageContainer.size = Vector2(messagesContainerAvailableSpace.x, 0.0f);
					messageContainer.bgColor = Rgba::TRANSPARENT;
					messageContainer.isAutoResizableY = true;
					messageContainer.DrawContent = [this, &message, &theme](const Gui::Container::State&) {
						const Vector2 messageContainerAvailableSpace = m_gui.GetAvailableSpace();
						/**
						 * NOTES:
						 * 	- Messages carry no user info so the sender is always a participant of the selected conversation
						 * 	- No nullptr check because the server only accepts messages from the participants and a conversation
						 * 	  is never drawn after it is removed
						 */
						const UserView* messageSender = FindConversationUser(m_selectedConversationId, message.senderId);

						// MESSAGE SENDER AVATAR CONTAINER
						Gui::Container messageSenderAvatarContainer = {};
						messageSenderAvatarContainer.id = "messageSenderAvatarContainer";
						messageSenderAvatarContainer.size = Vector2(38.0f, 38.0f);
						messageSenderAvatarContainer.bgColor = Rgba::TRANSPARENT;
						messageSenderAvatarContainer.DrawContent = [this, &theme, messageSender](const Gui::Container::State&) {
							// MESSAGE SENDER AVATAR CIRCLE
							Gui::Circle messageSenderAvatarCircle = {};
							messageSenderAvatarCircle.position = m_gui.GetPosition();
							messageSenderAvatarCircle.diameter = m_gui.GetAvailableSpace().x;
							messageSenderAvatarCircle.color = theme.avatarColor;

							m_gui.DrawCircle(messageSenderAvatarCircle);

							// MESSAGE SENDER AVATAR INITIALS
							DrawAvatarInitials(*messageSender, SMALL_AVATAR_INITIALS_TEXT_STYLE, theme);
						};

						m_gui.DrawContainer(messageSenderAvatarContainer);

						/**
						 * NOTES:
						 * 	- Gap between the avatar and the details
						 * 	- It places the details and is left out of the width
						 */
						const float messageDetailsContainerSpacing = 15.0f;

						// MESSAGE DETAILS CONTAINER
						Gui::Container messageDetailsContainer = {};
						messageDetailsContainer.id = "messageDetailsContainer";
						messageDetailsContainer.size = Vector2(messageContainerAvailableSpace.x - messageSenderAvatarContainer.size.x - messageDetailsContainerSpacing, 0.0f);
						// NOTE: Gap between the name line and the text (without it the messages list's 20 is inherited)
						messageDetailsContainer.itemSpacing = Vector2(Gui::UNSET, 2.0f);
						messageDetailsContainer.bgColor = Rgba::TRANSPARENT;
						messageDetailsContainer.isAutoResizableY = true;
						messageDetailsContainer.DrawContent = [this, &message, &theme, messageSender](const Gui::Container::State&) {
							// MESSAGE SENDER FULL NAME TEXT
							Gui::Font messageSenderFullNameTextFont = {};
							messageSenderFullNameTextFont.size = MESSAGE_SENDER_TEXT_STYLE.fontSize;
							messageSenderFullNameTextFont.weight = MESSAGE_SENDER_TEXT_STYLE.fontWeight;

							Gui::Text messageSenderFullNameText = {};
							messageSenderFullNameText.value = GetUserFullName(*messageSender);
							messageSenderFullNameText.color = theme.textColor;
							messageSenderFullNameText.font = messageSenderFullNameTextFont;

							m_gui.DrawText(messageSenderFullNameText);

							// MESSAGE CREATED AT TEXT
							Gui::Font messageCreatedAtTextFont = {};
							messageCreatedAtTextFont.size = MESSAGE_TIME_TEXT_STYLE.fontSize;
							messageCreatedAtTextFont.weight = MESSAGE_TIME_TEXT_STYLE.fontWeight;

							Gui::Text messageCreatedAtText = {};
							messageCreatedAtText.color = theme.mutedTextColor;
							messageCreatedAtText.font = messageCreatedAtTextFont;

							// NOTE: localtime() returns nullptr when the time cannot be converted so the time stays empty
							const std::tm* messageCreatedAtDate = std::localtime(&message.createdAt);
							if (messageCreatedAtDate != nullptr)
							{
								// NOTE: "HH:MM" is 5 characters plus the null terminator
								char messageCreatedAtTime[6] = {};
								std::strftime(messageCreatedAtTime, sizeof(messageCreatedAtTime), "%H:%M", messageCreatedAtDate);
								messageCreatedAtText.value = messageCreatedAtTime;
							}

							m_gui.DisplayInline(10.0f);
							// NOTE: Lowered 2px so the 15px time sits on the 18px name's baseline (Lato's baseline is at about 82% of the size)
							m_gui.SetPositionY(m_gui.GetPositionY() + 2.0f);
							m_gui.DrawText(messageCreatedAtText);

							// MESSAGE TEXT
							Gui::Font messageTextFont = {};
							messageTextFont.size = BODY_TEXT_STYLE.fontSize;
							messageTextFont.weight = BODY_TEXT_STYLE.fontWeight;

							Gui::Text messageText = {};
							messageText.value = message.text;
							messageText.color = theme.textColor;
							messageText.font = messageTextFont;

							Gui::TextWrapped messageTextWrapped = {};
							messageTextWrapped.text = std::move(messageText);
							messageTextWrapped.lineHeight = 26.0f;

							m_gui.DrawTextWrapped(messageTextWrapped);

						};

						m_gui.DisplayInline(messageDetailsContainerSpacing);
						m_gui.DrawContainer(messageDetailsContainer);

					};

					m_gui.DrawContainer(messageContainer);
				}

				DrawMessageFailures(*currentUser, theme);

				const bool isAtBottom = m_gui.GetScrollPositionY() >= m_gui.GetMaxScrollPositionY();
				// NOTE: Scrolls to the end only when the list is at the bottom and no older page is being anchored
				if (isAtBottom && !m_messagesScrollAnchor.HasAnchor())
				{
					m_gui.ScrollToY(1.0f);
				}

				/**
				 * NOTES:
				 * 	- Cursor Y after the last message is drawn (below it so it includes the last message height)
				 * 	- Changes while messages are added or get their real height. The ScrollAnchor compares it with
				 * 	  the previous frame to know when the layout has settled
				 * 	- Would break if participant could leave a conversation (groups) but it is not the case right now
				 */
				const float messagesBottomY = m_gui.GetPositionY();
				m_messagesScrollAnchor.EndFrame(messagesBottomY);
				m_messagesFirstUnreadMatcher.EndFrame();

				/**
				 * NOTES:
				 * 	- Loads next older page before user reaches the top
				 * 	- No scroll direction check (a short history has no scrollbar
				 * 	  so scroll stays 0 and must still load to fill the view)
				 * 	- After EndFrame() so IsSettled() covers the frame's layout
				 * 	- Stops after a failure or the same page would be asked again on every reply
				 */
				const float olderMessagesLoadingThresholdY = messagesContainerAvailableSpace.y;
				const bool isNearTop = m_gui.GetScrollPositionY() < olderMessagesLoadingThresholdY;
				const bool hasOlderMessages = !messageHistory->nextCursor.empty();
				if (
					isNearTop &&
					hasOlderMessages &&
					!messageHistory->isLoading &&
					!messageHistory->isOlderPageFailed &&
					m_messagesScrollAnchor.IsSettled())
				{
					FindOlderMessagesPage(m_selectedConversationId);
				}
			};

			m_gui.DrawContainer(messagesContainer);

			// NOTE: Known before the message text input container is drawn so it leaves room for the send button container on its right (the 112px button and 25px of right margin)
			const float sendButtonContainerWidth = 112.0f + 25.0f;

			// MESSAGE TEXT INPUT CONTAINER
			Gui::Container messageTextInputContainer = {};
			messageTextInputContainer.id = "messageTextInputContainer";
			messageTextInputContainer.size = Vector2(selectedConversationContainerAvailableSpace.x - sendButtonContainerWidth, messageTextInputContainerHeight);
			messageTextInputContainer.padding = Vector2(25.0f, 18.0f);
			messageTextInputContainer.bgColor = Rgba::TRANSPARENT;
			messageTextInputContainer.DrawContent = [this, &theme, &outlineBorder, currentUser](const Gui::Container::State&) {
				const Vector2 messageTextInputContainerAvailableSpace = m_gui.GetAvailableSpace();

				// MESSAGE TEXT INPUT
				Gui::Placeholder messageTextInputPlaceholder = {};
				messageTextInputPlaceholder.color = theme.placeholderTextColor;

				const ConversationView* selectedConversation = FindConversation(m_selectedConversationId);
				if (selectedConversation != nullptr)
				{
					const UserView* displayedConversationUser = GetDisplayedConversationUser(*selectedConversation, *currentUser);
					messageTextInputPlaceholder.text = "Message " + GetUserFullName(*displayedConversationUser);
				}

				Gui::Font messageTextInputFont = {};
				messageTextInputFont.size = BODY_TEXT_STYLE.fontSize;
				messageTextInputFont.weight = BODY_TEXT_STYLE.fontWeight;

				Gui::TextInput messageTextInput = {};
				messageTextInput.id = "messageTextInput";
				messageTextInput.padding = Vector2(15.0f, 14.0f);
				messageTextInput.cornerRounding = 8.0f;
				messageTextInput.bgColor = theme.inputBackgroundColor;
				messageTextInput.textColor = theme.textColor;
				messageTextInput.border = outlineBorder;
				messageTextInput.font = messageTextInputFont;
				messageTextInput.placeholder = std::move(messageTextInputPlaceholder);

				Gui::TextInputMultiline messageTextInputMultiline = {};
				messageTextInputMultiline.textInput = std::move(messageTextInput);
				// NOTE: One line tall (the font size plus its 14px padding above and below)
				messageTextInputMultiline.size = Vector2(messageTextInputContainerAvailableSpace.x, BODY_TEXT_STYLE.fontSize + 14.0f * 2.0f);

				m_gui.DrawTextInputMultiline(m_messageText, messageTextInputMultiline);
			};

			m_gui.DrawContainer(messageTextInputContainer);

			// SEND BUTTON CONTAINER
			Gui::Container sendButtonContainer = {};
			sendButtonContainer.id = "sendButtonContainer";
			sendButtonContainer.size = Vector2(sendButtonContainerWidth, messageTextInputContainerHeight);
			sendButtonContainer.padding = Vector2(0.0f, 18.0f);
			sendButtonContainer.bgColor = Rgba::TRANSPARENT;
			sendButtonContainer.DrawContent = [this, &theme](const Gui::Container::State&) {
				// SEND BUTTON
				Gui::Font sendButtonFont = {};
				sendButtonFont.size = BUTTON_TEXT_STYLE.fontSize;
				sendButtonFont.weight = BUTTON_TEXT_STYLE.fontWeight;

				Gui::Button sendButton = {};
				sendButton.label = "Send";
				sendButton.size = Vector2(112.0f, 0.0f);
				sendButton.padding = Vector2(0.0f, 14.0f);
				sendButton.bgColor = theme.primaryButtonColor;
				sendButton.textColor = theme.primaryButtonTextColor;
				sendButton.bgColorActive = theme.primaryButtonColorActive;
				sendButton.bgColorHovered = theme.primaryButtonColorHovered;
				sendButton.font = sendButtonFont;
				sendButton.cornerRounding = 8.0f;
				sendButton.isDisabled = m_messageText.empty() || m_selectedConversationId.empty();
				sendButton.OnClick = [this]() {
					HandleSendMessageButtonClicked();
				};

				m_gui.DrawButton(sendButton);
			};

			m_gui.DisplayInline(0.0f);
			m_gui.DrawContainer(sendButtonContainer);
		};

		m_gui.DisplayInline(chatsContainerRightDivider.height);
		m_gui.DrawContainer(selectedConversationContainer);
	};

	m_gui.DrawWindow(chatWindow);
}

void ChatLayer::OnUpdate()
{
	// Debounces search users
	const bool isSearchValueDebounced = m_searchUsersDebouncer.Update(m_searchUsersValue);
	if (isSearchValueDebounced)
	{
		UsersApi::SearchUsersParams searchUsersParams = {};
		searchUsersParams.search = m_searchUsersValue;
		m_usersApi.Search(std::move(searchUsersParams));
	}
}

// ***********
// * PRIVATE *
// ***********
void ChatLayer::HandleAllPresencesFound(const AllPresencesFoundEvent& allPresencesFoundEvent)
{
	m_otherUsersPresences.Set(allPresencesFoundEvent.presences);
}

void ChatLayer::HandleAllOpenPresencesFound(const AllOpenPresencesFoundEvent& allOpenPresencesFoundEvent)
{
	m_otherUsersPresences.SetAll(allOpenPresencesFoundEvent.presences);
}

void ChatLayer::HandleAllOpenConversationsFound(const AllOpenConversationsFoundEvent& allOpenConversationsFoundEvent)
{
	m_conversations = allOpenConversationsFoundEvent.conversations;

	m_messagesApi.FindAllOpenReadStates();
	m_presencesApi.FindAllOpen();
}

void ChatLayer::HandleAllOpenMessagesReadStatesFound(const AllOpenMessagesReadStatesFoundEvent& allOpenMessagesReadStatesFoundEvent)
{
	m_messagesReadStates.SetAll(allOpenMessagesReadStatesFoundEvent.messagesReadStates);

	/**
	 * NOTES:
	 * 	- Nothing is selected at login so this is usually ignored (Find("") returns nullptr)
	 * 	- Sidebar rows are shown before read states arrive so the user can select a conversation in between
	 * 	- That selection (SelectConversation()) had no read state to capture yet so it is captured here
	 * 	- Ignored if a read position was already captured
	 */
	const MessagesReadStateView* messagesReadState = m_messagesReadStates.Find(m_selectedConversationId);
	m_messagesFirstUnreadMatcher.Capture(messagesReadState);
}

void ChatLayer::HandleConversationClosed(const ConversationClosedEvent& conversationClosedEvent)
{
	const ConversationView& closedConversation = conversationClosedEvent.conversation;

	// Removes conversation
	for (std::size_t index = 0; index < m_conversations.size(); index++)
	{
		const ConversationView& conversation = m_conversations[index];
		if (conversation.id == closedConversation.id)
		{
			m_conversations.erase(m_conversations.begin() + index);
			break;
		}
	}

	// Removes message history
	m_messageHistories.Remove(closedConversation.id);
	// Removes read state
	m_messagesReadStates.Remove(closedConversation.id);

	// Checks if list is now empty
	if (m_conversations.empty())
	{
		m_selectedConversationId = "";
		m_messagesFirstUnreadMatcher.Reset();
		m_messagesScrollAnchor.Reset();

		return;
	}

	// Selects first conversation if deleted conversation is the selected one
	if (m_selectedConversationId == closedConversation.id)
	{
		SelectConversation(m_conversations[0].id);
	}
}

void ChatLayer::HandleConversationOpened(const ConversationOpenedEvent& conversationOpenedEvent)
{
	const ConversationView& conversation = conversationOpenedEvent.conversation;

	FindMessagesReadState(conversation.id);
	FindAllPresences(conversation.id);
	UpsertConversation(conversation);
	// NOTE: Client asked to open it so it gets the focus
	SelectConversation(conversation.id);
}

void ChatLayer::HandleConversationReopened(const ConversationReopenedEvent& conversationReopenedEvent)
{
	const ConversationView& conversation = conversationReopenedEvent.conversation;

	FindMessagesReadState(conversation.id);
	FindAllPresences(conversation.id);
	// NOTE: Reopened by someone else's message so it is added without taking the focus
	UpsertConversation(conversation);
}

void ChatLayer::HandleCreateMessageFailed(const CreateMessageFailedEvent& createMessageFailedEvent)
{
	m_messageFailures.Add(
		createMessageFailedEvent.conversationId,
		createMessageFailedEvent.text,
		MessageFailures::Reason::UNKNOWN
	);
}

void ChatLayer::HandleFindMessagesPageFailed(const FindMessagesPageFailedEvent& findMessagesPageFailedEvent)
{
	// NOTE: No history means the conversation was closed while the page was in flight
	const MessageHistories::MessageHistory* messageHistory = m_messageHistories.Find(findMessagesPageFailedEvent.conversationId);
	if (messageHistory == nullptr)
	{
		return;
	}

	// NOTE: The conversation was closed and opened again so this page belongs to the old history
	if (findMessagesPageFailedEvent.cursor != messageHistory->nextCursor)
	{
		return;
	}

	// NOTE: An empty cursor means the first page failed (without an entry it can be asked again)
	if (findMessagesPageFailedEvent.cursor.empty())
	{
		m_messageHistories.Remove(findMessagesPageFailedEvent.conversationId);
		return;
	}

	m_messageHistories.FailLoading(findMessagesPageFailedEvent.conversationId);
}

void ChatLayer::HandleMessageCreated(const MessageCreatedEvent& messageCreatedEvent)
{
	const MessageView& message = messageCreatedEvent.message;

	// NOTE: A message in a conversation a user had closed comes after CONVERSATION_REOPENED so the conversation is already open again
	m_messageHistories.AppendLiveMessage(message);

	const bool isConversationDisplayed = IsConversationDisplayed(message.conversationId);
	const bool isMessageSender = message.senderId == m_authApi.GetCurrentUser()->id;
	const bool isUnread = !isConversationDisplayed && !isMessageSender;
	m_messagesReadStates.ApplyLiveMessage(message, isUnread);

	if (isConversationDisplayed && !isMessageSender)
	{
		MarkMessagesRead(message.conversationId);
	}
}

void ChatLayer::HandleMessageTextTooLong(const MessageTextTooLongEvent& messageTextTooLongEvent)
{
	m_messageFailures.Add(
		messageTextTooLongEvent.conversationId,
		messageTextTooLongEvent.text,
		MessageFailures::Reason::TEXT_TOO_LONG
	);
}

void ChatLayer::HandleMessagesMarkedRead(const MessagesMarkedReadEvent& messagesMarkedReadEvent)
{
	m_messagesReadStates.Set(messagesMarkedReadEvent.messagesReadState);
}

void ChatLayer::HandleMessagesPageFound(const MessagesPageFoundEvent& messagesPageFoundEvent)
{
	// NOTE: No history means the conversation was closed while the page was in flight
	const MessageHistories::MessageHistory* messageHistory = m_messageHistories.Find(messagesPageFoundEvent.conversationId);
	if (messageHistory == nullptr)
	{
		return;
	}

	const bool isSelectedConversation = messagesPageFoundEvent.conversationId == m_selectedConversationId;
	// NOTE: Read before MergePage() overwrites nextCursor (empty before the first page merge and set after it)
	const bool isFirstPage = messageHistory->nextCursor.empty();

	// NOTE: Only an older page anchors (the first page merge goes to the bottom instead)
	if (isSelectedConversation && !isFirstPage)
	{
		m_messagesScrollAnchor.Start(messageHistory->messages.front().id);
	}

	m_messageHistories.MergePage(messagesPageFoundEvent.conversationId, messagesPageFoundEvent.messagesPage);

	// NOTE: Only the first page shows the newest messages
	if (isSelectedConversation && isFirstPage)
	{
		MarkMessagesRead(messagesPageFoundEvent.conversationId);
	}
}

void ChatLayer::HandleMessagesReadStateFound(const MessagesReadStateFoundEvent& messagesReadStateFoundEvent)
{
	const MessagesReadStateView& messagesReadState = messagesReadStateFoundEvent.messagesReadState;

	m_messagesReadStates.Set(messagesReadState);

	// NOTE: Only the selected conversation's read position is captured
	if (messagesReadState.conversationId != m_selectedConversationId)
	{
		return;
	}

	/**
	 * NOTES:
	 * 	- An opened conversation is selected right away so its read state arrives after the selection and is captured here
	 * 	- A reopened conversation is not selected but its sidebar row is shown before its read state arrives so the user can
	 * 	  select it in between
	 * 	- Ignored if a read position was already captured
	 * 	- Safe to pass the read state address (&messagesReadState) because Capture() copies the position and does not keep the pointer
	 */
	m_messagesFirstUnreadMatcher.Capture(&messagesReadState);
}

void ChatLayer::HandleLoggedOut(const LoggedOutEvent&)
{
	m_navigation.GoToLoginScreen();
}

void ChatLayer::HandlePresencesFound(const PresencesFoundEvent& presencesFoundEvent)
{
	m_otherUsersPresences.Set(presencesFoundEvent.presences);
}

void ChatLayer::HandleUserOffline(const UserOfflineEvent& userOfflineEvent)
{
	PresenceView presence = {};
	presence.status = PresenceViewStatus::OFFLINE;
	presence.userId = userOfflineEvent.id;
	m_otherUsersPresences.Set(std::move(presence));
}

void ChatLayer::HandleUserOnline(const UserOnlineEvent& userOnlineEvent)
{
	PresenceView presence = {};
	presence.status = PresenceViewStatus::ONLINE;
	presence.userId = userOnlineEvent.user.id;
	m_otherUsersPresences.Set(std::move(presence));
}

void ChatLayer::HandleUsersSearched(const UsersSearchedEvent& usersSearchedEvent)
{
	m_searchedUsers = usersSearchedEvent.users;

	// NOTE: No users means no presences to fetch
	if (usersSearchedEvent.users.empty())
	{
		return;
	}

	// Fetches searched users presences
	PresencesApi::FindPresencesParams findPresencesParams = {};
	findPresencesParams.userIds.reserve(usersSearchedEvent.users.size());

	for (const UserView& user : usersSearchedEvent.users)
	{
		findPresencesParams.userIds.push_back(user.id);
	}

	m_presencesApi.Find(std::move(findPresencesParams));
}

void ChatLayer::HandleCloseConversationButtonClicked(const std::string& conversationId)
{
	ConversationsApi::CloseConversationParams closeConversationParams = {};
	closeConversationParams.id = conversationId;
	m_conversationsApi.Close(std::move(closeConversationParams));
}

void ChatLayer::HandleLogoutButtonClicked()
{
	m_authApi.Logout();
}

void ChatLayer::HandleRetryFindMessagesPageButtonClicked()
{
	// NOTE: No history means the first page failed
	if (!m_messageHistories.Has(m_selectedConversationId))
	{
		SelectConversation(m_selectedConversationId);
		return;
	}

	FindOlderMessagesPage(m_selectedConversationId);
}

void ChatLayer::HandleRetrySendMessageButtonClicked(const std::string& text)
{
	CreateMessage(m_selectedConversationId, text);
}

void ChatLayer::HandleSendMessageButtonClicked()
{
	CreateMessage(m_selectedConversationId, std::move(m_messageText));

	// Resets message text after each send
	m_messageText = "";
}

void ChatLayer::HandleSearchedUserButtonClicked(const std::string& userId)
{
	ConversationsApi::OpenConversationParams openConversationParams = {};
	openConversationParams.userIds = { userId };
	m_conversationsApi.Open(std::move(openConversationParams));
}

void ChatLayer::CreateMessage(std::string conversationId, std::string text)
{
	MessagesApi::CreateMessageParams createMessageParams = {};
	createMessageParams.conversationId = std::move(conversationId);
	createMessageParams.text = std::move(text);
	m_messagesApi.Create(std::move(createMessageParams));
}

void ChatLayer::FindAllPresences(const std::string& conversationId)
{
	PresencesApi::FindAllPresencesParams findAllPresencesParams = {};
	findAllPresencesParams.conversationId = conversationId;
	m_presencesApi.FindAll(std::move(findAllPresencesParams));
}

const ConversationView* ChatLayer::FindConversation(const std::string& conversationId) const
{
	for (const ConversationView& conversation : m_conversations)
	{
		if (conversation.id == conversationId)
		{
			return &conversation;
		}
	}

	return nullptr;
}

const UserView* ChatLayer::FindConversationUser(const std::string& conversationId, const std::string& userId) const
{
	const ConversationView* foundConversation = FindConversation(conversationId);
	if (foundConversation == nullptr)
	{
		return nullptr;
	}

	for (const ConversationUserView& foundConversationUser: foundConversation->users)
	{
		if (foundConversationUser.user.id == userId)
		{
			return &foundConversationUser.user;
		}
	}

	return nullptr;
}

void ChatLayer::FindMessagesReadState(const std::string& conversationId)
{
	MessagesApi::FindMessagesReadStateParams findMessagesReadStateParams = {};
	findMessagesReadStateParams.conversationId = conversationId;
	m_messagesApi.FindReadState(std::move(findMessagesReadStateParams));
}

void ChatLayer::FindOlderMessagesPage(const std::string& conversationId)
{
	const MessageHistories::MessageHistory* messageHistory = m_messageHistories.Find(conversationId);
	if (messageHistory == nullptr)
	{
		return;
	}

	m_messageHistories.StartLoading(conversationId);

	MessagesApi::FindMessagesPageParams findMessagesPageParams = {};
	findMessagesPageParams.conversationId = conversationId;
	findMessagesPageParams.cursor = messageHistory->nextCursor;
	m_messagesApi.FindPage(std::move(findMessagesPageParams));
}

PresenceViewStatus ChatLayer::FindPresenceStatusByUserId(const std::string& userId, const UserView& currentUser) const
{
	const bool isCurrentUser = currentUser.id == userId;

	// NOTE: Current user presence lives in auth api and everyone else presence in m_otherUsersPresences
	const PresenceView* presence = isCurrentUser
		? m_authApi.GetCurrentUserPresence()
		: m_otherUsersPresences.Find(userId);

	// NOTE: No presence yet
	if (presence == nullptr)
	{
		return PresenceViewStatus::OFFLINE;
	}

	return presence->status;
}

const UserView* ChatLayer::GetDisplayedConversationUser(const ConversationView& conversation, const UserView& currentUser) const
{
	for (const ConversationUserView& conversationUser: conversation.users)
	{
		if (conversationUser.user.id != currentUser.id)
		{
			return &conversationUser.user;
		}
	}

	return &currentUser;
}

std::string ChatLayer::GetUserDisplayName(const UserView& user, const UserView& currentUser) const
{
	std::string displayName = GetUserFullName(user);

	const bool isCurrentUser = user.id == currentUser.id;
	if (isCurrentUser)
	{
		displayName += " (you)";
	}

	return displayName;
}

std::string ChatLayer::GetUserFullName(const UserView& user) const
{
	return user.firstName + " " + user.lastName;
}

bool ChatLayer::IsConversationDisplayed(const std::string& conversationId) const
{
	return conversationId == m_selectedConversationId && m_messageHistories.Has(conversationId);
}

void ChatLayer::MarkMessagesRead(const std::string& conversationId)
{
	// NOTE: No history or no messages means nothing is on the screen to mark read
	const MessageHistories::MessageHistory* messageHistory = m_messageHistories.Find(conversationId);
	if (messageHistory == nullptr || messageHistory->messages.empty())
	{
		return;
	}

	MessagesApi::MarkMessagesReadParams markMessagesReadParams = {};
	markMessagesReadParams.conversationId = conversationId;
	// NOTE: History is oldest first so the newest displayed is the last one
	markMessagesReadParams.messageId = messageHistory->messages.back().id;
	m_messagesApi.MarkRead(std::move(markMessagesReadParams));
}

void ChatLayer::Reset()
{
	// Settings
	m_isSettingsDropDownMenuOpen = false;

	// Search
	m_searchedUsers.clear();
	m_searchUsersValue.clear();
	m_searchUsersDebouncer.Reset();

	// Messages
	m_messageText.clear();
	m_messageFailures.Clear();
	m_copiedMessageFailureId.Reset();
	m_messageHistories.Clear();
	m_messagesFirstUnreadMatcher.Reset();
	m_messagesReadStates.Clear();
	m_messagesScrollAnchor.Reset();

	// Presences
	m_otherUsersPresences.Clear();

	// Conversations
	m_conversations.clear();
	m_selectedConversationId = "";

	// Textures
	m_closableImageTexture.Destroy();
}

void ChatLayer::SelectConversation(const std::string& conversationId)
{
	m_selectedConversationId = conversationId;
	// NOTE: A pending correction belongs to the previous conversation
	m_messagesScrollAnchor.Reset();
	m_messagesFirstUnreadMatcher.Reset();
	// NOTE: Captured before MarkMessagesRead() moves the read position
	const MessagesReadStateView* messagesReadState = m_messagesReadStates.Find(conversationId);
	m_messagesFirstUnreadMatcher.Capture(messagesReadState);

	// NOTE: Already loading or loaded so nothing to fetch
	if (m_messageHistories.Has(conversationId))
	{
		MarkMessagesRead(conversationId);
		return;
	}

	// NOTE: Added before the fetch so live messages arriving while first page is in flight are kept
	m_messageHistories.Add(conversationId);

	// Fetches first messages page
	MessagesApi::FindMessagesPageParams findMessagesPageParams = {};
	findMessagesPageParams.conversationId = conversationId;
	m_messagesApi.FindPage(std::move(findMessagesPageParams));
}

void ChatLayer::UpsertConversation(const ConversationView& upsertedConversation)
{
	/**
	 * NOTES:
	 * 	- Replaces conversation with most recent one if already listed (Open() returns the existing one for the same users)
	 * 	- Replaces conversation because other participants properties may have been updated (ex: name)
	 */
	for (ConversationView& conversation : m_conversations)
	{
		if (conversation.id == upsertedConversation.id)
		{
			conversation = upsertedConversation;

			return;
		}
	}

	m_conversations.push_back(upsertedConversation);
}

void ChatLayer::DrawAvatarInitials(const UserView& user, const TextStyle& textStyle, const Theme& theme) const
{
	Gui::Font avatarInitialsTextFont = {};
	avatarInitialsTextFont.size = textStyle.fontSize;
	avatarInitialsTextFont.weight = textStyle.fontWeight;

	Gui::Text avatarInitialsText = {};
	// NOTE: substr() gives an empty string for an empty name instead of reading past it
	avatarInitialsText.value = ConvertStringToUpperCase(user.firstName.substr(0, 1) + user.lastName.substr(0, 1));
	avatarInitialsText.color = theme.textColor;
	avatarInitialsText.font = avatarInitialsTextFont;

	const Vector2 avatarInitialsTextSize = m_gui.GetTextSize(avatarInitialsText);
	m_gui.AlignCenter(avatarInitialsTextSize);
	m_gui.DrawText(avatarInitialsText);
}


void ChatLayer::DrawMessageFailures(const UserView& currentUser, const Theme& theme)
{
	const std::vector<MessageFailures::MessageFailure>* messageFailures = m_messageFailures.Find(m_selectedConversationId);
	if (messageFailures == nullptr)
	{
		return;
	}

	const Vector2 messagesContainerAvailableSpace = m_gui.GetAvailableSpace();

	// NOTE: Set by click and removed after the loop because removing it here would change the list being drawn
	std::optional<std::uint64_t> removedMessageFailureId = std::nullopt;
	for (const MessageFailures::MessageFailure& messageFailure : *messageFailures)
	{
		// MESSAGE FAILURE CONTAINER
		Gui::Container messageFailureContainer = {};
		messageFailureContainer.id = "messageFailureContainer" + std::to_string(messageFailure.id);
		messageFailureContainer.size = Vector2(messagesContainerAvailableSpace.x, 0.0f);
		messageFailureContainer.bgColor = Rgba::TRANSPARENT;
		messageFailureContainer.isAutoResizableY = true;
		messageFailureContainer.DrawContent = [this, &currentUser, &messageFailure, &removedMessageFailureId, &theme](const Gui::Container::State&) {
			const Vector2 messageFailureContainerAvailableSpace = m_gui.GetAvailableSpace();

			// MESSAGE FAILURE SENDER AVATAR CONTAINER
			Gui::Container messageFailureSenderAvatarContainer = {};
			messageFailureSenderAvatarContainer.id = "messageFailureSenderAvatarContainer";
			messageFailureSenderAvatarContainer.size = Vector2(38.0f, 38.0f);
			messageFailureSenderAvatarContainer.bgColor = Rgba::TRANSPARENT;
			messageFailureSenderAvatarContainer.DrawContent = [this, &currentUser, &theme](const Gui::Container::State&) {
				// MESSAGE FAILURE SENDER AVATAR CIRCLE
				Gui::Circle messageFailureSenderAvatarCircle = {};
				messageFailureSenderAvatarCircle.position = m_gui.GetPosition();
				messageFailureSenderAvatarCircle.diameter = m_gui.GetAvailableSpace().x;
				messageFailureSenderAvatarCircle.color = theme.avatarColor;

				m_gui.DrawCircle(messageFailureSenderAvatarCircle);

				// MESSAGE FAILURE SENDER AVATAR INITIALS
				DrawAvatarInitials(currentUser, SMALL_AVATAR_INITIALS_TEXT_STYLE, theme);
			};

			m_gui.DrawContainer(messageFailureSenderAvatarContainer);

			// NOTE: Gap between the avatar and the details
			const float messageFailureDetailsContainerSpacing = 15.0f;

			// MESSAGE FAILURE DETAILS CONTAINER
			Gui::Container messageFailureDetailsContainer = {};
			messageFailureDetailsContainer.id = "messageFailureDetailsContainer";
			messageFailureDetailsContainer.size = Vector2(messageFailureContainerAvailableSpace.x - messageFailureSenderAvatarContainer.size.x - messageFailureDetailsContainerSpacing, 0.0f);
			// NOTE: Gap between the name and the text
			messageFailureDetailsContainer.itemSpacing = Vector2(Gui::UNSET, 2.0f);
			messageFailureDetailsContainer.bgColor = Rgba::TRANSPARENT;
			messageFailureDetailsContainer.isAutoResizableY = true;
			messageFailureDetailsContainer.DrawContent = [this, &currentUser, &messageFailure, &removedMessageFailureId, &theme](const Gui::Container::State&) {
				// MESSAGE FAILURE SENDER FULL NAME TEXT
				Gui::Font messageFailureSenderFullNameTextFont = {};
				messageFailureSenderFullNameTextFont.size = MESSAGE_SENDER_TEXT_STYLE.fontSize;
				messageFailureSenderFullNameTextFont.weight = MESSAGE_SENDER_TEXT_STYLE.fontWeight;

				Gui::Text messageFailureSenderFullNameText = {};
				messageFailureSenderFullNameText.value = GetUserFullName(currentUser);
				messageFailureSenderFullNameText.color = theme.textColor;
				messageFailureSenderFullNameText.font = messageFailureSenderFullNameTextFont;

				m_gui.DrawText(messageFailureSenderFullNameText);

				// MESSAGE FAILURE TEXT
				Gui::Font messageFailureTextFont = {};
				messageFailureTextFont.size = BODY_TEXT_STYLE.fontSize;
				messageFailureTextFont.weight = BODY_TEXT_STYLE.fontWeight;

				Gui::Text messageFailureText = {};
				messageFailureText.value = messageFailure.text;
				// NOTE: Muted because the message was not sent
				messageFailureText.color = theme.mutedTextColor;
				messageFailureText.font = messageFailureTextFont;

				Gui::TextWrapped messageFailureTextWrapped = {};
				messageFailureTextWrapped.text = std::move(messageFailureText);
				messageFailureTextWrapped.lineHeight = 26.0f;

				m_gui.DrawTextWrapped(messageFailureTextWrapped);

				const bool isTextTooLong = messageFailure.reason == MessageFailures::Reason::TEXT_TOO_LONG;

				// MESSAGE FAILURE REASON TEXT
				Gui::Font messageFailureReasonTextFont = {};
				messageFailureReasonTextFont.size = MESSAGE_FAILURE_REASON_TEXT_STYLE.fontSize;
				messageFailureReasonTextFont.weight = MESSAGE_FAILURE_REASON_TEXT_STYLE.fontWeight;

				Gui::Text messageFailureReasonText = {};
				messageFailureReasonText.value = "Could not send.";
				messageFailureReasonText.color = theme.mutedTextColor;
				messageFailureReasonText.font = messageFailureReasonTextFont;

				if (isTextTooLong)
				{
					messageFailureReasonText.value = "Too long to send.";
				}

				// NOTE: 7 plus 2 of the item spacing leaves 9px under the text
				m_gui.SetPositionY(m_gui.GetPositionY() + 7.0f);
				m_gui.DrawText(messageFailureReasonText);

				const bool isCopied = m_copiedMessageFailureId.Matches(messageFailure.id);

				if (isTextTooLong && isCopied)
				{
					// COPIED MESSAGE FAILURE TEXT
					Gui::Font copiedMessageFailureTextFont = {};
					copiedMessageFailureTextFont.size = MESSAGE_FAILURE_REASON_TEXT_STYLE.fontSize;
					copiedMessageFailureTextFont.weight = MESSAGE_FAILURE_REASON_TEXT_STYLE.fontWeight;

					Gui::Text copiedMessageFailureText = {};
					copiedMessageFailureText.value = "Copied";
					copiedMessageFailureText.color = theme.mutedTextColor;
					copiedMessageFailureText.font = copiedMessageFailureTextFont;

					m_gui.DisplayInline(12.0f);
					m_gui.DrawText(copiedMessageFailureText);
				}

				if (isTextTooLong && !isCopied)
				{
					// COPY MESSAGE FAILURE BUTTON
					Gui::Font copyMessageFailureButtonFont = {};
					copyMessageFailureButtonFont.size = MESSAGE_FAILURE_REASON_TEXT_STYLE.fontSize;
					copyMessageFailureButtonFont.weight = MESSAGE_FAILURE_REASON_TEXT_STYLE.fontWeight;

					Gui::Button copyMessageFailureButton = {};
					copyMessageFailureButton.label = "Copy";
					// NOTE: As wide as its label in whole pixels and as tall as its font size
					copyMessageFailureButton.size = Vector2(std::ceil(m_gui.GetTextSize(copyMessageFailureButton.label, copyMessageFailureButtonFont).x), MESSAGE_FAILURE_REASON_TEXT_STYLE.fontSize);
					copyMessageFailureButton.bgColor = Rgba::TRANSPARENT;
					copyMessageFailureButton.bgColorActive = Rgba::TRANSPARENT;
					copyMessageFailureButton.bgColorHovered = Rgba::TRANSPARENT;
					copyMessageFailureButton.textColor = theme.linkTextColor;
					copyMessageFailureButton.font = copyMessageFailureButtonFont;
					copyMessageFailureButton.OnClick = [this, &messageFailure]() {
						m_gui.CopyToClipboard(messageFailure.text);
						m_copiedMessageFailureId.Set(messageFailure.id);
					};

					m_gui.DisplayInline(12.0f);
					m_gui.DrawButton(copyMessageFailureButton);
				}

				if (!isTextTooLong)
				{
					// RETRY SEND MESSAGE BUTTON
					Gui::Font retrySendMessageButtonFont = {};
					retrySendMessageButtonFont.size = MESSAGE_FAILURE_REASON_TEXT_STYLE.fontSize;
					retrySendMessageButtonFont.weight = MESSAGE_FAILURE_REASON_TEXT_STYLE.fontWeight;

					Gui::Button retrySendMessageButton = {};
					retrySendMessageButton.label = "Try again";
					// NOTE: As wide as its label in whole pixels and as tall as its font size
					retrySendMessageButton.size = Vector2(std::ceil(m_gui.GetTextSize(retrySendMessageButton.label, retrySendMessageButtonFont).x), MESSAGE_FAILURE_REASON_TEXT_STYLE.fontSize);
					retrySendMessageButton.bgColor = Rgba::TRANSPARENT;
					retrySendMessageButton.bgColorActive = Rgba::TRANSPARENT;
					retrySendMessageButton.bgColorHovered = Rgba::TRANSPARENT;
					retrySendMessageButton.textColor = theme.linkTextColor;
					retrySendMessageButton.font = retrySendMessageButtonFont;
					retrySendMessageButton.OnClick = [this, &messageFailure, &removedMessageFailureId]() {
						HandleRetrySendMessageButtonClicked(messageFailure.text);
						// NOTE: The message comes back as a new failure if the server refuses it again
						removedMessageFailureId = messageFailure.id;
					};

					m_gui.DisplayInline(12.0f);
					m_gui.DrawButton(retrySendMessageButton);
				}

				// DELETE MESSAGE FAILURE BUTTON
				Gui::Font deleteMessageFailureButtonFont = {};
				deleteMessageFailureButtonFont.size = MESSAGE_FAILURE_REASON_TEXT_STYLE.fontSize;
				deleteMessageFailureButtonFont.weight = MESSAGE_FAILURE_REASON_TEXT_STYLE.fontWeight;

				Gui::Button deleteMessageFailureButton = {};
				deleteMessageFailureButton.label = "Delete";
				// NOTE: As wide as its label in whole pixels and as tall as its font size
				deleteMessageFailureButton.size = Vector2(std::ceil(m_gui.GetTextSize(deleteMessageFailureButton.label, deleteMessageFailureButtonFont).x), MESSAGE_FAILURE_REASON_TEXT_STYLE.fontSize);
				deleteMessageFailureButton.bgColor = Rgba::TRANSPARENT;
				deleteMessageFailureButton.bgColorActive = Rgba::TRANSPARENT;
				deleteMessageFailureButton.bgColorHovered = Rgba::TRANSPARENT;
				deleteMessageFailureButton.textColor = theme.linkTextColor;
				deleteMessageFailureButton.font = deleteMessageFailureButtonFont;
				deleteMessageFailureButton.OnClick = [&messageFailure, &removedMessageFailureId]() {
					removedMessageFailureId = messageFailure.id;
				};

				m_gui.DisplayInline(12.0f);
				m_gui.DrawButton(deleteMessageFailureButton);
			};

			m_gui.DisplayInline(messageFailureDetailsContainerSpacing);
			m_gui.DrawContainer(messageFailureDetailsContainer);
		};

		m_gui.DrawContainer(messageFailureContainer);
	}

	if (removedMessageFailureId.has_value())
	{
		m_messageFailures.Remove(m_selectedConversationId, removedMessageFailureId.value());
	}
}

void ChatLayer::DrawPresenceDot(const std::string& userId, const Vector2& avatarPosition, const Vector2& avatarSize, const UserView& currentUser, const Theme& theme) const
{
	Gui::Border presenceDotBorder = {};
	presenceDotBorder.color = theme.surfaceColor;
	presenceDotBorder.height = RING_BORDER_STYLE.height;

	Gui::Circle presenceDotCircle = {};
	// NOTE: Same size on every avatar like the design
	presenceDotCircle.diameter = 14.0f;
	presenceDotCircle.border = presenceDotBorder;
	presenceDotCircle.color = theme.presenceOfflineColor;

	const PresenceViewStatus presenceStatus = FindPresenceStatusByUserId(userId, currentUser);
	if (presenceStatus == PresenceViewStatus::ONLINE)
	{
		presenceDotCircle.color = theme.presenceOnlineColor;
	}

	// NOTE: Inside the bottom right corner of the avatar
	const Vector2 presenceDotCircleSize = Vector2(presenceDotCircle.diameter, presenceDotCircle.diameter);
	presenceDotCircle.position = avatarPosition + avatarSize - presenceDotCircleSize;

	m_gui.DrawCircle(presenceDotCircle);
}

void ChatLayer::DrawRetryFindMessagesPageButton(const Theme& theme)
{
	Gui::Font retryFindMessagesPageButtonFont = {};
	retryFindMessagesPageButtonFont.size = LINK_TEXT_STYLE.fontSize;
	retryFindMessagesPageButtonFont.weight = LINK_TEXT_STYLE.fontWeight;

	Gui::Button retryFindMessagesPageButton = {};
	retryFindMessagesPageButton.label = "Could not load messages. Try again";
	// NOTE: As wide as its label in whole pixels and as tall as its font size
	retryFindMessagesPageButton.size = Vector2(std::ceil(m_gui.GetTextSize(retryFindMessagesPageButton.label, retryFindMessagesPageButtonFont).x), LINK_TEXT_STYLE.fontSize);
	retryFindMessagesPageButton.bgColor = Rgba::TRANSPARENT;
	retryFindMessagesPageButton.bgColorActive = Rgba::TRANSPARENT;
	retryFindMessagesPageButton.bgColorHovered = Rgba::TRANSPARENT;
	retryFindMessagesPageButton.textColor = theme.linkTextColor;
	retryFindMessagesPageButton.font = retryFindMessagesPageButtonFont;
	retryFindMessagesPageButton.OnClick = [this]() {
		HandleRetryFindMessagesPageButtonClicked();
	};

	m_gui.AlignCenterX(retryFindMessagesPageButton.size.x);
	m_gui.DrawButton(retryFindMessagesPageButton);
}

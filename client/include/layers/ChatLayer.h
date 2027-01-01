#pragma once

#include "Gui.h"
#include "ScrollAnchor.h"
#include "auth/LoggedOutEvent.h"
#include "conversations/AllOpenConversationsFoundEvent.h"
#include "conversations/ConversationClosedEvent.h"
#include "conversations/ConversationOpenedEvent.h"
#include "conversations/ConversationReopenedEvent.h"
#include "layer/Layer.h"
#include "messages/AllOpenMessagesReadStatesFoundEvent.h"
#include "messages/CreateMessageFailedEvent.h"
#include "messages/FindMessagesPageFailedEvent.h"
#include "messages/MessageFailures.h"
#include "messages/MessageHistories.h"
#include "messages/MessageCreatedEvent.h"
#include "messages/MessageTextTooLongEvent.h"
#include "messages/MessagesFirstUnreadMatcher.h"
#include "messages/MessagesMarkedReadEvent.h"
#include "messages/MessagesPageFoundEvent.h"
#include "messages/MessagesReadStateFoundEvent.h"
#include "messages/MessagesReadStates.h"
#include "observer/Observer.h"
#include "presences/AllPresencesFoundEvent.h"
#include "presences/AllOpenPresencesFoundEvent.h"
#include "presences/PresencesFoundEvent.h"
#include "presences/Presences.h"
#include "presences/UserOfflineEvent.h"
#include "presences/UserOnlineEvent.h"
#include "Texture.h"
#include "users/UsersSearchedEvent.h"
#include "utils/Debouncer.h"
#include "utils/ExpiringValue.h"
#include "views/ConversationView.h"
#include "views/MessageView.h"
#include "views/PresenceViewStatus.h"
#include "views/UserView.h"

#include <chrono>
#include <cstdint>
#include <string>
#include <vector>

// Forward declarations
class AuthApi;
class ConversationsApi;
class Logger;
class MessagesApi;
class Navigation;
class PresencesApi;
struct TextStyle;
struct Theme;
class ThemeSwitcher;
class UsersApi;

class ChatLayer : public Layer
{
public:
	ChatLayer(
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
	);

	void OnAttach() override;
	void OnDetach() override;
	void OnRender() override;
	void OnUpdate() override;

private:
	const Gui& m_gui;

	Navigation& m_navigation;

	ThemeSwitcher& m_themeSwitcher;

	AuthApi& m_authApi;
	Observer<LoggedOutEvent, ChatLayer> m_loggedOutObserver;

	ConversationsApi& m_conversationsApi;
	Observer<AllOpenConversationsFoundEvent, ChatLayer> m_allOpenConversationsFoundObserver;
	Observer<ConversationClosedEvent, ChatLayer> m_conversationClosedObserver;
	Observer<ConversationOpenedEvent, ChatLayer> m_conversationOpenedObserver;
	Observer<ConversationReopenedEvent, ChatLayer> m_conversationReopenedObserver;

	MessagesApi& m_messagesApi;
	Observer<AllOpenMessagesReadStatesFoundEvent, ChatLayer> m_allOpenMessagesReadStatesFoundObserver;
	Observer<CreateMessageFailedEvent, ChatLayer> m_createMessageFailedObserver;
	Observer<FindMessagesPageFailedEvent, ChatLayer> m_findMessagesPageFailedObserver;
	Observer<MessageCreatedEvent, ChatLayer> m_messageCreatedObserver;
	Observer<MessageTextTooLongEvent, ChatLayer> m_messageTextTooLongObserver;
	Observer<MessagesPageFoundEvent, ChatLayer> m_messagesPageFoundObserver;
	Observer<MessagesMarkedReadEvent, ChatLayer> m_messagesMarkedReadObserver;
	Observer<MessagesReadStateFoundEvent, ChatLayer> m_messagesReadStateFoundObserver;

	PresencesApi& m_presencesApi;
	Observer<AllPresencesFoundEvent, ChatLayer> m_allPresencesFoundObserver;
	Observer<AllOpenPresencesFoundEvent, ChatLayer> m_allOpenPresencesFoundObserver;
	Observer<PresencesFoundEvent, ChatLayer> m_presencesFoundObserver;
	Observer<UserOfflineEvent, ChatLayer> m_userOfflineObserver;
	Observer<UserOnlineEvent, ChatLayer> m_userOnlineObserver;

	UsersApi& m_usersApi;
	Observer<UsersSearchedEvent, ChatLayer> m_usersSearchedObserver;

	// Settings
	bool m_isSettingsDropDownMenuOpen = false;

	// Search
	std::vector<UserView> m_searchedUsers = {};
	std::string m_searchUsersValue = "";
	Debouncer m_searchUsersDebouncer = Debouncer(std::chrono::milliseconds(300));

	// Messages
	std::string m_messageText = "";
	MessageFailures m_messageFailures = {};
	// NOTE: The failed message whose button shows "Copied" for 2 seconds
	ExpiringValue<std::uint64_t> m_copiedMessageFailureId = ExpiringValue<std::uint64_t>(std::chrono::seconds(2));
	MessageHistories m_messageHistories = {};
	MessagesFirstUnreadMatcher m_messagesFirstUnreadMatcher = {};
	MessagesReadStates m_messagesReadStates = {};
	ScrollAnchor m_messagesScrollAnchor = {};

	// Presences
	// NOTE: Every user except the current one whose presence lives in auth api next to the current user
	Presences m_otherUsersPresences = {};

	// Conversations
	std::vector<ConversationView> m_conversations = {};
	std::string m_selectedConversationId = "";

	// Textures
	Texture m_closableImageTexture = {};

	void HandleAllPresencesFound(const AllPresencesFoundEvent& allPresencesFoundEvent);
	void HandleAllOpenPresencesFound(const AllOpenPresencesFoundEvent& allOpenPresencesFoundEvent);
	void HandleAllOpenConversationsFound(const AllOpenConversationsFoundEvent& allOpenConversationsFoundEvent);
	void HandleAllOpenMessagesReadStatesFound(const AllOpenMessagesReadStatesFoundEvent& allOpenMessagesReadStatesFoundEvent);
	void HandleConversationClosed(const ConversationClosedEvent& conversationClosedEvent);
	void HandleConversationOpened(const ConversationOpenedEvent& conversationOpenedEvent);
	void HandleConversationReopened(const ConversationReopenedEvent& conversationReopenedEvent);
	void HandleCreateMessageFailed(const CreateMessageFailedEvent& createMessageFailedEvent);
	void HandleFindMessagesPageFailed(const FindMessagesPageFailedEvent& findMessagesPageFailedEvent);
	void HandleMessageCreated(const MessageCreatedEvent& messageCreatedEvent);
	void HandleMessageTextTooLong(const MessageTextTooLongEvent& messageTextTooLongEvent);
	void HandleMessagesMarkedRead(const MessagesMarkedReadEvent& messagesMarkedReadEvent);
	void HandleMessagesPageFound(const MessagesPageFoundEvent& messagesPageFoundEvent);
	void HandleMessagesReadStateFound(const MessagesReadStateFoundEvent& messagesReadStateFoundEvent);
	void HandleLoggedOut(const LoggedOutEvent& loggedOutEvent);
	void HandlePresencesFound(const PresencesFoundEvent& presencesFoundEvent);
	void HandleUserOffline(const UserOfflineEvent& userOfflineEvent);
	void HandleUserOnline(const UserOnlineEvent& userOnlineEvent);
	void HandleUsersSearched(const UsersSearchedEvent& usersSearchedEvent);
	void HandleCloseConversationButtonClicked(const std::string& conversationId);
	void HandleLogoutButtonClicked();
	void HandleRetryFindMessagesPageButtonClicked();
	void HandleRetrySendMessageButtonClicked(const std::string& text);
	void HandleSendMessageButtonClicked();
	// NOTE: Opens a conversation with the clicked user (the server adds the current user)
	void HandleSearchedUserButtonClicked(const std::string& userId);

	void CreateMessage(std::string conversationId, std::string text);
	void FindAllPresences(const std::string& conversationId);
	[[nodiscard]] const ConversationView* FindConversation(const std::string& conversationId) const;
	[[nodiscard]] const UserView* FindConversationUser(const std::string& conversationId, const std::string& userId) const;
	void FindMessagesReadState(const std::string& conversationId);
	void FindOlderMessagesPage(const std::string& conversationId);
	[[nodiscard]] PresenceViewStatus FindPresenceStatusByUserId(const std::string& userId, const UserView& currentUser) const;
	// NOTE: First user that is not the current user (the current user for a conversation with oneself)
	[[nodiscard]] const UserView* GetDisplayedConversationUser(const ConversationView& conversation, const UserView& currentUser) const;
	// NOTE: Full name with " (you)" after it for the current user
	[[nodiscard]] std::string GetUserDisplayName(const UserView& user, const UserView& currentUser) const;
	[[nodiscard]] std::string GetUserFullName(const UserView& user) const;
	[[nodiscard]] bool IsConversationDisplayed(const std::string& conversationId) const;
	void MarkMessagesRead(const std::string& conversationId);
	void Reset();
	void SelectConversation(const std::string& conversationId);
	void UpsertConversation(const ConversationView& upsertedConversation);

	// NOTE: Draws the user's initials centered in the current container
	void DrawAvatarInitials(const UserView& user, const TextStyle& textStyle, const Theme& theme) const;
	// NOTE: Not const because a click changes the layer
	void DrawMessageFailures(const UserView& currentUser, const Theme& theme);
	// NOTE: Draws over the bottom right corner of an avatar (gray if offline or no presence yet)
	void DrawPresenceDot(const std::string& userId, const Vector2& avatarPosition, const Vector2& avatarSize, const UserView& currentUser, const Theme& theme) const;
	// NOTE: Not const because a click changes the layer
	void DrawRetryFindMessagesPageButton(const Theme& theme);
};

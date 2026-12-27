#pragma once

#include "deserializers/AllOpenMessagesReadStatesFoundByUserIdSocketEventPayloadDeserializer.h"
#include "deserializers/ErrorSocketEventPayloadDeserializer.h"
#include "deserializers/MessageCreatedSocketEventPayloadDeserializer.h"
#include "deserializers/MessagesMarkedReadSocketEventPayloadDeserializer.h"
#include "deserializers/MessagesPageFoundByConversationIdSocketEventPayloadDeserializer.h"
#include "deserializers/MessagesReadStateFoundByConversationIdSocketEventPayloadDeserializer.h"
#include "messages/AllOpenMessagesReadStatesFoundEvent.h"
#include "messages/CreateMessageFailedEvent.h"
#include "messages/FindMessagesPageFailedEvent.h"
#include "messages/MessageCreatedEvent.h"
#include "messages/MessageTextTooLongEvent.h"
#include "messages/MessagesMarkedReadEvent.h"
#include "messages/MessagesPageFoundEvent.h"
#include "messages/MessagesReadStateFoundEvent.h"
#include "observer/IObservable.h"
#include "observer/Subject.h"
#include "serializers/CreateMessageSocketEventSerializer.h"
#include "serializers/FindAllOpenMessagesReadStatesByUserIdSocketEventSerializer.h"
#include "serializers/FindMessagesPageByConversationIdSocketEventSerializer.h"
#include "serializers/FindMessagesReadStateByConversationIdSocketEventSerializer.h"
#include "serializers/MarkMessagesReadSocketEventSerializer.h"
#include "socket/PendingRequests.h"
#include "socket/TcpClient.h"

#include <string>

// Forward declarations
class Logger;

class MessagesApi
{
public:
	struct CreateMessageParams
	{
		std::string conversationId;
		std::string text;
	};

	struct FindMessagesPageParams
	{
		std::string conversationId;
		std::string cursor;
	};

	struct FindMessagesReadStateParams
	{
		std::string conversationId;
	};

	struct MarkMessagesReadParams
	{
		std::string conversationId;
		// NOTE: The newest message id on the screen (every message up to this one is marked read)
		std::string messageId;
	};

	MessagesApi(TcpClient& tcpClient, const Logger& logger);
	~MessagesApi();

	// NOTE: Not copyable because the tcp client keeps a pointer to it
	MessagesApi(const MessagesApi&) = delete;
	MessagesApi& operator=(const MessagesApi&) = delete;

	// NOTE: Exposes observable view only so callers cannot notify
	[[nodiscard]] IObservable<AllOpenMessagesReadStatesFoundEvent>& GetAllOpenMessagesReadStatesFoundSubject();
	[[nodiscard]] IObservable<CreateMessageFailedEvent>& GetCreateMessageFailedSubject();
	[[nodiscard]] IObservable<FindMessagesPageFailedEvent>& GetFindMessagesPageFailedSubject();
	[[nodiscard]] IObservable<MessageCreatedEvent>& GetMessageCreatedSubject();
	[[nodiscard]] IObservable<MessageTextTooLongEvent>& GetMessageTextTooLongSubject();
	[[nodiscard]] IObservable<MessagesMarkedReadEvent>& GetMessagesMarkedReadSubject();
	[[nodiscard]] IObservable<MessagesPageFoundEvent>& GetMessagesPageFoundSubject();
	[[nodiscard]] IObservable<MessagesReadStateFoundEvent>& GetMessagesReadStateFoundSubject();

	void Create(CreateMessageParams createMessageParams);
	void FindAllOpenReadStates();
	void FindPage(FindMessagesPageParams findMessagesPageParams);
	void FindReadState(FindMessagesReadStateParams findMessagesReadStateParams);
	void MarkRead(MarkMessagesReadParams markMessagesReadParams);

private:
	TcpClient& m_tcpClient;

	Subject<AllOpenMessagesReadStatesFoundEvent> m_allOpenMessagesReadStatesFoundSubject = {};
	Subject<CreateMessageFailedEvent> m_createMessageFailedSubject = {};
	Subject<FindMessagesPageFailedEvent> m_findMessagesPageFailedSubject = {};
	Subject<MessageCreatedEvent> m_messageCreatedSubject = {};
	Subject<MessageTextTooLongEvent> m_messageTextTooLongSubject = {};
	Subject<MessagesMarkedReadEvent> m_messagesMarkedReadSubject = {};
	Subject<MessagesPageFoundEvent> m_messagesPageFoundSubject = {};
	Subject<MessagesReadStateFoundEvent> m_messagesReadStateFoundSubject = {};

	// NOTE: The messages the server has not answered yet
	PendingRequests<CreateMessageParams> m_pendingCreateRequests = {};
	// NOTE: The page requests the server has not answered yet
	PendingRequests<FindMessagesPageParams> m_pendingFindPageRequests = {};

	CreateMessageSocketEventSerializer m_createMessageSocketEventSerializer = {};
	MessageCreatedSocketEventPayloadDeserializer m_messageCreatedSocketEventPayloadDeserializer = {};

	ErrorSocketEventPayloadDeserializer m_errorSocketEventPayloadDeserializer = {};

	FindAllOpenMessagesReadStatesByUserIdSocketEventSerializer m_findAllOpenMessagesReadStatesByUserIdSocketEventSerializer = {};
	AllOpenMessagesReadStatesFoundByUserIdSocketEventPayloadDeserializer m_allOpenMessagesReadStatesFoundByUserIdSocketEventPayloadDeserializer = {};

	FindMessagesPageByConversationIdSocketEventSerializer m_findMessagesPageByConversationIdSocketEventSerializer = {};
	MessagesPageFoundByConversationIdSocketEventPayloadDeserializer m_messagesPageFoundByConversationIdSocketEventPayloadDeserializer = {};

	FindMessagesReadStateByConversationIdSocketEventSerializer m_findMessagesReadStateByConversationIdSocketEventSerializer = {};
	MessagesReadStateFoundByConversationIdSocketEventPayloadDeserializer m_messagesReadStateFoundByConversationIdSocketEventPayloadDeserializer = {};

	MarkMessagesReadSocketEventSerializer m_markMessagesReadSocketEventSerializer = {};
	MessagesMarkedReadSocketEventPayloadDeserializer m_messagesMarkedReadSocketEventPayloadDeserializer = {};

	const Logger& m_logger;

	void HandleAck(const TcpClient::AckContext& context);
	void HandleAllOpenMessagesReadStatesFound(const TcpClient::EventContext& context);
	void HandleCreateError(const ErrorSocketEventPayload& errorSocketEventPayload);
	void HandleFindPageError(const ErrorSocketEventPayload& errorSocketEventPayload);
	void HandleError(const TcpClient::EventContext& context);
	void HandleMessageCreated(const TcpClient::EventContext& context);
	void HandleMessagesMarkedRead(const TcpClient::EventContext& context);
	void HandleMessagesPageFound(const TcpClient::EventContext& context);
	void HandleMessagesReadStateFound(const TcpClient::EventContext& context);
};

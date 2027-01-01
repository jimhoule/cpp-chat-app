#include "users/UsersApi.h"

#include "log/Logger.h"

#include <utility>

// **********
// * PUBLIC *
// **********
UsersApi::UsersApi(TcpClient& tcpClient, const Logger& logger)
	: m_tcpClient(tcpClient)
	, m_logger(logger)
{
	m_tcpClient.On(SocketEventName::ERROR, this, &UsersApi::HandleError);
	m_tcpClient.On(SocketEventName::USERS_SEARCHED, this, &UsersApi::HandleUsersSearched);
}

UsersApi::~UsersApi()
{
	m_tcpClient.Off(SocketEventName::ERROR, this);
	m_tcpClient.Off(SocketEventName::USERS_SEARCHED, this);
}

IObservable<UsersSearchedEvent>& UsersApi::GetUsersSearchedSubject()
{
	return m_usersSearchedSubject;
}

void UsersApi::Search(SearchUsersParams searchUsersParams)
{
	// Serializes search users socket event
	SearchUsersSocketEventPayload searchUsersSocketEventPayload(std::move(searchUsersParams.search));
	const SearchUsersSocketEvent searchUsersSocketEvent(std::move(searchUsersSocketEventPayload));
	std::string serializedSearchUsersSocketEvent = m_searchUsersSocketEventSerializer.Serialize(searchUsersSocketEvent);

	// Sends search users socket event
	m_tcpClient.Send(std::move(serializedSearchUsersSocketEvent));
}

// ***********
// * PRIVATE *
// ***********
void UsersApi::HandleError(const TcpClient::EventContext& context)
{
	// Gets error socket event payload
	const ErrorSocketEventPayload errorSocketEventPayload = m_errorSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	switch (errorSocketEventPayload.failedEventName)
	{
		case SocketEventName::SEARCH_USERS:
			m_logger.Warning("Failed to search users, " + errorSocketEventPayload.code);
			break;

		// NOTE: Every api receives every Error so the others are ignored
		default:
			break;
	}
}

void UsersApi::HandleUsersSearched(const TcpClient::EventContext& context)
{
	// Gets users searched socket event payload
	UsersSearchedSocketEventPayload usersSearchedSocketEventPayload = m_usersSearchedSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Sends event to subcriptions
	const UsersSearchedEvent usersSearchedEvent(std::move(usersSearchedSocketEventPayload.users));
	m_usersSearchedSubject.Notify(usersSearchedEvent);
}

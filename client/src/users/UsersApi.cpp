#include "users/UsersApi.h"

#include <utility>

// **********
// * PUBLIC *
// **********
UsersApi::UsersApi(TcpClient& tcpClient, const Logger& logger)
	: m_tcpClient(tcpClient)
	, m_logger(logger)
{
	m_tcpClient.On(SocketEventName::USERS_SEARCHED, this, &UsersApi::HandleUsersSearched);
}

UsersApi::~UsersApi()
{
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
void UsersApi::HandleUsersSearched(const TcpClient::EventContext& context)
{
	// Gets users searched socket event payload
	UsersSearchedSocketEventPayload usersSearchedSocketEventPayload = m_usersSearchedSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Sends event to subcriptions
	const UsersSearchedEvent usersSearchedEvent(std::move(usersSearchedSocketEventPayload.users));
	m_usersSearchedSubject.Notify(usersSearchedEvent);
}

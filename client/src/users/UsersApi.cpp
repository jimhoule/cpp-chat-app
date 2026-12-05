#include "users/UsersApi.h"

// **********
// * PUBLIC *
// **********
UsersApi::UsersApi(TcpClient& tcpClient, Logger& logger)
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

void UsersApi::Search(const SearchUsersParams& searchUsersParams)
{
    // Serializes search users socket event
    const SearchUsersSocketEventPayload searchUsersSocketEventPayload(searchUsersParams.search);
    const SearchUsersSocketEvent searchUsersSocketEvent(searchUsersSocketEventPayload);
    const std::string serializedSearchUsersSocketEvent = m_searchUsersSocketEventSerializer.Serialize(searchUsersSocketEvent);

    // Sends search users socket event
    m_tcpClient.Send(serializedSearchUsersSocketEvent);
}

// ***********
// * PRIVATE *
// ***********
void UsersApi::HandleUsersSearched(const TcpClient::EventContext& context)
{
    // Gets users searched socket event payload
    const UsersSearchedSocketEventPayload usersSearchedSocketEventPayload = m_usersSearchedSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

    // Sends event to subcriptions
    const UsersSearchedEvent usersSearchedEvent(usersSearchedSocketEventPayload.users);
    m_usersSearchedSubject.Notify(usersSearchedEvent);
}

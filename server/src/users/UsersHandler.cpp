#include "users/UsersHandler.h"

#include "users/UsersService.h"

// **********
// * PUBLIC *
// **********
UsersHandler::UsersHandler(TcpServer& tcpServer, UsersService& usersService, Logger& logger)
    : m_tcpServer(tcpServer)
    , m_usersService(usersService)
    , m_logger(logger)
{}

void UsersHandler::HandleSearchUsers(const TcpServer::EventContext& context)
{
    // Gets search users socket event payload
    const SearchUsersSocketEventPayload searchUsersSocketEventPayload = m_searchUsersSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

    // Searches users
    UsersService::SearchUsersDto searchUsersDto = {};
    searchUsersDto.search = searchUsersSocketEventPayload.search;
    const UsersService::UsersResult usersResult = m_usersService.Search(searchUsersDto);
    
    // Serializes users searched socket event
    const UsersSearchedSocketEventPayload usersSearchedSocketEventPayload(usersResult.data);
    const UsersSearchedSocketEvent usersSearchedSocketEvent(usersSearchedSocketEventPayload);
    const std::string serializedUsersSearchedSocketEvent = m_usersSearchedSocketEventSerializer.Serialize(usersSearchedSocketEvent);

    // Sends users searched socket event
    m_tcpServer.SendTo(context.clientSocket, serializedUsersSearchedSocketEvent);
}

#include "users/UsersHandler.h"

#include "users/UsersService.h"

#include <utility>

// **********
// * PUBLIC *
// **********
UsersHandler::UsersHandler(TcpServer& tcpServer, UsersService& usersService, const Logger& logger)
	: m_tcpServer(tcpServer)
	, m_usersService(usersService)
	, m_logger(logger)
{}

void UsersHandler::HandleSearchUsers(const TcpServer::EventContext& context)
{
	// Gets search users socket event payload
	SearchUsersSocketEventPayload searchUsersSocketEventPayload = m_searchUsersSocketEventPayloadDeserializer.Deserialize(context.serializedPayload);

	// Searches users
	UsersService::SearchUsersDto searchUsersDto = {};
	searchUsersDto.search = std::move(searchUsersSocketEventPayload.search);
	UsersService::UsersResult usersResult = m_usersService.Search(searchUsersDto);

	// Serializes users searched socket event
	UsersSearchedSocketEventPayload usersSearchedSocketEventPayload(std::move(usersResult.data));
	const UsersSearchedSocketEvent usersSearchedSocketEvent(std::move(usersSearchedSocketEventPayload));
	const std::string serializedUsersSearchedSocketEvent = m_usersSearchedSocketEventSerializer.Serialize(usersSearchedSocketEvent);

	// Sends users searched socket event
	m_tcpServer.SendTo(context.clientSocket, serializedUsersSearchedSocketEvent);
}

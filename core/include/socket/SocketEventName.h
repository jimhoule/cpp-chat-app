#pragma once

#include <nlohmann/json.hpp>
#include <ostream>
#include <string>

enum class SocketEventName
{
    ERROR,

    // Auth
    AUTHENTICATE,
    AUTHENTICATED,
    LOGIN,
    LOGGEDIN,
    LOGOUT,
    LOGGEDOUT,
    REGISTER,
    REGISTERED,

    // Conversations
    CLOSE_CONVERSATION,
    CONVERSATION_CLOSED,
    OPEN_CONVERSATION,
    CONVERSATION_OPENED,
    CONVERSATION_REOPENED,
    FIND_ALL_OPEN_CONVERSATIONS_BY_USER_ID,
    ALL_OPEN_CONVERSATIONS_FOUND_BY_USER_ID,
    FIND_CONVERSATION_BY_USER_IDS,
    CONVERSATION_FOUND_BY_USER_IDS,

    // Messages
    CREATE_MESSAGE,
    MESSAGE_CREATED,
    FIND_ALL_OPEN_MESSAGES_READ_STATES_BY_USER_ID,
    ALL_OPEN_MESSAGES_READ_STATES_FOUND_BY_USER_ID,
    FIND_MESSAGES_PAGE_BY_CONVERSATION_ID,
    MESSAGES_PAGE_FOUND_BY_CONVERSATION_ID,
    FIND_MESSAGES_READ_STATE_BY_CONVERSATION_ID,
    MESSAGES_READ_STATE_FOUND_BY_CONVERSATION_ID,
    MARK_MESSAGES_READ,
    MESSAGES_MARKED_READ,

    // Presences
    FIND_ALL_OPEN_PRESENCES_BY_USER_ID,
    ALL_OPEN_PRESENCES_FOUND_BY_USER_ID,
    FIND_ALL_PRESENCES_BY_CONVERSATION_ID,
    ALL_PRESENCES_FOUND_BY_CONVERSATION_ID,
    USER_OFFLINE,
    USER_ONLINE,

    // Users
    SEARCH_USERS,
    USERS_SEARCHED
};

/**
 * NOTES:
 *  - Makes the enum travel as a string instead of its position, so adding a value in the middle cannot silently change the meaning of the ones after it
 *  - The strings below are the protocol, ConvertSocketEventNameToString is for logs only
 *  - An unknown name falls back to the first pair instead of throwing, which is what lets Json::GetEnum stay non throwing
 */
NLOHMANN_JSON_SERIALIZE_ENUM(SocketEventName, {
    { SocketEventName::ERROR, "ERROR" },
    
    // Auth
    { SocketEventName::AUTHENTICATE, "AUTHENTICATE" },
    { SocketEventName::AUTHENTICATED, "AUTHENTICATED" },
    { SocketEventName::LOGIN, "LOGIN" },
    { SocketEventName::LOGGEDIN, "LOGGEDIN" },
    { SocketEventName::LOGOUT, "LOGOUT" },
    { SocketEventName::LOGGEDOUT, "LOGGEDOUT" },
    { SocketEventName::REGISTER, "REGISTER" },
    { SocketEventName::REGISTERED, "REGISTERED" },

    // Conversations
    { SocketEventName::CLOSE_CONVERSATION, "CLOSE_CONVERSATION" },
    { SocketEventName::CONVERSATION_CLOSED, "CONVERSATION_CLOSED" },
    { SocketEventName::OPEN_CONVERSATION, "OPEN_CONVERSATION" },
    { SocketEventName::CONVERSATION_OPENED, "CONVERSATION_OPENED" },
    { SocketEventName::CONVERSATION_REOPENED, "CONVERSATION_REOPENED" },
    { SocketEventName::FIND_ALL_OPEN_CONVERSATIONS_BY_USER_ID, "FIND_ALL_OPEN_CONVERSATIONS_BY_USER_ID" },
    { SocketEventName::ALL_OPEN_CONVERSATIONS_FOUND_BY_USER_ID, "ALL_OPEN_CONVERSATIONS_FOUND_BY_USER_ID" },
    { SocketEventName::FIND_CONVERSATION_BY_USER_IDS, "FIND_CONVERSATION_BY_USER_IDS" },
    { SocketEventName::CONVERSATION_FOUND_BY_USER_IDS, "CONVERSATION_FOUND_BY_USER_IDS" },

    // Messages
    { SocketEventName::CREATE_MESSAGE, "CREATE_MESSAGE" },
    { SocketEventName::MESSAGE_CREATED, "MESSAGE_CREATED" },
    { SocketEventName::FIND_ALL_OPEN_MESSAGES_READ_STATES_BY_USER_ID, "FIND_ALL_OPEN_MESSAGES_READ_STATES_BY_USER_ID" },
    { SocketEventName::ALL_OPEN_MESSAGES_READ_STATES_FOUND_BY_USER_ID, "ALL_OPEN_MESSAGES_READ_STATES_FOUND_BY_USER_ID" },
    { SocketEventName::FIND_MESSAGES_PAGE_BY_CONVERSATION_ID, "FIND_MESSAGES_PAGE_BY_CONVERSATION_ID" },
    { SocketEventName::MESSAGES_PAGE_FOUND_BY_CONVERSATION_ID, "MESSAGES_PAGE_FOUND_BY_CONVERSATION_ID" },
    { SocketEventName::FIND_MESSAGES_READ_STATE_BY_CONVERSATION_ID, "FIND_MESSAGES_READ_STATE_BY_CONVERSATION_ID" },
    { SocketEventName::MESSAGES_READ_STATE_FOUND_BY_CONVERSATION_ID, "MESSAGES_READ_STATE_FOUND_BY_CONVERSATION_ID" },
    { SocketEventName::MARK_MESSAGES_READ, "MARK_MESSAGES_READ" },
    { SocketEventName::MESSAGES_MARKED_READ, "MESSAGES_MARKED_READ" },

    // Presences
    { SocketEventName::FIND_ALL_OPEN_PRESENCES_BY_USER_ID, "FIND_ALL_OPEN_PRESENCES_BY_USER_ID" },
    { SocketEventName::ALL_OPEN_PRESENCES_FOUND_BY_USER_ID, "ALL_OPEN_PRESENCES_FOUND_BY_USER_ID" },
    { SocketEventName::FIND_ALL_PRESENCES_BY_CONVERSATION_ID, "FIND_ALL_PRESENCES_BY_CONVERSATION_ID" },
    { SocketEventName::ALL_PRESENCES_FOUND_BY_CONVERSATION_ID, "ALL_PRESENCES_FOUND_BY_CONVERSATION_ID" },
    { SocketEventName::USER_OFFLINE, "USER_OFFLINE" },
    { SocketEventName::USER_ONLINE, "USER_ONLINE" },

    // Users
    { SocketEventName::SEARCH_USERS, "SEARCH_USERS" },
    { SocketEventName::USERS_SEARCHED, "USERS_SEARCHED" }
});

[[nodiscard]] std::string ConvertSocketEventNameToString(SocketEventName socketEventName);

// NOTE: Overloads the stream insertion operator (<<)
std::ostream& operator<<(std::ostream& Os, SocketEventName SocketEventName);

// NOTE:  Overloads concatenation operator for std::string on the left side
std::string operator+(const std::string& string, SocketEventName socketEventName);
// NOTE: Overloads concatenation operator for std::string on the right side
std::string operator+(SocketEventName socketEventName, const std::string& string);
// NOTE: Overloads concatenation operator for c style string on the left side
std::string operator+(const char* cString, SocketEventName socketEventName);
// NOTE: Overloads concatenation operator for c style string on the right side
std::string operator+(SocketEventName socketEventName, const char* cString);

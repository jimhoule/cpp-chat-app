#include "socket/SocketEventName.h"

std::string ConvertSocketEventNameToString(SocketEventName socketEventName)
{
    switch (socketEventName)
    {
        case SocketEventName::ERROR:
            return "ERROR";


        // Auth
        case SocketEventName::AUTHENTICATE:
            return "AUTHENTICATE";

        case SocketEventName::AUTHENTICATED:
            return "AUTHENTICATED";

        case SocketEventName::LOGIN:
            return "LOGIN";

        case SocketEventName::LOGGEDIN:
            return "LOGGEDIN";

        case SocketEventName::LOGOUT:
            return "LOGOUT";

        case SocketEventName::LOGGEDOUT:
            return "LOGGEDOUT";

        case SocketEventName::REGISTER:
            return "REGISTER";

        case SocketEventName::REGISTERED:
            return "REGISTERED";


        // Conversations
        case SocketEventName::CLOSE_CONVERSATION:
            return "CLOSE CONVERSATION";

        case SocketEventName::CONVERSATION_CLOSED:
            return "CONVERSATION CLOSED";

        case SocketEventName::OPEN_CONVERSATION:
            return "OPEN CONVERSATION";

        case SocketEventName::CONVERSATION_OPENED:
            return "CONVERSATION OPENED";

        case SocketEventName::CONVERSATION_REOPENED:
            return "CONVERSATION REOPENED";

        case SocketEventName::FIND_ALL_OPEN_CONVERSATIONS_BY_USER_ID:
            return "FIND ALL OPEN CONVERSATIONS BY USER ID";

        case SocketEventName::ALL_OPEN_CONVERSATIONS_FOUND_BY_USER_ID:
            return "ALL OPEN CONVERSATIONS FOUND BY USER ID";

        case SocketEventName::FIND_CONVERSATION_BY_USER_IDS:
            return "FIND CONVERSATION BY USER IDS";

        case SocketEventName::CONVERSATION_FOUND_BY_USER_IDS:
            return "CONVERSATION FOUND BY USER IDS";


        // Messages
        case SocketEventName::CREATE_MESSAGE:
            return "CREATE MESSAGE";

        case SocketEventName::MESSAGE_CREATED:
            return "MESSAGE CREATED";

        case SocketEventName::FIND_ALL_OPEN_MESSAGES_READ_STATES_BY_USER_ID:
            return "FIND ALL OPEN MESSAGES READ STATES BY USER ID";

        case SocketEventName::ALL_OPEN_MESSAGES_READ_STATES_FOUND_BY_USER_ID:
            return "ALL OPEN MESSAGES READ STATES FOUND BY USER ID";

        case SocketEventName::FIND_MESSAGES_PAGE_BY_CONVERSATION_ID:
            return "FIND MESSAGES PAGE BY CONVERSATION ID";

        case SocketEventName::MESSAGES_PAGE_FOUND_BY_CONVERSATION_ID:
            return "MESSAGES PAGE FOUND BY CONVERSATION ID";

        case SocketEventName::FIND_MESSAGES_READ_STATE_BY_CONVERSATION_ID:
            return "FIND MESSAGES READ STATE BY CONVERSATION ID";

        case SocketEventName::MESSAGES_READ_STATE_FOUND_BY_CONVERSATION_ID:
            return "MESSAGES READ STATE FOUND BY CONVERSATION ID";

        case SocketEventName::MARK_MESSAGES_READ:
            return "MARK MESSAGES READ";

        case SocketEventName::MESSAGES_MARKED_READ:
            return "MESSAGES MARKED READ";

            
        // Presences
        case SocketEventName::FIND_ALL_OPEN_PRESENCES_BY_USER_ID:
            return "FIND ALL OPEN PRESENCES BY USER ID";

        case SocketEventName::ALL_OPEN_PRESENCES_FOUND_BY_USER_ID:
            return "ALL OPEN PRESENCES FOUND BY USER ID";

        case SocketEventName::FIND_ALL_PRESENCES_BY_CONVERSATION_ID:
            return "FIND ALL PRESENCES BY CONVERSATION ID";

        case SocketEventName::ALL_PRESENCES_FOUND_BY_CONVERSATION_ID:
            return "ALL PRESENCES FOUND BY CONVERSATION ID";

        case SocketEventName::USER_OFFLINE:
            return "USER OFFLINE";

        case SocketEventName::USER_ONLINE:
            return "USER ONLINE";


        // Users
        case SocketEventName::SEARCH_USERS:
            return "SEARCH USERS";

        case SocketEventName::USERS_SEARCHED:
            return "USERS SEARCHED";
        

        // NOTE: Handles cases where the enum value might be out of range
        default:
            return "Unknown socket event name";
    }
}

// NOTE: Overloads the stream insertion operator (<<)
std::ostream& operator<<(std::ostream& Os, SocketEventName SocketEventName)
{
    Os << ConvertSocketEventNameToString(SocketEventName);

    // NOTE: Enables chaining
    return Os;
}

// NOTE: Overloads concatenation operator for std::string on the left side
std::string operator+(const std::string& string, SocketEventName socketEventName)
{
    return string + ConvertSocketEventNameToString(socketEventName);
}

// NOTE: Overloads concatenation operator for std::string on the right side
std::string operator+(SocketEventName socketEventName, const std::string& string)
{
    return ConvertSocketEventNameToString(socketEventName) + string;
}

// NOTE: Overloads concatenation operator for c style string on the left side
std::string operator+(const char* cString, SocketEventName socketEventName)
{
    return std::string(cString) + ConvertSocketEventNameToString(socketEventName);
}

// NOTE: Overloads concatenation operator for c style string on the right side
std::string operator+(SocketEventName socketEventName, const char* cString)
{
    return ConvertSocketEventNameToString(socketEventName) + cString;
}

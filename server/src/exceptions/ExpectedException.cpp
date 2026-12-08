#include "exceptions/ExpectedException.h"

// **********
// * PUBLIC *
// **********
ExpectedException::ExpectedException(SocketErrorCode socketErrorCode, const std::string& message)
	: std::runtime_error(message)
	, m_socketErrorCode(socketErrorCode)
{}

SocketErrorCode ExpectedException::GetSocketErrorCode() const
{
	return m_socketErrorCode;
}

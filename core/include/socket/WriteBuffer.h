#pragma once

#include <string>

/**
 * NOTES:
 * 	- Bytes waiting to be sent on one socket (the write side counterpart of Framer)
 * 	- send() on a non-blocking socket only takes what fits and the rest waits here until socket has room again
 */
class WriteBuffer
{
public:
	// NOTE: Appends behind the bytes already waiting so frames always go out in order
	void Append(const std::string& bytes);
	void Clear();
	[[nodiscard]] bool IsEmpty() const;
	/**
	 * NOTES:
	 * 	- Sends what fits and keeps the rest (true even when bytes are still waiting)
	 * 	- False on a real error (peer gone) and errno is left set for the caller to log
	 */
	[[nodiscard]] bool Send(int socket);

private:
	std::string m_bytes = "";
};

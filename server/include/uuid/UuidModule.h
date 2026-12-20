#pragma once

#include "log/Logger.h"
#include "uuid/UuidService.h"

class UuidModule
{
public:
	UuidModule();

	// NOTE: Not copyable because its members keep references to each other
	UuidModule(const UuidModule&) = delete;
	UuidModule& operator=(const UuidModule&) = delete;

	[[nodiscard]] UuidService& GetService();

private:
	Logger m_uuidProviderLogger;
	Logger m_uuidServiceLogger;

	UuidService m_uuidService;
};
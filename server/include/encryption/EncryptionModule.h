#pragma once

#include "log/Logger.h"
#include "encryption/EncryptionService.h"

class EncryptionModule
{
public:
	EncryptionModule();

	// NOTE: Not copyable because its members keep references to each other
	EncryptionModule(const EncryptionModule&) = delete;
	EncryptionModule& operator=(const EncryptionModule&) = delete;

	[[nodiscard]] EncryptionService& GetService();

private:
	Logger m_encryptionProviderLogger;
	Logger m_encryptionServiceLogger;

	EncryptionService m_encryptionService;
};
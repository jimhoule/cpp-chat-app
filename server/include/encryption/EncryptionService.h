#pragma once

#include "encryption/providers/IEncryptionProvider.h"

#include <memory>
#include <string>

// Forward declarations
class Logger;

class EncryptionService
{
public:
	struct EncryptStringDto
	{
		std::string string;
	};

	struct VerifyStringDto
	{
		std::string string;
		std::string hashedString;

	};

	EncryptionService(std::unique_ptr<IEncryptionProvider> encryptionProvider, const Logger& logger);

	[[nodiscard]] std::string Encrypt(const EncryptStringDto& encryptStringDto) const;
	[[nodiscard]] bool Verify(const VerifyStringDto& verifyStringDto) const;

private:
	std::unique_ptr<IEncryptionProvider> m_encryptionProvider = nullptr;

	/**
	 * NOTES:
	 * 	- Borrowed from the module, which owns it and outlives this service
	 * 	- Not used yet, kept so every class takes its logger the same way (drop [[maybe_unused]] once it logs)
	 */
	[[maybe_unused]] const Logger& m_logger;
};

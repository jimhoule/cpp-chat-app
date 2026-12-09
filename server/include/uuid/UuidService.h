#pragma once

#include "uuid/providers/IUuidProvider.h"

#include <memory>
#include <string>

// Forward declarations
class Logger;

class UuidService
{
public:
	UuidService(std::unique_ptr<IUuidProvider> uuidProvider, const Logger& logger);

	[[nodiscard]] std::string Generate() const;

private:
	std::unique_ptr<IUuidProvider> m_uuidProvider = nullptr;

	/**
	 * NOTES:
	 * 	- Borrowed from the module, which owns it and outlives this service
	 * 	- Not used yet, kept so every class takes its logger the same way (drop [[maybe_unused]] once it logs)
	 */
	[[maybe_unused]] const Logger& m_logger;
};

#pragma once

#include "uuid/providers/IUuidProvider.h"

#include <string>

class Logger;

class StduuidlibUuidProvider : public IUuidProvider
{
public:
	StduuidlibUuidProvider(const Logger& logger);

	[[nodiscard]] std::string Generate() const override;

private:
	/**
	 * NOTES:
	 * 	- Borrowed from the module, which owns it and outlives this provider
	 * 	- Not used yet, kept so every class takes its logger the same way (drop [[maybe_unused]] once it logs)
	 */
	[[maybe_unused]] const Logger& m_logger;
};

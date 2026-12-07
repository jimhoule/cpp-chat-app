#pragma once

#include <string>

class Texture
{
  public:
	enum class LoadResult
	{
		OK,
		// NOTE: File missing or not a readable image (ex: client not started from build/client)
		FILE_NOT_READABLE,
		UNSUPPORTED_CHANNEL_COUNT
	};

	Texture() = default;

	[[nodiscard]] unsigned int GetId() const;
	[[nodiscard]] unsigned int GetUnit() const;

	[[nodiscard]] LoadResult Load(const std::string &filePath, const unsigned int unit);
	void Destroy() const;
	void Bind() const;
	void Unbind() const;

	[[nodiscard]] std::string ConvertLoadResultToString(LoadResult loadResult) const;

  private:
	unsigned int m_id = 0;
	unsigned int m_unit = 0;
};

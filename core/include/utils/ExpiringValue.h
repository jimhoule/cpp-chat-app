#pragma once

#include <chrono>
#include <optional>
#include <utility>


/**
 * NOTES:
 * 	- Remembers one value for a limited time
 * 	- Every function stays in the header because a template class cannot have a .cpp file
 */
template<typename TValue>
class ExpiringValue
{
public:
	ExpiringValue(std::chrono::milliseconds duration)
		: m_duration(duration)
	{}

	// NOTE: False if another value was set or if the time has passed
	[[nodiscard]] bool Matches(const TValue& value) const
	{
		if (m_value != value)
		{
			return false;
		}

		return std::chrono::steady_clock::now() - m_setAt < m_duration;
	}

	void Reset()
	{
		m_value = std::nullopt;
		m_setAt ={};
	}

	// NOTE: Replaces the previous value and restarts the time
	void Set(TValue value)
	{
		m_value = std::move(value);
		m_setAt = std::chrono::steady_clock::now();
	}

private:
	std::optional<TValue> m_value = std::nullopt;
	std::chrono::milliseconds m_duration = {};
	std::chrono::steady_clock::time_point m_setAt = {};
};

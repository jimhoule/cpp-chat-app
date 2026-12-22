#pragma once

#include <chrono>
#include <functional>
#include <string>
#include <vector>

/**
 * NOTES:
 * 	- Runs each task every time its own interval passes
 * 	- Update() is called on every pass of a loop and runs only the tasks that are due
 */
class IntervalScheduler
{
public:
	enum class AddResult
	{
		OK,
		EMPTY_TASK,
		NON_POSITIVE_INTERVAL
	};

	using Task = std::function<void()>;

	// NOTE: The first run comes one interval after Add()
	[[nodiscard]] AddResult Add(std::chrono::seconds interval, Task Run);
	void Update();

	[[nodiscard]] std::string ConvertAddResultToString(AddResult addResult) const;

private:
	struct ScheduledTask
	{
		std::chrono::seconds interval = {};
		std::chrono::steady_clock::time_point nextRunAt = {};
		Task Run = nullptr;
	};

	std::vector<ScheduledTask> m_scheduledTasks = {};
};

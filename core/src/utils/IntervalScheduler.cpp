#include "utils/IntervalScheduler.h"

#include <utility>

// **********
// * PUBLIC *
// **********
IntervalScheduler::AddResult IntervalScheduler::Add(std::chrono::seconds interval, Task Run)
{
	if (!Run)
	{
		return AddResult::EMPTY_TASK;
	}

	if (interval <= std::chrono::seconds(0))
	{
		return AddResult::NON_POSITIVE_INTERVAL;
	}

	ScheduledTask scheduledTask = {};
	scheduledTask.interval = interval;
	// NOTE: The first run comes one interval from now
	scheduledTask.nextRunAt = std::chrono::steady_clock::now() + interval;
	scheduledTask.Run = std::move(Run);

	m_scheduledTasks.push_back(std::move(scheduledTask));

	return AddResult::OK;
}

void IntervalScheduler::Update()
{
	const std::chrono::steady_clock::time_point now = std::chrono::steady_clock::now();

	for (ScheduledTask& scheduledTask : m_scheduledTasks)
	{
		// NOTE: Task is not due yet
		if (scheduledTask.nextRunAt > now)
		{
			continue;
		}

		// NOTE: Counted from the planned time so a late run does not push every later run back
		scheduledTask.nextRunAt += scheduledTask.interval;

		// NOTE: After a long stall the missed runs are skipped instead of run back to back
		if (scheduledTask.nextRunAt <= now)
		{
			scheduledTask.nextRunAt = now + scheduledTask.interval;
		}

		scheduledTask.Run();
	}
}

std::string IntervalScheduler::ConvertAddResultToString(AddResult addResult) const
{
	switch (addResult)
	{
		case AddResult::OK:
			return "OK";

		case AddResult::EMPTY_TASK:
			return "EMPTY TASK";

		case AddResult::NON_POSITIVE_INTERVAL:
			return "NON POSITIVE INTERVAL";

		default:
			return "Unknown add result";
	}
}

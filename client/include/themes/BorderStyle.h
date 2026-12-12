#pragma once

/**
 * NOTES:
 * 	- Same in every theme
 * 	- The color comes from the current Theme
 */
struct BorderStyle
{
	float height;

	// NOTE: height of 0.0f means it is unset
	[[nodiscard]] constexpr bool IsComplete() const
	{
		return height != 0.0f;
	}
};

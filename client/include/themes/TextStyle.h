#pragma once

#include "Gui.h"

/**
 * NOTES:
 * 	- Same in every theme
 * 	- The color comes from the current Theme
 */
struct TextStyle
{
	float height;
	Gui::FontWeight weight;

	/**
	 * NOTES:
	 * 	- height of 0.0f means it is left unset (Gui::UNSET is -1.0f)
	 * 	- weight has no unset value (both FontWeight values are real)
	 */
	[[nodiscard]] constexpr bool IsComplete() const
	{
		return height != 0.0f;
	}
};

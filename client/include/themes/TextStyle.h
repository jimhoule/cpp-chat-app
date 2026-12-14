#pragma once

#include "Gui.h"

/**
 * NOTES:
 * 	- Same in every theme
 * 	- The color comes from the current Theme
 */
struct TextStyle
{
	float fontSize;
	Gui::Font::Weight fontWeight;

	/**
	 * NOTES:
	 * 	- fontSize of 0.0f means it is left unset (Gui::UNSET is -1.0f)
	 * 	- fontWeight has no unset value (both Font::Weight values are real)
	 */
	[[nodiscard]] constexpr bool IsComplete() const
	{
		return fontSize != 0.0f;
	}
};

#pragma once

#include "themes/BorderStyle.h"

constexpr BorderStyle CreateOutlineBorderStyle()
{
	BorderStyle borderStyle = {};
	borderStyle.height = 1.0f;

	return borderStyle;
}

inline constexpr BorderStyle OUTLINE_BORDER_STYLE = CreateOutlineBorderStyle();
static_assert(OUTLINE_BORDER_STYLE.IsComplete(), "OUTLINE_BORDER_STYLE leaves a value unset");

constexpr BorderStyle CreateRingBorderStyle()
{
	BorderStyle borderStyle = {};
	borderStyle.height = 2.0f;

	return borderStyle;
}

inline constexpr BorderStyle RING_BORDER_STYLE = CreateRingBorderStyle();
static_assert(RING_BORDER_STYLE.IsComplete(), "RING_BORDER_STYLE leaves a value unset");

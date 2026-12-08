#pragma once

#include "color/Rgba.h"

struct Theme
{
public:
	// Surfaces
	Rgba windowBackgroundColor;
	Rgba surfaceColor;
	Rgba surfaceHoveredColor;
	Rgba selectedColor;
	Rgba inputBackgroundColor;
	Rgba borderColor;
	Rgba dividerColor;

	// Text
	Rgba textColor;
	Rgba mutedTextColor;
	Rgba placeholderTextColor;
	Rgba linkTextColor;
	Rgba brandTextColor;

	// Primary button
	Rgba primaryButtonColor;
	Rgba primaryButtonHoveredColor;
	Rgba primaryButtonActiveColor;
	Rgba primaryButtonTextColor;

	// Icons
	Rgba iconColor;
	Rgba iconHoveredColor;

	/**
	 * NOTES:
	 * 	- Unread
	 * 	- both for the badge and the divider
	 */
	Rgba unreadColor;
	Rgba unreadTextColor;

	// Presence
	Rgba presenceOnlineColor;
	Rgba presenceOfflineColor;

	// Scrollbar
	Rgba scrollbarColor;
	Rgba scrollbarHoveredColor;

	// Modal
	Rgba modalBackdropColor;

	/**
	 * NOTES:
	 * 	- Only place listing every member
	 * 	- A theme leaving one unset fails its static_assert in Themes.h
	 */
	[[nodiscard]] constexpr bool IsComplete() const
	{
		return (
			!windowBackgroundColor.IsEmpty() &&
			!surfaceColor.IsEmpty() &&
			!surfaceHoveredColor.IsEmpty() &&
			!selectedColor.IsEmpty() &&
			!inputBackgroundColor.IsEmpty() &&
			!borderColor.IsEmpty() &&
			!dividerColor.IsEmpty() &&
			!textColor.IsEmpty() &&
			!mutedTextColor.IsEmpty() &&
			!placeholderTextColor.IsEmpty() &&
			!linkTextColor.IsEmpty() &&
			!brandTextColor.IsEmpty() &&
			!primaryButtonColor.IsEmpty() &&
			!primaryButtonHoveredColor.IsEmpty() &&
			!primaryButtonActiveColor.IsEmpty() &&
			!primaryButtonTextColor.IsEmpty() &&
			!iconColor.IsEmpty() &&
			!iconHoveredColor.IsEmpty() &&
			!unreadColor.IsEmpty() &&
			!unreadTextColor.IsEmpty() &&
			!presenceOnlineColor.IsEmpty() &&
			!presenceOfflineColor.IsEmpty() &&
			!scrollbarColor.IsEmpty() &&
			!scrollbarHoveredColor.IsEmpty() &&
			!modalBackdropColor.IsEmpty()
		);
	}
};

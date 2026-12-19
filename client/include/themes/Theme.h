#pragma once

#include "color/Rgba.h"

struct Theme
{
public:
	// Surfaces
	Rgba windowBackgroundColor;
	Rgba surfaceColor;
	Rgba surfaceColorHovered;
	Rgba surfaceColorSelected;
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
	Rgba primaryButtonColorHovered;
	Rgba primaryButtonColorActive;
	Rgba primaryButtonTextColor;

	// Icons
	Rgba iconColor;
	Rgba iconColorHovered;

	/**
	 * NOTES:
	 * 	- Unread
	 * 	- both for the badge and the divider
	 */
	Rgba unreadColor;
	Rgba unreadTextColor;

	// Avatar
	Rgba avatarColor;

	// Presence
	Rgba presenceOnlineColor;
	Rgba presenceOfflineColor;

	// Scrollbar
	Rgba scrollbarColor;
	Rgba scrollbarColorHovered;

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
			!surfaceColorHovered.IsEmpty() &&
			!surfaceColorSelected.IsEmpty() &&
			!inputBackgroundColor.IsEmpty() &&
			!borderColor.IsEmpty() &&
			!dividerColor.IsEmpty() &&
			!textColor.IsEmpty() &&
			!mutedTextColor.IsEmpty() &&
			!placeholderTextColor.IsEmpty() &&
			!linkTextColor.IsEmpty() &&
			!brandTextColor.IsEmpty() &&
			!primaryButtonColor.IsEmpty() &&
			!primaryButtonColorHovered.IsEmpty() &&
			!primaryButtonColorActive.IsEmpty() &&
			!primaryButtonTextColor.IsEmpty() &&
			!iconColor.IsEmpty() &&
			!iconColorHovered.IsEmpty() &&
			!unreadColor.IsEmpty() &&
			!unreadTextColor.IsEmpty() &&
			!avatarColor.IsEmpty() &&
			!presenceOnlineColor.IsEmpty() &&
			!presenceOfflineColor.IsEmpty() &&
			!scrollbarColor.IsEmpty() &&
			!scrollbarColorHovered.IsEmpty() &&
			!modalBackdropColor.IsEmpty()
		);
	}
};

#pragma once

#include "themes/ColorPalette.h"
#include "themes/Theme.h"

constexpr Theme CreateDarkTheme()
{
	Theme theme = {};
	theme.windowBackgroundColor = ColorPalette::INK_900;
	theme.surfaceColor = ColorPalette::INK_850;
	theme.surfaceColorHovered = ColorPalette::INK_800;
	theme.surfaceColorSelected = ColorPalette::INDIGO_900;
	theme.inputBackgroundColor = ColorPalette::INK_950;
	theme.borderColor = ColorPalette::INK_700;
	theme.dividerColor = ColorPalette::INK_800;
	theme.textColor = ColorPalette::STEEL_150;
	theme.mutedTextColor = ColorPalette::STEEL_400;
	theme.placeholderTextColor = ColorPalette::STEEL_450;
	theme.linkTextColor = ColorPalette::INDIGO_300;
	theme.brandTextColor = ColorPalette::INDIGO_400;
	theme.primaryButtonColor = ColorPalette::INDIGO_600;
	theme.primaryButtonColorHovered = ColorPalette::INDIGO_500;
	theme.primaryButtonColorActive = ColorPalette::INDIGO_700;
	theme.primaryButtonTextColor = ColorPalette::WHITE;
	theme.iconColor = ColorPalette::STEEL_350;
	theme.iconColorHovered = ColorPalette::WHITE;
	theme.unreadColor = ColorPalette::ROSE_600;
	theme.unreadTextColor = ColorPalette::WHITE;
	theme.avatarColor = ColorPalette::INDIGO_700;
	theme.presenceOnlineColor = ColorPalette::GREEN_500;
	theme.presenceOfflineColor = ColorPalette::GRAY_500;
	theme.scrollbarColor = ColorPalette::INK_600;
	theme.scrollbarColorHovered = ColorPalette::STEEL_700;
	theme.modalBackdropColor = ColorPalette::BLACK_ALPHA_60;

	return theme;
}

inline constexpr Theme DARK_THEME = CreateDarkTheme();
static_assert(DARK_THEME.IsComplete(), "DARK_THEME leaves a color unset");

constexpr Theme CreateLightTheme()
{
	Theme theme = {};
	theme.windowBackgroundColor = ColorPalette::STEEL_50;
	theme.surfaceColor = ColorPalette::WHITE;
	theme.surfaceColorHovered = ColorPalette::STEEL_100;
	theme.surfaceColorSelected = ColorPalette::INDIGO_50;
	theme.inputBackgroundColor = ColorPalette::WHITE;
	theme.borderColor = ColorPalette::STEEL_250;
	theme.dividerColor = ColorPalette::STEEL_200;
	theme.textColor = ColorPalette::INK_900;
	theme.mutedTextColor = ColorPalette::STEEL_700;
	theme.placeholderTextColor = ColorPalette::STEEL_600;
	theme.linkTextColor = ColorPalette::INDIGO_700;
	theme.brandTextColor = ColorPalette::INDIGO_600;
	theme.primaryButtonColor = ColorPalette::INDIGO_600;
	theme.primaryButtonColorHovered = ColorPalette::INDIGO_700;
	theme.primaryButtonColorActive = ColorPalette::INDIGO_800;
	theme.primaryButtonTextColor = ColorPalette::WHITE;
	theme.iconColor = ColorPalette::STEEL_700;
	theme.iconColorHovered = ColorPalette::INK_900;
	theme.unreadColor = ColorPalette::ROSE_600;
	theme.unreadTextColor = ColorPalette::WHITE;
	theme.avatarColor = ColorPalette::INDIGO_300;
	theme.presenceOnlineColor = ColorPalette::GREEN_600;
	theme.presenceOfflineColor = ColorPalette::STEEL_500;
	theme.scrollbarColor = ColorPalette::STEEL_300;
	theme.scrollbarColorHovered = ColorPalette::STEEL_400;
	theme.modalBackdropColor = ColorPalette::INK_900_ALPHA_40;

	return theme;
}

inline constexpr Theme LIGHT_THEME = CreateLightTheme();
static_assert(LIGHT_THEME.IsComplete(), "LIGHT_THEME leaves a color unset");

constexpr Theme CreateNeonTheme()
{
	Theme theme = {};
	theme.windowBackgroundColor = ColorPalette::VOID_950;
	theme.surfaceColor = ColorPalette::VOID_900;
	theme.surfaceColorHovered = ColorPalette::VOID_850;
	theme.surfaceColorSelected = ColorPalette::VIOLET_900;
	theme.inputBackgroundColor = ColorPalette::VOID_925;
	theme.borderColor = ColorPalette::VOID_700;
	theme.dividerColor = ColorPalette::VOID_800;
	theme.textColor = ColorPalette::LAVENDER_50;
	theme.mutedTextColor = ColorPalette::LAVENDER_300;
	theme.placeholderTextColor = ColorPalette::LAVENDER_400;
	theme.linkTextColor = ColorPalette::NEON_CYAN;
	theme.brandTextColor = ColorPalette::NEON_CYAN;
	theme.primaryButtonColor = ColorPalette::NEON_MAGENTA;
	theme.primaryButtonColorHovered = ColorPalette::NEON_MAGENTA_LIGHT;
	theme.primaryButtonColorActive = ColorPalette::NEON_MAGENTA_DARK;
	theme.primaryButtonTextColor = ColorPalette::VOID_950;
	theme.iconColor = ColorPalette::LAVENDER_350;
	theme.iconColorHovered = ColorPalette::NEON_CYAN;
	theme.unreadColor = ColorPalette::NEON_YELLOW;
	theme.unreadTextColor = ColorPalette::VOID_950;
	theme.avatarColor = ColorPalette::VOID_600;
	theme.presenceOnlineColor = ColorPalette::NEON_GREEN;
	theme.presenceOfflineColor = ColorPalette::LAVENDER_600;
	theme.scrollbarColor = ColorPalette::VOID_600;
	theme.scrollbarColorHovered = ColorPalette::LAVENDER_600;
	theme.modalBackdropColor = ColorPalette::BLACK_ALPHA_60;

	return theme;
}

inline constexpr Theme NEON_THEME = CreateNeonTheme();
static_assert(NEON_THEME.IsComplete(), "NEON_THEME leaves a color unset");

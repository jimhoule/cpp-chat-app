#pragma once

#include "Gui.h"
#include "themes/TextStyle.h"

constexpr TextStyle CreateTitleTextStyle()
{
	TextStyle textStyle = {};
	textStyle.height = 40.0f;
	textStyle.weight = Gui::FontWeight::BOLD;

	return textStyle;
}

inline constexpr TextStyle TITLE_TEXT_STYLE = CreateTitleTextStyle();
static_assert(TITLE_TEXT_STYLE.IsComplete(), "TITLE_TEXT_STYLE leaves a value unset");

constexpr TextStyle CreateUnreadConversationNameTextStyle()
{
	TextStyle textStyle = {};
	textStyle.height = Gui::UNSET;
	textStyle.weight = Gui::FontWeight::BOLD;

	return textStyle;
}

inline constexpr TextStyle UNREAD_CONVERSATION_NAME_TEXT_STYLE = CreateUnreadConversationNameTextStyle();
static_assert(UNREAD_CONVERSATION_NAME_TEXT_STYLE.IsComplete(), "UNREAD_CONVERSATION_NAME_TEXT_STYLE leaves a value unset");

constexpr TextStyle CreateUnreadBadgeTextStyle()
{
	TextStyle textStyle = {};
	textStyle.height = Gui::UNSET;
	textStyle.weight = Gui::FontWeight::BOLD;

	return textStyle;
}

inline constexpr TextStyle UNREAD_BADGE_TEXT_STYLE = CreateUnreadBadgeTextStyle();
static_assert(UNREAD_BADGE_TEXT_STYLE.IsComplete(), "UNREAD_BADGE_TEXT_STYLE leaves a value unset");

constexpr TextStyle CreateUnreadDividerTextStyle()
{
	TextStyle textStyle = {};
	textStyle.height = Gui::UNSET;
	textStyle.weight = Gui::FontWeight::BOLD;

	return textStyle;
}

inline constexpr TextStyle UNREAD_DIVIDER_TEXT_STYLE = CreateUnreadDividerTextStyle();
static_assert(UNREAD_DIVIDER_TEXT_STYLE.IsComplete(), "UNREAD_DIVIDER_TEXT_STYLE leaves a value unset");

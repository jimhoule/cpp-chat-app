#pragma once

#include "Gui.h"
#include "themes/TextStyle.h"

// Body
constexpr TextStyle CreateBodyTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 14.0f;
	textStyle.fontWeight = Gui::Font::Weight::REGULAR;

	return textStyle;
}

inline constexpr TextStyle BODY_TEXT_STYLE = CreateBodyTextStyle();
static_assert(BODY_TEXT_STYLE.IsComplete(), "BODY_TEXT_STYLE leaves a value unset");

// Splash brand
constexpr TextStyle CreateSplashBrandTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 44.0f;
	textStyle.fontWeight = Gui::Font::Weight::BOLD;

	return textStyle;
}

inline constexpr TextStyle SPLASH_BRAND_TEXT_STYLE = CreateSplashBrandTextStyle();
static_assert(SPLASH_BRAND_TEXT_STYLE.IsComplete(), "SPLASH_BRAND_TEXT_STYLE leaves a value unset");

// Form brand
constexpr TextStyle CreateFormBrandTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 42.0f;
	textStyle.fontWeight = Gui::Font::Weight::BOLD;

	return textStyle;
}

inline constexpr TextStyle FORM_BRAND_TEXT_STYLE = CreateFormBrandTextStyle();
static_assert(FORM_BRAND_TEXT_STYLE.IsComplete(), "FORM_BRAND_TEXT_STYLE leaves a value unset");

// Form body (subtitle and inputs)
constexpr TextStyle CreateFormBodyTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 18.0f;
	textStyle.fontWeight = Gui::Font::Weight::REGULAR;

	return textStyle;
}

inline constexpr TextStyle FORM_BODY_TEXT_STYLE = CreateFormBodyTextStyle();
static_assert(FORM_BODY_TEXT_STYLE.IsComplete(), "FORM_BODY_TEXT_STYLE leaves a value unset");

// Form button
constexpr TextStyle CreateFormButtonTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 18.0f;
	textStyle.fontWeight = Gui::Font::Weight::BOLD;

	return textStyle;
}

inline constexpr TextStyle FORM_BUTTON_TEXT_STYLE = CreateFormButtonTextStyle();
static_assert(FORM_BUTTON_TEXT_STYLE.IsComplete(), "FORM_BUTTON_TEXT_STYLE leaves a value unset");

// Form link
constexpr TextStyle CreateFormLinkTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 16.0f;
	textStyle.fontWeight = Gui::Font::Weight::REGULAR;

	return textStyle;
}

inline constexpr TextStyle FORM_LINK_TEXT_STYLE = CreateFormLinkTextStyle();
static_assert(FORM_LINK_TEXT_STYLE.IsComplete(), "FORM_LINK_TEXT_STYLE leaves a value unset");

// Navbar brand
constexpr TextStyle CreateNavbarBrandTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 22.0f;
	textStyle.fontWeight = Gui::Font::Weight::BOLD;

	return textStyle;
}

inline constexpr TextStyle NAVBAR_BRAND_TEXT_STYLE = CreateNavbarBrandTextStyle();
static_assert(NAVBAR_BRAND_TEXT_STYLE.IsComplete(), "NAVBAR_BRAND_TEXT_STYLE leaves a value unset");

// Button
constexpr TextStyle CreateButtonTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 14.0f;
	textStyle.fontWeight = Gui::Font::Weight::BOLD;

	return textStyle;
}

inline constexpr TextStyle BUTTON_TEXT_STYLE = CreateButtonTextStyle();
static_assert(BUTTON_TEXT_STYLE.IsComplete(), "BUTTON_TEXT_STYLE leaves a value unset");

// Link
constexpr TextStyle CreateLinkTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 13.0f;
	textStyle.fontWeight = Gui::Font::Weight::REGULAR;

	return textStyle;
}

inline constexpr TextStyle LINK_TEXT_STYLE = CreateLinkTextStyle();
static_assert(LINK_TEXT_STYLE.IsComplete(), "LINK_TEXT_STYLE leaves a value unset");

// Section label
constexpr TextStyle CreateSectionLabelTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 11.0f;
	textStyle.fontWeight = Gui::Font::Weight::BOLD;

	return textStyle;
}

inline constexpr TextStyle SECTION_LABEL_TEXT_STYLE = CreateSectionLabelTextStyle();
static_assert(SECTION_LABEL_TEXT_STYLE.IsComplete(), "SECTION_LABEL_TEXT_STYLE leaves a value unset");

// Avatar initals
constexpr TextStyle CreateAvatarInitialsTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 13.0f;
	textStyle.fontWeight = Gui::Font::Weight::BOLD;

	return textStyle;
}

inline constexpr TextStyle AVATAR_INITIALS_TEXT_STYLE = CreateAvatarInitialsTextStyle();
static_assert(AVATAR_INITIALS_TEXT_STYLE.IsComplete(), "AVATAR_INITIALS_TEXT_STYLE leaves a value unset");

// Small avatar initals
constexpr TextStyle CreateSmallAvatarInitialsTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 12.0f;
	textStyle.fontWeight = Gui::Font::Weight::BOLD;

	return textStyle;
}

inline constexpr TextStyle SMALL_AVATAR_INITIALS_TEXT_STYLE = CreateSmallAvatarInitialsTextStyle();
static_assert(SMALL_AVATAR_INITIALS_TEXT_STYLE.IsComplete(), "SMALL_AVATAR_INITIALS_TEXT_STYLE leaves a value unset");

// Unread conversation name
constexpr TextStyle CreateUnreadConversationNameTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = Gui::UNSET;
	textStyle.fontWeight = Gui::Font::Weight::BOLD;

	return textStyle;
}

inline constexpr TextStyle UNREAD_CONVERSATION_NAME_TEXT_STYLE = CreateUnreadConversationNameTextStyle();
static_assert(UNREAD_CONVERSATION_NAME_TEXT_STYLE.IsComplete(), "UNREAD_CONVERSATION_NAME_TEXT_STYLE leaves a value unset");

// Unread badge
constexpr TextStyle CreateUnreadBadgeTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 11.0f;
	textStyle.fontWeight = Gui::Font::Weight::BOLD;

	return textStyle;
}

inline constexpr TextStyle UNREAD_BADGE_TEXT_STYLE = CreateUnreadBadgeTextStyle();
static_assert(UNREAD_BADGE_TEXT_STYLE.IsComplete(), "UNREAD_BADGE_TEXT_STYLE leaves a value unset");

// Unread divider
constexpr TextStyle CreateUnreadDividerTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 12.0f;
	textStyle.fontWeight = Gui::Font::Weight::BOLD;

	return textStyle;
}

inline constexpr TextStyle UNREAD_DIVIDER_TEXT_STYLE = CreateUnreadDividerTextStyle();
static_assert(UNREAD_DIVIDER_TEXT_STYLE.IsComplete(), "UNREAD_DIVIDER_TEXT_STYLE leaves a value unset");

// Header name
constexpr TextStyle CreateHeaderNameTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 14.0f;
	textStyle.fontWeight = Gui::Font::Weight::BOLD;

	return textStyle;
}

inline constexpr TextStyle HEADER_NAME_TEXT_STYLE = CreateHeaderNameTextStyle();
static_assert(HEADER_NAME_TEXT_STYLE.IsComplete(), "HEADER_NAME_TEXT_STYLE leaves a value unset");

// Header status
constexpr TextStyle CreateHeaderStatusTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 13.0f;
	textStyle.fontWeight = Gui::Font::Weight::REGULAR;

	return textStyle;
}

inline constexpr TextStyle HEADER_STATUS_TEXT_STYLE = CreateHeaderStatusTextStyle();
static_assert(HEADER_STATUS_TEXT_STYLE.IsComplete(), "HEADER_STATUS_TEXT_STYLE leaves a value unset");

// Message sender
constexpr TextStyle CreateMessageSenderTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 14.0f;
	textStyle.fontWeight = Gui::Font::Weight::BOLD;

	return textStyle;
}

inline constexpr TextStyle MESSAGE_SENDER_TEXT_STYLE = CreateMessageSenderTextStyle();
static_assert(MESSAGE_SENDER_TEXT_STYLE.IsComplete(), "MESSAGE_SENDER_TEXT_STYLE leaves a value unset");

// Message time
constexpr TextStyle CreateMessageTimeTextStyle()
{
	TextStyle textStyle = {};
	textStyle.fontSize = 12.0f;
	textStyle.fontWeight = Gui::Font::Weight::REGULAR;

	return textStyle;
}

inline constexpr TextStyle MESSAGE_TIME_TEXT_STYLE = CreateMessageTimeTextStyle();
static_assert(MESSAGE_TIME_TEXT_STYLE.IsComplete(), "MESSAGE_TIME_TEXT_STYLE leaves a value unset");

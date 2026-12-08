#pragma once

#include "color/Rgba.h"

// NOTE: Raw colors named by what they are, never used directly by layers (they read a Theme)
struct ColorPalette
{
	// NOTE: Only a group of colors, never created
	ColorPalette() = delete;

	// Ink: dark theme neutrals (higher number = darker)
	static constexpr Rgba INK_950 = Rgba(21, 24, 36, 255); // #151824
	static constexpr Rgba INK_900 = Rgba(26, 29, 41, 255); // #1A1D29
	static constexpr Rgba INK_850 = Rgba(34, 38, 54, 255); // #222636
	static constexpr Rgba INK_800 = Rgba(44, 49, 69, 255); // #2C3145
	static constexpr Rgba INK_700 = Rgba(52, 58, 82, 255); // #343A52
	static constexpr Rgba INK_600 = Rgba(58, 64, 96, 255); // #3A4060

	// Steel: cool grays, light theme neutrals and dark theme text (higher number = darker)
	static constexpr Rgba STEEL_50 = Rgba(244, 245, 249, 255); // #F4F5F9
	static constexpr Rgba STEEL_100 = Rgba(236, 238, 244, 255); // #ECEEF4
	static constexpr Rgba STEEL_150 = Rgba(232, 234, 242, 255); // #E8EAF2
	static constexpr Rgba STEEL_200 = Rgba(228, 231, 238, 255); // #E4E7EE
	static constexpr Rgba STEEL_250 = Rgba(213, 217, 228, 255); // #D5D9E4
	static constexpr Rgba STEEL_300 = Rgba(197, 202, 214, 255); // #C5CAD6
	static constexpr Rgba STEEL_350 = Rgba(180, 186, 208, 255); // #B4BAD0
	static constexpr Rgba STEEL_400 = Rgba(154, 160, 184, 255); // #9AA0B8
	static constexpr Rgba STEEL_450 = Rgba(138, 144, 171, 255); // #8A90AB
	static constexpr Rgba STEEL_500 = Rgba(135, 141, 159, 255); // #878D9F
	static constexpr Rgba STEEL_600 = Rgba(110, 116, 137, 255); // #6E7489
	static constexpr Rgba STEEL_700 = Rgba(91, 97, 120, 255); // #5B6178
	static constexpr Rgba GRAY_500 = Rgba(107, 114, 128, 255); // #6B7280

	// Indigo: accent of the dark and light themes (higher number = darker)
	static constexpr Rgba INDIGO_50 = Rgba(224, 227, 255, 255); // #E0E3FF
	static constexpr Rgba INDIGO_300 = Rgba(165, 180, 252, 255); // #A5B4FC
	static constexpr Rgba INDIGO_400 = Rgba(129, 140, 248, 255); // #818CF8
	static constexpr Rgba INDIGO_500 = Rgba(90, 82, 232, 255); // #5A52E8
	static constexpr Rgba INDIGO_600 = Rgba(79, 70, 229, 255); // #4F46E5
	static constexpr Rgba INDIGO_700 = Rgba(67, 56, 202, 255); // #4338CA
	static constexpr Rgba INDIGO_800 = Rgba(55, 48, 163, 255); // #3730A3
	static constexpr Rgba INDIGO_900 = Rgba(52, 59, 92, 255); // #343B5C

	// Status
	static constexpr Rgba ROSE_600 = Rgba(225, 29, 72, 255); // #E11D48
	static constexpr Rgba GREEN_500 = Rgba(34, 197, 94, 255); // #22C55E
	static constexpr Rgba GREEN_600 = Rgba(22, 163, 74, 255); // #16A34A

	// Void: neon theme neutrals (higher number = darker)
	static constexpr Rgba VOID_950 = Rgba(11, 10, 20, 255); // #0B0A14
	static constexpr Rgba VOID_925 = Rgba(15, 13, 31, 255); // #0F0D1F
	static constexpr Rgba VOID_900 = Rgba(20, 18, 42, 255); // #14122A
	static constexpr Rgba VOID_850 = Rgba(30, 26, 61, 255); // #1E1A3D
	static constexpr Rgba VOID_800 = Rgba(42, 36, 80, 255); // #2A2450
	static constexpr Rgba VOID_700 = Rgba(58, 47, 122, 255); // #3A2F7A
	static constexpr Rgba VOID_600 = Rgba(74, 61, 153, 255); // #4A3D99
	static constexpr Rgba VIOLET_900 = Rgba(42, 31, 85, 255); // #2A1F55

	// Lavender: neon theme text and icons (higher number = darker)
	static constexpr Rgba LAVENDER_50 = Rgba(242, 240, 255, 255); // #F2F0FF
	static constexpr Rgba LAVENDER_300 = Rgba(169, 159, 217, 255); // #A99FD9
	static constexpr Rgba LAVENDER_350 = Rgba(157, 149, 208, 255); // #9D95D0
	static constexpr Rgba LAVENDER_400 = Rgba(143, 133, 199, 255); // #8F85C7
	static constexpr Rgba LAVENDER_600 = Rgba(110, 104, 150, 255); // #6E6896

	// Neon accents
	static constexpr Rgba NEON_MAGENTA = Rgba(255, 43, 214, 255); // #FF2BD6
	static constexpr Rgba NEON_MAGENTA_LIGHT = Rgba(255, 102, 227, 255); // #FF66E3
	static constexpr Rgba NEON_MAGENTA_DARK = Rgba(224, 31, 189, 255); // #E01FBD
	static constexpr Rgba NEON_CYAN = Rgba(0, 240, 255, 255); // #00F0FF
	static constexpr Rgba NEON_YELLOW = Rgba(255, 230, 0, 255); // #FFE600
	static constexpr Rgba NEON_GREEN = Rgba(57, 255, 20, 255); // #39FF14

	// Pure and translucent
	static constexpr Rgba WHITE = Rgba(255, 255, 255, 255); // #FFFFFF
	static constexpr Rgba BLACK_ALPHA_60 = Rgba(0, 0, 0, 153); // #000000 at 60%
	static constexpr Rgba INK_900_ALPHA_40 = Rgba(26, 29, 41, 102); // #1A1D29 at 40%
};

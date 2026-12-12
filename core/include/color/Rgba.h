#pragma once

#include "Vector.h"

#include <algorithm>

constexpr int RGBA_EMPTY_VALUE = -1;
constexpr int RGBA_MIN_VALUE = 0;
constexpr int RGBA_MAX_VALUE = 255;

struct Rgba
{
public:
	// NOTE: Defined after the struct because Rgba is not a complete type inside its own body
	static const Rgba TRANSPARENT;

	int r = RGBA_EMPTY_VALUE;
	int g = RGBA_EMPTY_VALUE;
	int b = RGBA_EMPTY_VALUE;
	int a = RGBA_EMPTY_VALUE;

	Rgba() = default;
	constexpr Rgba(int r, int g, int b, int a)
		: r(Clamp(r))
		, g(Clamp(g))
		, b(Clamp(b))
		, a(Clamp(a))
	{}

	[[nodiscard]] constexpr bool IsEmpty() const
	{
		return r <= RGBA_EMPTY_VALUE && g <= RGBA_EMPTY_VALUE && b <= RGBA_EMPTY_VALUE && a <= RGBA_EMPTY_VALUE;
	}

	[[nodiscard]] Vector4 ToVector4() const
	{
		constexpr float RGBA_MAX_VALUE_FLOAT = static_cast<float>(RGBA_MAX_VALUE);
		return Vector4(
			static_cast<float>(r) / RGBA_MAX_VALUE_FLOAT,
			static_cast<float>(g) / RGBA_MAX_VALUE_FLOAT,
			static_cast<float>(b) / RGBA_MAX_VALUE_FLOAT,
			static_cast<float>(a) / RGBA_MAX_VALUE_FLOAT
		);
	}

private:
	[[nodiscard]] static constexpr int Clamp(int value)
	{
		return std::clamp(value, RGBA_MIN_VALUE, RGBA_MAX_VALUE);
	}
};

inline constexpr Rgba Rgba::TRANSPARENT = Rgba(0, 0, 0, 0);

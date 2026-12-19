/*
**  ClanLib SDK
**  Copyright (c) 1997-2020 The ClanLib Team
**
**  This software is provided 'as-is', without any express or implied
**  warranty.  In no event will the authors be held liable for any damages
**  arising from the use of this software.
**
**  Permission is granted to anyone to use this software for any purpose,
**  including commercial applications, and to alter it and redistribute it
**  freely, subject to the following restrictions:
**
**  1. The origin of this software must not be misrepresented; you must not
**     claim that you wrote the original software. If you use this software
**     in a product, an acknowledgment in the product documentation would be
**     appreciated but is not required.
**  2. Altered source versions must be plainly marked as such, and must not be
**     misrepresented as being the original software.
**  3. This notice may not be removed or altered from any source distribution.
**
**  Note: Some of the libraries ClanLib may link to may have additional
**  requirements or restrictions.
**
**  File Author(s):
**
**    Bernhard M. Wiedemann
*/

#include "test.h"

#include <cmath>
#include <cstdio>
#include <limits>

namespace
{
	// The value of an IEEE 754 binary16, computed without the lookup tables
	float half_reference(unsigned short hf)
	{
		int exponent = (hf >> 10) & 0x1f;
		int mantissa = hf & 0x3ff;

		float value;
		if (exponent == 0)
			value = std::ldexp((float)mantissa, -24);
		else if (exponent == 31)
			value = mantissa ? std::numeric_limits<float>::quiet_NaN() : std::numeric_limits<float>::infinity();
		else
			value = std::ldexp((float)(mantissa + 1024), exponent - 25);

		return (hf & 0x8000) ? -value : value;
	}

	bool is_half_nan(unsigned short hf)
	{
		return (hf & 0x7c00) == 0x7c00 && (hf & 0x03ff) != 0;
	}

	// Also tells -0 from +0, which operator== does not
	bool same_float(float a, float b)
	{
		if (std::isnan(a) || std::isnan(b))
			return std::isnan(a) && std::isnan(b);
		return a == b && std::signbit(a) == std::signbit(b);
	}

	void report_float(const char *function, unsigned short hf, float result, float expected)
	{
		char text[160];
		std::snprintf(text, sizeof(text), "    %s(0x%04x) returned %.9g, expected %.9g", function, (unsigned int)hf, result, expected);
		Console::write_line(text);
	}

	// expected < 0 means any NaN
	void report_half(const char *function, float value, unsigned short result, int expected)
	{
		char text[160];
		if (expected < 0)
			std::snprintf(text, sizeof(text), "    %s(%.9g) returned 0x%04x, expected a NaN", function, value, (unsigned int)result);
		else
			std::snprintf(text, sizeof(text), "    %s(%.9g) returned 0x%04x, expected 0x%04x", function, value, (unsigned int)result, (unsigned int)expected);
		Console::write_line(text);
	}
}

void TestApp::test_half_float()
{
	Console::write_line(" Header: half_float.h");
	Console::write_line("  Class: HalfFloat");

	Console::write_line("   Function: float half_to_float(unsigned short hf)");
	{
		for (unsigned int i = 0; i < 0x10000; i++)
		{
			unsigned short hf = (unsigned short)i;
			float result = HalfFloat::half_to_float(hf);
			float expected = half_reference(hf);
			if (!same_float(result, expected))
			{
				report_float("half_to_float", hf, result, expected);
				fail();
			}
		}

		if (HalfFloat::half_to_float(0x3c00) != 1.0f) fail();
		if (HalfFloat::half_to_float(0xbc00) != -1.0f) fail();
		if (HalfFloat::half_to_float(0xc000) != -2.0f) fail();
		if (HalfFloat::half_to_float(0xfc00) != -std::numeric_limits<float>::infinity()) fail();
	}

	Console::write_line("   Function: unsigned short float_to_half(float float_value)");
	{
		for (unsigned int i = 0; i < 0x10000; i++)
		{
			unsigned short hf = (unsigned short)i;
			float value = half_reference(hf);
			unsigned short result = HalfFloat::float_to_half(value);
			if (is_half_nan(hf) ? !is_half_nan(result) : result != hf)
			{
				report_half("float_to_half", value, result, is_half_nan(hf) ? -1 : hf);
				fail();
			}
		}

		if (HalfFloat::float_to_half(1.0f) != 0x3c00) fail();
		if (HalfFloat::float_to_half(-2.0f) != 0xc000) fail();
	}

	Console::write_line("   Function: float half_to_float_simple(unsigned short hf)");
	Console::write_line("   Function: unsigned short float_to_half_simple(float float_value)");
	{
		for (unsigned int i = 0; i < 0x10000; i++)
		{
			unsigned short hf = (unsigned short)i;
			int exponent = (hf >> 10) & 0x1f;
			if (exponent == 0 || exponent == 31)
				continue; // Not a 'normal' half-float value

			float value = half_reference(hf);
			float result = HalfFloat::half_to_float_simple(hf);
			if (!same_float(result, value))
			{
				report_float("half_to_float_simple", hf, result, value);
				fail();
			}
			unsigned short half = HalfFloat::float_to_half_simple(value);
			if (half != hf)
			{
				report_half("float_to_half_simple", value, half, hf);
				fail();
			}
		}
	}

	Console::write_line("   Function: HalfFloat(float v), operator float()");
	{
		HalfFloat value(-2.5f);
		if ((float)value != -2.5f) fail();

		value = 0.75f;
		if (value.to_float() != 0.75f) fail();

		Vec4hf vector(Vec4f(-1.0f, 2.0f, -0.5f, 1.0f));
		if (vector.to_float() != Vec4f(-1.0f, 2.0f, -0.5f, 1.0f)) fail();
	}
}

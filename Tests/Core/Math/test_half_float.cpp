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
}

void TestApp::test_half_float()
{
	Console::write_line(" Header: half_float.h");
	Console::write_line("  Class: HalfFloat");

	Console::write_line("   Function: float half_to_float(unsigned short hf)");
	{
		if (HalfFloat::half_to_float(0x3c00) != 1.0f) fail();
		if (HalfFloat::half_to_float(0xbc00) != -1.0f) fail();
		if (HalfFloat::half_to_float(0xc000) != -2.0f) fail();
		if (HalfFloat::half_to_float(0xfc00) != -std::numeric_limits<float>::infinity()) fail();

		for (unsigned int i = 0; i < 0x10000; i++)
		{
			unsigned short hf = (unsigned short)i;
			if (!same_float(HalfFloat::half_to_float(hf), half_reference(hf)))
				fail();
		}
	}

	Console::write_line("   Function: unsigned short float_to_half(float float_value)");
	{
		if (HalfFloat::float_to_half(1.0f) != 0x3c00) fail();
		if (HalfFloat::float_to_half(-2.0f) != 0xc000) fail();

		for (unsigned int i = 0; i < 0x10000; i++)
		{
			unsigned short hf = (unsigned short)i;
			unsigned short result = HalfFloat::float_to_half(half_reference(hf));
			if (is_half_nan(hf))
			{
				if (!is_half_nan(result))
					fail();
			}
			else if (result != hf)
			{
				fail();
			}
		}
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

			if (!same_float(HalfFloat::half_to_float_simple(hf), half_reference(hf)))
				fail();
			if (HalfFloat::float_to_half_simple(half_reference(hf)) != hf)
				fail();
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

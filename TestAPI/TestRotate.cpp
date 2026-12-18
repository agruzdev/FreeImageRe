// ==========================================================
// FreeImage 3 Test Script
//
// Rotate: angles outside of [0 .. 360)
//
// This file is part of FreeImage 3
//
// COVERED CODE IS PROVIDED UNDER THIS LICENSE ON AN "AS IS" BASIS, WITHOUT WARRANTY
// OF ANY KIND, EITHER EXPRESSED OR IMPLIED, INCLUDING, WITHOUT LIMITATION, WARRANTIES
// THAT THE COVERED CODE IS FREE OF DEFECTS, MERCHANTABLE, FIT FOR A PARTICULAR PURPOSE
// OR NON-INFRINGING. THE ENTIRE RISK AS TO THE QUALITY AND PERFORMANCE OF THE COVERED
// CODE IS WITH YOU. SHOULD ANY COVERED CODE PROVE DEFECTIVE IN ANY RESPECT, YOU (NOT
// THE INITIAL DEVELOPER OR ANY OTHER CONTRIBUTOR) ASSUME THE COST OF ANY NECESSARY
// SERVICING, REPAIR OR CORRECTION. THIS DISCLAIMER OF WARRANTY CONSTITUTES AN ESSENTIAL
// PART OF THIS LICENSE. NO USE OF ANY COVERED CODE IS AUTHORIZED HEREUNDER EXCEPT UNDER
// THIS DISCLAIMER.
//
// Use at your own risk!
// ==========================================================

#include "TestSuite.h"

#include <cmath>
#include <cstring>
#include <memory>

// ----------------------------------------------------------

using BitmapPtr = std::unique_ptr<FIBITMAP, decltype(&::FreeImage_Unload)>;

static bool sameBitmaps(FIBITMAP *dib1, FIBITMAP *dib2) {
	if (!dib1 || !dib2) {
		return false;
	}
	const unsigned width = FreeImage_GetWidth(dib1);
	const unsigned height = FreeImage_GetHeight(dib1);
	const unsigned line = FreeImage_GetLine(dib1);
	if (width != FreeImage_GetWidth(dib2) || height != FreeImage_GetHeight(dib2) || FreeImage_GetBPP(dib1) != FreeImage_GetBPP(dib2)) {
		return false;
	}
	for (unsigned y = 0; y < height; y++) {
		if (memcmp(FreeImage_GetScanLine(dib1, y), FreeImage_GetScanLine(dib2, y), line) != 0) {
			return false;
		}
	}
	return true;
}

// ----------------------------------------------------------

TEST(Tools, RotateAngleRange)
{
	BitmapPtr dib(createZonePlateImage(64, 32, 128), &::FreeImage_Unload);
	ASSERT_TRUE(dib != nullptr);

	// rotating by an angle and by the same angle reduced with fmod gives the same image;
	// large angles must be reduced without iterating over each turn
	const double angles[] = { 450, 393.5, 1e20, -1e20 };
	for (double angle : angles) {
		BitmapPtr dst1(FreeImage_Rotate(dib.get(), angle, nullptr), &::FreeImage_Unload);
		BitmapPtr dst2(FreeImage_Rotate(dib.get(), std::fmod(angle, 360), nullptr), &::FreeImage_Unload);
		EXPECT_TRUE(sameBitmaps(dst1.get(), dst2.get())) << "angle " << angle;
	}

	// an infinite angle has no meaning
	BitmapPtr dst(FreeImage_Rotate(dib.get(), HUGE_VAL, nullptr), &::FreeImage_Unload);
	EXPECT_TRUE(dst == nullptr);
}

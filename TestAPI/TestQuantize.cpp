// ==========================================================
// FreeImage 3 Test Script
//
// NNQuant: images higher or wider than 65535 pixels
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

#include <memory>

// ----------------------------------------------------------

TEST(Tools, NNQuantizeLargeSize)
{
	const unsigned sizes[][2] = { { 1, 65537 }, { 65537, 1 } };

	for (const auto& size : sizes) {
		const unsigned width = size[0];
		const unsigned height = size[1];
		std::unique_ptr<FIBITMAP, decltype(&::FreeImage_Unload)> dib(FreeImage_Allocate(width, height, 24), &::FreeImage_Unload);
		ASSERT_TRUE(dib != nullptr);
		// fill the image with a color gradient
		for (unsigned y = 0; y < height; y++) {
			uint8_t *bits = FreeImage_GetScanLine(dib.get(), y);
			for (unsigned x = 0; x < width; x++) {
				bits[FI_RGBA_BLUE] = (uint8_t)(x + y);
				bits[FI_RGBA_GREEN] = (uint8_t)((x + y) >> 8);
				bits[FI_RGBA_RED] = 128;
				bits += 3;
			}
		}

		std::unique_ptr<FIBITMAP, decltype(&::FreeImage_Unload)> dst(FreeImage_ColorQuantize(dib.get(), FIQ_NNQUANT), &::FreeImage_Unload);
		ASSERT_TRUE(dst != nullptr);
		EXPECT_EQ(FreeImage_GetBPP(dst.get()), 8u);
		EXPECT_EQ(FreeImage_GetWidth(dst.get()), width);
		EXPECT_EQ(FreeImage_GetHeight(dst.get()), height);
	}
}

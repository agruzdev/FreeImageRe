// ==========================================================
// FreeImageRe Test Script
//
// G3: raw CCITT Group 3 fax decoding
//
// This file is part of FreeImageRe
//
// Use at your own risk!
// ==========================================================

#include "TestSuite.h"

#if FREEIMAGE_WITH_LIBTIFF

#include <cstdint>

// ----------------------------------------------------------

static uint64_t bitmapHash(FIBITMAP *dib)
{
	const unsigned pitch = FreeImage_GetPitch(dib);
	const unsigned height = FreeImage_GetHeight(dib);
	const uint8_t *bits = FreeImage_GetBits(dib);
	if (!bits) {
		return 0;
	}
	uint64_t hash = 14695981039346656037ULL;
	for (unsigned i = 0; i < pitch * height; i++) {
		hash ^= bits[i];
		hash *= 1099511628211ULL;
	}
	return hash;
}


TEST(G3, TiffSample)
{
	FIBITMAP *dib = FreeImage_Load(FIF_TIFF, TEST_INPUT_CSTR("sample.g3.tif"), 0);
	ASSERT_NE(dib, nullptr);

	EXPECT_EQ(600u, FreeImage_GetWidth(dib));
	EXPECT_EQ(400u, FreeImage_GetHeight(dib));
	EXPECT_EQ(1u, FreeImage_GetBPP(dib));
	EXPECT_EQ(76u, FreeImage_GetPitch(dib));
	EXPECT_EQ(0x39A9D64EDB861765ULL, bitmapHash(dib));

	FreeImage_Unload(dib);
}

TEST(G3, RawSample)
{
	FIBITMAP *dib = FreeImage_Load(FIF_FAXG3, TEST_INPUT_CSTR("sample.g3"), 0);
	ASSERT_NE(dib, nullptr);

	// Raw G3 has no width field; the loader uses its default width of 1728 pixels.
	EXPECT_EQ(1728u, FreeImage_GetWidth(dib));
	EXPECT_EQ(400u, FreeImage_GetHeight(dib));
	EXPECT_EQ(1u, FreeImage_GetBPP(dib));
	EXPECT_EQ(216u, FreeImage_GetPitch(dib));
	EXPECT_EQ(0x0F32395399AD15E5ULL, bitmapHash(dib));

	FreeImage_Unload(dib);
}

#endif // FREEIMAGE_WITH_LIBTIFF

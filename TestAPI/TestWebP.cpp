// ==========================================================
// FreeImage 3 Test Script
//
// WebP: encoding method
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

#if FREEIMAGE_WITH_LIBWEBP

#include <cstdint>
#include <cstring>
#include <vector>

// ----------------------------------------------------------

static FIBITMAP* createTestImage(unsigned bpp) {
	const unsigned size = 128;
	FIBITMAP *dib = FreeImage_Allocate(size, size, bpp);
	uint32_t noise = 1;
	for (unsigned y = 0; y < size; y++) {
		uint8_t *bits = FreeImage_GetScanLine(dib, y);
		for (unsigned x = 0; x < size; x++) {
			noise = noise * 1664525u + 1013904223u;
			bits[FI_RGBA_RED] = (uint8_t)(2 * x);
			bits[FI_RGBA_GREEN] = (uint8_t)(2 * y);
			bits[FI_RGBA_BLUE] = (uint8_t)(x + (noise >> 27));
			if (bpp == 32) {
				bits[FI_RGBA_ALPHA] = (uint8_t)(128 + (x + y) / 2);
			}
			bits += bpp / 8;
		}
	}
	return dib;
}

static std::vector<uint8_t> encode(FIBITMAP *dib, int flags) {
	std::vector<uint8_t> file;
	FIMEMORY *hmem = FreeImage_OpenMemory();
	if (FreeImage_SaveToMemory(FIF_WEBP, dib, hmem, flags)) {
		uint8_t *data = nullptr;
		uint32_t size = 0;
		FreeImage_AcquireMemory(hmem, &data, &size);
		file.assign(data, data + size);
	}
	FreeImage_CloseMemory(hmem);
	return file;
}

static FIBITMAP* decode(std::vector<uint8_t>& file) {
	FIMEMORY *hmem = FreeImage_OpenMemory(file.data(), (uint32_t)file.size());
	FIBITMAP *dib = FreeImage_LoadFromMemory(FIF_WEBP, hmem, 0);
	FreeImage_CloseMemory(hmem);
	return dib;
}

static bool samePixels(FIBITMAP *a, FIBITMAP *b) {
	if (FreeImage_GetWidth(a) != FreeImage_GetWidth(b) || FreeImage_GetHeight(a) != FreeImage_GetHeight(b) || FreeImage_GetBPP(a) != FreeImage_GetBPP(b)) {
		return false;
	}
	for (unsigned y = 0; y < FreeImage_GetHeight(a); y++) {
		if (memcmp(FreeImage_GetScanLine(a, y), FreeImage_GetScanLine(b, y), FreeImage_GetLine(a)) != 0) {
			return false;
		}
	}
	return true;
}

// ----------------------------------------------------------

TEST(WebP, Quality) {
	FIBITMAP *dib = createTestImage(24);
	EXPECT_EQ(WEBP_QUALITY(75), 75);
	EXPECT_EQ(encode(dib, WEBP_DEFAULT), encode(dib, WEBP_QUALITY(75)));
	EXPECT_LT(encode(dib, WEBP_QUALITY(10)).size(), encode(dib, WEBP_QUALITY(100)).size());
	FreeImage_Unload(dib);
}

TEST(WebP, MethodBounds) {
	FIBITMAP *dib = createTestImage(24);
	EXPECT_EQ(encode(dib, WEBP_QUALITY(75) | WEBP_METHOD_FASTEST), encode(dib, WEBP_QUALITY(75) | WEBP_METHOD(0)));
	EXPECT_EQ(encode(dib, WEBP_QUALITY(75) | WEBP_METHOD_SLOWEST), encode(dib, WEBP_QUALITY(75) | WEBP_METHOD(6)));
	EXPECT_NE(encode(dib, WEBP_QUALITY(75) | WEBP_METHOD_FASTEST), encode(dib, WEBP_QUALITY(75) | WEBP_METHOD_SLOWEST));
	for (int method : { -5, -1, 7, 8, 9, 10, 100, 1000 }) {
		EXPECT_EQ(encode(dib, WEBP_QUALITY(75) | WEBP_METHOD(method)), encode(dib, WEBP_QUALITY(75))) << "method = " << method;
	}
	FreeImage_Unload(dib);
}

TEST(WebP, MethodDefault) {
	for (unsigned bpp : { 24u, 32u }) {
		FIBITMAP *dib = createTestImage(bpp);
		for (int flags : { WEBP_DEFAULT, WEBP_QUALITY(75), WEBP_LOSSLESS }) {
			const std::vector<uint8_t> file = encode(dib, flags);
			EXPECT_FALSE(file.empty());
			EXPECT_EQ(file, encode(dib, flags | WEBP_METHOD_SLOWEST)) << "bpp = " << bpp << ", flags = " << flags;
		}
		FreeImage_Unload(dib);
	}
}

TEST(WebP, MethodLossy) {
	for (unsigned bpp : { 24u, 32u }) {
		FIBITMAP *dib = createTestImage(bpp);
		const std::vector<uint8_t> best = encode(dib, WEBP_QUALITY(75));
		for (int method = 0; method <= 6; method++) {
			std::vector<uint8_t> file = encode(dib, WEBP_QUALITY(75) | WEBP_METHOD(method));
			FIBITMAP *check = decode(file);
			ASSERT_NE(check, nullptr) << "method = " << method;
			EXPECT_EQ(FreeImage_GetWidth(check), FreeImage_GetWidth(dib));
			EXPECT_EQ(FreeImage_GetHeight(check), FreeImage_GetHeight(dib));
			EXPECT_EQ(FreeImage_GetBPP(check), bpp);
			FreeImage_Unload(check);
		}
		EXPECT_NE(best, encode(dib, WEBP_QUALITY(75) | WEBP_METHOD_FASTEST));
		EXPECT_NE(encode(dib, WEBP_QUALITY(75) | WEBP_METHOD(2)), encode(dib, WEBP_QUALITY(50) | WEBP_METHOD(2)));
		FreeImage_Unload(dib);
	}
}

TEST(WebP, MethodLossless) {
	for (unsigned bpp : { 24u, 32u }) {
		FIBITMAP *dib = createTestImage(bpp);
		for (int method = 0; method <= 6; method++) {
			std::vector<uint8_t> file = encode(dib, WEBP_LOSSLESS | WEBP_METHOD(method));
			FIBITMAP *check = decode(file);
			ASSERT_NE(check, nullptr) << "method = " << method;
			EXPECT_TRUE(samePixels(dib, check)) << "bpp = " << bpp << ", method = " << method;
			FreeImage_Unload(check);
		}
		FreeImage_Unload(dib);
	}
}

#endif // FREEIMAGE_WITH_LIBWEBP

// ==========================================================
// FreeImage 3 Test Script
//
// DDS: uncompressed RGB images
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


#include <vector>
#include <cstdint>

#if FREEIMAGE_WITH_PLUGIN_DDS

// ----------------------------------------------------------

static void push32(std::vector<uint8_t>& v, unsigned value) {
	for (int i = 0; i < 4; i++) {
		v.push_back((uint8_t)((value >> (8 * i)) & 0xFF));
	}
}

/**
Build an uncompressed DDS file (DDPF_RGB) with the given bit count and masks
*/
static std::vector<uint8_t> makeRGBDds(unsigned width, unsigned height, unsigned bit_count, unsigned rmask, unsigned gmask, unsigned bmask, const std::vector<uint8_t>& data) {
	std::vector<uint8_t> file = { 'D', 'D', 'S', ' ' };
	push32(file, 124);			// dwSize
	push32(file, 0x1007);		// DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT
	push32(file, height);
	push32(file, width);
	push32(file, 0);			// pitch
	push32(file, 0);			// depth
	push32(file, 0);			// mip map count
	for (int i = 0; i < 11; i++) {
		push32(file, 0);		// reserved
	}
	push32(file, 32);			// pixel format: size
	push32(file, 0x40);			// DDPF_RGB
	push32(file, 0);			// four cc
	push32(file, bit_count);
	push32(file, rmask);
	push32(file, gmask);
	push32(file, bmask);
	push32(file, 0);			// alpha mask
	push32(file, 0x1000);		// DDSCAPS_TEXTURE
	push32(file, 0);
	push32(file, 0);
	push32(file, 0);
	push32(file, 0);			// reserved 2
	file.insert(file.end(), data.begin(), data.end());
	return file;
}

static FIBITMAP* loadDds(std::vector<uint8_t>& file) {
	FIMEMORY *hmem = FreeImage_OpenMemory(file.data(), (uint32_t)file.size());
	FIBITMAP *dib = FreeImage_LoadFromMemory(FIF_DDS, hmem, 0);
	FreeImage_CloseMemory(hmem);
	return dib;
}

static bool expect(bool condition, const char *what) {
	if (!condition) {
		printf("testDDS: FAILED: %s\n", what);
	}
	return condition;
}

// ----------------------------------------------------------

TEST(DDS, RGB)
{
	bool ok = true;

	// 24-bit 2x2, the file lines are 6 bytes
	{
		std::vector<uint8_t> data = { 10, 11, 12, 20, 21, 22, 30, 31, 32, 40, 41, 42 };	// B, G, R of each pixel
		std::vector<uint8_t> file = makeRGBDds(2, 2, 24, 0xFF0000, 0xFF00, 0xFF, data);
		FIBITMAP *dib = loadDds(file);
		ok &= expect(dib != nullptr && FreeImage_GetBPP(dib) == 24 && FreeImage_GetWidth(dib) == 2 && FreeImage_GetHeight(dib) == 2, "24-bit DDS is loaded");
		if (dib) {
			FIRGBA8 color;
			// the first row of the file is the top row of the image
			ok &= expect(FreeImage_GetPixelColor(dib, 1, 1, &color) && color.blue == 20 && color.green == 21 && color.red == 22, "24-bit DDS pixel");
			FreeImage_Unload(dib);
		}
	}

	// 16-bit R5G6B5 2x2: converted to a 24-bit dib, the file lines are 4 bytes. Pixels 0xF800 (the channel order of the result is not checked)
	{
		std::vector<uint8_t> data = { 0x00, 0xF8, 0x00, 0xF8, 0x00, 0xF8, 0x00, 0xF8 };
		std::vector<uint8_t> file = makeRGBDds(2, 2, 16, 0xF800, 0x07E0, 0x001F, data);
		FIBITMAP *dib = loadDds(file);
		ok &= expect(dib != nullptr && FreeImage_GetBPP(dib) == 24, "16-bit DDS is loaded as a 24-bit image");
		if (dib) {
			FIRGBA8 color;
			ok &= expect(FreeImage_GetPixelColor(dib, 1, 1, &color) && color.green == 0 && (color.red == 0) != (color.blue == 0), "16-bit DDS pixel (one outer channel set, green clear)");
			FreeImage_Unload(dib);
		}
	}

	// a bit count which is not a bit depth of an image: the file lines would be larger than the lines of the
	// 8-bit image to which FreeImage_Allocate falls back
	const unsigned bad[] = { 12, 20, 40 };
	for (unsigned bit_count : bad) {
		std::vector<uint8_t> data(8 * 16, 0x55);
		std::vector<uint8_t> file = makeRGBDds(8, 2, bit_count, 0xFF0000, 0xFF00, 0xFF, data);
		FIBITMAP *dib = loadDds(file);
		ok &= expect(dib == nullptr, "DDS with an unsupported bit count is rejected");
		if (dib) {
			FreeImage_Unload(dib);
		}
	}

	EXPECT_TRUE(ok);
}

TEST(DDS, LargeWidthPitch)
{
	// CVE-2026-150465, as found by the poc1_file sample from
	// https://sourceforge.net/p/freeimage/patches/202/: at this width a 32-bit
	// DXT5 image has a 1543503888-byte line. FreeImage_GetLine used to multiply
	// width by bpp in 32 bits, while LoadDXT_Helper got the line from
	// CalculateLine. That made DecodeDXTBlock use one pitch for the writes and
	// FreeImage_GetScanLine another for the destination pointer.
	// Use a header-only bitmap, so the test does not need a multi-gigabyte
	// pixel allocation, and compare the line with the true row size.
	const unsigned valid[] = {
		0x07FFFFFCu,	// just below the 32-bit overflow of width * 32
		0x08000000u,	// the first overflowing width
		385875972u,		// the width in poc1_file
		0x3FFFFFFCu		// the widest 32-bit image whose pitch fits in unsigned
	};
	for (unsigned width : valid) {
		FIBITMAP *dib = FreeImage_AllocateHeader(TRUE, static_cast<int>(width), 4, 32);
		ASSERT_NE(nullptr, dib);

		const uint64_t expected_line = (static_cast<uint64_t>(width) * 32 + 7) / 8;
		EXPECT_EQ(static_cast<unsigned>(expected_line), FreeImage_GetLine(dib));
		EXPECT_EQ(static_cast<unsigned>((expected_line + 3) & ~static_cast<uint64_t>(3)), FreeImage_GetPitch(dib));

		FreeImage_Unload(dib);
	}

	// FreeImage_GetLine returns unsigned; a row which does not fit is rejected
	FIBITMAP *tooWide = FreeImage_AllocateHeader(TRUE, 0x40000000, 4, 32);
	EXPECT_EQ(nullptr, tooWide);
	if (tooWide) {
		FreeImage_Unload(tooWide);
	}
}

/**
Build a DXT5 DDS file whose header has the given image size.
*/
static std::vector<uint8_t> makeDxt5Dds(unsigned width, unsigned height) {
	std::vector<uint8_t> file = { 'D', 'D', 'S', ' ' };
	push32(file, 124);			// dwSize
	push32(file, 0x1007);		// DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT
	push32(file, height);
	push32(file, width);
	push32(file, 0);			// pitch / linear size
	push32(file, 0);			// depth
	push32(file, 0);			// mip map count
	for (int i = 0; i < 11; i++) {
		push32(file, 0);		// reserved
	}
	push32(file, 32);			// pixel format: size
	push32(file, 0x4);			// DDPF_FOURCC
	push32(file, 0x35545844);	// 'DXT5'
	push32(file, 0);			// RGB bit count
	push32(file, 0);			// red mask
	push32(file, 0);			// green mask
	push32(file, 0);			// blue mask
	push32(file, 0);			// alpha mask
	push32(file, 0x1000);		// DDSCAPS_TEXTURE
	push32(file, 0);
	push32(file, 0);
	push32(file, 0);
	push32(file, 0);			// reserved 2
	for (int i = 0; i < 4; i++) {
		push32(file, 0);		// one DXT5 block
	}
	return file;
}

// A width of 2^27 was enough to overflow the 32-bit width * 32 in
// FreeImage_GetLine. This is a smaller variant of poc1_file which reaches the
// same out-of-bounds write in DecodeDXTBlock, but asks for about 2 GiB of
// pixels and 512 MiB of decoder input instead of about 6 GiB and 1.5 GiB.
// This is the full decoder reproducer; keep it disabled in normal runs.
TEST(DDS, DISABLED_DxtLargeWidthLoad)
{
	std::vector<uint8_t> file = makeDxt5Dds(0x08000000u, 4);
	FIMEMORY *hmem = FreeImage_OpenMemory(file.data(), static_cast<uint32_t>(file.size()));
	ASSERT_NE(nullptr, hmem);

	FIBITMAP *dib = FreeImage_LoadFromMemory(FIF_DDS, hmem, 0);
	if (!dib) {
		FreeImage_CloseMemory(hmem);
		GTEST_SKIP() << "the loader rejected the file without decoding it; allocation may have failed";
	}
	FreeImage_Unload(dib);
	FreeImage_CloseMemory(hmem);
}

#endif

// ==========================================================
// FreeImage 3 Test Script
//
// IFF: PBM RLE decoding, chunk and FORM sizes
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


#if FREEIMAGE_WITH_PLUGIN_IFF

#include <vector>
#include <cstdint>

// ----------------------------------------------------------

/**
Load a 2x2 8-bit RLE PBM file from memory. The first line (top) is a literal run
of 2 bytes (5, 7), the second line (bottom) holds the RLE data given by the caller.
*/
static FIBITMAP* loadPbm2x2(const std::vector<uint8_t>& line2) {
	const uint32_t body_size = (uint32_t)(3 + line2.size());
	const uint32_t form_size = 4 + 28 + 8 + body_size + (body_size & 1);
	std::vector<uint8_t> file = {
		'F', 'O', 'R', 'M', 0, 0, 0, (uint8_t)form_size, 'P', 'B', 'M', ' ',
		// bitmap header: 2x2 pixels, 8 planes, no mask, RLE compression
		'B', 'M', 'H', 'D', 0, 0, 0, 20,
		0, 2, 0, 2, 0, 0, 0, 0, 8, 0, 1, 0, 0, 0, 1, 1, 0, 2, 0, 2,
		'B', 'O', 'D', 'Y', 0, 0, 0, (uint8_t)body_size,
		0x01, 5, 7
	};
	file.insert(file.end(), line2.begin(), line2.end());
	if (body_size & 1) {
		file.push_back(0);
	}
	return loadLimited(FIF_IFF, file.data(), file.size());
}

// ----------------------------------------------------------

TEST(IFF, RLERunLongerThanLine)
{
	// a literal run of 8 bytes and a replicate run of 8 bytes in a 2-byte line:
	// the run must stop at the end of the line. The bottom line is stored first
	// in the image buffer, so without a bound its run overwrites the top line.
	const std::vector<uint8_t> runs[] = {
		{ 0x07, 1, 2, 3, 4, 5, 6, 7, 8 },
		{ 0xF9, 3 }
	};
	const uint8_t expected[][2] = { { 1, 2 }, { 3, 3 } };

	for (int i = 0; i < 2; i++) {
		FIBITMAP *dib = loadPbm2x2(runs[i]);
		ASSERT_NE(dib, nullptr);
		const uint8_t *top = FreeImage_GetScanLine(dib, 1);
		const uint8_t *bottom = FreeImage_GetScanLine(dib, 0);
		EXPECT_EQ(top[0], 5);
		EXPECT_EQ(top[1], 7);
		EXPECT_EQ(bottom[0], expected[i][0]);
		EXPECT_EQ(bottom[1], expected[i][1]);
		FreeImage_Unload(dib);
	}
}

TEST(IFF, TruncatedRLE)
{
	// PBM file of 2x1 pixels, 8-bit, RLE compressed: a literal run of 2 bytes (5, 7)
	const std::vector<uint8_t> valid = {
		'F', 'O', 'R', 'M', 0, 0, 0, 44, 'P', 'B', 'M', ' ',
		// bitmap header: 2x1 pixels, 8 planes, no mask, RLE compression
		'B', 'M', 'H', 'D', 0, 0, 0, 20,
		0, 2, 0, 1, 0, 0, 0, 0, 8, 0, 1, 0, 0, 0, 1, 1, 0, 2, 0, 1,
		// RLE data, followed by a pad byte
		'B', 'O', 'D', 'Y', 0, 0, 0, 3,
		0x01, 5, 7, 0
	};
	FIBITMAP *dib = loadLimited(FIF_IFF, valid.data(), valid.size());
	ASSERT_NE(dib, nullptr);
	const uint8_t *bits = FreeImage_GetScanLine(dib, 0);
	EXPECT_EQ(bits[0], 5);
	EXPECT_EQ(bits[1], 7);
	FreeImage_Unload(dib);

	// the same file truncated after the first RLE byte, which is a no-op (128):
	// the loader must stop at the end of the file and return the truncated image
	std::vector<uint8_t> truncated(valid.begin(), valid.begin() + 48);
	truncated.push_back(0x80);
	dib = loadLimited(FIF_IFF, truncated.data(), truncated.size());
	EXPECT_NE(dib, nullptr);
	if (dib) {
		FreeImage_Unload(dib);
	}
}

TEST(IFF, ChunkSize)
{
	// PBM file of 2x1 pixels, 8-bit, uncompressed, with a 3-color palette:
	// the CMAP chunk has an odd size and is followed by a pad byte
	const std::vector<uint8_t> padded = {
		'F', 'O', 'R', 'M', 0, 0, 0, 60, 'P', 'B', 'M', ' ',
		// bitmap header: 2x1 pixels, 8 planes, no mask, no compression
		'B', 'M', 'H', 'D', 0, 0, 0, 20,
		0, 2, 0, 1, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 1, 1, 0, 2, 0, 1,
		// palette, followed by a pad byte
		'C', 'M', 'A', 'P', 0, 0, 0, 9,
		0, 0, 0, 10, 20, 30, 40, 50, 60, 0,
		// pixels
		'B', 'O', 'D', 'Y', 0, 0, 0, 2,
		1, 2
	};
	FIBITMAP *dib = loadLimited(FIF_IFF, padded.data(), padded.size());
	ASSERT_NE(dib, nullptr);
	const uint8_t *bits = FreeImage_GetScanLine(dib, 0);
	const FIRGBA8 *pal = FreeImage_GetPalette(dib);
	EXPECT_EQ(bits[0], 1);
	EXPECT_EQ(bits[1], 2);
	EXPECT_EQ(pal[1].red, 10);
	EXPECT_EQ(pal[2].blue, 60);
	FreeImage_Unload(dib);

	// the loader must fail instead of looking for chunks forever
	const std::vector<uint8_t> invalid[] = {
		// odd FORM size (13): an unknown empty chunk leaves 1 byte, which a chunk header does not fit in
		{ 'F', 'O', 'R', 'M', 0, 0, 0, 13, 'I', 'L', 'B', 'M', 'A', 'B', 'C', 'D', 0, 0, 0, 0 },
		// FORM size of 2 GB, the file ends after an unknown empty chunk
		{ 'F', 'O', 'R', 'M', 0x7F, 0xFF, 0xFF, 0xFF, 'I', 'L', 'B', 'M', 'A', 'B', 'C', 'D', 0, 0, 0, 0 },
		// chunk size (0xFFFFFFF8) larger than the FORM: skipping it moves back to the chunk header
		{ 'F', 'O', 'R', 'M', 0, 0, 0, 20, 'I', 'L', 'B', 'M', 'A', 'B', 'C', 'D', 0xFF, 0xFF, 0xFF, 0xF8,
		  0, 0, 0, 0, 0, 0, 0, 0 },
		// FORM size 3 is smaller than the 4-byte form type, although the file
		// contains a complete image: the loader must reject the FORM size
		{ 'F', 'O', 'R', 'M', 0, 0, 0, 3, 'P', 'B', 'M', ' ',
		  'B', 'M', 'H', 'D', 0, 0, 0, 20,
		  0, 2, 0, 1, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 1, 1, 0, 2, 0, 1,
		  'B', 'O', 'D', 'Y', 0, 0, 0, 2,
		  1, 2 },
		// FORM size 40 ends after the BODY chunk header, but the BODY length
		// says 2 bytes of pixels: the loader must not return the image from
		// inside the chunk loop
		{ 'F', 'O', 'R', 'M', 0, 0, 0, 40, 'P', 'B', 'M', ' ',
		  'B', 'M', 'H', 'D', 0, 0, 0, 20,
		  0, 2, 0, 1, 0, 0, 0, 0, 8, 0, 0, 0, 0, 0, 1, 1, 0, 2, 0, 1,
		  'B', 'O', 'D', 'Y', 0, 0, 0, 2,
		  1, 2 }
	};
	for (const auto& file : invalid) {
		dib = loadLimited(FIF_IFF, file.data(), file.size());
		EXPECT_EQ(dib, nullptr);
		if (dib) {
			FreeImage_Unload(dib);
		}
	}
}

#endif // FREEIMAGE_WITH_PLUGIN_IFF

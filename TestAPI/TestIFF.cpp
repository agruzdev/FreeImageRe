// ==========================================================
// FreeImage 3 Test Script
//
// IFF: chunk and FORM sizes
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
		  0, 0, 0, 0, 0, 0, 0, 0 }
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

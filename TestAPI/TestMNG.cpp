// ==========================================================
// FreeImage 3 Test Script
//
// MNG: end of file and chunk lengths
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


#if FREEIMAGE_WITH_PLUGIN_MNG

#include <vector>
#include <cstdint>

// ----------------------------------------------------------

TEST(MNG, NoEndChunk)
{
	// MNG file without MEND chunk, ending with an empty unknown chunk named "djhp":
	// the CRC of this chunk (0x2D61612D) reads the same in both byte orders.
	// The loader must fail instead of reading the end of the file forever.
	const std::vector<uint8_t> mng = {
		// MNG signature
		138, 77, 78, 71, 13, 10, 26, 10,
		// MHDR chunk (28 bytes) and its CRC
		0, 0, 0, 28, 'M', 'H', 'D', 'R',
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
		0xA8, 0x38, 0xC0, 0x64,
		// empty "djhp" chunk and its CRC
		0, 0, 0, 0, 'd', 'j', 'h', 'p',
		0x2D, 0x61, 0x61, 0x2D
	};
	FIBITMAP *dib = loadLimited(FIF_MNG, mng.data(), mng.size());
	EXPECT_EQ(dib, nullptr);
	if (dib) {
		FreeImage_Unload(dib);
	}
}

TEST(MNG, ChunkLengthLargerThanFile)
{
	// MNG file with an embedded PNG stream: a valid IHDR chunk followed by a chunk
	// whose length (0xFFFFFFF4) is larger than the file. Where long is a 32-bit type
	// (Windows, 32-bit builds), this length converted to long is -12, and skipping
	// the chunk moved the stream back to the start of the chunk.
	// The loader must fail instead of reading the same chunk forever.
	const std::vector<uint8_t> mng = {
		// MNG signature
		138, 77, 78, 71, 13, 10, 26, 10,
		// IHDR chunk: 1x1 pixel, 8-bit greyscale, and its CRC
		0, 0, 0, 13, 'I', 'H', 'D', 'R',
		0, 0, 0, 1, 0, 0, 0, 1, 8, 0, 0, 0, 0,
		0x3A, 0x7E, 0x9B, 0x55,
		// chunk header with a length of 0xFFFFFFF4
		0xFF, 0xFF, 0xFF, 0xF4, 'a', 'b', 'c', 'd'
	};
	FIBITMAP *dib = loadLimited(FIF_MNG, mng.data(), mng.size());
	EXPECT_EQ(dib, nullptr);
	if (dib) {
		FreeImage_Unload(dib);
	}
}

#endif // FREEIMAGE_WITH_PLUGIN_MNG

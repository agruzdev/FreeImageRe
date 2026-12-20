// ==========================================================
// FreeImage 3 Test Script
//
// PICT: negative lengths and truncated files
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


#if FREEIMAGE_WITH_PLUGIN_PICT

#include <vector>
#include <cstdint>

// ----------------------------------------------------------

TEST(PICT, NegativeOpcodeLength)
{
	// version 2 PICT file with two reserved opcodes 0x00D0, each followed by a 32-bit length:
	// the first length is 0, the second one is -12, which moves the stream back to the first opcode.
	// The loader must fail instead of reading the same opcodes forever.
	std::vector<uint8_t> pict(564, 0);
	// version opcode and version number (offset 522, checked by Validate)
	pict[523] = 0x11;
	pict[524] = 0x02;
	pict[525] = 0xFF;
	// version 2 header opcode, followed by 24 bytes of header data
	pict[526] = 0x0C;
	// reserved opcode 0x00D0 (offset 552) with a length of 0
	pict[553] = 0xD0;
	// reserved opcode 0x00D0 (offset 558) with a length of -12
	pict[559] = 0xD0;
	pict[560] = 0xFF;
	pict[561] = 0xFF;
	pict[562] = 0xFF;
	pict[563] = 0xF4;

	FIBITMAP *dib = loadLimited(FIF_PICT, pict.data(), pict.size());
	EXPECT_EQ(dib, nullptr);
	if (dib) {
		FreeImage_Unload(dib);
	}
}

TEST(PICT, Truncated)
{
	// the loader must fail instead of reading the end of the file forever

	// the 512-byte header, the picture size and the picture frame, followed by zeros only:
	// the version opcode is missing. Such a file does not pass Validate, but it is loaded
	// with the PICT plugin when the format is deduced from the file extension.
	{
		const std::vector<uint8_t> pict(530, 0);
		FIBITMAP *dib = loadLimited(FIF_PICT, pict.data(), pict.size());
		EXPECT_EQ(dib, nullptr);
		if (dib) {
			FreeImage_Unload(dib);
		}
	}

	// version 2 PICT file ending with a QuickTime JPEG opcode (0x8200)
	// whose length is larger than the rest of the file, with no JPEG data
	{
		std::vector<uint8_t> pict(566, 0);
		// version opcode and version number (offset 522, checked by Validate)
		pict[523] = 0x11;
		pict[524] = 0x02;
		pict[525] = 0xFF;
		// version 2 header opcode, followed by 24 bytes of header data
		pict[526] = 0x0C;
		// QuickTime JPEG opcode with a length of 1000 bytes, followed by 8 bytes of zeros
		pict[552] = 0x82;
		pict[556] = 0x03;
		pict[557] = 0xE8;
		FIBITMAP *dib = loadLimited(FIF_PICT, pict.data(), pict.size());
		EXPECT_EQ(dib, nullptr);
		if (dib) {
			FreeImage_Unload(dib);
		}
	}
}

#endif // FREEIMAGE_WITH_PLUGIN_PICT

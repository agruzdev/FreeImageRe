// ==========================================================
// FreeImage 3 Test Script
//
// WBMP: truncated extension headers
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


#if FREEIMAGE_WITH_PLUGIN_WBMP

#include <vector>
#include <cstdint>

// ----------------------------------------------------------

TEST(WBMP, MissingExtHeader)
{
	// WBMP file made of 2 bytes: the type field (0) and a fixed header field announcing
	// extension headers (0x80), which are missing. WBMP files have no signature: they are
	// loaded by the WBMP plugin when the format is deduced from the file extension.
	// The loader must fail instead of reading the end of the file forever.
	const std::vector<uint8_t> wbmp = { 0x00, 0x80 };
	FIBITMAP *dib = loadLimited(FIF_WBMP, wbmp.data(), wbmp.size());
	EXPECT_EQ(dib, nullptr);
	if (dib) {
		FreeImage_Unload(dib);
	}
}

#endif // FREEIMAGE_WITH_PLUGIN_WBMP

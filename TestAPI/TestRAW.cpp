// ==========================================================
// FreeImage 3 Test Script
//
// RAW: seek offsets which do not fit in a long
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


#if FREEIMAGE_WITH_LIBRAW

#include <vector>
#include <cstdint>
#include <cstring>

// ----------------------------------------------------------

TEST(RAW, LeafRecordSize)
{
	// TIFF structured file whose only tag is the Leaf metadata tag (34310), holding
	// a Leaf PKTS record with a record size of 0xFFFFFFCC. LibRaw skips the record by
	// seeking 0xFFFFFFCC bytes past its header (beyond the end of the file). Where long
	// is a 32-bit type (Windows, 32-bit builds), this offset was truncated to the start
	// of the record, which was then read again forever.
	std::vector<uint8_t> raw(96, 0);
	const uint8_t header[] = {
		// big endian TIFF header, first IFD at offset 8
		'M', 'M', 0, 42, 0, 0, 0, 8,
		// 1 entry: tag 34310, type UNDEFINED, 60 bytes at offset 26, then no next IFD
		0, 1, 0x86, 0x06, 0, 7, 0, 0, 0, 60, 0, 0, 0, 26, 0, 0, 0, 0,
		// PKTS record header (offset 26): tag, 4 bytes, 40-byte name (empty), record size
		'P', 'K', 'T', 'S'
	};
	memcpy(raw.data(), header, sizeof(header));
	raw[74] = 0xFF;
	raw[75] = 0xFF;
	raw[76] = 0xFF;
	raw[77] = 0xCC;

#if FREEIMAGE_WITH_LIBTIFF
	// FreeImage_GetFileType checks TIFF files with the RAW plugin, which parses them with LibRaw
	EXPECT_EQ(getFileTypeLimited(raw.data(), raw.size()), FIF_TIFF);
#endif

	// this is not a valid RAW file
	FIBITMAP *dib = loadLimited(FIF_RAW, raw.data(), raw.size());
	EXPECT_EQ(dib, nullptr);
	if (dib) {
		FreeImage_Unload(dib);
	}
}

#endif // FREEIMAGE_WITH_LIBRAW

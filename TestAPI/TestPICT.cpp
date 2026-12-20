// ==========================================================
// FreeImage 3 Test Script
//
// PICT: negative lengths, truncated files and reserved opcodes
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

namespace {

const int kWidth = 8;
const int kHeight = 2;

const uint8_t kPixels[kHeight][kWidth] = {
	{ 0, 1, 2, 3, 3, 2, 1, 0 },
	{ 3, 3, 0, 0, 1, 1, 2, 2 },
};

const uint8_t kColors[4][3] = {
	{ 0x00, 0x00, 0x00 },
	{ 0xFF, 0x00, 0x00 },
	{ 0x00, 0xFF, 0x00 },
	{ 0x00, 0x00, 0xFF },
};

void putWord(std::vector<uint8_t>& file, unsigned value) {
	file.push_back((uint8_t)(value >> 8));
	file.push_back((uint8_t)value);
}

void putDword(std::vector<uint8_t>& file, unsigned value) {
	putWord(file, value >> 16);
	putWord(file, value);
}

void putRect(std::vector<uint8_t>& file) {
	putWord(file, 0);
	putWord(file, 0);
	putWord(file, kHeight);
	putWord(file, kWidth);
}

/**
PackBitsRect (opcode 0x0098): an 8x2 image with 8-bit pixels and a 4 color table
*/
std::vector<uint8_t> makePackBitsRect() {
	std::vector<uint8_t> op;
	putWord(op, 0x0098);
	putWord(op, 0x8000 | kWidth);	// rowBytes, pixmap flag
	putRect(op);					// bounds
	putWord(op, 0);					// version
	putWord(op, 0);					// packType
	putDword(op, 0);				// packSize
	putDword(op, 0x00480000);		// hRes
	putDword(op, 0x00480000);		// vRes
	putWord(op, 0);					// pixelType
	putWord(op, 8);					// pixelSize
	putWord(op, 1);					// cmpCount
	putWord(op, 8);					// cmpSize
	putDword(op, 0);				// planeBytes
	putDword(op, 0);				// pmTable
	putDword(op, 0);				// pmReserved
	putDword(op, 0);				// color table seed
	putWord(op, 0);					// color table flags
	putWord(op, 3);					// number of colors - 1
	for (unsigned i = 0; i < 4; i++) {
		putWord(op, i);
		for (int c = 0; c < 3; c++) {
			putWord(op, kColors[i][c] * 0x0101u);
		}
	}
	putRect(op);					// source rectangle
	putRect(op);					// destination rectangle
	putWord(op, 0);					// transfer mode
	for (int y = 0; y < kHeight; y++) {
		op.push_back(1 + kWidth);	// packed line length
		op.push_back(kWidth - 1);	// PackBits: kWidth literal bytes
		op.insert(op.end(), kPixels[y], kPixels[y] + kWidth);
	}
	return op;
}

/**
Version 2 PICT file: header, a reserved opcode with its data, the image and the end opcode.
For opcodes 0x0100-0x7FFF, the data size is 2 * the high byte of the opcode, with no length field.
The first 4 data bytes, if read as a 32-bit length, would skip the rest of the data and the image,
up to the end opcode.
*/
std::vector<uint8_t> makePict(unsigned opcode) {
	const std::vector<uint8_t> image = makePackBitsRect();
	const unsigned dataSize = 2 * (opcode >> 8);

	std::vector<uint8_t> file(512, 0);
	putWord(file, 0);				// version 1 picture size
	putRect(file);					// picture frame
	putWord(file, 0x0011);			// version opcode
	putWord(file, 0x02FF);			// version 2
	putWord(file, 0x0C00);			// header opcode, 24 bytes
	putWord(file, 0xFFFE);
	putWord(file, 0);
	putDword(file, 0x00480000);
	putDword(file, 0x00480000);
	putRect(file);
	putDword(file, 0);
	putWord(file, opcode);
	if (dataSize >= 4) {
		putDword(file, (unsigned)(dataSize - 4 + image.size()));
		file.insert(file.end(), dataSize - 4, 0xA5);
	}
	else {
		file.insert(file.end(), dataSize, 0xA5);
	}
	file.insert(file.end(), image.begin(), image.end());
	putWord(file, 0x00FF);			// end of picture
	return file;
}

/**
The image after the reserved opcode must be loaded: read with the wrong length rule, the
opcode data would skip it and the load would fail
*/
void checkImage(unsigned opcode) {
	SCOPED_TRACE(testing::Message() << "reserved opcode 0x" << std::hex << opcode);
	std::vector<uint8_t> file = makePict(opcode);
	FIMEMORY *hmem = FreeImage_OpenMemory(file.data(), (uint32_t)file.size());
	ASSERT_NE(hmem, nullptr);
	FIBITMAP *dib = FreeImage_LoadFromMemory(FIF_PICT, hmem, 0);
	FreeImage_CloseMemory(hmem);
	ASSERT_NE(dib, nullptr);
	EXPECT_EQ(FreeImage_GetBPP(dib), 8u);
	EXPECT_EQ(FreeImage_GetWidth(dib), (unsigned)kWidth);
	EXPECT_EQ(FreeImage_GetHeight(dib), (unsigned)kHeight);
	FreeImage_Unload(dib);
}

} // namespace

TEST(PICT, ReservedOpcodeData)
{
	// reserved opcodes 0x0100-0x7FFF are followed by 2 * (high byte) bytes of data:
	// at the start of the range, and above 0x1FA3 (8100 in decimal)
	checkImage(0x0100);
	checkImage(0x2000);
	checkImage(0x7F00);
}

#endif // FREEIMAGE_WITH_PLUGIN_PICT

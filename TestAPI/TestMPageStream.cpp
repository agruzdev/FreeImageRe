// ==========================================================
// FreeImage 3 Test Script
//
// Design and implementation by
// - Herv? Drolon (drolon@infonie.fr)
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

// --------------------------------------------------------------------------

static unsigned DLL_CALLCONV
myReadProc(void *buffer, unsigned size, unsigned count, fi_handle handle) {
	return (unsigned)fread(buffer, size, count, (FILE *)handle);
}

static unsigned DLL_CALLCONV
myWriteProc(void *buffer, unsigned size, unsigned count, fi_handle handle) {
	return (unsigned)fwrite(buffer, size, count, (FILE *)handle);
}

static int DLL_CALLCONV
mySeekProc(fi_handle handle, long offset, int origin) {
	return fseek((FILE *)handle, offset, origin);
}

static long DLL_CALLCONV
myTellProc(fi_handle handle) {
	return ftell((FILE *)handle);
}

FIBOOL testStreamMultiPageOpen(const char *input, int flags) {
	// initialize your own IO functions

	FreeImageIO io;

	io.read_proc  = myReadProc;
	io.write_proc = myWriteProc;
	io.seek_proc  = mySeekProc;
	io.tell_proc  = myTellProc;

	FIBOOL bSuccess = FALSE;

	// Open src stream in read-only mode
	FILE *file = fopen(input, "r+b");	
	if (file != NULL) {
		// Open the multi-page file
		FREE_IMAGE_FORMAT fif = FreeImage_GetFileTypeFromHandle(&io, (fi_handle)file);
		FIMULTIBITMAP *src = FreeImage_OpenMultiBitmapFromHandle(fif, &io, (fi_handle)file, flags);

		if(src) {
			// get the page count
			int count = FreeImage_GetPageCount(src);
			EXPECT_TRUE(count > 1);

			// delete page 0 (modifications are stored to the cache)
			FreeImage_DeletePage(src, 0);

			// Close src file (nothing is done, the cache is cleared)
			bSuccess = FreeImage_CloseMultiBitmap(src, 0);
			EXPECT_TRUE(bSuccess);
		}

		// Close the src stream
		fclose(file);

		return bSuccess;
	}
		
	return bSuccess;
}

FIBOOL testStreamMultiPageSave(const char *input, const char *output, int input_flag, int output_flag) {
	// initialize your own IO functions

	FreeImageIO io;

	io.read_proc  = myReadProc;
	io.write_proc = myWriteProc;
	io.seek_proc  = mySeekProc;
	io.tell_proc  = myTellProc;

	FIBOOL bCreateNew = FALSE;
	FIBOOL bReadOnly = TRUE;
	FIBOOL bMemoryCache = TRUE;

	// Open src file (read-only, use memory cache)
	FREE_IMAGE_FORMAT fif = FreeImage_GetFileType(input);
	FIMULTIBITMAP *src = FreeImage_OpenMultiBitmap(fif, input, bCreateNew, bReadOnly, bMemoryCache, input_flag);
	
	if(src) {
		// Open dst stream in read/write mode
		FILE *file = fopen(output, "w+b");	
		if (file != NULL) {
			// Save the multi-page file to the stream
			FIBOOL bSuccess = FreeImage_SaveMultiBitmapToHandle(fif, src, &io, (fi_handle)file, output_flag);
			EXPECT_TRUE(bSuccess);

			// Close the dst stream
			fclose(file);

			// Close src file
			FreeImage_CloseMultiBitmap(src, 0);

			return TRUE;
		}
		
		// Close src
		FreeImage_CloseMultiBitmap(src, 0);
	}

	return FALSE;
}

FIBOOL testStreamMultiPageOpenSave(const char *input, const char *output, int input_flag, int output_flag) {
	// initialize your own IO functions

	FreeImageIO io;

	io.read_proc  = myReadProc;
	io.write_proc = myWriteProc;
	io.seek_proc  = mySeekProc;
	io.tell_proc  = myTellProc;

	FIBOOL bSuccess = FALSE;

	// Open src stream in read-only mode
	FILE *src_file = fopen(input, "r+b");
	EXPECT_TRUE(src_file);
	if (src_file != NULL) {
		// Open the multi-page file
		FREE_IMAGE_FORMAT fif = FreeImage_GetFileTypeFromHandle(&io, (fi_handle)src_file);
		FIMULTIBITMAP *src = FreeImage_OpenMultiBitmapFromHandle(fif, &io, (fi_handle)src_file, input_flag);

		if(src) {
			// get the page count
			int count = FreeImage_GetPageCount(src);
			EXPECT_TRUE(count > 2);

			// Load the bitmap at position '2'
			FIBITMAP *dib = FreeImage_LockPage(src, 2);
			if(dib) {
				FreeImage_Invert(dib);
				// Unload the bitmap (apply change to src, modifications are stored to the cache)
				FreeImage_UnlockPage(src, dib, TRUE);
			}

			// delete page 0 (modifications are stored to the cache)
			FreeImage_DeletePage(src, 0);

			// insert a new page at position '0' (modifications are stored to the cache)
			FIBITMAP *page = createZonePlateImage(512, 512, 128);
			FreeImage_InsertPage(src, 0, page);
			FreeImage_Unload(page);

			// Open dst stream in read/write mode
			FILE *dst_file = fopen(output, "w+b");	
			EXPECT_TRUE(dst_file);
			if (dst_file != NULL) {
				// Save the multi-page file to the stream (modifications are applied)
				FIBOOL bSuccess = FreeImage_SaveMultiBitmapToHandle(fif, src, &io, (fi_handle)dst_file, output_flag);
				EXPECT_TRUE(bSuccess);

				// Close the dst stream
				fclose(dst_file);
			}

			// Close src file (nothing is done, the cache is cleared)
			bSuccess = FreeImage_CloseMultiBitmap(src, 0);
			EXPECT_TRUE(bSuccess);
		}

		// Close the src stream
		fclose(src_file);

		return bSuccess;
	}

	return FALSE;
}

// --------------------------------------------------------------------------

TEST(TIFF, StreamMultiPage)
{
	std::string lpszPathName = TEST_INPUT("sample.tif");

	FIBOOL bSuccess;
	

	// test multipage stream (opening)
	bSuccess = testStreamMultiPageOpen(lpszPathName.c_str(), 0);
	EXPECT_TRUE(bSuccess);

	// test multipage stream (save as)
	bSuccess = testStreamMultiPageSave(lpszPathName.c_str(), TEST_OUTPUT_CSTR("clone-stream.tif"), 0, 0);
	EXPECT_TRUE(bSuccess);
	
	// test multipage stream (open, modify, save as)
	bSuccess = testStreamMultiPageOpenSave(lpszPathName.c_str(), TEST_OUTPUT_CSTR("redirect-stream.tif"), 0, 0);
	EXPECT_TRUE(bSuccess);

}

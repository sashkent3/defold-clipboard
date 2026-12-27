#include <dmsdk/sdk.h>
#include "clipboard_private.h"

#if defined(DM_PLATFORM_WINDOWS)

#include <windows.h>
#include <stdlib.h>

// Texts in Lua are UTF-8, in the clipboard UTF-16. Windows converts them for apps that only use CF_TEXT.

void clipboard_to_clipboard(const char* text) {
	// https://stackoverflow.com/a/15378096/1266551
	if (OpenClipboard(NULL)) {
		EmptyClipboard();
		int length = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
		HGLOBAL hClipboardData = GlobalAlloc(GMEM_MOVEABLE, length * sizeof(WCHAR));
		if (hClipboardData) {
			WCHAR* pchData = (WCHAR*) GlobalLock(hClipboardData);
			if (pchData) {
				MultiByteToWideChar(CP_UTF8, 0, text, -1, pchData, length);
				GlobalUnlock(hClipboardData);
				SetClipboardData(CF_UNICODETEXT, hClipboardData);
			}
		}
		CloseClipboard();
	}
}

// The returned string stays valid until the next call. It is empty if there is no text, as on other platforms.
const char* clipboard_from_clipboard() {
	static char* last_pasted;
	free(last_pasted);
	last_pasted = NULL;

	if (OpenClipboard(NULL)) {
		HANDLE hClipboardData = GetClipboardData(CF_UNICODETEXT);
		if (hClipboardData) {
			WCHAR *pchData = (WCHAR*) GlobalLock(hClipboardData);
			if (pchData) {
				int size = WideCharToMultiByte(CP_UTF8, 0, pchData, -1, NULL, 0, NULL, NULL);
				last_pasted = (char*) calloc(size + 1, 1); // ends with a zero even if the conversion fails
				if (last_pasted) WideCharToMultiByte(CP_UTF8, 0, pchData, -1, last_pasted, size, NULL, NULL);
				GlobalUnlock(hClipboardData);
			}
		}
		CloseClipboard();
	}
	return last_pasted ? last_pasted : "";
}

#endif

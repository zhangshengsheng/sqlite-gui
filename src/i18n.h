#ifndef __I18N_H__
#define __I18N_H__

#include <windows.h>
#include <tchar.h>

namespace i18n {
	enum ELanguage {
		I18N_AUTO = 0,
		I18N_ENGLISH = 1,
		I18N_CHINESE = 2
	};

	// Call after prefs::load()
	void init();

	// Raw preference value (I18N_AUTO / I18N_ENGLISH / I18N_CHINESE)
	int getLanguageSetting();
	// Effective language (I18N_ENGLISH / I18N_CHINESE)
	int getLanguage();

	void setLanguage(int setting);

	// Translate English source string; returns original when no translation exists
	const TCHAR* tr(const TCHAR* text);
	// Always look up Chinese translation regardless of active language (used for menu lookup)
	const TCHAR* toChinese(const TCHAR* text);

	// LoadString with translation applied
	int loadString(HINSTANCE hInstance, UINT uID, LPTSTR lpBuffer, int cchBufferMax);

	// LoadMenu with translation applied
	HMENU loadMenu(HINSTANCE hInstance, LPCTSTR lpMenuName);
	// Recursively translate all menu items
	void translateMenu(HMENU hMenu);
	// Translate window caption and all child controls
	void translateWindow(HWND hWnd);
}

// Convenience macro for UI strings: T("Open")
// Preserves the TCHAR* type of TEXT() so existing WinAPI call sites stay compatible.
#define T(s) const_cast<TCHAR*>(i18n::tr(TEXT(s)))

#endif

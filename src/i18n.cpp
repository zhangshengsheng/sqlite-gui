#include <windows.h>
#include <commctrl.h>
#include <tchar.h>
#include <string>
#include <unordered_map>
#include <vector>
#include <algorithm>
#include <cstdio>

#include "i18n.h"
#include "prefs.h"
#include "resource.h"

extern TCHAR APP_PATH[MAX_PATH];

namespace i18n {
	static int settingLanguage = LANG_AUTO;
	static int activeLanguage = LANG_ENGLISH;
	static bool initialized = false;
	static std::unordered_map<std::wstring, std::wstring> dict;
	static std::unordered_map<std::wstring, std::wstring> revDict;

	static std::wstring utf8to16(const std::string& s) {
		if (s.empty())
			return std::wstring();
		int len = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), 0, 0);
		std::wstring out((size_t)len, L'\0');
		if (len > 0)
			MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &out[0], len);
		return out;
	}

	static bool readJsonString(const char*& p, const char* end, std::string& out) {
		while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n'))
			p++;
		if (p >= end || *p != '"')
			return false;
		p++;
		out.clear();
		while (p < end) {
			unsigned char c = (unsigned char)*p++;
			if (c == '"')
				return true;
			if (c == '\\') {
				if (p >= end)
					return false;
				char e = *p++;
				switch (e) {
					case '"':  out += '"';  break;
					case '\\': out += '\\'; break;
					case '/':  out += '/';  break;
					case 'b':  out += '\b'; break;
					case 'f':  out += '\f'; break;
					case 'n':  out += '\n'; break;
					case 'r':  out += '\r'; break;
					case 't':  out += '\t'; break;
					case 'u': {
						if (p + 4 > end)
							return false;
						unsigned int cp = 0;
						for (int i = 0; i < 4; i++) {
							char h = *p++;
							cp <<= 4;
							if (h >= '0' && h <= '9') cp += (unsigned int)(h - '0');
							else if (h >= 'a' && h <= 'f') cp += (unsigned int)(h - 'a' + 10);
							else if (h >= 'A' && h <= 'F') cp += (unsigned int)(h - 'A' + 10);
							else return false;
						}
						// Encode the code point back as UTF-8
						if (cp < 0x80) {
							out += (char)cp;
						} else if (cp < 0x800) {
							out += (char)(0xC0 | (cp >> 6));
							out += (char)(0x80 | (cp & 0x3F));
						} else {
							out += (char)(0xE0 | (cp >> 12));
							out += (char)(0x80 | ((cp >> 6) & 0x3F));
							out += (char)(0x80 | (cp & 0x3F));
						}
						break;
					}
					default:
						out += e;
						break;
				}
			} else {
				out += (char)c;
			}
		}
		return false;
	}

	static bool parseJson(const char* data, int len) {
		const char* p = data;
		const char* end = data + len;
		// Skip UTF-8 BOM
		if (len >= 3 && (unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF)
			p += 3;

		while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n'))
			p++;
		if (p >= end || *p != '{')
			return false;
		p++;

		std::string key, val;
		while (p < end) {
			while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n' || *p == ','))
				p++;
			if (p < end && *p == '}')
				return true;
			if (!readJsonString(p, end, key))
				return false;
			while (p < end && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n'))
				p++;
			if (p >= end || *p != ':')
				return false;
			p++;
			if (!readJsonString(p, end, val))
				return false;
			if (!key.empty() && !val.empty())
				dict[utf8to16(key)] = utf8to16(val);
		}
		return dict.size() > 0;
	}

	static bool loadEmbedded(const char*& data, int& len) {
		HMODULE hMod = GetModuleHandle(0);
		HRSRC rc = FindResource(hMod, MAKEINTRESOURCE(IDR_LANG_ZH), RT_RCDATA);
		if (!rc)
			return false;
		HGLOBAL hRes = LoadResource(hMod, rc);
		if (!hRes)
			return false;
		len = SizeofResource(hMod, rc);
		data = (const char*)LockResource(hRes);
		return data && len > 0;
	}

	static bool loadFromFile(const TCHAR* path, std::string& out) {
		FILE* f = _tfopen(path, TEXT("rb"));
		if (!f)
			return false;
		if (fseek(f, 0, SEEK_END) != 0) {
			fclose(f);
			return false;
		}
		long size = ftell(f);
		if (size <= 0 || fseek(f, 0, SEEK_SET) != 0) {
			fclose(f);
			return false;
		}
		out.resize((size_t)size);
		size_t n = fread(&out[0], 1, (size_t)size, f);
		fclose(f);
		out.resize(n);
		return n > 0;
	}

	static bool buildReverseDict() {
		revDict.clear();
		// Deterministic order: prefer the shortest English source when several
		// English strings share the same Chinese translation.
		std::vector<std::wstring> keys;
		keys.reserve(dict.size());
		for (std::unordered_map<std::wstring, std::wstring>::const_iterator it = dict.begin(); it != dict.end(); ++it)
			keys.push_back(it->first);
		std::sort(keys.begin(), keys.end(), [](const std::wstring& a, const std::wstring& b) {
			if (a.size() != b.size())
				return a.size() < b.size();
			return a < b;
		});
		for (size_t i = 0; i < keys.size(); i++)
			revDict[dict[keys[i]]] = keys[i];
		return !dict.empty();
	}

	static bool loadDictionary() {
		dict.clear();
		revDict.clear();
		std::string content;
		TCHAR path[MAX_PATH + 64];
		_sntprintf(path, MAX_PATH + 64, TEXT("%s\\lang\\zh_CN.json"), APP_PATH);
		if (loadFromFile(path, content) && parseJson(content.c_str(), (int)content.size()))
			return buildReverseDict();

		const char* data = 0;
		int len = 0;
		if (loadEmbedded(data, len))
			return parseJson(data, len) && buildReverseDict();
		return false;
	}

	static int detectSystemLanguage() {
		LANGID langId = GetUserDefaultUILanguage();
		return PRIMARYLANGID(langId) == LANG_CHINESE ? LANG_CHINESE : LANG_ENGLISH;
	}

	void init() {
		settingLanguage = prefs::get("language");
		if (settingLanguage != LANG_ENGLISH && settingLanguage != LANG_CHINESE)
			settingLanguage = LANG_AUTO;
		activeLanguage = (settingLanguage == LANG_AUTO) ? detectSystemLanguage() : settingLanguage;
		loadDictionary();
		initialized = true;
	}

	int getLanguageSetting() {
		return settingLanguage;
	}

	int getLanguage() {
		return activeLanguage;
	}

	void setLanguage(int setting) {
		if (setting != LANG_AUTO && setting != LANG_ENGLISH && setting != LANG_CHINESE)
			setting = LANG_AUTO;
		settingLanguage = setting;
		prefs::set("language", setting);
		prefs::save();
		activeLanguage = (setting == LANG_AUTO) ? detectSystemLanguage() : setting;
		loadDictionary();
	}

	const TCHAR* tr(const TCHAR* text) {
		if (!initialized || !text || !*text || activeLanguage != LANG_CHINESE || dict.empty())
			return text;
		std::unordered_map<std::wstring, std::wstring>::const_iterator it = dict.find(text);
		return it != dict.end() ? it->second.c_str() : text;
	}

	const TCHAR* toChinese(const TCHAR* text) {
		if (!initialized || !text || !*text || dict.empty())
			return text;
		std::unordered_map<std::wstring, std::wstring>::const_iterator it = dict.find(text);
		return it != dict.end() ? it->second.c_str() : text;
	}

	// Translate displayed text in either direction
	static const TCHAR* translateText(const TCHAR* text) {
		if (!initialized || !text || !*text)
			return text;
		const std::unordered_map<std::wstring, std::wstring>& table = (activeLanguage == LANG_CHINESE) ? dict : revDict;
		if (table.empty())
			return text;
		std::unordered_map<std::wstring, std::wstring>::const_iterator it = table.find(text);
		return it != table.end() ? it->second.c_str() : text;
	}

	int loadString(HINSTANCE hInstance, UINT uID, LPTSTR lpBuffer, int cchBufferMax) {
		int n = ::LoadString(hInstance, uID, lpBuffer, cchBufferMax);
		if (n > 0 && cchBufferMax > 1) {
			const TCHAR* translated = tr(lpBuffer);
			if (translated != lpBuffer) {
				_tcsncpy(lpBuffer, translated, cchBufferMax - 1);
				lpBuffer[cchBufferMax - 1] = 0;
				n = (int)_tcslen(lpBuffer);
			}
		}
		return n;
	}

	HMENU loadMenu(HINSTANCE hInstance, LPCTSTR lpMenuName) {
		HMENU hMenu = ::LoadMenu(hInstance, lpMenuName);
		translateMenu(hMenu);
		return hMenu;
	}

	void translateMenu(HMENU hMenu) {
		if (!hMenu)
			return;
		int count = GetMenuItemCount(hMenu);
		TCHAR buf[1024];
		for (int i = 0; i < count; i++) {
			buf[0] = 0;
			if (GetMenuString(hMenu, i, buf, 1024, MF_BYPOSITION) > 0) {
				const TCHAR* translated = translateText(buf);
				if (translated != buf) {
					MENUITEMINFO mii = {0};
					mii.cbSize = sizeof(MENUITEMINFO);
					mii.fMask = MIIM_STRING;
					mii.dwTypeData = (TCHAR*)translated;
					SetMenuItemInfo(hMenu, i, TRUE, &mii);
				}
			}
			MENUITEMINFO sub = {0};
			sub.cbSize = sizeof(MENUITEMINFO);
			sub.fMask = MIIM_SUBMENU;
			if (GetMenuItemInfo(hMenu, i, TRUE, &sub) && sub.hSubMenu)
				translateMenu(sub.hSubMenu);
		}
	}

	static void translateHeader(HWND hHeader) {
		if (!hHeader)
			return;
		int count = Header_GetItemCount(hHeader);
		TCHAR buf[512];
		for (int i = 0; i < count; i++) {
			buf[0] = 0;
			HDITEM hdi = {0};
			hdi.mask = HDI_TEXT;
			hdi.pszText = buf;
			hdi.cchTextMax = 512;
			if (Header_GetItem(hHeader, i, &hdi) && buf[0]) {
				const TCHAR* translated = translateText(buf);
				if (translated != buf) {
					hdi.pszText = (TCHAR*)translated;
					Header_SetItem(hHeader, i, &hdi);
				}
			}
		}
	}

	static void translateTabs(HWND hTab) {
		int count = TabCtrl_GetItemCount(hTab);
		TCHAR buf[512];
		for (int i = 0; i < count; i++) {
			buf[0] = 0;
			TCITEM tci = {0};
			tci.mask = TCIF_TEXT;
			tci.pszText = buf;
			tci.cchTextMax = 512;
			if (TabCtrl_GetItem(hTab, i, &tci) && buf[0]) {
				const TCHAR* translated = translateText(buf);
				if (translated != buf) {
					tci.pszText = (TCHAR*)translated;
					TabCtrl_SetItem(hTab, i, &tci);
				}
			}
		}
	}

	static BOOL CALLBACK enumChildProc(HWND hWnd, LPARAM) {
		TCHAR cls[64];
		GetClassName(hWnd, cls, 64);
		if (!_tcscmp(cls, WC_LISTVIEW)) {
			translateHeader((HWND)SendMessage(hWnd, LVM_GETHEADER, 0, 0));
		} else if (!_tcscmp(cls, WC_TABCONTROL)) {
			translateTabs(hWnd);
		} else {
			TCHAR buf[1024];
			buf[0] = 0;
			int n = GetWindowText(hWnd, buf, 1024);
			if (n > 0) {
				const TCHAR* translated = translateText(buf);
				if (translated != buf)
					SetWindowText(hWnd, translated);
			}
		}
		return TRUE;
	}

	void translateWindow(HWND hWnd) {
		if (!hWnd)
			return;
		TCHAR buf[1024];
		buf[0] = 0;
		if (GetWindowText(hWnd, buf, 1024) > 0) {
			const TCHAR* translated = translateText(buf);
			if (translated != buf)
				SetWindowText(hWnd, translated);
		}
		EnumChildWindows(hWnd, enumChildProc, 0);
	}
}

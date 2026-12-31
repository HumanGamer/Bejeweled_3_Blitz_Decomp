#pragma once

#pragma warning(disable:4786)
#pragma warning(disable:4503)

#undef _WIN32_WINNT
#undef WIN32_LEAN_AND_MEAN

#define WIN32_LEAN_AND_MEAN
#define _WIN32_WINNT 0x0501
#undef _UNICODE
#undef UNICODE

#include <string>
#include <vector>
#include <set>
#include <map>
#include <list>
#include <algorithm>
#include <cstdlib>

#include <Windows.h>
#include <shellapi.h>
#include <mmsystem.h>

#ifdef _USE_WIDE_STRING

typedef std::wstring SexyString;
#define _S(x)        L ##x

#define sexystrncmp			wcsncmp
#define sexystrcmp			wcscmp
#define sexystricmp			wcsicmp
#define sexysscanf			swscanf
#define sexyatoi			_wtoi
#define sexystrcpy			wcscpy

#define SexyStringToStringFast(x)	WStringToString(x)
#define SexyStringToWStringFast(x)	(x)
#define StringToSexyStringFast(x)	StringToWString(x)
#define WStringToSexyStringFast(x)	(x)

#ifndef SEXYFRAMEWORK_NO_REDEFINE_WIN_API
// Redefine the functions and structs we need to be wide-string
#undef CreateWindowEx
#undef RegisterClass
#undef MessageBox
#undef ShellExecute
#undef GetTextExtentPoint32
#undef RegisterWindowMessage
#undef CreateMutex
#undef DrawTextEx
#undef TextOut

#define CreateWindowEx				CreateWindowExW
#define RegisterClass				RegisterClassW
#define WNDCLASS					WNDCLASSW
#define MessageBox					MessageBoxW
#define ShellExecute				ShellExecuteW
#define GetTextExtentPoint32		GetTextExtentPoint32W
#define RegisterWindowMessage		RegisterWindowMessageW
#define CreateMutex					CreateMutexW
#define DrawTextEx					DrawTextExW
#define TextOut						TextOutW
#endif

#else

typedef std::string			SexyString;
#define _S(x)				x


#define sexystrncmp			strncmp
#define sexystrcmp			strcmp
#define sexystricmp			stricmp
#define sexysscanf			sscanf
#define sexyatoi			atoi
#define sexystrcpy			strcpy

#define SexyStringToStringFast(x)	(x)
#define SexyStringToWStringFast(x)	StringToWString(x)
#define StringToSexyStringFast(x)	(x)
#define WStringToSexyStringFast(x)	WStringToString(x)

#endif

#define LONG_BIGE_TO_NATIVE(l) (((l >> 24) & 0xFF) | ((l >> 8) & 0xFF00) | ((l << 8) & 0xFF0000) | ((l << 24) & 0xFF000000))
#define WORD_BIGE_TO_NATIVE(w) (((w >> 8) & 0xFF) | ((w << 8) & 0xFF00))
#define LONG_LITTLEE_TO_NATIVE(l) (l)
#define WORD_LITTLEE_TO_NATIVE(w) (w)

#define LENGTH(anyarray) (sizeof(anyarray) / sizeof(anyarray[0]))

typedef unsigned char uchar;
typedef unsigned short ushort;
typedef unsigned int uint;
typedef unsigned long ulong;
typedef __int64 int64;

typedef std::map<std::string, std::string>		DefinesMap;
typedef std::map<std::wstring, std::wstring>	WStringWStringMap;
typedef SexyString::value_type					SexyChar;
#define HAS_SEXYCHAR

#define SEXY_PI 3.14159265358979323846
#define SEXY_PI_SHORT 3.14159

namespace Sexy
{
    const ulong SEXY_RAND_MAX = 0x7FFFFFFF;

    extern bool gDebug;
    extern HINSTANCE gHInstance;

    int Rand();
    int Rand(int range);
    float Rand(float range);
    void SRand(ulong theSeed);

    float DegToRad(float theDeg);

    extern std::string	vformat(const char* fmt, va_list argPtr);
    extern std::wstring	vformat(const wchar_t* fmt, va_list argPtr);
    extern std::string	StrFormat(const char* fmt ...);
    extern std::wstring	StrFormat(const wchar_t* fmt ...);

    bool CheckFor98Mill();
    bool CheckForVista();
    std::string GetAppDataFolder();
    void SetAppDataFolder(const std::string& thePath);

    std::string			StringToUpper(const std::string& theString);
    std::wstring		StringToUpper(const std::wstring& theString);
    std::string			StringToLower(const std::string& theString);
    std::wstring		StringToLower(const std::wstring& theString);

    std::wstring		StringToWString(const std::string &theString);
    std::string			WStringToString(const std::wstring &theString);
    SexyString			StringToSexyString(const std::string& theString);
    SexyString			WStringToSexyString(const std::wstring& theString);
    std::string			SexyStringToString(const SexyString& theString);
    std::wstring		SexyStringToWString(const SexyString& theString);
    SexyString          ToSexyString(const std::string& theString);
    SexyString          ToSexyString(const std::wstring& theString);
    std::string         ToString(const std::string& theString);
    std::string         ToString(const std::wstring& theString);

    std::string			Upper(const std::string& theData);
    std::wstring		Upper(const std::wstring& theData);
    std::string			Lower(const std::string& theData);
    std::wstring		Lower(const std::wstring& theData);
    std::string			Trim(const std::string& theString);
    std::wstring		Trim(const std::wstring& theString);

    bool StringToInt(const std::string theString, int* theIntVal);
    bool StringToDouble(const std::string theString, double* theDoubleVal);
    bool StringToInt(const std::wstring theString, int* theIntVal);
    bool StringToDouble(const std::wstring theString, double* theDoubleVal);

    SexyString CommaSeperate(int theValue);

    std::string XMLDecodeString(const std::string& theString);
    std::string XMLEncodeString(const std::string& theString);
    std::wstring XMLDecodeString(const std::wstring& theString);
    std::wstring XMLEncodeString(const std::wstring& theString);

    bool Deltree(const std::string& thePath);
    bool FileExists(const std::string& theFileName);
    void MkDir(const std::string& theDir);
    std::string GetFileName(const std::string& thePath, bool noExtension = false);
    std::wstring GetFileName(const std::wstring& thePath, bool noExtension = false);
    std::string GetFileDir(const std::string& thePath, bool withSlash = false);

    std::string RemoveTrailingSlash(const std::string& theDirectory);

    std::string GetCurDir();
    std::string GetFullPath(const std::string& theRelPath);
    std::string GetPathFrom(const std::string& theRelPath, const std::string& theDir);

    int GetNextUTF8CharFromStream(const char** theBuffer, int theLen, wchar_t* theChar);
    std::wstring UTF8StringToWString(const std::string& theUTF8String);

    std::string GetOSVersionString();
    void GetProcessorInfoStrings(std::vector<std::string>& strings);

    struct StringLessNoCase { bool operator()(const std::string &s1, const std::string &s2) const { return _stricmp(s1.c_str(),s2.c_str())<0; } };
}

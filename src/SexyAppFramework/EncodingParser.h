#pragma once

#include "Common.h"

struct PFILE;

namespace Sexy
{
    typedef std::vector<wchar_t> EncodingParserBuffer;

    class EncodingParser
    {
    protected:
        PFILE* mFile;
        EncodingParserBuffer mBufferedText;
        bool (EncodingParser::*mGetCharFunc)(wchar_t* theChar, bool* error);
        bool mForcedEncodingType;
        bool mFirstChar;
        bool mByteSwap;

    public:
        enum EncodingType
        {
            ASCII,
            UTF_8,
            UTF_16,
            UTF_16_LE,
            UTF_16_BE,
        };
        enum GetCharReturnType
        {
            SUCCESSFUL,
            INVALID_CHARACTER,
            END_OF_FILE,
            FAILURE,
        };

    public:
        EncodingParser();
        virtual ~EncodingParser();

        virtual void SetEncodingType(EncodingType theEncoding);
        virtual bool OpenFile(const std::string& theFileName);
        virtual bool CloseFile();
        virtual bool EndOfFile();
        virtual void SetStringSource(const std::wstring& theString);
        virtual GetCharReturnType GetChar(wchar_t* theChar);
        virtual bool PutChar(const wchar_t& theChar);
        virtual bool PutString(const std::wstring& theString);

    private:
        bool GetAsciiChar(wchar_t* theChar, bool* error);
        bool GetUTF8Char(wchar_t* theChar, bool* error);
        bool GetUTF16Char(wchar_t* theChar, bool* error);
        bool GetUTF16LEChar(wchar_t* theChar, bool* error);
        bool GetUTF16BEChar(wchar_t* theChar, bool* error);
    };
}

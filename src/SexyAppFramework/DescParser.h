#pragma once

#include "Common.h"
#include "EncodingParser.h"

namespace Sexy
{
    class DataElement
    {
        // TODO: Implement
    };

    class ListDataElement : public DataElement
    {
        // TODO: Implement
    };

    typedef std::map<std::wstring, DataElement*> DataElementMap;
    class DescParser : public EncodingParser
    {
    public:
        int mCmdSep;
        std::wstring mError;
        int mCurrentLineNum;
        std::wstring mCurrentLine;
	    DataElementMap mDefineMap;

    public:
        // TODO: Implement

	    bool LoadDescriptor(const std::string& theFileName);
    };
}

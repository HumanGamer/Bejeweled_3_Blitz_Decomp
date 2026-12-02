#pragma once

#include "Common.h"
#include "EncodingParser.h"

namespace Sexy
{
    class XMLParser : public EncodingParser
    {
    protected:
        std::string mFileName;
        SexyString mErrorText;
        int mLineNum;
        bool mHasFailed;
        bool mAllowComments;
	    SexyString mSection;

    protected:
        // TODO: Implement

    public:
        // TODO: Implement

    public:

        // TODO: Implement

        int GetCurrentLineNum();
        std::string GetFileName();

        // TODO: Implement
    };
}

#pragma once

#include "Common.h"
#include "SexyAppBase.h"

namespace Sexy
{
    class XMLParser;
    class Buffer;
    class SexyAppBase;

    class PropertiesParser
    {
    public:
        SexyAppBase* mApp;
        XMLParser* mXMLParser;
        SexyString mError;
        bool mHasFailed;

    protected:
	    void Fail(const SexyString& theErrorText);

        bool ParseSingleElement(SexyString* theString);
        bool ParseStringArray(StringVector* theStringVector);
        bool ParseProperties();
	    bool DoParseProperties();

    public:
        PropertiesParser(SexyAppBase* theApp);
        virtual ~PropertiesParser();

        bool ParsePropertiesFile(const std::string& theFilename);
        bool ParsePropertiesBuffer(const Buffer& theBuffer);
        SexyString GetErrorText();
    };
}

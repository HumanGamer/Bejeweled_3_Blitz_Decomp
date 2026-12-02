#pragma once

#include "Common.h"
#include "EncodingParser.h"

namespace Sexy
{
    typedef std::map<SexyString, SexyString>	XMLParamMap;
    typedef std::list<XMLParamMap::iterator>	XMLParamMapIteratorList;

    class XMLElement
    {
    public:
        enum
        {
            TYPE_NONE,
            TYPE_START,
            TYPE_END,
            TYPE_ELEMENT,
            TYPE_INSTRUCTION,
            TYPE_COMMENT
        };
    public:

        int mType;
        SexyString mSection;
        SexyString mValue;
        SexyString mValueEncoded;
        SexyString mInstruction;
        XMLParamMap mAttributes;
        XMLParamMap mAttributesEncoded;
        XMLParamMapIteratorList	mAttributeIteratorList; // stores attribute iterators in their original order
        XMLParamMapIteratorList	mAttributeEncodedIteratorList; // stores attribute encoded iterators in their original order
    };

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
        void Fail(const SexyString& theErrorText);
        void Init();

        bool AddAttribute(XMLElement* theElement, const SexyString& theAttributeKey, const SexyString& theAttributeValue);
        bool AddAttributeEncoded(XMLElement* theElement, const SexyString& theAttributeKey, const SexyString& theAttributeEncodedValue);

    public:
        XMLParser();
        ~XMLParser() override;

	    bool OpenFile(const std::string& theFileName) override;
        void SetStringSource(const std::wstring& theString) override;
        void SetStringSource(const std::string& theString);
        bool NextElement(XMLElement* theElement);
        SexyString GetErrorText();
        int GetCurrentLineNum();
        std::string GetFileName();

        inline void AllowComments(bool doAllow) { mAllowComments = doAllow; }

	    bool HasFailed();
    };
}

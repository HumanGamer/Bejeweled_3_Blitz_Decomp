#pragma once

#include "Common.h"
#include "EncodingParser.h"

namespace Sexy
{
    class DataElement
    {
    public:
        bool mIsList;

    public:
        DataElement();
        virtual ~DataElement();

        virtual DataElement* Duplicate() = 0;
    };

    typedef std::vector<DataElement*> DataElementVector;

    class ListDataElement : public DataElement
    {
    public:
        DataElementVector mElementVector;

    public:
        ListDataElement();
        ListDataElement(const ListDataElement &theListDataElement);
        ~ListDataElement() override;

        ListDataElement& operator=(const ListDataElement& theListDataElement);

        DataElement *Duplicate() override;
    };

    class SingleDataElement : public DataElement
    {
    public:
        std::wstring mString;
        DataElement* mValue;

    public:
        SingleDataElement();
        SingleDataElement(const std::wstring& theString);
        SingleDataElement(const SingleDataElement &theSingleDataElement);
        ~SingleDataElement() override;

        DataElement *Duplicate() override;
    };

    typedef std::map<std::wstring, DataElement*> DataElementMap;
    typedef std::vector<std::string> StringVector;
    typedef std::vector<std::wstring> WideStringVector;
    typedef std::vector<int> IntVector;
    typedef std::vector<double> DoubleVector;

    class DescParser : public EncodingParser
    {
    public:
        enum
        {
            CMDSEP_SEMICOLON = 1,
            CMDSEP_NO_INDENT = 2,
        };

    public:
        int mCmdSep;
        std::wstring mError;
        int mCurrentLineNum;
        std::wstring mCurrentLine;
	    DataElementMap mDefineMap;

    public:
        virtual bool Error(const std::wstring& theError);
        virtual DataElement* Dereference(const std::wstring& theString);
        bool IsImmediate(const std::wstring& theString);
	    std::wstring Unquote(const std::wstring& theQuotedString);
        bool GetValues(ListDataElement* theSource, ListDataElement* theValues);
        std::wstring DataElementToString(DataElement* theDataElement, bool foldedConstant = true); // TODO: Figure out foldedConstant
	    bool DataToString(DataElement* theSource, std::wstring* theString);
        bool DataToInt(DataElement* theSource, int* theInt);
        bool DataToStringVector(DataElement* theSource, WideStringVector* theStringVector);
        bool DataToList(DataElement* theSource, ListDataElement* theValues);
	    bool DataToIntVector(DataElement* theSource, IntVector* theIntVector);
	    bool DataToDoubleVector(DataElement* theSource, DoubleVector* theDoubleVector);
        bool ParseToList(const std::wstring& theString, ListDataElement* theList, bool expectListEnd, int* theStringPos);
        bool ParseDescriptorLine(const std::wstring& theDescriptorLine);

        // You must implement this one
        virtual bool HandleCommand(const ListDataElement& theParams) = 0;

    public:
        DescParser();
        ~DescParser() override;
        // TODO: Implement

	    bool LoadDescriptor(const std::string& theFileName);
    };
}

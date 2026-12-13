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
        int mCmdSep;
        std::wstring mError;
        int mCurrentLineNum;
        std::wstring mCurrentLine;
	    DataElementMap mDefineMap;

    public:

        // TODO: Implement

        virtual DataElement* Dereference(const std::wstring& theString);
        bool IsImmediate(const std::wstring& mString);

        // TODO: Implement

        bool GetValues(ListDataElement* theSource, ListDataElement* theValues);

        // TODO: Implement

	    bool DataToString(DataElement* theSource, std::wstring* theString);
        bool DataToInt(DataElement* theSource, int* theInt);
        bool DataToStringVector(DataElement* theSource, WideStringVector* theStringVector);
        bool DataToList(DataElement* theSource, ListDataElement* theValues);
	    bool DataToIntVector(DataElement* theSource, IntVector* theIntVector);
	    bool DataToDoubleVector(DataElement* theSource, DoubleVector* theDoubleVector);

        // TODO: Implement

    public:
        DescParser();
        ~DescParser() override;
        // TODO: Implement

	    bool LoadDescriptor(const std::string& theFileName);
    };
}

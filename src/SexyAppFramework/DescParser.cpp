#include "DescParser.h"

using namespace Sexy;

DataElement::DataElement()
{
    mIsList = false;
}

DataElement::~DataElement() = default;

ListDataElement::ListDataElement()
{
    mIsList = true;
}

ListDataElement::ListDataElement(const ListDataElement &theListDataElement)
{
    mIsList = true;
    for (ulong i = 0; i < theListDataElement.mElementVector.size(); i++)
        mElementVector.push_back(theListDataElement.mElementVector[i]->Duplicate());
}

ListDataElement::~ListDataElement()
{
    for (ulong i = 0; i < mElementVector.size(); i++)
        delete mElementVector[i];
}

ListDataElement &ListDataElement::operator=(const ListDataElement &theListDataElement)
{
    ulong i;

    for (i = 0; i < mElementVector.size(); i++)
        delete mElementVector[i];
    mElementVector.clear();

    for (i = 0; i < theListDataElement.mElementVector.size(); i++)
        mElementVector.push_back(theListDataElement.mElementVector[i]->Duplicate());

    return *this;
}

DataElement *ListDataElement::Duplicate()
{
    return new ListDataElement(*this);
}

SingleDataElement::SingleDataElement()
{
    mIsList = false;
    mValue = nullptr;
}

SingleDataElement::SingleDataElement(const std::wstring &theString)
{
    mString = theString;
    mIsList = false;
    mValue = nullptr;
}

SingleDataElement::SingleDataElement(const SingleDataElement &theSingleDataElement)
{
    mIsList = theSingleDataElement.mIsList;
    mString = theSingleDataElement.mString;
    mValue = theSingleDataElement.mValue;
}

SingleDataElement::~SingleDataElement()
{
    delete mValue;
}

DataElement *SingleDataElement::Duplicate()
{
    SingleDataElement* aSingleDataElement = new SingleDataElement(*this);
    if (mValue != nullptr)
        aSingleDataElement->mValue = mValue->Duplicate();

    return aSingleDataElement;
}

DescParser::DescParser()
{

}

DescParser::~DescParser()
{

}

DataElement *DescParser::Dereference(const std::wstring &theString)
{
    // TODO: Implement
    return nullptr;
}

bool DescParser::IsImmediate(const std::wstring &mString)
{
    // TODO: Implement
    return false;
}

bool DescParser::GetValues(ListDataElement *theSource, ListDataElement *theValues)
{
    // TODO: Implement
    return false;
}

bool DescParser::DataToString(DataElement *theSource, std::wstring *theString)
{
    // TODO: Implement
    return false;
}

bool DescParser::DataToInt(DataElement *theSource, int *theInt)
{
    // TODO: Implement
    return false;
}

bool DescParser::DataToStringVector(DataElement *theSource, WideStringVector *theStringVector)
{
    // TODO: Implement
    return false;
}

bool DescParser::DataToList(DataElement *theSource, ListDataElement *theValues)
{
    // TODO: Implement
    return false;
}

bool DescParser::DataToIntVector(DataElement *theSource, IntVector *theIntVector)
{
    // TODO: Implement
    return false;
}

bool DescParser::DataToDoubleVector(DataElement *theSource, DoubleVector *theDoubleVector)
{
    // TODO: Implement
    return false;
}

bool DescParser::LoadDescriptor(const std::string &theFileName)
{
    // TODO: Implement
    return true;
}

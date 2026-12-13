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
    mCmdSep = CMDSEP_SEMICOLON;
}

DescParser::~DescParser() = default;

bool DescParser::Error(const std::wstring &theError)
{
	mError = theError;
	return false;
}

DataElement *DescParser::Dereference(const std::wstring &theString)
{
	// TODO: Copied from PopCapFramework v1.34, needs to be verified against original binary

	std::wstring aDefineName = StringToUpper(theString);

	DataElementMap::iterator anItr = mDefineMap.find(aDefineName);
	if (anItr != mDefineMap.end())
		return anItr->second;
	else
		return nullptr;
}

bool DescParser::IsImmediate(const std::wstring &theString)
{
	// TODO: Copied from PopCapFramework v1.34, needs to be verified against original binary

	return (((theString[0] >= '0') && (theString[0] <= '9')) || (theString[0] == '-') ||
		(theString[0] == '+') || (theString[0] == '\'') || (theString[0] == '"'));
}

std::wstring DescParser::Unquote(const std::wstring &theQuotedString)
{
	if ((theQuotedString[0] != _S('\'')) && (theQuotedString[0] != _S('"')))
		return theQuotedString;

	SexyChar aQuoteChar = theQuotedString[0];
	SexyString aLiteralString;
	bool lastWasQuote = true;
	bool lastWasSlash = false;

	for (uint i = 1; i < theQuotedString.length() - 1; i++)
	{
		if (lastWasSlash)
		{
			SexyChar aChar = theQuotedString[i];
			if (aChar == _S('n'))
				aChar = _S('\n');
			else if (aChar == _S('t'))
				aChar = _S('\t');

			aLiteralString += aChar;
			lastWasSlash = false;
		}
		else if (theQuotedString[i] == aQuoteChar)
		{
			if (lastWasQuote)
				aLiteralString += aQuoteChar;
			lastWasQuote = true;
		}
		else
		{
			if (theQuotedString[i] == _S('\\'))
				lastWasSlash = true;
			else
				aLiteralString += theQuotedString[i];
			lastWasQuote = false;
		}
	}

	return aLiteralString;
}

bool DescParser::GetValues(ListDataElement *theSource, ListDataElement *theValues)
{
	// TODO: Copied from PopCapFramework v1.34, needs to be verified against original binary

	theValues->mElementVector.clear();

	for (ulong aSourceNum = 0; aSourceNum < theSource->mElementVector.size(); aSourceNum++)
	{
		if (theSource->mElementVector[aSourceNum]->mIsList)
		{
			ListDataElement* aChildList = new ListDataElement();
			theValues->mElementVector.push_back(aChildList);

			if (!GetValues((ListDataElement*) theSource->mElementVector[aSourceNum], aChildList))
				return false;
		}
		else
		{
			std::wstring aString = ((SingleDataElement*) theSource->mElementVector[aSourceNum])->mString;

			if (aString.length() > 0)
			{
				if ((aString[0] == '\'') || (aString[0] == '"'))
				{
					SingleDataElement* aChildData = new SingleDataElement(Unquote(aString));
					theValues->mElementVector.push_back(aChildData);
				}
				else if (IsImmediate(aString))
				{
					theValues->mElementVector.push_back(new SingleDataElement(aString));
				}
				else
				{
					std::wstring aDefineName = StringToUpper(aString);

					DataElementMap::iterator anItr = mDefineMap.find(aDefineName);

					if (anItr == mDefineMap.end())
					{
						Error(L"Unable to Dereference \"" + aString + L"\"");
						return false;
					}

					theValues->mElementVector.push_back(anItr->second->Duplicate());
				}
			}


		}
	}

	return true;
}

std::wstring DescParser::DataElementToString(DataElement *theDataElement, bool foldedConstant)
{
	// TODO: Copied from PopCapFramework v1.34, needs to be verified against original binary

	if (theDataElement->mIsList)
	{
		ListDataElement* aListDataElement = (ListDataElement*) theDataElement;

		std::wstring aString = L"(";

		for (ulong i = 0; i < aListDataElement->mElementVector.size(); i++)
		{
			if (i != 0)
				aString += L", ";

			aString += DataElementToString(aListDataElement->mElementVector[i]);
		}

		aString += L")";

		return aString;
	}
	else
	{
		SingleDataElement* aSingleDataElement = (SingleDataElement*) theDataElement;
		return aSingleDataElement->mString;
	}
}

bool DescParser::DataToString(DataElement *theSource, std::wstring *theString)
{
	// TODO: Copied from PopCapFramework v1.34, needs to be verified against original binary

	*theString = L"";

	if (theSource->mIsList)
		return false;

	std::wstring aDefName = ((SingleDataElement*) theSource)->mString;

	DataElement* aDataElement = Dereference(aDefName);

	if (aDataElement != nullptr)
	{
		if (aDataElement->mIsList)
			return false;

		*theString = Unquote(((SingleDataElement*) aDataElement)->mString);
	}
	else
		*theString = Unquote(aDefName);

	return true;
}

bool DescParser::DataToInt(DataElement *theSource, int *theInt)
{
	// TODO: Copied from PopCapFramework v1.34, needs to be verified against original binary

	*theInt = 0;

	std::wstring aTempString;
	if (!DataToString(theSource, &aTempString))
		return false;

	if (!StringToInt(aTempString, theInt))
		return false;

	return true;
}

bool DescParser::DataToStringVector(DataElement *theSource, WideStringVector *theStringVector)
{
	// TODO: Copied from PopCapFramework v1.34, needs to be verified against original binary

	theStringVector->clear();

	ListDataElement aStaticValues;
	ListDataElement* aValues;

	if (theSource->mIsList)
	{
		if (!GetValues((ListDataElement*) theSource, &aStaticValues))
			return false;

		aValues = &aStaticValues;
	}
	else
	{
		std::wstring aDefName = ((SingleDataElement*) theSource)->mString;

		DataElement* aDataElement = Dereference(aDefName);

		if (aDataElement == nullptr)
		{
			Error((L"Unable to Dereference \"" + aDefName + (L"\"")));
			return false;
		}

		if (!aDataElement->mIsList)
			return false;

		aValues = (ListDataElement*) aDataElement;
	}

	for (ulong i = 0; i < aValues->mElementVector.size(); i++)
	{
		if (aValues->mElementVector[i]->mIsList)
		{
			theStringVector->clear();
			return false;
		}

		SingleDataElement* aSingleDataElement = (SingleDataElement*) aValues->mElementVector[i];

		theStringVector->push_back(aSingleDataElement->mString);
	}

	return true;
}

bool DescParser::DataToList(DataElement *theSource, ListDataElement *theValues)
{
	// TODO: Copied from PopCapFramework v1.34, needs to be verified against original binary

	if (theSource->mIsList)
	{
		return GetValues((ListDataElement*) theSource, theValues);
	}

	DataElement* aDataElement = Dereference(((SingleDataElement*) theSource)->mString);

	if ((aDataElement == nullptr) || (!aDataElement->mIsList))
		return false;

	ListDataElement* aListElement = (ListDataElement*) aDataElement;

	*theValues = *aListElement;

	return true;
}

bool DescParser::DataToIntVector(DataElement *theSource, IntVector *theIntVector)
{
	// TODO: Copied from PopCapFramework v1.34, needs to be verified against original binary

	theIntVector->clear();

	WideStringVector aStringVector;
	if (!DataToStringVector(theSource, &aStringVector))
		return false;

	for (ulong i = 0; i < aStringVector.size(); i++)
	{
		int aIntVal;
		if (!StringToInt(aStringVector[i], &aIntVal))
			return false;

		theIntVector->push_back(aIntVal);
	}

	return true;
}

bool DescParser::DataToDoubleVector(DataElement *theSource, DoubleVector *theDoubleVector)
{
	// TODO: Copied from PopCapFramework v1.34, needs to be verified against original binary

	theDoubleVector->clear();

	WideStringVector aStringVector;
	if (!DataToStringVector(theSource, &aStringVector))
		return false;

	for (ulong i = 0; i < aStringVector.size(); i++)
	{
		double aDoubleVal;
		if (!StringToDouble(aStringVector[i], &aDoubleVal))
			return false;

		theDoubleVector->push_back(aDoubleVal);
	}

	return true;
}

bool DescParser::ParseToList(const SexyString& theString, ListDataElement* theList, bool expectListEnd, int* theStringPos)
{
	bool inSingleQuotes = false;
	bool inDoubleQuotes = false;
	bool escaped = false;
	bool wantTerminateSingleDataElement = false;

	SingleDataElement* aCurSingleDataElement = nullptr;
	SingleDataElement* aKeyDataElement = nullptr;		// element waiting for a "= value"

	int aStringPos = 0;

	if (theStringPos == nullptr)
		theStringPos = &aStringPos;

	while (*theStringPos < (int) theString.length())
	{
		bool addSingleChar = false;
		SexyChar aChar = theString[(*theStringPos)++];

		bool isSeperator = (aChar == _S(' ')) || (aChar == _S('\t')) || (aChar == _S('\n')) || (aChar == _S(','));

		if (escaped)
		{
			addSingleChar = true;
		}
		else
		{
			if ((aChar == _S('\'')) && (!inDoubleQuotes))
				inSingleQuotes = !inSingleQuotes;
			else if ((aChar == _S('"')) && (!inSingleQuotes))
				inDoubleQuotes = !inDoubleQuotes;

			if (aChar == _S('\\'))
			{
				escaped = true;
			}
			else if ((!inSingleQuotes) && (!inDoubleQuotes))
			{
				if (aChar == _S(')'))
				{
					if (expectListEnd)
						return true;
					else
					{
						Error(_S("Unexpected List End"));
						return false;
					}
				}
				else if (aChar == _S('('))
				{
					if (wantTerminateSingleDataElement)
					{
						aCurSingleDataElement = nullptr;
						wantTerminateSingleDataElement = false;
					}

					if (aCurSingleDataElement != nullptr)
					{
						Error(_S("Unexpected List Start"));
						return false;
					}

					ListDataElement* aChildList = new ListDataElement();

					if (!ParseToList(theString, aChildList, true, theStringPos))
						return false;

					if (aKeyDataElement != nullptr)
					{
						aKeyDataElement->mValue = aChildList;
						aKeyDataElement = nullptr;
					}
					else
						theList->mElementVector.push_back(aChildList);
				}
				else if (aChar == _S('='))
				{
					// Make the next element the value of the current one
					aKeyDataElement = aCurSingleDataElement;
					wantTerminateSingleDataElement = true;
				}
				else if (isSeperator)
				{
					if ((aCurSingleDataElement != nullptr) && (!aCurSingleDataElement->mString.empty()))
						wantTerminateSingleDataElement = true;
				}
				else
				{
					if (wantTerminateSingleDataElement)
					{
						aCurSingleDataElement = nullptr;
						wantTerminateSingleDataElement = false;
					}

					addSingleChar = true;
				}
			}
			else
			{
				if (wantTerminateSingleDataElement)
				{
					aCurSingleDataElement = nullptr;
					wantTerminateSingleDataElement = false;
				}

				addSingleChar = true;
			}
		}

		if (addSingleChar)
		{
			if (aCurSingleDataElement == nullptr)
			{
				aCurSingleDataElement = new SingleDataElement();

				if (aKeyDataElement != nullptr)
				{
					aKeyDataElement->mValue = aCurSingleDataElement;
					aKeyDataElement = nullptr;
				}
				else
					theList->mElementVector.push_back(aCurSingleDataElement);
			}

			if (escaped)
			{
				aCurSingleDataElement->mString += _S("\\");
				escaped = false;
			}

			aCurSingleDataElement->mString += aChar;
		}
	}

	if (inSingleQuotes)
	{
		Error(_S("Unterminated Single Quotes"));
		return false;
	}

	if (inDoubleQuotes)
	{
		Error(_S("Unterminated Double Quotes"));
		return false;
	}

	if (expectListEnd)
	{
		Error(_S("Unterminated List"));
		return false;
	}

	return true;
}

bool DescParser::ParseDescriptorLine(const std::wstring &theDescriptorLine)
{
	ListDataElement aParams;
	if (!ParseToList(theDescriptorLine, &aParams, false, nullptr))
		return false;

	if (aParams.mElementVector.size() > 0)
	{
		if (aParams.mElementVector[0]->mIsList)
		{
			Error(_S("Missing Command"));
			return false;
		}

		if (!HandleCommand(aParams))
			return false;
	}

	return true;
}

bool DescParser::LoadDescriptor(const std::string &theFileName)
{
    mCurrentLineNum = 0;
	int aLineCount = 0;
	bool hasErrors = false;

	mError.erase();
	mCurrentLine = _S("");

	if (!EncodingParser::OpenFile(theFileName))
		return Error(_S("Unable to open file: ") + StringToSexyString(theFileName));

	while (!EndOfFile())
	{
		SexyChar aChar;

		bool skipLine = false;
		bool atLineStart = true;
		bool inSingleQuotes = false;
		bool inDoubleQuotes = false;
		bool escaped = false;
		bool isIndented = false;

		for (;;)
		{
			EncodingParser::GetCharReturnType aResult = GetChar(&aChar);
			if (aResult == END_OF_FILE)
				break;

			if (aResult == INVALID_CHARACTER)
				return Error(_S("Invalid Character"));
			if (aResult != SUCCESSFUL)
				return Error(_S("Internal Error"));

			if (aChar != _S('\r'))
			{
				if (aChar == _S('\n'))
					aLineCount++;

				if (((aChar == _S(' ')) || (aChar == _S('\t'))) && (atLineStart))
					isIndented = true;

				if ((!atLineStart) || ((aChar != _S(' ')) && (aChar != _S('\t')) && (aChar != _S('\n'))))
				{
					if (atLineStart)
					{
						if ((mCmdSep & CMDSEP_NO_INDENT) && (!isIndented) && (mCurrentLine.size() > 0))
						{
							// Start a new non-indented line
							PutChar(aChar);
							break;
						}

						if (aChar == _S('#'))
							skipLine = true;

						atLineStart = false;
					}

					if (aChar == _S('\n'))
					{
						isIndented = false;
						atLineStart = true;
					}

					if ((aChar == _S('\n')) && (skipLine))
					{
						skipLine = false;
					}
					else if (!skipLine)
					{
						if ((aChar == _S('\\')) && (inSingleQuotes || inDoubleQuotes) && (!escaped))
							escaped = true;
						else
						{
							if ((aChar == _S('\'')) && (!inDoubleQuotes) && (!escaped))
								inSingleQuotes = !inSingleQuotes;

							if ((aChar == _S('"')) && (!inSingleQuotes) && (!escaped))
								inDoubleQuotes = !inDoubleQuotes;

							if ((aChar == _S(';')) && (mCmdSep & CMDSEP_SEMICOLON) && (!inSingleQuotes) && (!inDoubleQuotes))
								break;

							if (escaped) // stay escaped for when this is actually parsed
							{
								mCurrentLine += _S('\\');
								escaped = false;
							}

							if (mCurrentLine.size() == 0)
								mCurrentLineNum = aLineCount + 1;

							mCurrentLine += aChar;
						}
					}
				}
			}
		}

		if (mCurrentLine.length() > 0)
		{
			if (!ParseDescriptorLine(mCurrentLine))
			{
				hasErrors = true;
				break;
			}

			mCurrentLine.erase();
		}
	}

	mCurrentLine.erase();
	mCurrentLineNum = 0;

	CloseFile();
	return !hasErrors;
}

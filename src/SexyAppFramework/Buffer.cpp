#include "Buffer.h"

using namespace Sexy;

Buffer::Buffer()
{
    mDataBitSize = 0;
    mReadBitPos = 0;
    mWriteBitPos = 0;
}

Buffer::~Buffer() {}

void Buffer::SeekFront() const
{
    mReadBitPos = 0;
}

void Buffer::Clear()
{
    mReadBitPos = 0;
    mWriteBitPos = 0;
    mDataBitSize = 0;
    mData.clear();
}

void Buffer::WriteByte(uchar theByte)
{
    if (mWriteBitPos % 8 == 0)
        mData.push_back((char) theByte);
    else
    {
        int anOfs = mWriteBitPos  % 8;
        mData[mWriteBitPos /8] |= theByte << anOfs;
        mData.push_back((char) (theByte >> (8-anOfs)));
    }

    mWriteBitPos += 8;
    if (mWriteBitPos > mDataBitSize)
        mDataBitSize = mWriteBitPos;
}

void Buffer::WriteNumBits(int theNum, int theBits)
{
    for (int aBitNum = 0; aBitNum < theBits; aBitNum++)
    {
        if (mWriteBitPos % 8 == 0)
            mData.push_back(0);
        if ((theNum & (1<<aBitNum)) != 0)
            mData[mWriteBitPos/8] |= 1 << (mWriteBitPos  % 8);
        mWriteBitPos++;
    }

    if (mWriteBitPos > mDataBitSize)
        mDataBitSize = mWriteBitPos;
}

void Buffer::WriteBoolean(bool theBool)
{
	WriteByte(theBool ? 1 : 0);
}

void Buffer::WriteShort(short theShort)
{
    WriteByte((uchar)theShort);
    WriteByte((uchar)(theShort >> 8));
}

void Buffer::WriteLong(long theLong)
{
    WriteByte((uchar)theLong);
    WriteByte((uchar)(theLong >> 8));
    WriteByte((uchar)(theLong >> 16));
    WriteByte((uchar)(theLong >> 24));
}

void Buffer::WriteBytes(const uchar *theByte, int theCount)
{
    for (int i = 0; i < theCount; i++)
        WriteByte(theByte[i]);
}

void Buffer::SetData(const ByteVector &theBuffer)
{
    mData = theBuffer;
    mDataBitSize = mData.size() * 8;
}

void Buffer::SetData(uchar *thePtr, int theCount)
{
    mData.clear();
    mData.insert(mData.begin(), thePtr, thePtr + theCount);
    mDataBitSize = mData.size() * 8;
}

//----------------------------------------------------------------------------
// Stream UTF8 data in a const char* to keep receiving wchar_ts
//----------------------------------------------------------------------------
static int GetUTF8Char(const char** theBuffer, int theLen, wchar_t* theChar)
{
	static const unsigned short aMaskData[] = {
		0xC0,		// 1 extra byte
		0xE0,		// 2 extra bytes
		0xF0,		// 3 extra bytes
		0xF8,		// 4 extra bytes
		0xFC		// 5 extra bytes
	};

	if (theLen == 0) return 0;

	const char* aBuffer = *theBuffer;

	int aTempChar = int((unsigned char)*aBuffer++);
	if ((aTempChar & 0x80) != 0)
	{
		if ((aTempChar & 0xC0) != 0xC0) return 0; // sanity check: high bit should not be set without the next highest bit being set, too.

		int aBytesRead[6];
		int* aBytesReadPtr = &aBytesRead[0];

		*aBytesReadPtr++ = aTempChar;

		int aLen;
		for (aLen = 0; aLen < (int)(sizeof(aMaskData)/sizeof(*aMaskData)); ++aLen)
		{
			if ( (aTempChar & aMaskData[aLen]) == ((aMaskData[aLen] << 1) & aMaskData[aLen]) ) break;
		}
		if (aLen >= (int)(sizeof(aMaskData)/sizeof(*aMaskData))) return 0;

		aTempChar &= ~aMaskData[aLen];
		int aTotalLen = aLen+1;

		if (aTotalLen < 2 || aTotalLen > 6) return 0;

		int anExtraChar = 0;
		while (aLen > 0 && (aBuffer - *theBuffer) < theLen)
		{
			anExtraChar = int((unsigned char)*aBuffer++);
			if ((anExtraChar & 0xC0) != 0x80) return 0; // sanity check: high bit set, and next highest bit NOT set.

			*aBytesReadPtr++ = anExtraChar;

			aTempChar = (aTempChar << 6) | (anExtraChar & 0x3F);
			--aLen;
		}
		if (aLen > 0) return 0; // ran out of data before ending sequence

		// validate substrings
		bool valid = true;
		switch (aTotalLen)
		{
			case 2:
				valid = !((aBytesRead[0] & 0x3E) == 0);
				break;
			case 3:
				valid = !((aBytesRead[0] & 0x1F) == 0 && (aBytesRead[1] & 0x20) == 0);
				break;
			case 4:
				valid = !((aBytesRead[0] & 0x0F) == 0 && (aBytesRead[1] & 0x30) == 0);
				break;
			case 5:
				valid = !((aBytesRead[0] & 0x07) == 0 && (aBytesRead[1] & 0x38) == 0);
				break;
			case 6:
				valid = !((aBytesRead[0] & 0x03) == 0 && (aBytesRead[1] & 0x3C) == 0);
				break;
		}
		if (!valid) return 0;
	}

	int aConsumedCount = aBuffer - *theBuffer;

	if ( (aTempChar >= 0xD800 && aTempChar <= 0xDFFF) || (aTempChar >= 0xFFFE && aTempChar <= 0xFFFF) )
		return 0;

	*theChar = (wchar_t)aTempChar;

	*theBuffer = aBuffer;
	return aConsumedCount;
}

std::wstring Buffer::UTF8ToWideString() const
{
    const char* aData = (const char*)GetDataPtr();
    int aLen = GetDataLen();

    bool firstChar = true;

    std::wstring aString;
    aString.reserve(aLen); // worst case
    while (aLen > 0)
    {
        wchar_t aChar;
        int aConsumed = GetUTF8Char(&aData, aLen, &aChar);
        if (aConsumed == 0) break;
        aLen -= aConsumed;

        if (firstChar)
        {
            firstChar = false;
            if (aChar == 0xFEFF) continue;
        }

        aString += aChar;
    }
    return aString;
}

uchar Buffer::ReadByte() const
{
    if ((mReadBitPos + 7)/8 >= (int)mData.size())
    {
        return 0; // Underflow
    }

    if (mReadBitPos % 8 == 0)
    {
        uchar b = mData[mReadBitPos/8];
        mReadBitPos += 8;
        return b;
    }
    else
    {
        int anOfs = mReadBitPos % 8;

        uchar b = 0;

        b = mData[mReadBitPos/8] >> anOfs;
        b |= mData[(mReadBitPos/8)+1] << (8 - anOfs);

        mReadBitPos += 8;

        return b;
    }
}

int Buffer::ReadNumBits(int theBits, bool isSigned) const
{
    int aByteLength = (int) mData.size();

    int theNum = 0;
    bool bset = false;
    for (int aBitNum = 0; aBitNum < theBits; aBitNum++)
    {
        int aBytePos = mReadBitPos/8;

        if (aBytePos >= aByteLength)
            break;

        if (bset = (mData[aBytePos] & (1<<(mReadBitPos%8))) != 0)
            theNum |= 1<<aBitNum;

        mReadBitPos++;
    }

    if ((isSigned) && (bset)) // sign extend
        for (int aBitNum = theBits; aBitNum < 32; aBitNum++)
            theNum |= 1<<aBitNum;

    return theNum;
}

bool Buffer::ReadBoolean() const
{
    return ReadByte() != 0;
}

short Buffer::ReadShort() const
{
    short aShort = ReadByte();
    aShort |= ((short) ReadByte() << 8);
    return aShort;
}

long Buffer::ReadLong() const
{
    long aLong = ReadByte();
    aLong |= ((long) ReadByte()) << 8;
    aLong |= ((long) ReadByte()) << 16;
    aLong |= ((long) ReadByte()) << 24;

    return aLong;
}

const uchar* Buffer::GetDataPtr() const
{
    if (mData.size() == 0)
        return NULL;
    return &mData[0];
}

int Buffer::GetDataLen() const
{
    return (mDataBitSize + 7) / 8; // Round up
}

bool Buffer::AtEnd() const
{
    return mReadBitPos >= mDataBitSize;
}

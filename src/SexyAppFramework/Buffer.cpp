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

int Buffer::GetDataLen() const
{
    return (mDataBitSize + 7) / 8; // Round up
}

bool Buffer::AtEnd() const
{
    return mReadBitPos >= mDataBitSize;
}

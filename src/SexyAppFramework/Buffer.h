#pragma once

#include "Common.h"

namespace Sexy
{
    typedef std::vector<uchar> ByteVector;

    class Buffer
    {
    public:
        ByteVector mData;
        int mDataBitSize;
        mutable int mReadBitPos;
        mutable int mWriteBitPos;

    public:
        Buffer();
        virtual ~Buffer();

    	void SeekFront() const;
		void Clear();

        // TODO: Implement

    	void WriteByte(uchar theByte);
        void WriteNumBits(int theNum, int theBits);
        // TODO: Implement
    	void WriteBoolean(bool theBool);
    	void WriteShort(short theShort);
    	void WriteLong(long theLong);

        // TODO: Implement

    	void WriteBytes(const uchar* theByte, int theCount);
    	void SetData(const ByteVector& theBuffer);
    	void SetData(uchar* thePtr, int theCount);

        // TODO: Implement

    	std::wstring UTF8ToWideString() const;
        uchar ReadByte() const;
	    int ReadNumBits(int theBits, bool isSigned) const;
        bool ReadBoolean() const;
	    short ReadShort() const;
	    long ReadLong() const;

    	// TODO: Implement

    	const uchar* GetDataPtr() const;
    	int GetDataLen() const;

    	// TODO: Implement

		bool AtEnd() const;

    	// TODO: Implement
    };
}

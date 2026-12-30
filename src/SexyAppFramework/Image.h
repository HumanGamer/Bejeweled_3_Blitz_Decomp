#pragma once

#include "Common.h"
#include "Rect.h"

namespace Sexy
{
    class MemoryImage;

    enum AnimType
    {
        AnimType_None,
        AnimType_Once,
        AnimType_PingPong,
        AnimType_Loop
    };

    struct AnimInfo
    {
        AnimType mAnimType;
        int mFrameDelay; // 1/100s
        int mNumCels;
        std::vector<int> mPerFrameDelay;
        std::vector<int> mFrameMap;
        int mTotalAnimTime;

        AnimInfo();
        void SetPerFrameDelay(int theFrame, int theTime);
        void Compute(int theNumCels, int theBeginFrameTime = 0, int theEndFrameTime = 0);

        int GetPerFrameCel(int theTime);
        int GetCel(int theTime);
    };

    enum ImageFlags
    {
        ImageFlag_None = 0x0,
        ImageFlag_MinimizeNumSubdivisions = 0x1,
        ImageFlag_Use64By64Subdivisions = 0x2,
        ImageFlag_UseA4R4G4B4 = 0x4,
        ImageFlag_UseA8R8G8B8 = 0x8,
        ImageFlag_RenderTarget = 0x10,
        ImageFlag_CubeMap = 0x20,
        ImageFlag_VolumeMap = 0x40,
        ImageFlag_NoTriRep = 0x80,
        ImageFlag_NoQuadRep = 0x80,
        ImageFlag_RTUseDefaultRenderMode = 0x100,
        REFLECT_ATTR$ENUM$FLAGS = 0xFFFFFFFF,
    };

    inline ImageFlags operator|(ImageFlags a, ImageFlags b)
    {
        return static_cast<ImageFlags>(static_cast<int>(a) | static_cast<int>(b));
    }

    inline ImageFlags operator|=(ImageFlags a, ImageFlags b)
    {
        a = a | b;
        return a;
    }

    class Image
    {
    public:
        ImageFlags mImageFlags;
        void* mRenderData{};
        bool mDrawn;
        std::string mFilePath;
        int mWidth;
        int mHeight;
        int mNumRows;
        int mNumCols;
        AnimInfo* mAnimInfo;

    public:
        Image();
        Image(const Image& theImage);
        virtual ~Image();

        int GetWidth();
        int GetHeight();
        int GetCelWidth();  // returns the width of just 1 cel in a strip of images
        int GetCelHeight(); // like above but for vertical strips
        int GetCelCount();

        // TODO: Implement

        Rect GetCelRect(int theCel);				// Gets the rectangle for the given cel at the specified row/col
        Rect GetCelRect(int theCol, int theRow);	// Same as above, but for an image with both multiple rows and cols

        virtual MemoryImage* AsMemoryImage() { return nullptr; }

        void AddImageFlags(ImageFlags theFlags);

        // TODO: Implement
    };
}

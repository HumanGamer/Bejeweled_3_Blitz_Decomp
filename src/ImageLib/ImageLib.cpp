#include "ImageLib.h"

#include <Windows.h>

#include "../PakLib/PakInterface.h"

using namespace ImageLib;

Image::Image()
{
    mWidth = 0;
    mHeight = 0;
    mBits = nullptr;
}

Image::~Image()
{
    delete mBits;
}

int	Image::GetWidth()
{
    return mWidth;
}

int	Image::GetHeight()
{
    return mHeight;
}

unsigned long* Image::GetBits()
{
    return mBits;
}

HMODULE gJ2KCodec = nullptr;
std::string gJ2KCodecKey = "Your registration here";

void ImageLib::InitJPEG2000()
{
    gJ2KCodec = LoadLibrary("j2k-codec.dll");
}

void ImageLib::CloseJPEG2000()
{
    if (gJ2KCodec != nullptr)
    {
        FreeLibrary(gJ2KCodec);
        gJ2KCodec = nullptr;
    }
}

void ImageLib::SetJ2KCodecKey(const std::string& theKey)
{
    gJ2KCodecKey = theKey;
}

int ImageLib::gAlphaComposeColor = 0xFFFFFF;
bool ImageLib::gAutoLoadAlpha = true;
bool ImageLib::gIgnoreJPEG2000Alpha = true;

Image *GetImageInternal(const std::string &theFileName, bool lookForAlphaImage, int searchOrder)
{
    // TODO: Implement
    return nullptr;
}

Image *ImageLib::GetImage(const std::string &theFileName, bool lookForAlphaImage, int searchOrder)
{
    int sOrder = searchOrder;
    if (sOrder == -1)
        sOrder = p_GetFileSearchOrder();

    if (searchOrder != 0)
        return GetImageInternal(theFileName, lookForAlphaImage, sOrder);

    Image* result = GetImageInternal(theFileName, lookForAlphaImage, 2);
    if (result == nullptr)
        result = GetImageInternal(theFileName, lookForAlphaImage, 3);

    return result;
}

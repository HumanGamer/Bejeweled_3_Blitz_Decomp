#include "ImageFont.h"

using namespace Sexy;

ImageFont::ImageFont(SexyAppBase* theSexyApp, const std::string& theFontDescFileName)
{
	// TODO: Implement
    mFontData = nullptr;
}

ImageFont::ImageFont(Image *theFontImage) // for constructing your own image font without a file descriptor
{
	// TODO: Implement
    mFontData = nullptr;
}

ImageFont::ImageFont(const ImageFont& theImageFont)
{
	// TODO: Implement
    mFontData = nullptr;
}

ImageFont::ImageFont(Image* theFontImage, const std::string& theFontDescFileName)
{
	// TODO: Implement
    mFontData = nullptr;
}

ImageFont::~ImageFont()
{
	// TODO: Implement
}

void ImageFont::GenerateActiveFontLayers()
{
    // TODO: Implement
}

Font* ImageFont::Duplicate()
{
    // TODO: Implement
    return nullptr;
}

bool ImageFont::AddTag(const std::string& theTagName)
{
    // TODO: Implement
    return false;
}

bool ImageFont::RemoveTag(const std::string& theTagName)
{
    // TODO: Implement
    return false;
}

bool ImageFont::HasTag(const std::string& theTagName)
{
    // TODO: Implement
    return false;
}

std::string ImageFont::GetDefine(const std::string& theName)
{
    // TODO: Implement
    return "";
}

void ImageFont::Prepare()
{
    // TODO: Implement
}

ImageFont* ImageFont::ReadFromCache(const std::string& aPath, const std::string &aVariant)
{
    // TODO: Implement
    return nullptr;
}

void ImageFont::WriteToCache(const std::string& aPath, const std::string &aVariant)
{
    // TODO: Implement
}

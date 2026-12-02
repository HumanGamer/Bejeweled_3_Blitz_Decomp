#include "XMLParser.h"

using namespace Sexy;

int XMLParser::GetCurrentLineNum()
{
    return mLineNum;
}

std::string XMLParser::GetFileName()
{
    return mFileName;
}

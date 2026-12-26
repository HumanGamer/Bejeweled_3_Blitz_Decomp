#include "PopAnim.h"

using namespace Sexy;

PopAnim::PopAnim(int theId, PopAnimListener *theListener)
{
    // TODO: Implement
    mMainAnimDef = nullptr;
    // TODO: Implement
}

PopAnim::PopAnim(const PopAnim &thePopAnim)
{
    // TODO: Implement
}

bool PopAnim::LoadFile(const std::string &fileName, bool unknownFolded)
{
    // TODO: Implement
    return false;
}

bool PopAnim::Play(int frame, bool constantFolded)
{
    // TODO: Implement
    return false;
}

SharedImageRef PopAnim::Load_GetImageHook(const std::string& theFileDir, const std::string& theOrigName, const std::string& theRemappedName)
{
    // TODO: Implement
    return {};
}

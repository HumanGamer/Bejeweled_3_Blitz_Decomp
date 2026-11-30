#pragma once

#include <Common.h>

namespace Sexy
{
    class ResourceManager;

    // Init Resources
    bool ExtractInitResources(ResourceManager *theMgr);

    // Loader Resources
    bool ExtractLoaderResources(ResourceManager *theMgr);

    // 2D Only Resources
    bool Extract2DOnlyResources(ResourceManager *theMgr);

    // Loading Thread Resources
    bool ExtractLoadingThreadResources(ResourceManager *theMgr);
}

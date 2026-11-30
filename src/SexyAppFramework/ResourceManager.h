#pragma once

#include "Common.h"
#include <CritSect.h>

namespace Sexy
{
    class SexyAppBase;

    class ResourceManager
    {
    public:
        // TODO: Implement

        int mBaseArtRes;
        int mCurArtRes;
        CritSect mLoadCrit;

    public:
        ResourceManager(SexyAppBase* theApp);
        virtual ~ResourceManager();

	    bool ParseResourcesFile(const std::string& theFilename);

        // TODO: Implement

	    std::string GetErrorText();

        // TODO: Implement

        int GetNumResources(const std::string &theGroup);

        virtual bool LoadNextResource();

        // TODO: Implement

        virtual void StartLoadResources(const std::string &theGroup);
	    virtual bool LoadResources(const std::string &theGroup);

        // TODO: Implement
    };

}

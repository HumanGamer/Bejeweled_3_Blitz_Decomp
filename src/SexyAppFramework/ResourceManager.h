#pragma once

#include "Common.h"
#include <CritSect.h>

#include "SharedImage.h"

namespace Sexy
{
    class PIEffect;
    class Font;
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

        // These throw a ResourceManagerException if the resource is not found
        virtual SharedImageRef GetImageThrow(const std::string &theId, bool optional);
        virtual int GetSoundThrow(const std::string &theId);
        virtual Font* GetFontThrow(const std::string &theId);
        virtual PIEffect* GetPIEffectThrow(const std::string &theId);

        // TODO: Implement
    };

    void InitResourceManager(ResourceManager* theManager);

    ///////////////////////////////////////////////////////////////////////////////
    ///////////////////////////////////////////////////////////////////////////////
    struct ResourceManagerException : public std::exception
    {
        std::string what;
        ResourceManagerException(const std::string &theWhat) : what(theWhat) { }
    };

}

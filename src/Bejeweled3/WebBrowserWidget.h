#pragma once

#include <Common.h>
#include <Widget.h>
#include <MemoryImage.h>
#include <SharedRenderTarget.h>
#include <CurvedVal.h>
#include <ButtonWidget.h>

#include "Bej3ButtonListener.h"

namespace Sexy
{
    class WebBrowserListener
    {
        // TODO: Implement
    };

    class WebBrowserWidget : public Widget
    {
    public:
        MemoryImage *mImage;
        //BrowserLib::IWebView *mWebView; // TODO: Implement
        //WebBrowserWidgetListenerProxy *mListenerProxy; // TODO: Implement
        std::vector<ulong> mBackgroundBufferBig;
        unsigned int mBackgroundBufferBigWidth;
        unsigned int mBackgroundBufferBigHeight;
        std::vector<ulong> mBackgroundBufferFitted;
        unsigned int mBackgroundBufferFittedWidth;
        unsigned int mBackgroundBufferFittedHeight;
        std::string mBackgroundFilterString;
        std::string mBackgroundImageUrl;
        Rect mOpaqueRect;
        SharedRenderTarget mBackgroundRT;
        bool mTransparent;
        bool mAllowNavigation;
        bool mNeedRender;
        bool mBackgroundNeedInject;
        bool mAllowTransparentMousethrough;

        //static BrowserLib::IwebApi* sWebApi; // TODO: Implement

        static std::wstring sCookieStoreFileName;
        static std::wstring sCacheDir;

    public:
        // TODO: Implement

        void RegisterCallback(const std::string& theName);

        static void SetCookieStoreFileName(const std::wstring& theName) { sCookieStoreFileName = theName; }
        static void SetCacheDir(const std::wstring& dir) { sCacheDir = dir; }
    };

    class CustomBrowserWidget : public WebBrowserWidget, Bej3ButtonListener
    {
    public:
        bool mPaused;
        int mCursor;
        bool mEscaped;
        CurvedVal mDisplayAlpha;
        CurvedVal mBrowserAlpha;
        CurvedVal mWaitAlpha;
        ButtonWidget *mBackBtn;
        ButtonWidget *mCancelButton;
        int mCancelAppearTimer;
        Color mBorderColor;
        bool mWhiteBg;
        bool mVisible2;

    public:
        CustomBrowserWidget(int theId, WebBrowserListener* theWebBrowserListener);
        // TODO: Implement
    };
}

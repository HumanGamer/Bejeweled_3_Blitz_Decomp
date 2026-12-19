#include "WebBrowserWidget.h"

using namespace Sexy;

BrowserLib::IWebApi* WebBrowserWidget::sWebApi = nullptr;

std::wstring WebBrowserWidget::sCookieStoreFileName;
std::wstring WebBrowserWidget::sCacheDir;

void WebBrowserWidget::RegisterCallback(const std::string &theName)
{
    // TODO: Implement
    //if (sWebApi != nullptr && mWebView != nullptr)
    //    mWebView->RegisterCallback(theName);
}

CustomBrowserWidget::CustomBrowserWidget(int theId, WebBrowserListener *theWebBrowserListener)
{
    // TODO: Implement
}

#pragma once

#include <Common.h>

#include <BassMusicInterface.h>

namespace Sexy
{
    class CustomBassMusicInterface : public BassMusicInterface
    {
    public:
        // TODO: Implement

    public:
        CustomBassMusicInterface(HWND hWnd);
        ~CustomBassMusicInterface() override;

        bool ReadMusicXML();

        void QueueEvent(const std::wstring& string1, const std::wstring& string2, bool bool1);
    };
}

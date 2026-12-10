#pragma once

#include <Common.h>

namespace Sexy
{
    typedef void (*TaskCallback)(void*);

    class WorkerThread
    {
    public:
        void* mSignalEvent;
        void* mDoneEvent;
        TaskCallback mTask;
        void* mTaskArg;
        bool mStopped;

    protected:
        static void StaticThreadProc(void* that);
        void ThreadProc();

    public:
        WorkerThread();
        virtual ~WorkerThread();

        void WaitForTask();

        void DoTask(TaskCallback theTask, void *theTaskArg);
    };
}

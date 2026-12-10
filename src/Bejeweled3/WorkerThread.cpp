#include "WorkerThread.h"

#include <process.h>

using namespace Sexy;

WorkerThread::WorkerThread()
{
    mStopped = false;
    mTask = nullptr;
    mSignalEvent = CreateEventA(nullptr, false, false, nullptr);
    mDoneEvent = CreateEventA(nullptr, false, false, nullptr);

    _beginthread(StaticThreadProc, 0, this);
}

WorkerThread::~WorkerThread()
{
    while (mTask != nullptr)
    {
        WaitForSingleObject(mDoneEvent, 1000);
    }

    ResetEvent(mDoneEvent);
    mStopped = true;
    SetEvent(mSignalEvent);
    WaitForSingleObject(mDoneEvent, 5000);
    CloseHandle(mSignalEvent);
    CloseHandle(mDoneEvent);
}

void WorkerThread::StaticThreadProc(void *that)
{
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
    ((WorkerThread*)that)->ThreadProc();
}

void WorkerThread::ThreadProc()
{
    WaitForSingleObject(mSignalEvent, 1000);
    while (!mStopped)
    {
        if (mTask != nullptr)
        {
            mTask(mTaskArg);
            mTask = nullptr;
            SetEvent(mDoneEvent);
        }

        WaitForSingleObject(mSignalEvent, 1000);
    }
    SetEvent(mDoneEvent);
}

void WorkerThread::WaitForTask()
{
    while (mTask != nullptr)
        WaitForSingleObject(mDoneEvent, 1000);
    ResetEvent(mDoneEvent);
}

void WorkerThread::DoTask(TaskCallback theTask, void *theTaskArg)
{
    WaitForTask();

    mTask = theTask;
    mTaskArg = theTaskArg;
    SetEvent(mSignalEvent);
}

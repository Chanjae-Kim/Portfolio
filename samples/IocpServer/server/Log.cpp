#include "Log.h"
#include <windows.h>
#include <cstdarg>
#include <cstdio>
#include <mutex>

namespace
{
    std::mutex g_logLock;

    void Write(const char* level, const char* fmt, va_list args)
    {
        char msg[1024];
        vsnprintf(msg, sizeof(msg), fmt, args);

        SYSTEMTIME t;
        GetLocalTime(&t);

        std::lock_guard<std::mutex> lock(g_logLock);
        printf("%02d:%02d:%02d.%03d [%s][T%05lu] %s\n",
               t.wHour, t.wMinute, t.wSecond, t.wMilliseconds,
               level, GetCurrentThreadId(), msg);
    }
}

void LogInfo(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    Write("INFO", fmt, args);
    va_end(args);
}

void LogError(const char* fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    Write("ERROR", fmt, args);
    va_end(args);
}

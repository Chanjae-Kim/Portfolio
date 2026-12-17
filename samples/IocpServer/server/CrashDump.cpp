#include "CrashDump.h"
#include <windows.h>
#include <dbghelp.h>
#include <cstdio>

namespace
{
    wchar_t g_prefix[64] = L"crash";

    LONG WINAPI WriteDump(EXCEPTION_POINTERS* ep)
    {
        SYSTEMTIME t;
        GetLocalTime(&t);

        wchar_t path[MAX_PATH];
        swprintf_s(path, L"%s_%04d%02d%02d_%02d%02d%02d.dmp",
                   g_prefix, t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);

        HANDLE file = CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file != INVALID_HANDLE_VALUE)
        {
            MINIDUMP_EXCEPTION_INFORMATION info;
            info.ThreadId = GetCurrentThreadId();
            info.ExceptionPointers = ep;
            info.ClientPointers = FALSE;

            MiniDumpWriteDump(GetCurrentProcess(), GetCurrentProcessId(), file,
                              static_cast<MINIDUMP_TYPE>(MiniDumpWithThreadInfo | MiniDumpWithIndirectlyReferencedMemory),
                              &info, nullptr, nullptr);
            CloseHandle(file);
            fwprintf(stderr, L"crash dump written: %s\n", path);
        }
        return EXCEPTION_EXECUTE_HANDLER;
    }
}

void CrashDump::Install(const wchar_t* prefix)
{
    wcsncpy_s(g_prefix, prefix, _TRUNCATE);
    SetUnhandledExceptionFilter(WriteDump);
}

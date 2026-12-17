#pragma once

// 처리되지 않은 예외로 죽을 때 실행 파일 옆에 .dmp를 남긴다.
// Visual Studio나 WinDbg로 열어서 죽은 위치와 콜스택을 확인할 수 있다.
namespace CrashDump
{
    void Install(const wchar_t* prefix);
}

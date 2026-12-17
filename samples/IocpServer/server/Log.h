#pragma once

// 여러 워커 스레드가 동시에 찍어도 줄이 섞이지 않게 락을 건다.
void LogInfo(const char* fmt, ...);
void LogError(const char* fmt, ...);

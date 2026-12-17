#pragma once
#include <winsock2.h>
#include <windows.h>
#include <memory>

class IocpObject;

enum class IoType
{
    Accept,
    Recv,
    Send,
};

// OVERLAPPED를 상속해서, 완료 통지로 받은 포인터를 그대로 캐스팅해 쓴다.
struct IoContext : public OVERLAPPED
{
    explicit IoContext(IoType t) : type(t) { Reset(); }

    void Reset() { ZeroMemory(static_cast<OVERLAPPED*>(this), sizeof(OVERLAPPED)); }

    IoType type;

    // I/O가 걸려 있는 동안 객체가 지워지지 않게 참조를 잡아 둔다.
    // 완료 처리 시점에 IocpCore가 꺼내서 놓아준다.
    std::shared_ptr<IocpObject> owner;
};

// IOCP에 등록되는 모든 객체(리스너, 세션)의 공통 인터페이스.
// IocpCore는 이 인터페이스만 알고, 실제로 무엇인지는 모른다.
class IocpObject : public std::enable_shared_from_this<IocpObject>
{
public:
    virtual ~IocpObject() = default;

    virtual HANDLE GetHandle() const = 0;
    virtual void OnCompleted(IoContext* ctx, DWORD bytes, bool success) = 0;
};

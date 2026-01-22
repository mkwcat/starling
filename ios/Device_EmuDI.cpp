// Device_EmuDI.cpp - Emulated DI RM
//   Written by Palapeli
//
// SPDX-License-Identifier: GPL-2.0-only

#include "Device_EmuDI.hpp"
#include "DI_Host.hpp"
#include "DI_IPC.hpp"
#include "DI_Interface.hpp"
#include <DI.hpp>
#include <Device_Starling.hpp>
#include <DiskManager.hpp>
#include <ES.hpp>
#include <EmuDITypes.hpp>
#include <Log.hpp>
#include <Syscalls.h>
#include <System.hpp>
#include <Types.h>
#include <array>
#include <cstring>
#include <new>

namespace Device::EmuDI
{
namespace
{

enum InternalResult {
    RESULT_NO_REPLY = 0x800,
    RESULT_CLOSED,
};

DI::Interface* s_current_di = &DI::g_ipc;

class EmuDIHandle
{
public:
    EmuDIHandle(DI::Interface* di)
      : m_di(di)
      , m_thread(ThreadEntry, this, nullptr, 0x1000, 40)
    {
    }

    ~EmuDIHandle()
    {
        if (m_di && m_di != s_current_di) {
            delete m_di;
        }
    }

    Queue<IOS::Request*>& GetQueue()
    {
        return m_queue;
    }

private:
    static s32 ThreadEntry(void* arg);
    bool DispatchRequest(IOS::Request* req);
    s32 RequestOpen(IOS::Request* req);
    DI::DIError RequestClose(IOS::Request* req);
    DI::DIError RequestIoctl(IOS::Request* req);
    DI::DIError RequestIoctlv(IOS::Request* req);

    Queue<IOS::Request*> m_queue;
    DI::Interface* m_di = nullptr;
    Thread m_thread;
};

s32 EmuDIHandle::ThreadEntry(void* arg)
{
    EmuDIHandle* self = static_cast<EmuDIHandle*>(arg);
    while (self->DispatchRequest(self->m_queue.Receive())) {
    }
    delete self;
    return IOS::IOSError::OK;
}

bool EmuDIHandle::DispatchRequest(IOS::Request* req)
{
    s32 err;
    IOS::Cmd cmd = static_cast<IOS::Cmd>(req->cmd);
    switch (cmd) {
    case IOS::Cmd::OPEN:
        err = RequestOpen(req);
        break;

    case IOS::Cmd::CLOSE:
        err = static_cast<s32>(RequestClose(req));
        break;

    case IOS::Cmd::IOCTL:
        err = static_cast<s32>(RequestIoctl(req));
        break;

    case IOS::Cmd::IOCTLV:
        err = static_cast<s32>(RequestIoctlv(req));
        break;

    default:
        PRINT(
            IOS_EmuDI, ERROR, "Received invalid IPC command for /dev/di: %d",
            cmd
        );
        err = static_cast<s32>(DI::DIError::SECURITY);
        break;
    }

    req->Reply(err);
    if (cmd != IOS::Cmd::CLOSE && err >= 0) {
        return false;
    }
    return true;
}

s32 EmuDIHandle::RequestOpen([[maybe_unused]] IOS::Request* req)
{
    s32 reply = reinterpret_cast<s32>(this);
    assert(reply > 0);
    return reply;
}

DI::DIError EmuDIHandle::RequestClose([[maybe_unused]] IOS::Request* req)
{
    PRINT(IOS_EmuDI, INFO, "Close emulated /dev/di");
    return DI::DIError::OK;
}

DI::DIError EmuDIHandle::RequestIoctl(IOS::Request* req)
{
    DI::DICommand* block =
        IOS::VectorCast<DI::DICommand, 32>(req->ioctl.in, req->ioctl.in_len);

    if (block == nullptr) {
        PRINT(IOS_EmuDI, ERROR, "Wrong input command block size");
        return DI::DIError::SECURITY;
    }

    if (m_di == nullptr) {
        PRINT(IOS_EmuDI, ERROR, "Device not opened");
        return DI::DIError::SECURITY;
    }

    return m_di->Ioctl(
        *block, static_cast<DI::DIIoctl>(req->ioctl.cmd), req->ioctl.out,
        req->ioctl.out_len
    );
}

DI::DIError EmuDIHandle::RequestIoctlv(IOS::Request* req)
{
    IOS::TVector vector[16] = {};
    u32 inCount = req->ioctlv.in_count, outCount = req->ioctlv.out_count,
        count = inCount + outCount;
    if (count > 16) {
        return DI::DIError::SECURITY;
    }
    for (u32 i = 0; i < count; i++) {
        vector[i] = req->ioctlv.vec[i];
        if (vector[i].size == 0) {
            vector[i].data = nullptr;
        }
    }

    DI::DICommand* block;
    if (inCount < 1 || (block = IOS::VectorCast<DI::DICommand, 32>(
                            vector[0].data, vector[0].size
                        )) == nullptr) {
        PRINT(IOS_EmuDI, ERROR, "Wrong input command block size");
        return DI::DIError::SECURITY;
    }

    if (m_di == nullptr) {
        PRINT(IOS_EmuDI, ERROR, "Device not opened");
        return DI::DIError::SECURITY;
    }

    return m_di->IoctlVec(
        *block, static_cast<DI::DIIoctl>(req->ioctlv.cmd), inCount, outCount,
        vector
    );
}

static Queue<IOS::Request*> s_ipc_queue;

static s32 ThreadEntry([[maybe_unused]] void* arg)
{
    PRINT(IOS_EmuDI, INFO, "Starting DI...");
    PRINT(IOS_EmuDI, INFO, "EmuDI thread ID: %d", ::IOS_GetThreadId());

    while (true) {
        IOS::Request* req = s_ipc_queue.Receive();
        EmuDIHandle* handle;
        if (req->cmd == IOS::Cmd::OPEN) {
            if (std::strcmp(req->open.path, "~dev/di") != 0) {
                req->Reply(IOS::IOSError::NOT_FOUND);
                continue;
            }

            PRINT(IOS_EmuDI, INFO, "Open emulated /dev/di");

            handle = new EmuDIHandle(s_current_di);
        } else {
            handle = reinterpret_cast<EmuDIHandle*>(req->handle);
        }
        handle->GetQueue().Send(req);
    }

    std::unreachable();
}
} // namespace

void Init()
{
    // The IOS_Open patch changes the first `/` to `~`
    s32 ret = ::IOS_RegisterResourceManager("~dev/di", s_ipc_queue.GetID());
    assert(ret == IOS::IOSError::OK);

    new Thread(ThreadEntry, nullptr, nullptr, 0x2000, 80);
}

} // namespace Device::EmuDI

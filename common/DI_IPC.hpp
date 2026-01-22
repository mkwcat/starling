// DI_IPC.hpp - Drive Interface I/O
//   Written by Palapeli
//
// SPDX-License-Identifier: GPL-2.0-only

#pragma once

#include "DI.hpp"
#include "DI_Forwarder.hpp"
#include "Log.hpp"

/**
 * Disc Drive Interface for interfacing over IPC with an IOS resource manager.
 */
class DI::IPC final : public DI::Forwarder
{
public:
    IPC(const char* path = "/dev/di")
    {
        PRINT(DVD, ERROR, "Attemping open DI (path: \"%s\")", path);

        for (u32 i = 0; i < 16; i++) {
            new (&m_di) IOS::ResourceCtrl<DIIoctl>(path, 0);
            if (m_di.GetFd() != IOS::IOSError::NOT_FOUND) {
                break;
            }
        }

        if (m_di.GetFd() < 0) {
            PRINT(
                DVD, ERROR, "Failed to open DI (path: \"%s\"): %d", path,
                m_di.GetFd()
            );
        }
    }

    s32 GetFd() const
    {
        return m_di.GetFd();
    }

    DIError Ioctl(
        DICommand& block, DIIoctl cmd, void* out = nullptr, u32 outLen = 0
    ) override
    {
        alignas(32) DICommand tmpBlock = block;
        return static_cast<DIError>(
            m_di.Ioctl(cmd, &tmpBlock, sizeof(DICommand), out, outLen)
        );
    }

    DIError IoctlVec(
        DICommand& block, DIIoctl cmd, u32 inCount, u32 outCount,
        IOVector* vector
    ) override
    {
        alignas(32) DICommand tmpBlock = block;
        vector[0] = {&tmpBlock, sizeof(tmpBlock)};
        return static_cast<DIError>(
            m_di.Ioctlv(cmd, inCount, outCount, vector)
        );
    }

    IOS::ResourceCtrl<DIIoctl> m_di;
};
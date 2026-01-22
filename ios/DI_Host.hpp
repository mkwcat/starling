// DI_Host.hpp - Disc drive host interface
//   Written by Palapeli
//
// SPDX-License-Identifier: GPL-2.0-only

#pragma once

#include "DI_IPC.hpp"
#include "DI_Interface.hpp"
#include "OS.hpp"
#include "Types.h"
#include <optional>

namespace DI
{
class Host;
class Image;
class ISO;
} // namespace DI

class DI::Host : public DI::Interface
{
public:
    virtual ~Host();

public:
    // Constants
    // ^^^^^^

    static constexpr u32 DISKID_OFFSET = 0;

public:
    // Virtual Interface
    // ^^^^^^

    virtual bool IsInserted() = 0;

public:
    // Implemented Virtual Methods
    // ^^^^^^

    virtual DIError Inquiry(DriveInfo* info) override
    {
        return g_ipc.Inquiry(info);
    }

    virtual DIError ReadDiskID(DiskID* diskid) override;

    virtual DIError Read(void* data, u32 lenBytes, u32 wordOffset) override = 0;

    virtual DIError WaitForCoverClose() override
    {
        return DIError::UNKNOWN;
    }

    virtual DIError GetLength(u32* length) override
    {
        *length = m_length;
        return DIError::OK;
    }

    virtual DIError Reset([[maybe_unused]] bool spinup) override
    {
        return DIError::OK;
    }

    virtual DIError OpenPartition(
        u32 wordOffset, ES::TMDFixed<512>* tmd, ES::ESError* esError = nullptr,
        const ES::Ticket* ticket = nullptr, const void* certs = nullptr,
        u32 certsLen = 0
    ) override = 0;

    virtual DIError ClosePartition() override = 0;

    virtual DIError
    UnencryptedRead(void* data, u32 lenBytes, u32 wordOffset) override = 0;

    virtual DIError OpenPartitionWithTmdAndTicket(
        u32 wordOffset, [[maybe_unused]] ES::TMD* tmd,
        ES::ESError* esError = nullptr, const ES::Ticket* ticket = nullptr,
        const void* certs = nullptr, u32 certsLen = 0
    ) override
    {
        ES::TMDFixed<512> dummyTmd;
        return OpenPartition(
            wordOffset, &dummyTmd, esError, ticket, certs, certsLen
        );
    }

    virtual DIError OpenPartitionWithTmdAndTicketView(
        u32 wordOffset, [[maybe_unused]] ES::TMD* tmd,
        ES::ESError* esError = nullptr,
        [[maybe_unused]] const ES::TicketView* ticketView = nullptr,
        const void* certs = nullptr, u32 certsLen = 0
    ) override
    {
        ES::TMDFixed<512> dummyTmd;
        return OpenPartition(
            wordOffset, &dummyTmd, esError, nullptr, certs, certsLen
        );
    }

    virtual DIError Seek([[maybe_unused]] u32 wordOffset) override
    {
        return DIError::OK;
    }

    virtual DIError ReadDiskBca(u8* out) override;

    virtual DIError Ioctl(
        DICommand& block, DIIoctl cmd, void* out = nullptr, u32 outLen = 0
    ) override;

    virtual DIError IoctlVec(
        DICommand& block, DIIoctl cmd, u32 inCount, u32 outCount,
        IOVector* vector
    ) override;

protected:
    // Utilities
    // ^^^^^^

    template <class T>
    DIError UnencryptedReadStruct(T* data, u32 wordOffset)
    {
        return UnencryptedRead(
            reinterpret_cast<void*>(data), wordOffset, sizeof(T)
        );
    }

    static DI::DIError
    WriteOutput(void* out, u32 outLen, const void* data, u32 dataLen)
    {
        if (outLen < dataLen)
            return DI::DIError::SECURITY;

        memcpy(out, data, dataLen);
        return DI::DIError::OK;
    }

    template <class T>
    static DI::DIError WriteOutputStruct(void* out, u32 outLen, const T* data)
    {
        return WriteOutput(
            out, outLen, reinterpret_cast<const void*>(data), sizeof(T)
        );
    }

protected:
    // Internal Memory Accessor
    // ^^^^^^

    class Buffer;

protected:
    std::optional<DI::DiskID> m_diskId;
    u32 m_length;
};

class DI::Host::Buffer
{
public:
    // Block Instance Interface
    // ^^^^^^

    ~Buffer()
    {
        s_mutex.Unlock();
    }

    [[nodiscard]]
    constexpr inline void* Data(u32 offset = 0) const
    {
        return s_block + offset;
    }

    [[nodiscard]]
    constexpr inline void* operator*() const
    {
        return Data();
    }

    [[nodiscard]]
    constexpr inline void* operator()(u32 offset = 0) const
    {
        return Data(offset);
    }

    /**
     * Returns true if the existing block tag matched the one supplied to
     * Lock.
     */
    [[nodiscard]]
    constexpr bool Unchanged() const
    {
        return s_committed;
    }

    inline void Commit()
    {
        s_committed = true;
    }

    void Relock(u32 offset)
    {
        s_mutex.Unlock();
        s_mutex.Lock();
        s_committed &= s_offset == offset;
        s_offset = offset;
    }

private:
    Buffer() = default;

public:
    // Block Static Interface
    // ^^^^^^

    static constexpr std::size_t SIZE = 0x10000;

    [[nodiscard]]
    static Buffer Lock(DI::Host* host, u32 offset = -1)
    {
        s_mutex.Lock();
        s_committed &= s_host == host && s_offset == offset;
        s_host = host;
        s_offset = offset;
        return Buffer();
    }

    static void ClearTag(DI::Host* host = nullptr)
    {
        if (!s_mutex.TryLock()) {
            return;
        }
        if (host == nullptr || s_host == host) {
            s_host = nullptr;
            s_offset = 0;
            s_committed = false;
        }
        s_mutex.Unlock();
    }

private:
    static Mutex s_mutex;
    static DI::Host* s_host;
    static u32 s_offset;
    static u8 s_block[SIZE];
    static bool s_committed;
};
// DI_Image.hpp - Wii disc image reader
//   Written by Palapeli
//
// SPDX-License-Identifier: GPL-2.0-only

#pragma once

#include "DI_Host.hpp"

class DI::Image : public DI::Host
{
public:
    static constexpr u32 BLOCK_SIZE = 0x8000, BLOCK_HEADER_SIZE = 0x400,
                         BLOCK_DATA_SIZE = BLOCK_SIZE - BLOCK_HEADER_SIZE,
                         BLOCK_IV_OFFSET = 0x3D0;

    DIError ReadAndDecryptBlock(Buffer& buffer, u32 wordOffset);

    DIError Read(void* out, u32 wordOffset, u32 byteLen) override;
    DIError ReadDiskID(DI::DiskID* out) override;

    virtual DIError OpenPartition(
        u32 wordOffset, ES::TMDFixed<512>* tmd, ES::ESError* esError = nullptr,
        const ES::Ticket* ticket = nullptr, const void* certs = nullptr,
        u32 certsLen = 0
    ) override;

    DI::DIError ReadTMD(ES::TMDFixed<512>* out);

protected:
    DI::Partition m_partition;
    u32 m_partitionOffset;
    alignas(4) u8 m_titleKey[16];
    bool m_partitionOpened = false;
    bool m_isEncrypted = true;

    static_assert(BLOCK_SIZE <= Buffer::SIZE);
};
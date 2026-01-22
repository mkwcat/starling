// DI_Forwarder.hpp - Drive Interface I/O
//   Written by Palapeli
//
// SPDX-License-Identifier: GPL-2.0-only

#pragma once

#include "DI_Interface.hpp"

/**
 * Disc Drive Interface that forwards all individual methods to the IOCTL
 * handler.
 */
class DI::Forwarder : public DI::Interface
{
public:
    virtual DIError Inquiry(DriveInfo* info) override;
    virtual DIError ReadDiskID(DiskID* diskid) override;
    virtual DIError Read(void* data, u32 lenBytes, u32 wordOffset) override;
    virtual DIError WaitForCoverClose() override;
    virtual DIError GetLength(u32* length) override;
    virtual DIError Reset(bool spinup) override;
    virtual DIError OpenPartition(
        u32 wordOffset, ES::TMDFixed<512>* tmd, ES::ESError* esError = nullptr,
        const ES::Ticket* ticket = nullptr, const void* certs = nullptr,
        u32 certsLen = 0
    ) override;
    virtual DIError ClosePartition() override;
    virtual DIError
    UnencryptedRead(void* data, u32 lenBytes, u32 wordOffset) override;
    virtual DIError OpenPartitionWithTmdAndTicket(
        u32 wordOffset, ES::TMD* tmd, ES::ESError* esError = nullptr,
        const ES::Ticket* ticket = nullptr, const void* certs = nullptr,
        u32 certsLen = 0
    ) override;

    virtual DIError OpenPartitionWithTmdAndTicketView(
        u32 wordOffset, ES::TMD* tmd, ES::ESError* esError = nullptr,
        const ES::TicketView* ticketView = nullptr, const void* certs = nullptr,
        u32 certsLen = 0
    ) override;
    virtual DIError Seek(u32 wordOffset) override;
    virtual DIError ReadDiskBca(u8* out) override;
};
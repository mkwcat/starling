// DI_Interface.hpp - Disc Drive Interface Base
//   Written by Palapeli
//
// SPDX-License-Identifier: GPL-2.0-only

#pragma once

#include "DI.hpp"

namespace DI
{

class Interface
{
public:
    virtual ~Interface() = default;

    /**
     * DVDLowInquiry; Retrieves information about the drive version.
     */
    virtual DIError Inquiry(DriveInfo* info) = 0;

    /**
     * DVDLowReadDiskID; Reads the current disc ID and initializes the drive.
     */
    virtual DIError ReadDiskID(DiskID* diskid) = 0;

    /**
     * DVDLowRead; Reads and decrypts disc data. This command can only be used
     * if hashing and encryption are enabled for the disc. DVDLowOpenPartition
     * needs to have been called before for the keys to be read.
     */
    virtual DIError Read(void* data, u32 lenBytes, u32 wordOffset) = 0;

    /**
     * DVDLowWaitForCoverClose; Waits for a disc to be inserted; if there is
     * already a disc inserted, it must be removed first. This command does not
     * time out; if no disc is inserted, it will wait forever. Returns
     * DIError::CoverClosed on success.
     */
    virtual DIError WaitForCoverClose() = 0;

    /**
     * DVDLowGetLength; Get the length of the last transfer.
     * @param[out] length Output length.
     */
    virtual DIError GetLength(u32* length) = 0;

    /**
     * DVDLowReset; Resets the disc drive.
     * @param[in] spinup Set to true to spinup the drive once a disc is
     * inserted, or false to stop the drive.
     */
    virtual DIError Reset(bool spinup) = 0;

    /**
     * DVDLowOpenPartition; Opens a partition, including verifying it through
     * ES. ReadDiskID needs to have been called beforehand.
     * @param[out] tmd Output title metadata (required, must be 32 byte aligned)
     * @param[in] ticket Input ticket (can be nullptr, must be 32 byte aligned)
     * @param[in] certs Input certificate chain (can be nullptr, must be 32 byte
     * aligned)
     */
    virtual DIError OpenPartition(
        u32 wordOffset, ES::TMDFixed<512>* tmd, ES::ESError* esError = nullptr,
        const ES::Ticket* ticket = nullptr, const void* certs = nullptr,
        u32 certsLen = 0
    ) = 0;

    /**
     * DVDLowClosePartition; Closes the currently-open partition, removing
     * information about its keys and such.
     */
    virtual DIError ClosePartition() = 0;

    /**
     * DVDLowUnencryptedRead; Reads raw data from the disc. Only usable in the
     * "System Area" of the disc.
     */
    virtual DIError
    UnencryptedRead(void* data, u32 lenBytes, u32 wordOffset) = 0;

    /**
     * DVDLowOpenPartitionWithTmdAndTicket; Opens a partition, including
     * verifying it through ES. ReadDiskID needs to have been called beforehand.
     * This function takes an already-read TMD and can take an already-read
     * ticket, which means it can be faster since the ticket does not need to be
     * read from the disc.
     * @param[in] tmd Input title metadata (required, must be 32 byte aligned)
     * @param[in] ticket Input ticket (can be nullptr, must be 32 byte aligned)
     * @param[in] certs Input certificate chain (can be nullptr, must be 32 byte
     * aligned)
     */
    virtual DIError OpenPartitionWithTmdAndTicket(
        u32 wordOffset, ES::TMD* tmd, ES::ESError* esError = nullptr,
        const ES::Ticket* ticket = nullptr, const void* certs = nullptr,
        u32 certsLen = 0
    ) = 0;

    /**
     * DVDLowOpenPartitionWithTmdAndTicketView; Opens a partition, including
     * verifying it through ES. ReadDiskID needs to have been called beforehand.
     * This function takes an already-read TMD and can take an already-read
     * ticket view, which means it can be faster since the ticket does not need
     * to be read from the disc.
     * @param[in] tmd Input title metadata (required, must be 32 byte aligned)
     * @param[in] ticketView Input ticket view (can be nullptr, must be 32 byte
     * aligned)
     * @param[in] certs Input certificate chain (can be nullptr, must be 32 byte
     * aligned)
     */
    virtual DIError OpenPartitionWithTmdAndTicketView(
        u32 wordOffset, ES::TMD* tmd, ES::ESError* esError = nullptr,
        const ES::TicketView* ticketView = nullptr, const void* certs = nullptr,
        u32 certsLen = 0
    ) = 0;

    /**
     * DVDLowSeek; Seeks to the sector containing a specific position on the
     * disc.
     */
    virtual DIError Seek(u32 wordOffset) = 0;

    /**
     * DVDLowReadDiskBca; Reads the last 64 bytes of the BCA (burst cutting
     * area).
     */
    virtual DIError ReadDiskBca(u8* out) = 0;

    /**
     * Handles an I/O control command.
     */
    virtual DIError Ioctl(
        DICommand& block, DIIoctl cmd, void* out = nullptr, u32 outLen = 0
    ) = 0;

    /**
     * Handles an I/O control command with vector arguments.
     */
    virtual DIError IoctlVec(
        DICommand& block, DIIoctl cmd, u32 inCount, u32 outCount,
        IOVector* vector
    ) = 0;

    /**
     * Handles an I/O control command with vector arguments.
     */
    template <std::size_t InCount, std::size_t OutCount>
    inline DIError IoctlVec(
        DICommand& block, DIIoctl cmd, IOS::IOVector<InCount, OutCount> vector
    )
    {
        return IoctlVec(block, cmd, InCount, OutCount, vector.data());
    }
};

}; // namespace DI
// DI.hpp - Disc Drive Interface
//   Written by Palapeli
//
// SPDX-License-Identifier: GPL-2.0-only

#pragma once

#include <ES.hpp>
#include <IOS.hpp>
#include <Types.h>
#include <Util.h>

// Documentation of the drive used here is referenced from
// - https://wiibrew.org/wiki//dev/di
// - Yet Another GameCube Documentation

namespace DI
{

enum class DIError : s32 {
    UNKNOWN = 0x0,
    OK = 0x1,
    DRIVE = 0x2,
    COVER_CLOSED = 0x4,
    TIMEOUT = 0x10,
    SECURITY = 0x20,
    VERIFY = 0x40,
    INVALID = 0x80,
};

enum class DIIoctl : u8 {
    Inquiry = 0x12,
    ReadDiskID = 0x70,
    Read = 0x71,
    WaitForCoverClose = 0x79,
    GetCoverRegister = 0x7A,
    NotifyReset = 0x7E,
    SetSpinupFlag = 0x7F,
    ReadDvdPhysical = 0x80,
    ReadDvdCopyright = 0x81,
    ReadDvdDiscKey = 0x82,
    GetLength = 0x83,
    GetDIMMBUF = 0x84,
    MaskCoverInterrupt = 0x85,
    ClearCoverInterrupt = 0x86,
    UnmaskStatusInterrupts = 0x87,
    GetCoverStatus = 0x88,
    UnmaskCoverInterrupt = 0x89,
    Reset = 0x8A,
    OpenPartition = 0x8B,
    ClosePartition = 0x8C,
    UnencryptedRead = 0x8D,
    EnableDvdVideo = 0x8E,
    GetNoDiscOpenPartitionParams = 0x90,
    NoDiscOpenPartition = 0x91,
    GetNoDiscBufferSizes = 0x92,
    OpenPartitionWithTmdAndTicket = 0x93,
    OpenPartitionWithTmdAndTicketView = 0x94,
    GetStatusRegister = 0x95,
    GetControlRegister = 0x96,
    ReportKey = 0xA4,
    Seek = 0xAB,
    ReadDvd = 0xD0,
    ReadDvdConfig = 0xD1,
    StopLaser = 0xD2,
    Offset = 0xD9,
    ReadDiskBca = 0xDA,
    RequestDiscStatus = 0xDB,
    RequestRetryNumber = 0xDC,
    SetMaximumRotation = 0xDD,
    SerMeasControl = 0xDF,
    RequestError = 0xE0,
    AudioStream = 0xE1,
    RequestAudioStatus = 0xE2,
    StopMotor = 0xE3,
    AudioBufferConfig = 0xE4,
};

struct DriveInfo {
    u16 revisionLevel;
    u16 deviceCode;
    u32 releaseDate;
    u8 version; // ?
    u8 pad[0x17];
};

struct DiskID {
    /**
     * Game Code, e.g. "RSPE" for Wii Sports.
     */
    /* 0x00 */ char gameCode[4];

    /**
     * Maker (Group) Code, typically in ASCII. For example, 0x3031 (01) for
     * first-party Nintendo-published games.
     */
    /* 0x04 */ u16 makerCode;

    /**
     * Disc Number, for multi-disc games.
     */
    /* 0x06 */ u8 discNumber;

    /**
     * Disc Version, for games with multiple revisions.
     */
    /* 0x07 */ u8 discVersion;

    /**
     * Disc Streaming Flag.
     */
    /* 0x08 */ u8 discStreamFlag;

    /**
     * Disc Streaming Buffer Size.
     */
    /* 0x09 */ u8 discStreamSize;

    /**
     * Padding.
     */
    /* 0x0A */ u8 pad[0x18 - 0x0A];

    enum class RVLMagic : u32 {
        False = 0,
        True = 0x5D1C9EA3,
    };

    enum class DOLMagic : u32 {
        False = 0,
        True = 0xC2339F3D,
    };

    /**
     * Disc Magic Number to designate this as a Wii disc.
     */
    RVLMagic discMagicRvl;

    /**
     * Disc Magic Number to designate this as a GameCube disc.
     */
    DOLMagic discMagicDol;
};

struct DICommand {
    DIIoctl cmd;
    // implicit pad
    u32 args[7];
};

static_assert(sizeof(DICommand) == 0x20);

struct Partition {
    ES::Ticket ticket;
    u32 tmdByteLength;
    u32 tmdWordOffset;
    u32 certChainByteLength;
    u32 certChainWordOffset;
    u32 h3TableWordOffset;
    u32 dataWordOffset;
    u32 dataWordLength;
};

static_assert(sizeof(DICommand) == 0x20);

const char* Name(DIError err);

inline int Int(DIError err)
{
    return static_cast<int>(err);
}

class Forwarder;
class IPC;

extern IPC g_ipc;

} // namespace DI
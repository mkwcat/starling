// DI_Host.cpp - Disc drive host interface
//   Written by Palapeli
//
// SPDX-License-Identifier: GPL-2.0-only

#include "DI_Host.hpp"
#include "DI.hpp"

DI::Host::~Host()
{
    Buffer::ClearTag(this);
}

DI::DIError DI::Host::ReadDiskID(DiskID* out)
{
    DI::DiskID diskId;
    if (DIError err = UnencryptedReadStruct(&diskId, DISKID_OFFSET);
        err != DIError::OK) {
        return err;
    }

    m_diskId = *out = diskId;
    return DI::DIError::OK;
}

DI::DIError DI::Host::ReadDiskBca(u8* out)
{
    std::memset(out, 0, 64);
    // NSMBW (SMN.) reads this as some form of copy protection
    if (m_diskId.has_value() && (!std::memcmp(m_diskId->gameCode, "SMN", 3) ||
                                 !std::memcmp(m_diskId->gameCode, "DAKJ", 4))) {
        out[0x33] = 1;
    }
    return DIError::OK;
}

static DI::DIError ReportOutputTest(const char* command, const char* type)
{
    PRINT(
        IOS_EmuDI, ERROR, "%s: Output buffer length does not match %s", command,
        type
    );
    return DI::DIError::SECURITY;
}

DI::DIError
DI::Host::Ioctl(DICommand& block, DIIoctl cmd, void* out, u32 outSize)
{
    switch (cmd) {
    case DI::DIIoctl::Reset: {
        PRINT(IOS_EmuDI, INFO, "Reset Drive");
        return Reset(block.args[0]);
    }

    case DI::DIIoctl::ClearCoverInterrupt: {
        return DI::DIError::OK;
    }

    case DI::DIIoctl::Inquiry: {
        if (auto* casted = IOS::VectorCast<DI::DriveInfo, 32>(out, outSize)) {
            return Inquiry(casted);
        }
        return ReportOutputTest("Inquiry", "DriveInfo");
    }

    case DI::DIIoctl::GetStatusRegister: {
        const u32 disr = 0;
        return WriteOutputStruct(out, outSize, &disr);
    }

    case DI::DIIoctl::Read: {
        const u32 inByteLength = block.args[0], inWordOffset = block.args[1];
        if (inByteLength != outSize) {
            return ReportOutputTest("Read", "command block");
        }
        return Read(out, inWordOffset, inByteLength);
    }

    case DI::DIIoctl::ReadDiskID: {
        if (auto* casted = IOS::VectorCast<DI::DiskID, 32>(out, outSize)) {
            return ReadDiskID(casted);
        }
        return ReportOutputTest("ReadDiskID", "DiskID");
    }

    case DI::DIIoctl::UnencryptedRead: {
        const u32 inByteLength = block.args[0], inWordOffset = block.args[1];
        if (inByteLength != outSize) {
            return ReportOutputTest("UnencryptedRead", "command block");
        }

        const u32 wordOffsetEnd = inWordOffset + ((inByteLength + 3) >> 2);

        // Read for modchip detection (Error #001, unauthorized device has
        // been detected)
        if (inWordOffset >= 0x460A0000 && wordOffsetEnd <= 0x460A0008) {
            return DI::DIError::DRIVE;
        }

        // Same as above but for dual layer discs
        if (inWordOffset >= 0x7ED40000 && wordOffsetEnd <= 0x7ED40008) {
            return DI::DIError::DRIVE;
        }

        // Only acceptable range
        if (wordOffsetEnd > 0x14000) {
            return DI::DIError::SECURITY;
        }

        return UnencryptedRead(out, inWordOffset, inByteLength);
    }

    case DI::DIIoctl::ReadDiskBca: {
        if (auto* casted =
                IOS::VectorCast<std::array<u8, 64>, 32>(out, outSize)) {
            return ReadDiskBca(casted->data());
        }
        return ReportOutputTest("ReadDiskBca", "BCA size");
    }

    case DI::DIIoctl::GetControlRegister: {
        const u32 dicr = 0;
        return WriteOutputStruct(out, outSize, &dicr);
    }

    case DI::DIIoctl::GetCoverRegister: {
        const u32 dicvr = IsInserted() ? 0 : 1;
        return WriteOutputStruct(out, outSize, &dicvr);
    }

    default: {
        PRINT(IOS_EmuDI, ERROR, "Unknown ioctl 0x%02X", static_cast<u32>(cmd));
        return DI::DIError::SECURITY;
    }
    }
}

DI::DIError DI::Host::IoctlVec(
    DICommand& block, DIIoctl cmd, u32 inCount, u32 outCount,
    IOS::TVector* vector
)
{
    switch (cmd) {
    case DI::DIIoctl::OpenPartition: {
        if (inCount != 3 || outCount != 2) {
            PRINT(IOS_EmuDI, ERROR, "OpenPartition: Invalid I/O vector count");
            return DI::DIError::SECURITY;
        }

        [[maybe_unused]] const ES::Ticket* inTicket = nullptr;
        [[maybe_unused]] bool useInTicket = false;
        [[maybe_unused]] const void* inCerts = nullptr;
        [[maybe_unused]] u32 inCertsLen = 0;

        if (vector[1].size != 0) {
            if (vector[1].size < sizeof(ES::Ticket)) {
                PRINT(
                    IOS_EmuDI, ERROR, "Input ticket vector size is too short"
                );
                return DI::DIError::SECURITY;
            }

            inTicket = reinterpret_cast<ES::Ticket*>(vector[1].data);
            useInTicket = true;
        }

        if (vector[2].size != 0) {
            inCerts = vector[2].data;
            inCertsLen = vector[2].size;
        }

        if (vector[3].size < sizeof(ES::TMDFixed<512>)) {
            PRINT(IOS_EmuDI, ERROR, "Output TMD vector size is too short");
            return DI::DIError::SECURITY;
        }

        auto outTmd = reinterpret_cast<ES::TMDFixed<512>*>(vector[3].data);

        if (vector[4].size < sizeof(ES::ESError)) {
            PRINT(IOS_EmuDI, ERROR, "Output ES error vector size is too short");
            return DI::DIError::SECURITY;
        }

        [[maybe_unused]] auto esError =
            reinterpret_cast<ES::ESError*>(vector[4].data);

        PRINT(IOS_EmuDI, INFO, "All open partition params correct");
        return OpenPartition(
            block.args[0], outTmd, esError, inTicket, inCerts, inCertsLen
        );
    }

    default: {
        PRINT(IOS_EmuDI, ERROR, "Unknown ioctlv 0x%02X", static_cast<u32>(cmd));
        return DI::DIError::SECURITY;
    }
    }
}

Mutex DI::Host::Buffer::s_mutex;
constinit DI::Host* DI::Host::Buffer::s_host = nullptr;
constinit u32 DI::Host::Buffer::s_offset = 0;
constinit u8 DI::Host::Buffer::s_block[SIZE] = {};
constinit bool DI::Host::Buffer::s_committed = false;

// DI_IPC.cpp - Drive Interface I/O
//   Written by Palapeli
//
// SPDX-License-Identifier: GPL-2.0-only

#include "DI_IPC.hpp"
#include <Log.hpp>

DI::DIError DI::Forwarder::Inquiry(DriveInfo* info)
{
    DICommand block = {
        .cmd = DIIoctl::Inquiry,
        .args = {0},
    };
    alignas(32) DriveInfo drvInfo;

    DIError res = Ioctl(block, DIIoctl::Inquiry, &drvInfo, sizeof(DriveInfo));
    if (res == DIError::OK) {
        *info = drvInfo;
    }
    return res;
}

DI::DIError DI::Forwarder::ReadDiskID(DiskID* diskid)
{
    DICommand block = {
        .cmd = DIIoctl::ReadDiskID,
        .args = {0},
    };
    alignas(32) DiskID drvDiskid;

    DIError res = Ioctl(block, DIIoctl::ReadDiskID, &drvDiskid, sizeof(DiskID));
    if (res == DIError::OK) {
        *diskid = drvDiskid;
    }
    return res;
}

DI::DIError DI::Forwarder::Read(void* data, u32 lenBytes, u32 wordOffset)
{
    DICommand block = {
        .cmd = DIIoctl::Read,
        .args = {lenBytes, wordOffset},
    };
    return Ioctl(block, DIIoctl::Read, data, lenBytes);
}

DI::DIError DI::Forwarder::WaitForCoverClose()
{
    DICommand block = {
        .cmd = DIIoctl::WaitForCoverClose,
        .args = {0},
    };
    return Ioctl(block, DIIoctl::WaitForCoverClose);
}

DI::DIError DI::Forwarder::GetLength(u32* length)
{
    DICommand block = {
        .cmd = DIIoctl::GetLength,
        .args = {0},
    };
    alignas(32) u32 drvLength;
    DIError res = Ioctl(block, DIIoctl::GetLength, &drvLength, sizeof(u32));
    *length = drvLength;
    return res;
}

DI::DIError DI::Forwarder::Reset(bool spinup)
{
    DICommand block = {
        .cmd = DIIoctl::Reset,
        .args = {static_cast<u32>(spinup)},
    };
    return Ioctl(block, DIIoctl::Reset);
}

DI::DIError DI::Forwarder::OpenPartition(
    u32 wordOffset, ES::TMDFixed<512>* tmd, ES::ESError* esError,
    const ES::Ticket* ticket, const void* certs, u32 certsLen
)
{
    if (!IsAligned(tmd, 32) || !IsAligned(ticket, 32) ||
        !IsAligned(certs, 32)) {
        return DIError::INVALID;
    }
    DICommand block = {
        .cmd = DIIoctl::OpenPartition,
        .args = {wordOffset},
    };
    alignas(32) u32 output[8];

    DIError res = IoctlVec(
        block, DIIoctl::OpenPartitionWithTmdAndTicket,
        IOS::IOVector<3, 2>{
            .in{
                {},
                {ticket, ticket ? sizeof(*ticket) : 0},
                {certs, certs ? certsLen : 0},
            },
            .out{
                {tmd, sizeof(*tmd)},
                {output, sizeof(output)},
            }
        }
    );

    if (esError) {
        *esError = static_cast<ES::ESError>(output[0]);
    }

    return res;
}

DI::DIError DI::Forwarder::ClosePartition()
{
    DICommand block = {
        .cmd = DIIoctl::ClosePartition,
        .args = {0},
    };
    return Ioctl(block, DIIoctl::ClosePartition);
}

DI::DIError
DI::Forwarder::UnencryptedRead(void* data, u32 lenBytes, u32 wordOffset)
{
    DICommand block = {
        .cmd = DIIoctl::UnencryptedRead, .args = {lenBytes, wordOffset}
    };
    return Ioctl(block, DIIoctl::UnencryptedRead, data, lenBytes);
}

DI::DIError DI::Forwarder::OpenPartitionWithTmdAndTicket(
    u32 wordOffset, ES::TMD* tmd, ES::ESError* esError,
    const ES::Ticket* ticket, const void* certs, u32 certsLen
)
{
    if (!IsAligned(tmd, 32) || !IsAligned(ticket, 32) ||
        !IsAligned(certs, 32)) {
        return DIError::INVALID;
    }
    DICommand block = {
        .cmd = DIIoctl::OpenPartitionWithTmdAndTicket,
        .args = {wordOffset},
    };
    alignas(32) u32 output[8];

    DIError res = IoctlVec(
        block, DIIoctl::OpenPartitionWithTmdAndTicket,
        IOS::IOVector<4, 1>{
            .in{
                {},
                {ticket, ticket ? sizeof(*ticket) : 0},
                {tmd, tmd->GetSize()},
                {certs, certs ? certsLen : 0},
            },
            .out{
                {output, sizeof(output)},
            }
        }
    );

    if (esError) {
        *esError = static_cast<ES::ESError>(output[0]);
    }

    return res;
}

DI::DIError DI::Forwarder::OpenPartitionWithTmdAndTicketView(
    u32 wordOffset, ES::TMD* tmd, ES::ESError* esError,
    const ES::TicketView* ticketView, const void* certs, u32 certsLen
)
{
    if (!IsAligned(tmd, 32) || !IsAligned(ticketView, 32) ||
        !IsAligned(certs, 32)) {
        return DIError::INVALID;
    }
    DICommand block = {
        .cmd = DIIoctl::OpenPartitionWithTmdAndTicketView,
        .args = {wordOffset},
    };
    u32 output[8] ATTRIBUTE_ALIGN(32);

    DIError res = IoctlVec(
        block, DIIoctl::OpenPartitionWithTmdAndTicket,
        IOS::IOVector<4, 1>{
            .in{
                {},
                {ticketView, ticketView ? sizeof(*ticketView) : 0},
                {tmd, tmd->GetSize()},
                {certs, certs ? certsLen : 0},
            },
            .out{
                {output, sizeof(output)},
            }
        }
    );

    if (esError) {
        *esError = static_cast<ES::ESError>(output[0]);
    }

    return res;
}

DI::DIError DI::Forwarder::Seek(u32 wordOffset)
{
    DICommand block = {
        .cmd = DIIoctl::Seek,
        .args = {wordOffset},
    };
    return Ioctl(block, DIIoctl::Seek);
}

DI::DIError DI::Forwarder::ReadDiskBca(u8* out)
{
    if (!IsAligned(out, 32)) {
        return DIError::INVALID;
    }
    DICommand block = {
        .cmd = DIIoctl::ReadDiskBca,
        .args = {0},
    };
    return Ioctl(block, DIIoctl::ReadDiskBca, out, 64);
}

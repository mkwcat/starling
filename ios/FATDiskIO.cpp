// FatFS.cpp - FatFS Disk I/O Layer
//   Written by mkwcat
//
// SPDX-License-Identifier: GPL-2.0-only

#include "FATDiskIO.h"

#include "DiskManager.hpp"
#include "FAT.h"
#include <Log.hpp>
#include <OS.hpp>
#include <limits>
#include <tuple>

FAT::DSTATUS FAT::disk_status(
    BYTE pdrv
) {
    auto devId = DiskManager::s_instance->DRVToDevID(pdrv);

    if (DiskManager::s_instance->IsMounted(devId)) {
        return 0;
    }

    return STA_NODISK;
}

FAT::DSTATUS FAT::disk_initialize(
    BYTE pdrv
) {
    auto devId = DiskManager::s_instance->DRVToDevID(pdrv);

    if (DiskManager::s_instance->DeviceInit(devId)) {
        return 0;
    }

    return STA_NOINIT;
}

FAT::DRESULT FAT::disk_read(
    BYTE pdrv, BYTE* buff, LBA_t sector, UINT count
) {
    auto devId = DiskManager::s_instance->DRVToDevID(pdrv);

    if (DiskManager::s_instance->DeviceRead(
            devId, reinterpret_cast<void*>(buff), static_cast<u32>(sector), static_cast<u32>(count)
        )) {
        return RES_OK;
    }

    return RES_ERROR;
}

FAT::DRESULT FAT::disk_write(
    BYTE pdrv, const BYTE* buff, LBA_t sector, UINT count
) {
    auto devId = DiskManager::s_instance->DRVToDevID(pdrv);

    if (DiskManager::s_instance->DeviceWrite(
            devId, reinterpret_cast<const void*>(buff), static_cast<u32>(sector),
            static_cast<u32>(count)
        )) {
        return RES_OK;
    }

    return RES_ERROR;
}

FAT::DRESULT FAT::disk_ioctl(
    BYTE pdrv, BYTE cmd, void* buff
) {
    auto devId = DiskManager::s_instance->DRVToDevID(pdrv);

    switch (cmd) {
    case CTRL_SYNC:
        return DiskManager::s_instance->DeviceSync(devId) ? RES_OK : RES_ERROR;

    case GET_SECTOR_SIZE:
        // Sectors are always 512 bytes
        *reinterpret_cast<WORD*>(buff) = 512;
        return RES_OK;

    default:
        PRINT(IOS_DevMgr, ERROR, "Unknown command: %d", cmd);
        return RES_PARERR;
    }
}

namespace {
// From https://howardhinnant.github.io/date_algorithms.html#civil_from_days
template <class Int>
constexpr std::tuple<Int, unsigned, unsigned> civil_from_days(
    Int z
) noexcept {
    static_assert(
        std::numeric_limits<unsigned>::digits >= 18,
        "This algorithm has not been ported to a 16 bit unsigned integer"
    );
    static_assert(
        std::numeric_limits<Int>::digits >= 20,
        "This algorithm has not been ported to a 16 bit signed integer"
    );
    z += 719468;
    const Int      era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = static_cast<unsigned>(z - era * 146097);               // [0, 146096]
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365; // [0, 399]
    const Int      y   = static_cast<Int>(yoe) + era * 400;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100); // [0, 365]
    const unsigned mp  = (5 * doy + 2) / 153;                     // [0, 11]
    const unsigned d   = doy - (153 * mp + 2) / 5 + 1;            // [1, 31]
    const unsigned m   = mp < 10 ? mp + 3 : mp - 9;               // [1, 12]
    return std::tuple<Int, unsigned, unsigned>(y + (m <= 2), m, d);
}
} // namespace

FAT::DWORD FAT::get_fattime() {
    struct {
        u32 year   : 7;
        u32 month  : 4;
        u32 day    : 5;
        u32 hour   : 5;
        u32 minute : 6;
        u32 second : 5;
    } fattime;

    u64  time64 = System::GetTime();
    u32  time32 = time64;

    s32  days = time64 / 86400;
    auto date = civil_from_days(days);

    fattime = {
        .year   = static_cast<u32>(std::get<0>(date) - 1980),
        .month  = std::get<1>(date),
        .day    = std::get<2>(date),
        .hour   = (time32 / 60 / 60) % 24,
        .minute = (time32 / 60) % 60,
        .second = time32 % 60,
    };

    DWORD ret = *reinterpret_cast<DWORD*>(&fattime);
    return ret;
}

namespace {
Mutex l_FATMutex[FF_VOLUMES + 1];
}

int FAT::ff_mutex_create(
    [[maybe_unused]] int vol
) {
    assert(ToUnsigned(vol) < std::size(l_FATMutex));
    return true;
}

void FAT::ff_mutex_delete(
    [[maybe_unused]] int vol
) {
    assert(ToUnsigned(vol) < std::size(l_FATMutex));
}

int FAT::ff_mutex_take(
    int vol
) {
    assert(ToUnsigned(vol) < std::size(l_FATMutex));
    l_FATMutex[vol].Lock();
    return true;
}

void FAT::ff_mutex_give(
    int vol
) {
    assert(ToUnsigned(vol) < std::size(l_FATMutex));
    l_FATMutex[vol].Unlock();
}

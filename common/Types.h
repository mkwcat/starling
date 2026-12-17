// Types.h - Common Starling types
//
// SPDX-License-Identifier: GPL-2.0-only

#pragma once

#include <cstddef>
#include <cstdint>

using u8  = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

using s8  = std::int8_t;
using s16 = std::int16_t;
using s32 = std::int32_t;
using s64 = std::int64_t;

#ifdef TARGET_PPC

using f32 = float;
using f64 = float;

#endif

enum {
    IOS_ERROR_OK         = 0,
    IOS_ERROR_NO_ACCESS  = -1,
    IOS_ERROR_EXISTS     = -2,
    IOS_ERROR_INVALID    = -4,
    IOS_ERROR_MAX_OPEN   = -5,
    IOS_ERROR_NOT_FOUND  = -6,
    IOS_ERROR_QUEUE_FULL = -8,
    IOS_ERROR_IO         = -12,
    IOS_ERROR_NO_MEMORY  = -22,
};

enum {
    IOS_CMD_OPEN   = 1,
    IOS_CMD_CLOSE  = 2,
    IOS_CMD_READ   = 3,
    IOS_CMD_WRITE  = 4,
    IOS_CMD_SEEK   = 5,
    IOS_CMD_IOCTL  = 6,
    IOS_CMD_IOCTLV = 7,
    IOS_CMD_REPLY  = 8,
};

enum {
    IOS_MODE_NONE       = 0,
    IOS_MODE_READ       = 1,
    IOS_MODE_WRITE      = 2,
    IOS_MODE_READ_WRITE = (IOS_MODE_READ | IOS_MODE_WRITE),
};

enum {
    IOS_SEEK_SET = 0,
    IOS_SEEK_CUR = 1,
    IOS_SEEK_END = 2,
};

class Empty {};

// DI_ISO.hpp - ISO virtual disc
//   Written by Palapeli
//
// SPDX-License-Identifier: GPL-2.0-only

#pragma once

#include "DI_Image.hpp"
#include "DiskManager.hpp"
#include "FAT.h"
#include "Types.h"
#include <array>

class DI::ISO : public DI::Image
{
public:
    ISO(const char* path, const char* path2);
    virtual ~ISO();

    virtual bool IsInserted() override;
    DIError UnencryptedRead(void* out, u32 wordOffset, u32 byteLen) override;

    bool EnableFastSeek();

private:
    FAT::FIL m_file[2];

    // If ISO is split into multiple parts.
    u32 m_numParts;
    u64 m_partSize;
    u64 m_lastPartSize;

    // FatFS fast seek feature
    std::array<FAT::DWORD, 0x1000>* m_clmt = nullptr;

    u32 m_devId = 0;
};

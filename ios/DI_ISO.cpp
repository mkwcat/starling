// DI_ISO.cpp - ISO virtual disc
//   Written by Palapeli
//
// SPDX-License-Identifier: GPL-2.0-only

#include "DI_ISO.hpp"
#include "Log.hpp"
#include "System.hpp"

DI::ISO::ISO(const char* path, const char* path2)
{
    m_numParts = 0;
    m_partSize = 0;
    m_lastPartSize = 0;

    assert(path != nullptr);
    FAT::FRESULT fret = FAT::f_open(&m_file[0], path, FA_READ);
    while (fret != FAT::FR_OK) {
        System::SleepUsec(16000);
        fret = FAT::f_open(&m_file[0], path, FA_READ);
    }
    assert(fret == FAT::FR_OK);

    m_numParts = 1;
    m_partSize = f_size(&m_file[0]);
    m_lastPartSize = m_partSize;

    if (path2 != nullptr) {
        fret = FAT::f_open(&m_file[1], path2, FA_READ);
        while (fret != FAT::FR_OK) {
            System::SleepUsec(16000);
            fret = FAT::f_open(&m_file[1], path2, FA_READ);
        }
        assert(fret == FAT::FR_OK);

        m_numParts = 2;
        m_lastPartSize = f_size(&m_file[1]);
    }

    // Use FatFS fast seek function to speed up long backwards seeks

    PRINT(IOS_EmuDI, INFO, "Successfully opened ISO file");
    PRINT(IOS_EmuDI, INFO, "Part size: %08X", m_partSize);
    PRINT(IOS_EmuDI, INFO, "Num parts: %08X", m_numParts);
    PRINT(IOS_EmuDI, INFO, "Last part size: %08X", m_lastPartSize);
}

DI::ISO::~ISO()
{
    FAT::f_close(&m_file[0]);
    FAT::f_close(&m_file[1]);
    delete m_clmt;
}

bool DI::ISO::IsInserted()
{
    return DiskManager::s_instance->IsInserted(m_devId);
}

DI::DIError DI::ISO::UnencryptedRead(void* buffer, u32 wordOffset, u32 byteLen)
{
    const u32 lastPart = m_numParts - 1;

    if (byteLen == 0) {
        PRINT(IOS_EmuDI, WARN, "Zero length read");
        return DIError::OK;
    }

    u64 realOffset = u64(wordOffset) * 4;

    u32 partNum = realOffset / m_partSize;
    u32 partNumEnd = (realOffset + byteLen - 1) / m_partSize;
    u64 partOffset = realOffset % m_partSize;

    if (partNumEnd >= m_numParts) {
        PRINT(IOS_EmuDI, ERROR, "Read off the end of the ISO parts");
        return DIError::INVALID;
    }

    if (partNumEnd == lastPart && (partOffset + byteLen) >= m_lastPartSize) {
        PRINT(
            IOS_EmuDI, ERROR,
            "Read off the end of the last part (%llX >= %llx)", partOffset,
            m_lastPartSize
        );
        return DIError::DRIVE;
    }

    while (byteLen > 0) {
        // TODO: Add support for larger discs that require more than two parts.
        FAT::FIL* fp = partNum == 0   ? &m_file[0]
                       : partNum == 1 ? &m_file[1]
                                      : nullptr;

        u32 lengthToRead =
            partNum == partNumEnd ? byteLen : m_partSize - partOffset;

        if (fp == nullptr) {
            PRINT(
                IOS_EmuDI, ERROR,
                "Part counts greater than 1 currently aren't supported"
            );
            return DIError::DRIVE;
        }

        if (FAT::FRESULT err = FAT::f_lseek(fp, partOffset);
            err != FAT::FR_OK) {
            return DIError::DRIVE;
        }
        FAT::UINT br;
        if (FAT::FRESULT err = FAT::f_read(fp, buffer, lengthToRead, &br);
            err != FAT::FR_OK) {
            return DIError::DRIVE;
        }

        partOffset = 0;
        byteLen -= lengthToRead;
        partNum++;
    }

    return DIError::OK;
}

bool DI::ISO::EnableFastSeek()
{
    if (m_clmt) {
        return false;
    }
    m_clmt = new std::remove_pointer_t<decltype(m_clmt)>;

    auto& clmt = *m_clmt;
    m_file[0].cltbl = clmt.data();
    clmt[0] = clmt.size();

    if (m_numParts == 1) {
        return FAT::f_lseek(&m_file[0], CREATE_LINKMAP) == FAT::FR_OK;
    }

    // Distribute cluster map equally across the two parts
    u32 dist = (u64(m_partSize) + u64(m_lastPartSize)) / clmt.size();
    u32 clmt1stSize = m_partSize / dist;

    clmt[0] = clmt1stSize;

    m_file[1].cltbl = clmt.data() + clmt1stSize;
    clmt[clmt1stSize] = clmt.size() - clmt1stSize;

    if (FAT::f_lseek(&m_file[0], CREATE_LINKMAP) != FAT::FR_OK) {
        return false;
    }

    return FAT::f_lseek(&m_file[1], CREATE_LINKMAP) == FAT::FR_OK;
}

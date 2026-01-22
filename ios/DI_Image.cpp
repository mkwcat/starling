// DI_Image.cpp - Wii disc image reader
//   Written by Palapeli
//
// SPDX-License-Identifier: GPL-2.0-only

#include "DI_Image.hpp"
#include "AES.hpp"
#include "DI.hpp"
#include "Device_EmuES.hpp"
#include "Log.hpp"
#include <algorithm>
#include <cstring>

DI::DIError DI::Image::ReadAndDecryptBlock(Buffer& buffer, u32 wordOffset)
{
    buffer.Relock(wordOffset);
    if (buffer.Unchanged()) {
        return DIError::OK;
    }

    if (DIError err = UnencryptedRead(buffer(), wordOffset, BLOCK_SIZE);
        err != DIError::OK) {
        PRINT(
            IOS_EmuDI, ERROR, "Failed to read block from the disc image: %d",
            err
        );
        return err;
    }

    // Decrypt the block using the unique title key
    [[maybe_unused]] int ret = AES::s_instance->Decrypt(
        m_titleKey, static_cast<u8*>(buffer(BLOCK_IV_OFFSET)),
        buffer(BLOCK_HEADER_SIZE), BLOCK_DATA_SIZE, buffer(BLOCK_HEADER_SIZE)
    );
    assert(ret == IOS::IOSError::OK);

    buffer.Commit();
    return DIError::OK;
}

DI::DIError DI::Image::Read(void* out, u32 wordOffset, u32 byteLen)
{
    if (!m_partitionOpened) {
        PRINT(IOS_EmuDI, ERROR, "Attempt read with no open partition");
        return DIError::INVALID;
    }

    if (byteLen == 0) {
        return DIError::OK;
    }

    if (!IsAligned(byteLen, 32)) {
        PRINT(IOS_EmuDI, ERROR, "Read length not 32-byte aligned");
        return DIError::INVALID;
    }

    u32 dataStart = m_partitionOffset + m_partition.dataWordOffset;
    // TODO use this to check for out of bounds reads
    [[maybe_unused]] u32 dataEnd = dataStart + m_partition.dataWordLength;

    // Find offset of the encrypted block
    u32 blockWordOffset =
        dataStart + wordOffset / (BLOCK_DATA_SIZE >> 2) * (BLOCK_SIZE >> 2);
    u8* writeBuffer = reinterpret_cast<u8*>(out);

    Buffer buffer = Buffer::Lock(this);

    // Decrypt first block separately if it's not aligned to a block boundary
    if (wordOffset % (BLOCK_DATA_SIZE >> 2)) {
        if (DIError err = ReadAndDecryptBlock(buffer, blockWordOffset);
            err != DIError::OK) {
            return err;
        }

        u32 copyOffset = wordOffset % (BLOCK_DATA_SIZE >> 2);
        u32 copyLen = std::min(byteLen, BLOCK_DATA_SIZE - (copyOffset << 2));
        std::memcpy(
            writeBuffer, buffer(BLOCK_HEADER_SIZE + (copyOffset << 2)), copyLen
        );

        writeBuffer += copyLen;
        byteLen -= copyLen;
        blockWordOffset += BLOCK_SIZE >> 2;
    }

    // Read the next full blocks
    while (byteLen >= BLOCK_DATA_SIZE) {
        if (DIError err = ReadAndDecryptBlock(buffer, blockWordOffset);
            err != DIError::OK) {
            return err;
        }

        std::memcpy(writeBuffer, buffer(BLOCK_HEADER_SIZE), BLOCK_DATA_SIZE);

        writeBuffer += BLOCK_DATA_SIZE;
        byteLen -= BLOCK_DATA_SIZE;
        blockWordOffset += BLOCK_SIZE >> 2;
    }

    // Read the last short block
    if (byteLen > 0) {
        if (DIError err = ReadAndDecryptBlock(buffer, blockWordOffset);
            err != DIError::OK) {
            return err;
        }

        std::memcpy(writeBuffer, buffer(BLOCK_HEADER_SIZE), byteLen);
    }

    return DIError::OK;
}

DI::DIError DI::Image::ReadTMD(ES::TMDFixed<512>* out)
{
    if (m_partition.tmdByteLength > sizeof(ES::TMDFixed<512>) ||
        m_partition.tmdByteLength < sizeof(ES::TMDFixed<1>)) {
        PRINT(IOS_EmuDI, ERROR, "TMD size is invalid");
        return DIError::SECURITY;
    }

    if (m_partition.tmdWordOffset == 0) {
        PRINT(IOS_EmuDI, ERROR, "TMD offset is invalid");
        return DIError::SECURITY;
    }

    if (DIError err = UnencryptedRead(
            static_cast<void*>(out),
            m_partitionOffset + m_partition.tmdWordOffset,
            m_partition.tmdByteLength
        );
        err != DIError::OK) {
        PRINT(
            IOS_EmuDI, ERROR, "Failed to read TMD from disc image: %s(%d)",
            Name(err), Int(err)
        );
        return DIError::DRIVE;
    }

    return DIError::OK;
}

DI::DIError DI::Image::OpenPartition(
    u32 wordOffset, ES::TMDFixed<512>* tmd, ES::ESError* esError,
    [[maybe_unused]] const ES::Ticket* ticket,
    [[maybe_unused]] const void* certs, [[maybe_unused]] u32 certsLen
)
{
    if (m_partitionOpened) {
        PRINT(
            IOS_EmuDI, ERROR,
            "Attempt to open a partition when one is already open"
        );
        return DIError::INVALID;
    }

    if (!m_diskId.has_value()) {
        PRINT(
            IOS_EmuDI, ERROR,
            "ReadDiskID must be called before attempting to open a partition"
        );
        return DIError::INVALID;
    }

    m_partitionOffset = wordOffset;

    if (DIError err = UnencryptedReadStruct(&m_partition, wordOffset);
        err != DIError::OK) {
        PRINT(
            IOS_EmuDI, ERROR,
            "Failed to read partition at offset 0x%08X: %s(0x%X)", wordOffset,
            Name(err), Int(err)
        );
        return err;
    }

    // Read TMD from disc image
    if (DIError err = ReadTMD(tmd); err != DIError::OK) {
        return err;
    }

    if (ES::ESError esErr = *esError = Device::EmuES::DIVerify(
            m_partition.ticket.info.titleID, &m_partition.ticket
        );
        esErr != ES::ESError::OK) {
        PRINT(IOS_EmuDI, ERROR, "DIVerify failed: %d", static_cast<int>(esErr));
        return DIError::VERIFY;
    }

    alignas(32) u8 titleKeyBuffer[32];
    std::memcpy(titleKeyBuffer, m_partition.ticket.titleKey, 16);

    // TODO: Get the keys and decrypt a more 'normal' way
    alignas(32) u8 key[16] = {0xeb, 0xe4, 0x2a, 0x22, 0x5e, 0x85, 0x93, 0xe4,
                              0x48, 0xd9, 0xc5, 0x45, 0x73, 0x81, 0xaa, 0xf7};

    u8 iv[16] = {0};
    std::memcpy(iv, &m_partition.ticket.info.titleID, 8);

    int err = AES::s_instance->Decrypt(
        key, iv, titleKeyBuffer, sizeof(titleKeyBuffer), titleKeyBuffer
    );
    assert(err == IOS::IOSError::OK);
    std::memcpy(m_titleKey, titleKeyBuffer, 16);

    m_partitionOpened = true;
    return DIError::OK;
}

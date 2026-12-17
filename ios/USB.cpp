// USB.cpp - USB2 Device I/O
//   Written by mkwcat
//
// SPDX-License-Identifier: GPL-2.0-only

#include "USB.hpp"

#include <DiskManager.hpp>
#include <Log.hpp>
#include <Syscalls.h>
#include <Types.h>
#include <Util.h>

USB* USB::s_instance = nullptr;

/**
 * Initialize the interface. This is a tick function; keep calling until
 * return is USB::USBError::READY or an error.
 * @param[in] index - The index of the USB interface to open.
 * @param[out] queue - The queue to send the response to. Cannot be nullptr.
 * @param[out] req - The request to use in the asynchronous open call.
 * Cannot be nullptr, and must be the same request for all calls.
 * @returns USB::USBError:OK if the chain is still in progress,
 * USB::USBError::READY if the chain is complete, or any other value for an
 * error.
 */
USB::USBError USB::InitChain(
    int index, Queue<IOS::Request*>* queue, IOS::Request* req
) {
    if (!IsOpen()) {
        if (GetOpenError() != IOS::IOSError::NOT_FOUND) {
            PRINT(IOS_USB, ERROR, "Failed to open /dev/usb/ven: %d", m_ven.GetFd());
            return static_cast<USBError>(GetOpenError());
        }

        // Faking asynchronous open because I don't think IOS_OpenAsync works?
        new (&m_ven) IOS::ResourceCtrl<USBv5Ioctl>("/dev/usb/ven", index);
        if (GetOpenError() != IOS::IOSError::OK && GetOpenError() != IOS::IOSError::NOT_FOUND) {
            PRINT(IOS_USB, ERROR, "Failed to open /dev/usb/ven: %d", GetOpenError());
            return static_cast<USBError>(GetOpenError());
        }

        if (GetOpenError() == IOS::IOSError::NOT_FOUND) {
            // Send a fake tick to get the caller to call again
            req->cmd    = IOS::Cmd::REPLY;
            req->result = IOS::IOSError::NOT_FOUND;
            queue->Send(req);
            return USBError::OK;
        }
    }

    if (m_verBuffer == nullptr) {
        // Check USB RM version
        m_verBuffer = (u32*) IOS::Alloc(32);
        s32 ret = m_ven.IoctlAsync(USBv5Ioctl::GetVersion, nullptr, 0, m_verBuffer, 32, queue, req);
        if (ret != IOS::IOSError::OK) {
            PRINT(IOS_USB, ERROR, "Failed to call GetVersion: %d", ret);
            IOS::Free(m_verBuffer);
            m_verBuffer = nullptr;
        }
        return static_cast<USBError>(ret);
    }

    u32 ver = m_verBuffer[0];

    IOS::Free(m_verBuffer);
    m_verBuffer = nullptr;

    if (req->result != IOS::IOSError::OK) {
        PRINT(IOS_USB, ERROR, "GetVersion error: %d", req->result);
        return static_cast<USBError>(req->result);
    }

    if (ver != 0x00050001) {
        PRINT(IOS_USB, ERROR, "Unrecognized USB RM version: 0x%X", ver);
        return USBError::Invalid;
    }

    return USBError::READY;
}

/**
 * Aynchronous call to get the next device change. Sends 'req' to 'queue'
 * when GetDeviceChange responds.
 * @param[out] devices - Output device entries, must have USB::MaxDevices
 * entries, 32-bit aligned, MEM2 virtual = physical address.
 */
bool USB::EnqueueDeviceChange(
    DeviceEntry* devices, Queue<IOS::Request*>* queue, IOS::Request* req
) {
    if (m_reqSent) {
        s32 ret = m_ven.Ioctl(USBv5Ioctl::AttachFinish, nullptr, 0, nullptr, 0);
        if (ret != IOS::IOSError::OK) {
            PRINT(IOS_USB, ERROR, "AttachFinish error: %d", ret);
            return false;
        }
    }

    m_reqSent = false;
    s32 ret   = m_ven.IoctlAsync(
        USBv5Ioctl::GetDeviceChange, nullptr, 0, devices, sizeof(DeviceEntry) * MaxDevices, queue,
        req
    );
    if (ret != IOS::IOSError::OK) {
        PRINT(IOS_USB, ERROR, "GetDeviceChange async error: %d", ret);
        return false;
    }

    m_reqSent = true;
    return true;
}

/**
 * Get USB descriptors for a device.
 */
USB::USBError USB::GetDeviceInfo(
    u32 devId, DeviceInfo* outInfo, u8 alt
) {
    u8* input = (u8*) IOS::Alloc(32);
    WriteU32(input, devId);
    WriteU8(input + 0x8, alt);

    void* tempInfo = IOS::Alloc(sizeof(DeviceInfo));

    s32   ret = m_ven.Ioctl(USBv5Ioctl::GetDeviceInfo, input, 32, tempInfo, sizeof(DeviceInfo));
    std::memcpy(outInfo, tempInfo, sizeof(DeviceInfo));

    IOS::Free(input);
    IOS::Free(tempInfo);
    return static_cast<USBError>(ret);
}

/**
 * Attaches the provided device to the current handle.
 */
USB::USBError USB::Attach(
    u32 devId
) {
    u8* input = (u8*) IOS::Alloc(32);
    WriteU32(input, devId);

    s32 ret = m_ven.Ioctl(USBv5Ioctl::Attach, input, 32, nullptr, 0);

    IOS::Free(input);
    return static_cast<USBError>(ret);
}

/**
 * Suspend or resume a device. Returns Invalid if the new state is the same
 * as the current one.
 */
USB::USBError USB::SuspendResume(
    u32 devId, State state
) {
    u8* input = (u8*) IOS::Alloc(32);
    WriteU32(input, devId);
    WriteU8(input + 0xB, state == State::Resume ? 1 : 0);

    s32 ret = m_ven.Ioctl(USBv5Ioctl::SuspendResume, input, 32, nullptr, 0);

    IOS::Free(input);
    return static_cast<USBError>(ret);
}

/**
 * Cancel ongoing transfer on an endpoint.
 */
USB::USBError USB::CancelEndpoint(
    u32 devId, u8 endpoint
) {
    u8* input = (u8*) IOS::Alloc(32);

    // Cancel all control messages
    WriteU32(input, devId);
    WriteU8(input + 0x8, endpoint);
    s32 ret = m_ven.Ioctl(USBv5Ioctl::CancelEndpoint, input, 32, nullptr, 0);

    IOS::Free(input);
    return static_cast<USBError>(ret);
}

USB::USBError USB::CtrlMsg(
    u32 devId, u8 requestType, u8 request, u16 value, u16 index, u16 length, void* data
) {
    // Must be in a physical = virtual region.
    assert((u32) data >= 0x10000000 && (u32) data < 0x14000000);

    if (!IsAligned(data, 32)) {
        return USBError::Invalid;
    }
    if (length && !data) {
        return USBError::Invalid;
    }
    if (!length && data) {
        return USBError::Invalid;
    }

    Input* msg = (Input*) IOS::Alloc(sizeof(Input));
    msg->fd    = devId;
    msg->ctrl  = {
         .requestType = requestType,
         .request     = request,
         .value       = value,
         .index       = index,
         .length      = length,
         .data        = data,
    };

    s32 ret;
    if ((requestType & CtrlType::Dir_Mask) == CtrlType::Dir_Host2Device) {
        IOS::IVector<2> vec;
        IOS_FlushDCache(data, length);
        vec.in[0].data = msg;
        vec.in[0].size = sizeof(Input);
        vec.in[1].data = data;
        vec.in[1].size = length;
        ret            = m_ven.Ioctlv(USBv5Ioctl::CtrlTransfer, vec);
    } else {
        IOS::IOVector<1, 1> vec;
        IOS_FlushDCache(data, length);
        vec.in[0].data  = msg;
        vec.in[0].size  = sizeof(Input);
        vec.out[0].data = data;
        vec.out[0].size = length;
        ret             = m_ven.Ioctlv(USBv5Ioctl::CtrlTransfer, vec);
    }

    IOS::Free(msg);
    if ((ret - 8) == length) {
        return USBError::OK;
    }

    if (ret >= 0) {
        return USBError::ShortTransfer;
    }

    return static_cast<USBError>(ret);
}

USB::USBError USB::IntrBulkMsg(
    u32 devId, USBv5Ioctl ioctl, u8 endpoint, u16 length, void* data
) {
    // Must be in a physical = virtual region.
    assert((u32) data >= 0x10000000 && (u32) data < 0x14000000);

    if (!IsAligned(data, 32)) {
        return USBError::Invalid;
    }
    if (length && !data) {
        return USBError::Invalid;
    }
    if (!length && data) {
        return USBError::Invalid;
    }

    Input* msg = (Input*) IOS::Alloc(sizeof(Input));
    msg->fd    = devId;

    if (ioctl == USBv5Ioctl::IntrTransfer) {
        msg->intr = {
            .data     = data,
            .length   = length,
            .endpoint = endpoint,
        };
    } else if (ioctl == USBv5Ioctl::BulkTransfer) {
        msg->bulk = {
            .data     = data,
            .length   = length,
            .pad      = {0},
            .endpoint = endpoint,
        };
    } else {
        IOS::Free(msg);
        return USBError::Invalid;
    }

    s32 ret;
    if (endpoint & DirEndpointIn) {
        IOS::IVector<2> vec;
        IOS_FlushDCache(data, length);
        vec.in[0].data = msg;
        vec.in[0].size = sizeof(Input);
        vec.in[1].data = data;
        vec.in[1].size = length;
        ret            = m_ven.Ioctlv(ioctl, vec);
    } else {
        IOS::IOVector<1, 1> vec;
        IOS_FlushDCache(data, length);
        vec.in[0].data  = msg;
        vec.in[0].size  = sizeof(Input);
        vec.out[0].data = data;
        vec.out[0].size = length;
        ret             = m_ven.Ioctlv(ioctl, vec);
    }

    IOS::Free(msg);
    if (ret == length) {
        return USBError::OK;
    }

    if (ret >= 0) {
        return USBError::ShortTransfer;
    }

    return static_cast<USBError>(ret);
}

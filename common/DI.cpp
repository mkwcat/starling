// DI.cpp - Disc Drive Interface
//   Written by mkwcat
//
// SPDX-License-Identifier: GPL-2.0-only

#include "DI.hpp"

#include "DI_IPC.hpp"
#include "Vendor/magic_enum.hpp"

DI::IPC DI::g_ipc;

const char* DI::Name(
    DIError err
) {
    return magic_enum::enum_name(err).data();
}

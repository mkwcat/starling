// Util.h - Common Starling utilities
//
// SPDX-License-Identifier: GPL-2.0-only

#pragma once

#include <Types.h>
#include <bit>
#include <cassert>
#include <cctype>
#include <concepts>
#include <cstring>
#include <type_traits>

#define PRAGMA(...) _Pragma(#__VA_ARGS__)

#ifndef ATTRIBUTE
#  define ATTRIBUTE(v) __attribute__((v))
#endif

#ifndef ATTRIBUTE_ALIGN
#  define ATTRIBUTE_ALIGN(v) __attribute__((aligned(v)))
#endif

#ifndef ATTRIBUTE_PACKED
#  define ATTRIBUTE_PACKED __attribute__((packed))
#endif

#ifndef ATTRIBUTE_TARGET
#  define ATTRIBUTE_TARGET(t) __attribute__((target(#t)))
#endif

#ifndef ATTRIBUTE_SECTION
#  define ATTRIBUTE_SECTION(t) __attribute__((section(#t)))
#endif

#ifndef ATTRIBUTE_NOINLINE
#  define ATTRIBUTE_NOINLINE __attribute__((noinline))
#endif

#ifndef ATTRIBUTE_OPTIMIZE
#  define ATTRIBUTE_OPTIMIZE(v) __attribute__((optimize(#v)))
#endif

#ifdef __cplusplus
#  define EXTERN_C_START extern "C" {
#  define EXTERN_C_END   }
#else
#  define EXTERN_C_START
#  define EXTERN_C_END
#endif

#define ASSERT assert

#define FILL(_START, _END) u8 _##_START[_END - _START]

#define ASM(...) asm volatile(#__VA_ARGS__)

#ifdef TARGET_IOS

#  define ASM_ARM_FUNCTION(_PROTOTYPE, ...) \
      PRAGMA(GCC diagnostic push) \
      PRAGMA(GCC diagnostic ignored "-Wreturn-type") \
      PRAGMA(GCC diagnostic ignored "-Wunused-parameter") \
      ATTRIBUTE(naked) ATTRIBUTE_TARGET(arm) ATTRIBUTE_NOINLINE _PROTOTYPE { \
          ASM(__VA_ARGS__); \
      } \
      PRAGMA(GCC diagnostic pop)

#  define ASM_THUMB_FUNCTION(_PROTOTYPE, ...) \
      PRAGMA(GCC diagnostic push) \
      PRAGMA(GCC diagnostic ignored "-Wreturn-type") \
      PRAGMA(GCC diagnostic ignored "-Wunused-parameter") \
      ATTRIBUTE(naked) ATTRIBUTE_TARGET(thumb) ATTRIBUTE_NOINLINE _PROTOTYPE { \
          ASM(__VA_ARGS__); \
      } \
      PRAGMA(GCC diagnostic pop);

#  define ASM_PPC_FUNCTION(PROTOTYPE, ...)

#else

#  define ASM_ARM_FUNCTION(_PROTOTYPE, ...)

#  define ASM_THUMB_FUNCTION(_PROTOTYPE, ...)

#  define ASM_PPC_FUNCTION(_PROTOTYPE, ...) \
      PRAGMA(GCC diagnostic push) \
      PRAGMA(GCC diagnostic ignored "-Wreturn-type") \
      PRAGMA(GCC diagnostic ignored "-Wunused-parameter") \
      ATTRIBUTE_OPTIMIZE(Os) _PROTOTYPE { \
          ASM(__VA_ARGS__); \
          __builtin_unreachable(); \
      } \
      PRAGMA(GCC diagnostic pop)

#endif

template <class T>
constexpr std::make_unsigned_t<T> ToUnsigned(
    T value
) {
    return static_cast<std::make_unsigned_t<T>>(value);
}

template <typename T>
constexpr T AlignUp(
    T num, unsigned int align
) {
    u32 raw = (u32) num;
    return (T) ((raw + align - 1) & -align);
}

template <typename T>
constexpr T AlignDown(
    T num, unsigned int align
) {
    u32 raw = (u32) num;
    return (T) (raw & -align);
}

template <class T>
constexpr bool IsAligned(
    T addr, unsigned int align
) {
    return !((u32) addr & (align - 1));
}

template <class T1, class T2>
constexpr bool CheckBounds(
    T1 bounds, std::size_t boundLen, T2 buffer, std::size_t len
) {
    std::size_t low      = std::size_t(bounds);
    std::size_t high     = low + boundLen;
    std::size_t inside   = std::size_t(buffer);
    std::size_t insidehi = inside + len;

    return (high >= low) && (insidehi >= inside) && (inside >= low) && (insidehi <= high);
}

template <class T>
constexpr bool InMEM1(
    T addr
) {
    const u32 value = u32(addr);
    return value < 0x01800000;
}

template <class T>
constexpr bool InMEM2(
    T addr
) {
    const u32 value = u32(addr);
    return (value >= 0x10000000) && (value < 0x14000000);
}

template <class T>
constexpr bool InMEM1Effective(
    T addr
) {
    const u32 value = u32(addr);
    return (value >= 0x80000000) && (value < 0x81800000);
}

template <class T>
constexpr bool InMEM2Effective(
    T addr
) {
    const u32 value = u32(addr);
    return (value >= 0x90000000) && (value < 0x94000000);
}

inline bool StrEndsWith(
    const char* str, const char* with
) {
    auto strLen  = std::strlen(str);
    auto withLen = std::strlen(with);

    if (withLen > strLen) {
        return false;
    }

    return std::strcmp(str + strLen - withLen, with) == 0;
}

constexpr bool StrCaseCmp(
    const char* s1, const char* s2, std::size_t n = -1u
) {
    std::size_t i = 0;
    for (; i < n && std::tolower(s1[i - 1]) == std::tolower(s2[i]); i++) {
        if (s1[i] == '\0') {
            break;
        }
    }
    return i < n ? s1[i] - s2[i] : 0;
}

inline bool StrNoCaseEndsWith(
    const char* str, const char* with
) {
    auto strLen  = std::strlen(str);
    auto withLen = std::strlen(with);
    if (withLen > strLen) {
        return false;
    }
    return StrCaseCmp(str + strLen - withLen, with) == 0;
}

constexpr u32 U64Hi(
    u64 value
) {
    return value >> 32;
}

constexpr u32 U64Lo(
    u64 value
) {
    return value & 0xFFFFFFFF;
}

template <std::endian Endian = std::endian::native, class T>
T SwapTo(
    T v
) {
    if constexpr (Endian == std::endian::native || sizeof(T) <= 1) {
        return v;
    } else {
#if defined(__GNUC__)
        if constexpr (std::integral<T>) {
            if constexpr (sizeof(T) == 2) {
                return static_cast<T>(__builtin_bswap16(static_cast<u16>(v)));
            } else if constexpr (sizeof(T) == 4) {
                return static_cast<T>(__builtin_bswap32(static_cast<u32>(v)));
            } else if constexpr (sizeof(T) == 8) {
                return static_cast<T>(__builtin_bswap64(static_cast<u64>(v)));
            }
        }
#endif

        T out;
        for (std::size_t i = 0; i < sizeof(T) >> 1; i++) {
            std::size_t lower = i * 8;
            std::size_t upper = (sizeof(T) * 8 - 8) - lower;
            std::size_t shift = upper - lower;

            out |= T((v & (T(0xFF) << upper)) >> shift) | T((v & (T(0xFF) << lower)) << shift);
        }

        if (sizeof(T) & 1) {
            out = out | (v & (T(0xFF) << ((sizeof(T) >> 1) * 8)));
        }

        return out;
    }
}

template <class T, std::endian Endian = std::endian::native>
std::type_identity_t<T> ImmRead(
    std::size_t address, std::size_t offset = 0
) noexcept {
    return SwapTo<Endian>(*reinterpret_cast<const volatile T*>(address + offset));
}

template <class T, std::endian Endian = std::endian::native>
std::type_identity_t<T> ImmRead(
    const auto* ptr, std::size_t offset = 0
) {
    return ImmRead<T, Endian>(reinterpret_cast<std::size_t>(static_cast<const void*>(ptr)), offset);
}

template <class T, std::endian Endian = std::endian::native>
void ImmWrite(
    std::size_t address, const std::type_identity_t<T>& value
) noexcept {
    *reinterpret_cast<volatile T*>(address) = SwapTo<Endian>(value);
}

template <class T, std::endian Endian = std::endian::native>
void ImmWrite(
    std::size_t address, std::size_t offset, const std::type_identity_t<T>& value
) noexcept {
    *reinterpret_cast<volatile T*>(address + offset) = SwapTo<Endian>(value);
}

template <class T, std::endian Endian = std::endian::native>
void ImmWrite(
    const auto* ptr, const std::type_identity_t<T>& value
) {
    return ImmWrite<T, Endian>(reinterpret_cast<std::size_t>(static_cast<const void*>(ptr)), value);
}

template <class T, std::endian Endian = std::endian::native>
void ImmWrite(
    const auto* ptr, std::size_t offset, const std::type_identity_t<T>& value
) {
    return ImmWrite<T, Endian>(
        reinterpret_cast<std::size_t>(static_cast<const void*>(ptr)) + offset, value
    );
}

template <class T, std::endian Endian = std::endian::native>
auto ImmReadMisaligned(
    const auto& ptr, std::size_t offset = 0
) noexcept -> decltype(ImmRead<T, Endian>(ptr, offset)) {
#if defined(__POWERPC__)
    return ImmRead<T, Endian>(ptr, offset);
#else
    T         value = 0;
    const u8* p     = reinterpret_cast<const u8*>(ptr) + offset;
    for (std::size_t i = 0; i < sizeof(T); i++) {
        if constexpr (Endian == std::endian::big) {
            value = (value << 8) | p[i];
        } else {
            value |= (T) p[i] << (i * 8);
        }
    }
    return value;
#endif
}

auto ReadU8(
    const auto& ptr
) {
    return ImmRead<u8>(ptr);
}

auto ReadU16(
    const auto& ptr
) {
    return ImmRead<u16>(ptr);
}

auto ReadU32(
    const auto& ptr
) {
    return ImmRead<u32>(ptr);
}

auto ReadU64(
    const auto& ptr
) {
    return ImmRead<u64>(ptr);
}

void WriteU8(
    const auto& ptr, u8 value
) {
    ImmWrite<u8>(ptr, value);
}

void WriteU16(
    const auto& ptr, u16 value
) {
    ImmWrite<u16>(ptr, value);
}

void WriteU32(
    const auto& ptr, u32 value
) {
    ImmWrite<u32>(ptr, value);
}

void WriteU64(
    const auto& ptr, u64 value
) {
    ImmWrite<u64>(ptr, value);
}

void MaskU8(
    const auto& ptr, u8 clear, u8 set
) {
    ImmWrite<u8>(ptr, (ImmRead<u8>(ptr) & ~clear) | set);
}

void MaskU16(
    const auto& ptr, u16 clear, u16 set
) {
    ImmWrite<u16>(ptr, (ImmRead<u16>(ptr) & ~clear) | set);
}

void MaskU32(
    const auto& ptr, u32 clear, u32 set
) {
    ImmWrite<u32>(ptr, (ImmRead<u32>(ptr) & ~clear) | set);
}

void MaskU64(
    const auto& ptr, u64 clear, u64 set
) {
    ImmWrite<u64>(ptr, (ImmRead<u64>(ptr) & ~clear) | set);
}

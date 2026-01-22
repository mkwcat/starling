#pragma once

#include <Types.h>

#ifdef TARGET_PPC

#  if __has_builtin(__builtin_dcbst)
#    define __dcbst(_ADDR)                                                     \
        __builtin_dcbst(reinterpret_cast<const void* const>(_ADDR))
#  else
#    define __dcbst(_ADDR)                                                     \
        asm("dcbst %y0" ::"Z"(*reinterpret_cast<const u8*>(_ADDR)))
#  endif

#  if __has_builtin(__builtin_dcbf)
#    define __dcbf(_ADDR) __builtin_dcbf(reinterpret_cast<const void*>(_ADDR))
#  else
#    define __dcbf(_ADDR)                                                      \
        asm("dcbf %y0" ::"Z"(*reinterpret_cast<const u8*>(_ADDR)))
#  endif

#  if __has_builtin(__builtin_dcbi)
#    define __dcbi(_ADDR)                                                      \
        __builtin_dcbi(reinterpret_cast<const void* const>(_ADDR))
#  else
#    define __dcbi(_ADDR)                                                      \
        asm("dcbi %y0" ::"Z"(*reinterpret_cast<const u8*>(_ADDR)))
#  endif

#  if __has_builtin(__builtin_dcbz)
#    define __dcbz(_ADDR)                                                      \
        __builtin_dcbz(reinterpret_cast<const void* const>(_ADDR))
#  else
#    define __dcbz(_ADDR)                                                      \
        asm("dcbz %y0" ::"Z"(*reinterpret_cast<const u8*>(_ADDR)))
#  endif

#  if __has_builtin(__builtin_icbi)
#    define __icbi(_ADDR)                                                      \
        __builtin_icbi(reinterpret_cast<const void* const>(_ADDR))
#  else
#    define __icbi(_ADDR)                                                      \
        asm("icbi %y0" ::"Z"(*reinterpret_cast<const u8*>(_ADDR)))
#  endif

#endif

namespace CPUCache
{

void DCStore(const void* start, u32 size);

template <typename T>
void DCStore(const T& val)
{
    DCStore(&val, sizeof(T));
}

void DCFlush(const void* start, u32 size);

template <typename T>
void DCFlush(const T& val)
{
    DCFlush(&val, sizeof(T));
}

void DCInvalidate(void* start, u32 size);

template <typename T>
void DCInvalidate(T& val)
{
    DCInvalidate(&val, sizeof(T));
}

#ifdef TARGET_PPC

void ICInvalidate(void* start, u32 size);

void FlushEntireCache(bool interrupts);

#endif

} // namespace CPUCache

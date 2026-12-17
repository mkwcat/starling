// LibCsetjmp.cpp
//   Written by mkwcat

#include <Util.h>
#include <csetjmp>

ASM_PPC_FUNCTION(
    int setjmp(std::jmp_buf env),
    // clang-format off
    stw     %r1, 0 * 4(%r3);
    stmw    %r14, 1 * 4(%r3);
    mflr    %r0;
    stw     %r0, 19 * 4(%r3);
    mfcr    %r0;
    stw     %r0, 20 * 4(%r3);
    stfd    %f14, 22 * 4(%r3);
    stfd    %f15, 24 * 4(%r3);
    stfd    %f16, 26 * 4(%r3);
    stfd    %f17, 28 * 4(%r3);
    stfd    %f18, 30 * 4(%r3);
    stfd    %f19, 32 * 4(%r3);
    stfd    %f20, 34 * 4(%r3);
    stfd    %f21, 36 * 4(%r3);
    stfd    %f22, 38 * 4(%r3);
    stfd    %f23, 40 * 4(%r3);
    stfd    %f24, 42 * 4(%r3);
    stfd    %f25, 44 * 4(%r3);
    stfd    %f26, 46 * 4(%r3);
    stfd    %f27, 48 * 4(%r3);
    stfd    %f28, 50 * 4(%r3);
    stfd    %f29, 52 * 4(%r3);
    stfd    %f30, 54 * 4(%r3);
    stfd    %f31, 56 * 4(%r3);
    li      %r3, 0;
    blr;
    // clang-format on
);

ASM_PPC_FUNCTION(
    void std::longjmp(std::jmp_buf env, int val),
    // clang-format off
    lwz     %r1, 0 * 4(%r3);
    lmw     %r14, 1 * 4(%r3);
    lwz     %r0, 19 * 4(%r3);
    mtlr    %r0;
    lwz     %r0, 20 * 4(%r3);
    mtcr    %r0;
    lfd     %f14, 22 * 4(%r3);
    lfd     %f15, 24 * 4(%r3);
    lfd     %f16, 26 * 4(%r3);
    lfd     %f17, 28 * 4(%r3);
    lfd     %f18, 30 * 4(%r3);
    lfd     %f19, 32 * 4(%r3);
    lfd     %f20, 34 * 4(%r3);
    lfd     %f21, 36 * 4(%r3);
    lfd     %f22, 38 * 4(%r3);
    lfd     %f23, 40 * 4(%r3);
    lfd     %f24, 42 * 4(%r3);
    lfd     %f25, 44 * 4(%r3);
    lfd     %f26, 46 * 4(%r3);
    lfd     %f27, 48 * 4(%r3);
    lfd     %f28, 50 * 4(%r3);
    lfd     %f29, 52 * 4(%r3);
    lfd     %f30, 54 * 4(%r3);
    lfd     %f31, 56 * 4(%r3);
    mr      %r3, %r4;
    blr;
    // clang-format on
);

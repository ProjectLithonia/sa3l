#include <stdlib.h> // abs()
#include <string.h>

#include "global.h"
#include "core.h"
#include "trig.h"
#include "flags.h"

/* TODO: Rename this module to something background-related */
#include "bg_triangles.h"

#ifndef NON_MATCHING
#define CODEGEN_BARRIER asm("")
#else
/* No asm block needed, better for optimization */
#define CODEGEN_BARRIER
#endif

#define HBLANK_ROW_ADVANCE(cur, offset) (int_vcount *)(((u8 *)(cur)) + (offset))

#if 0 // SA1
#elif 0 // SA2
const u16 kHBlankFxPerZoneWords[] = {
    // ZONE_LOOP_VAR 1
    0x0001,
    0x0001,
    0x2430,
    0x0000,

    // ZONE_LOOP_VAR 2
    0x0004,
    0x0024,
    0x0300,
    0x0080,

    // ZONE_LOOP_VAR 3
    0x0200,
    0x0098,
    0x2430,
    0x0000,

    // ZONE_LOOP_VAR 4
    0x0004,
    0x0024,
    0x0300,
    0x0080,

    // ZONE_LOOP_VAR 5
    0x0200,
    0x0098,
    0x2430,
    0x0000,

    // ZONE_LOOP_VAR 6
    0x0004,
    0x0024,
    0x0300,
    0x0080,

    // ZONE_LOOP_VAR 7
    0x0200,
    0x0098,
    0x2430,
    0x0000,

    // ZONE_LOOP_VAR Extra
    0x0004,
    0x0024,
    0x0300,
    0x0080,

    // Dummies?
    0x0200,
    0x0098,
};
#else // SA3
#endif

typedef struct {
    s16 x;
    s16 y;
} HBlankFxPoint;

#ifndef NON_MATCHING
// TODO: Fake-match
void HBlankFx_ScaleBgVertically(u32 bg_in, u32 srcRowTopIn, u32 srcRowBottomIn, u32 topYIn, u32 bottomYIn, s32 qScaleIn, u32 srcRowPivotIn, u32 pivotYIn, u32 scrollXIn)
{
    volatile u32 bg;
    volatile u32 srcRowBottom;
    volatile u32 bottomY;
    volatile u32 srcRowPivot;
    volatile u32 scrollX;
    volatile s32 dir;
    volatile s32 step;
    volatile s32 bg4;
    volatile s32 qScaleAbsShl16;
    volatile s32 dir24;
    volatile s32 end40;
    register u32 r_a0 asm("r0") = bg_in;
    register u32 r_a1 asm("r1") = srcRowTopIn;
    register u32 r_a2 asm("r2") = srcRowBottomIn;
    register u32 r_a3 asm("r3") = topYIn;
    register u32 srcRowTop asm("ip");
    register u32 topY asm("sl");
    register s32 qScaleLow16 asm("r5");
    register u32 pivotY asm("r6");
    register s32 qScale asm("r2");
    register u16 *cursor asm("r4");
    register u16 val asm("r5");
    register s32 rem asm("r6");
    register s32 r_dx1 asm("r4");
    register s32 r_u5 asm("r7");
    register s32 r_dx2 asm("r8");
    register s32 r_prod1 asm("r0");
    register s32 r_cmp asm("r2");

    (void)bottomYIn;
    (void)qScaleIn;
    (void)srcRowPivotIn;
    (void)pivotYIn;
    (void)scrollXIn;
    asm("" : "=m"(step), "=m"(bg4), "=m"(qScaleAbsShl16), "=m"(dir24), "=m"(end40));
    asm("ldr r4, [sp, #76]\n\t"
        "ldr r5, [sp, #80]\n\t"
        "mov r9, r5\n\t"
        "ldr r5, [sp, #84]\n\t"
        "ldr r6, [sp, #88]\n\t"
        "ldr r7, [sp, #92]\n\t"
        "mov r8, r7\n\t"
        "lsl r0, r0, #24\n\t"
        "lsr r0, r0, #24\n\t"
        "str r0, %0\n\t"
        "lsl r1, r1, #16\n\t"
        "lsr r1, r1, #16\n\t"
        "mov ip, r1\n\t"
        "lsl r2, r2, #16\n\t"
        "lsr r2, r2, #16\n\t"
        "str r2, %1\n\t"
        "lsl r3, r3, #24\n\t"
        "lsr r3, r3, #24\n\t"
        "mov sl, r3\n\t"
        "lsl r4, r4, #24\n\t"
        "lsr r4, r4, #24\n\t"
        "str r4, %2\n\t"
        "mov r0, r9\n\t"
        "lsl r0, r0, #16\n\t"
        "lsl r5, r5, #16\n\t"
        "lsr r5, r5, #16\n\t"
        "str r5, %3\n\t"
        "lsl r6, r6, #24\n\t"
        "lsr r6, r6, #24\n\t"
        "mov r1, r8\n\t"
        "lsl r1, r1, #16\n\t"
        "lsr r1, r1, #16\n\t"
        "str r1, %4\n\t"
        "mov r2, #1\n\t"
        "str r2, %5\n\t"
        "lsr r5, r0, #16\n\t"
        "asr r2, r0, #16"
        : "=m"(bg), "=m"(srcRowBottom), "=m"(bottomY), "=m"(srcRowPivot), "=m"(scrollX), "=m"(dir)
        : "r"(r_a0), "r"(r_a1), "r"(r_a2), "r"(r_a3)
        : "r4", "r5", "r6", "r7", "r8", "r9", "r10", "r12");
    asm("" : "=r"(srcRowTop), "=r"(topY), "=r"(qScaleLow16), "=r"(pivotY), "=r"(qScale));
    if (qScale != 0) {
        register s32 c256 asm("r0") = 256;
        if (qScale != c256)
            goto body;
    }
    gCoreFlags &= ~SYS_FLAG_HBLANK_BUFFER_COPY;
    return;
body:

    asm("ldr r3, %3\n\t"
        "mov r4, ip\n\t"
        "sub r0, r3, r4\n\t"
        "lsl r0, r0, #16\n\t"
        "lsr r1, r0, #16\n\t"
        "ldr r7, %4\n\t"
        "sub r0, r7, r3\n\t"
        "lsl r0, r0, #16\n\t"
        "lsr r3, r0, #16\n\t"
        "cmp r2, #0\n\t"
        "bge 1f\n\t"
        "mov r0, #255\n\t"
        "str r0, %5\n\t"
        "neg r0, r2\n\t"
        "lsl r0, r0, #16\n\t"
        "lsr r5, r0, #16\n\t"
        "ldr r2, %3\n\t"
        "add r0, r2, r1\n\t"
        "lsl r0, r0, #16\n\t"
        "lsr r0, r0, #16\n\t"
        "str r0, %4\n\t"
        "sub r0, r2, r3\n\t"
        "lsl r0, r0, #16\n\t"
        "lsr r0, r0, #16\n\t"
        "mov ip, r0\n\t"
        "eor r1, r3\n\t"
        "lsl r1, r1, #16\n\t"
        "lsr r0, r1, #16\n\t"
        "eor r3, r0\n\t"
        "lsl r0, r3, #16\n\t"
        "eor r0, r1\n\t"
        "lsr r1, r0, #16\n"
        "1:\n\t"
        "lsl r0, r1, #16\n\t"
        "asr r4, r0, #16\n\t"
        "lsl r1, r5, #16\n\t"
        "asr r7, r1, #16\n\t"
        "add r0, r4, #0\n\t"
        "mul r0, r7\n\t"
        "asr r0, r0, #8\n\t"
        "mov r5, sl\n\t"
        "sub r2, r6, r5\n\t"
        "str r1, %0\n\t"
        "lsl r3, r3, #16\n\t"
        "mov r8, r3"
        : "=m"(qScaleAbsShl16), "=r"(r_dx1), "=r"(r_u5)
        : "m"(srcRowPivot), "m"(srcRowBottom), "m"(dir), "r"(srcRowTop), "r"(topY), "r"(qScaleLow16), "r"(qScale)
        : "r0", "r1", "r2", "r3", "r5", "r8", "r12");
    asm("" : "=r"(r_dx2), "=r"(r_prod1), "=r"(r_cmp));
    asm("ldr r1, %3\n\t"
        "sub r1, r1, r6\n\t"
        "str r1, %0\n\t"
        "ldr r3, %4\n\t"
        "lsl r3, r3, #2\n\t"
        "str r3, %1\n\t"
        "ldr r5, %5\n\t"
        "lsl r5, r5, #24\n\t"
        "str r5, %2"
        : "=m"(end40), "=m"(bg4), "=m"(dir24)
        : "m"(bottomY), "m"(bg), "m"(dir), "r"(pivotY), "r"(r_prod1), "r"(r_cmp)
        : "r1", "r3", "r5");

    {
        register s32 r_dy8 asm("r6");
        s32 r_u5_b;
        register s32 r_divRes asm("r2");

        asm volatile("cmp %0, %1\n\t"
                     "bge 1f\n\t"
                     "mov r3, sl\n\t"
                     "lsl r0, r7, #8\n\t"
                     "mul r0, r4\n\t"
                     "lsl r0, r0, #8\n\t"
                     "asr r0, r0, #24\n\t"
                     "sub r0, r6, r0\n\t"
                     "lsl r0, r0, #24\n\t"
                     "lsr r0, r0, #24\n\t"
                     "mov sl, r0\n\t"
                     "lsl r1, r3, #2\n\t"
                     "ldr r7, =gHBlankScrollFront\n\t"
                     "ldr r0, [r7, #0]\n\t"
                     "add r4, r0, r1\n\t"
                     "mov r0, ip\n\t"
                     "sub r5, r0, r3\n\t"
                     "ldr r1, =0x000001FF\n\t"
                     "add r0, r1, #0\n\t"
                     "and r5, r0\n\t"
                     "cmp r3, sl\n\t"
                     "bcs 1f\n"
                     "0:\n\t"
                     "mov r2, sp\n\t"
                     "ldrh r2, [r2, #16]\n\t"
                     "strh r2, [r4, #0]\n\t"
                     "add r4, #2\n\t"
                     "add r0, r5, #0\n\t"
                     "sub r1, r0, #1\n\t"
                     "lsl r1, r1, #16\n\t"
                     "lsr r5, r1, #16\n\t"
                     "strh r0, [r4, #0]\n\t"
                     "add r4, #2\n\t"
                     "add r0, r3, #1\n\t"
                     "lsl r0, r0, #24\n\t"
                     "lsr r3, r0, #24\n\t"
                     "cmp r3, sl\n\t"
                     "bcc 0b\n"
                     "1:\n\t"
                     "mov r3, r8\n\t"
                     "asr r2, r3, #16\n\t"
                     "ldr r4, [sp, #32]\n\t"
                     "asr r1, r4, #16\n\t"
                     "add r0, r2, #0\n\t"
                     "mul r0, r1\n\t"
                     "asr r0, r0, #8\n\t"
                     "mov r5, sl\n\t"
                     "sub r5, r6, r5\n\t"
                     "mov r8, r5\n\t"
                     "mov r7, sl\n\t"
                     "lsl r7, r7, #2\n\t"
                     "mov r9, r7\n\t"
                     "ldr r3, [sp, #40]\n\t"
                     "cmp r0, r3\n\t"
                     "bge 2f\n\t"
                     "ldr r7, [sp, #8]\n\t"
                     "lsl r0, r1, #8\n\t"
                     "mul r0, r2\n\t"
                     "lsl r0, r0, #8\n\t"
                     "asr r0, r0, #24\n\t"
                     "add r0, r6, r0\n\t"
                     "lsl r0, r0, #24\n\t"
                     "lsr r0, r0, #24\n\t"
                     "str r0, [sp, #8]\n\t"
                     "add r3, r0, #0\n\t"
                     "lsl r1, r0, #2\n\t"
                     "ldr r4, =gHBlankScrollFront\n\t"
                     "ldr r0, [r4, #0]\n\t"
                     "add r4, r0, r1\n\t"
                     "ldr r0, [sp, #4]\n\t"
                     "sub r5, r0, r3\n\t"
                     "ldr r1, =0x000001FF\n\t"
                     "add r0, r1, #0\n\t"
                     "and r5, r0\n\t"
                     "cmp r3, r7\n\t"
                     "bcs 2f\n"
                     "3:\n\t"
                     "mov r2, sp\n\t"
                     "ldrh r2, [r2, #16]\n\t"
                     "strh r2, [r4, #0]\n\t"
                     "add r4, #2\n\t"
                     "add r0, r5, #0\n\t"
                     "sub r1, r0, #1\n\t"
                     "lsl r1, r1, #16\n\t"
                     "lsr r5, r1, #16\n\t"
                     "strh r0, [r4, #0]\n\t"
                     "add r4, #2\n\t"
                     "add r0, r3, #1\n\t"
                     "lsl r0, r0, #24\n\t"
                     "lsr r3, r0, #24\n\t"
                     "cmp r3, r7\n\t"
                     "bcc 3b\n"
                     "2:\n\t"
                     "ldr r3, =gCoreFlags\n\t"
                     "ldr r0, [r3, #0]\n\t"
                     "mov r1, #4\n\t"
                     "orr r0, r1\n\t"
                     "str r0, [r3, #0]\n\t"
                     "ldr r4, [sp, #28]\n\t"
                     "ldr r5, =0x04000010\n\t"
                     "add r0, r4, r5\n\t"
                     "ldr r7, =gHBlankDmaDest\n\t"
                     "str r0, [r7, #0]\n\t"
                     "ldr r0, =gHBlankDmaBytes\n\t"
                     "strb r1, [r0, #0]\n\t"
                     "ldr r1, =gHBlankScrollFront\n\t"
                     "ldr r0, [r1, #0]\n\t"
                     "mov r2, r9\n\t"
                     "add r4, r0, r2\n\t"
                     "mov r3, r8\n\t"
                     "lsl r6, r3, #8"
                     :
                     : "r"(r_prod1), "r"(r_cmp), "r"(r_dx1), "r"(r_u5), "r"(r_dx2)
                     : "r3", "r4", "r5", "r6", "r7", "r8", "r9", "r10", "r12", "memory");
        {
            register s32 r_dy asm("r3");
            asm("" : "=r"(cursor), "=r"(r_dy8), "=r"(r_dy));
            asm volatile("lsl r0, r3, #16\n\t"
                         "ldr r5, [sp, #32]\n\t"
                         "asr r1, r5, #16\n\t"
                         "bl __divsi3\n\t"
                         "asr r2, r0, #8"
                         : "=r"(r_divRes)
                         : "r"(r_dy)
                         : "r0", "r1", "r3", "r5", "r12");
        }

        {
            register s32 r_xBase asm("r0");
            asm volatile("ldr r7, [sp, #36]\n\t"
                         "asr r1, r7, #24\n\t"
                         "mov r0, #1\n\t"
                         "neg r0, r0\n\t"
                         "cmp r1, r0\n\t"
                         "beq 4f\n\t"
                         "ldr r1, [sp, #12]\n\t"
                         "sub r0, r1, r2\n\t"
                         "b 5f\n\t"
                         ".align 2, 0\n\t"
                         ".ltorg\n"
                         "4:\n\t"
                         "ldr r1, [sp, #12]\n\t"
                         "add r0, r1, r2\n"
                         "5:\n\t"
                         "mov r3, sl\n\t"
                         "sub r5, r0, r3\n\t"
                         "ldr r7, =0x000001FF\n\t"
                         "add r0, r7, #0\n\t"
                         "and r5, r0"
                         : "=r"(val), "=r"(r_xBase)
                         : "r"(r_divRes), "r"(topY)
                         : "r1", "r3", "r7");
            r_u5_b = (s16)(qScaleAbsShl16 >> 16);
            {
                register s32 r_rem_s asm("r1");
                asm volatile("add r0, r2, #0\n\t"
                             "mul r0, r7\n\t"
                             "sub r0, r6, r0\n\t"
                             "lsl r0, r0, #16\n\t"
                             "lsr r6, r0, #16\n\t"
                             "asr r1, r0, #16\n\t"
                             "cmp r1, #0\n\t"
                             "beq 6f\n\t"
                             "ldr r2, [sp, #36]\n\t"
                             "asr r0, r2, #24\n\t"
                             "sub r0, r5, r0\n\t"
                             "lsl r0, r0, #16\n\t"
                             "lsr r5, r0, #16\n\t"
                             "sub r0, r7, r1\n\t"
                             "lsl r0, r0, #16\n\t"
                             "lsr r6, r0, #16\n"
                             "6:"
                             : "=r"(val), "=r"(rem), "=r"(r_rem_s)
                             : "0"(val), "1"(r_dy8), "r"(r_divRes), "r"(r_u5_b)
                             : "r0", "r2");
            }
        }

        asm volatile("mov r3, #128\n\t"
                     "lsl r3, r3, #1\n\t"
                     "mov r8, r3\n\t"
                     "cmp r7, r8\n\t"
                     "ble 9f\n\t"
                     "mov r3, sl\n\t"
                     "ldr r0, [sp, #8]\n\t"
                     "cmp r3, r0\n\t"
                     "bcc 13f\n\t"
                     "b 15f\n"
                     "13:\n\t"
                     "ldr r1, [sp, #32]\n\t"
                     "mov sl, r1\n\t"
                     "mov r9, r7\n\t"
                     "ldr r2, =0x000001FF\n\t"
                     "mov ip, r2\n"
                     "6:\n\t"
                     "mov r7, sp\n\t"
                     "ldrh r7, [r7, #16]\n\t"
                     "strh r7, [r4, #0]\n\t"
                     "add r4, #2\n\t"
                     "strh r5, [r4, #0]\n\t"
                     "add r4, #2\n\t"
                     "sub r0, r5, #1\n\t"
                     "lsl r0, r0, #16\n\t"
                     "lsr r5, r0, #16\n\t"
                     "lsl r0, r6, #16\n\t"
                     "asr r0, r0, #16\n\t"
                     "mov r1, #128\n\t"
                     "lsl r1, r1, #1\n\t"
                     "add r0, r0, r1\n\t"
                     "lsl r0, r0, #16\n\t"
                     "lsr r6, r0, #16\n\t"
                     "lsl r2, r6, #16\n\t"
                     "asr r0, r2, #16\n\t"
                     "mov r7, sl\n\t"
                     "add r3, #1\n\t"
                     "mov r8, r3\n\t"
                     "cmp r0, r9\n\t"
                     "ble 7f\n\t"
                     "ldr r0, [sp, #36]\n\t"
                     "asr r3, r0, #24\n"
                     "8:\n\t"
                     "add r0, r5, r3\n\t"
                     "lsl r0, r0, #16\n\t"
                     "lsr r5, r0, #16\n\t"
                     "asr r0, r2, #16\n\t"
                     "asr r1, r7, #16\n\t"
                     "sub r0, r0, r1\n\t"
                     "lsl r0, r0, #16\n\t"
                     "lsr r6, r0, #16\n\t"
                     "lsl r2, r6, #16\n\t"
                     "asr r0, r2, #16\n\t"
                     "cmp r0, r1\n\t"
                     "bgt 8b\n"
                     "7:\n\t"
                     "mov r1, ip\n\t"
                     "and r5, r1\n\t"
                     "mov r2, r8\n\t"
                     "lsl r0, r2, #24\n\t"
                     "lsr r3, r0, #24\n\t"
                     "ldr r7, [sp, #8]\n\t"
                     "cmp r3, r7\n\t"
                     "bcc 6b\n\t"
                     "b 15f\n\t"
                     ".align 2, 0\n\t"
                     ".ltorg\n"
                     "9:\n\t"
                     "mov r0, #128\n\t"
                     "lsl r0, r0, #9\n\t"
                     "add r1, r7, #0\n\t"
                     "bl __udivsi3\n\t"
                     "lsr r0, r0, #8\n\t"
                     "mov r1, #255\n\t"
                     "and r0, r1\n\t"
                     "add r1, r0, #0\n\t"
                     "mul r1, r7\n\t"
                     "mov r2, r8\n\t"
                     "sub r1, r2, r1\n\t"
                     "lsl r1, r1, #16\n\t"
                     "lsr r2, r1, #16\n\t"
                     "sub r0, #1\n\t"
                     "lsl r0, r0, #16\n\t"
                     "lsr r0, r0, #16\n\t"
                     "mov r9, r0\n\t"
                     "ldr r3, [sp, #36]\n\t"
                     "asr r1, r3, #24\n\t"
                     "mov r0, #1\n\t"
                     "neg r0, r0\n\t"
                     "cmp r1, r0\n\t"
                     "bne 14f\n\t"
                     "mov r1, r9\n\t"
                     "lsl r0, r1, #16\n\t"
                     "mov r3, #128\n\t"
                     "lsl r3, r3, #10\n\t"
                     "add r0, r0, r3\n\t"
                     "neg r0, r0\n\t"
                     "lsr r0, r0, #16\n\t"
                     "mov r9, r0\n"
                     "14:\n\t"
                     "mov r3, sl\n\t"
                     "ldr r0, [sp, #8]\n\t"
                     "cmp r3, r0\n\t"
                     "bcs 15f\n\t"
                     "lsl r0, r2, #16\n\t"
                     "asr r0, r0, #16\n\t"
                     "str r0, [sp, #24]\n\t"
                     "ldr r1, [sp, #32]\n\t"
                     "mov ip, r1\n\t"
                     "mov sl, r7\n"
                     "10:\n\t"
                     "mov r2, sp\n\t"
                     "ldrh r2, [r2, #16]\n\t"
                     "strh r2, [r4, #0]\n\t"
                     "add r4, #2\n\t"
                     "strh r5, [r4, #0]\n\t"
                     "add r4, #2\n\t"
                     "mov r7, r9\n\t"
                     "add r0, r5, r7\n\t"
                     "lsl r0, r0, #16\n\t"
                     "lsr r5, r0, #16\n\t"
                     "lsl r0, r6, #16\n\t"
                     "asr r0, r0, #16\n\t"
                     "ldr r1, [sp, #24]\n\t"
                     "add r0, r0, r1\n\t"
                     "lsl r0, r0, #16\n\t"
                     "lsr r6, r0, #16\n\t"
                     "lsl r2, r6, #16\n\t"
                     "asr r0, r2, #16\n\t"
                     "mov r7, ip\n\t"
                     "add r3, #1\n\t"
                     "mov r8, r3\n\t"
                     "cmp r0, sl\n\t"
                     "ble 11f\n\t"
                     "ldr r0, [sp, #36]\n\t"
                     "asr r3, r0, #24\n"
                     "12:\n\t"
                     "add r0, r5, r3\n\t"
                     "lsl r0, r0, #16\n\t"
                     "lsr r5, r0, #16\n\t"
                     "asr r0, r2, #16\n\t"
                     "asr r1, r7, #16\n\t"
                     "sub r0, r0, r1\n\t"
                     "lsl r0, r0, #16\n\t"
                     "lsr r6, r0, #16\n\t"
                     "lsl r2, r6, #16\n\t"
                     "asr r0, r2, #16\n\t"
                     "cmp r0, r1\n\t"
                     "bgt 12b\n"
                     "11:\n\t"
                     "ldr r1, =0x000001FF\n\t"
                     "and r5, r1\n\t"
                     "mov r2, r8\n\t"
                     "lsl r0, r2, #24\n\t"
                     "lsr r3, r0, #24\n\t"
                     "ldr r7, [sp, #8]\n\t"
                     "cmp r3, r7\n\t"
                     "bcc 10b\n"
                     "15:"
                     :
                     : "r"(cursor), "r"(val), "r"(rem), "r"(r_u5_b)
                     : "r0", "r1", "r2", "r3", "r7", "r8", "r9", "r10", "r12");
    }
}
asm(".ltorg");
#else
void HBlankFx_ScaleBgVertically(u8 bg, u16 srcRowTop, u16 srcRowBottom, u8 topY, u8 bottomY, s16 qScale, u16 srcRowPivot, u8 pivotY, u16 scrollX)
{
    s8 dir = 1;
    s16 qScaleAbs = qScale;
    s16 dx1, dx2;
    u16 *cursor;
    u16 val;
    s16 rem;

    if (qScale == 0 || qScale == 0x100) {
        gCoreFlags &= ~SYS_FLAG_HBLANK_BUFFER_COPY;
        return;
    }

    dx1 = srcRowPivot - srcRowTop;
    dx2 = srcRowBottom - srcRowPivot;

    if (qScale < 0) {
        dir = -1;
        qScaleAbs = -qScale;
        srcRowBottom = srcRowPivot + dx1;
        srcRowTop = srcRowPivot - dx2;
        dx1 ^= dx2;
        dx2 ^= dx1;
        dx1 ^= dx2;
    }

    {
        s32 prod1 = ((s16)dx1 * (s16)qScaleAbs) >> 8;
        if (prod1 < (pivotY - topY)) {
            u8 endY = (s16)pivotY - (((((s16)qScaleAbs << 8) * (s16)dx1) << 8) >> 24);
            cursor = &((u16 *)gHBlankScrollFront)[topY * 2];
            val = (srcRowTop - topY) & 0x1FF;
            for (; topY < endY; topY++) {
                *cursor++ = scrollX;
                *cursor++ = val--;
            }
        }
    }

    if (((s16)dx2 * (s16)qScaleAbs) >> 8 < (bottomY - pivotY)) {
        u8 y = (s16)pivotY + (((((s16)qScaleAbs << 8) * (s16)dx2) << 8) >> 24);
        u8 end = bottomY;
        bottomY = y;
        cursor = &((u16 *)gHBlankScrollFront)[y * 2];
        val = (srcRowBottom - y) & 0x1FF;
        for (; y < end; y++) {
            *cursor++ = scrollX;
            *cursor++ = val--;
        }
    }

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;
    gHBlankDmaDest = (void *)((u8 *)&REG_BG0HOFS + (bg << 2));
    gHBlankDmaBytes = 4;

    {
        s32 dy = pivotY - topY;
        s32 dy8;
        s32 divRes;
        s32 xBase;
        u8 y;

        cursor = &((u16 *)gHBlankScrollFront)[topY * 2];
        dy8 = dy << 8;
        divRes = ((dy << 16) / (s16)qScaleAbs) >> 8;

        if (dir != -1) {
            xBase = srcRowPivot - divRes;
        } else {
            xBase = srcRowPivot + divRes;
        }

        val = (xBase - topY) & 0x1FF;
        rem = dy8 - (s16)qScaleAbs * divRes;
        if ((s16)rem != 0) {
            val -= dir;
            rem = (s16)qScaleAbs - (s16)rem;
        }

        if ((s16)qScaleAbs > 256) {
            for (y = topY; y < bottomY; y++) {
                *cursor++ = scrollX;
                *cursor++ = val;
                val--;
                rem += 256;
                while ((s16)rem > (s16)qScaleAbs) {
                    val += dir;
                    rem -= (s16)qScaleAbs;
                }
                val &= 0x1FF;
            }
        } else {
            s16 step;
            u32 d = ((u32)0x10000 / (u32)(s16)qScaleAbs) >> 8;
            u16 d16;
            d &= 0xFF;
            step = 256 - d * (s16)qScaleAbs;
            d16 = d - 1;
            if (dir == -1) {
                d16 = -(((s32)d16 << 16) + 0x20000) >> 16;
            }
            for (y = topY; y < bottomY; y++) {
                *cursor++ = scrollX;
                *cursor++ = val;
                val += d16;
                rem += step;
                while ((s16)rem > (s16)qScaleAbs) {
                    val += dir;
                    rem -= (s16)qScaleAbs;
                }
                val &= 0x1FF;
            }
        }
    }
}
#endif

void HBlankFx_DrawWindowLine(u8 bg, u8 startX, u8 startY, u8 endX, u8 endY)
{
    int_vcount *cursor;
    s16 deltaX, majorStep, errorTerm, deltaY, absDy2, absDx2;

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    if (bg >= 2) {
        gHBlankDmaBytes = sizeof(REG_WIN0H) * 2;

        if (bg & 1) {
            cursor = (int_vcount *)gHBlankScrollFront + sizeof(REG_WIN0H);
            gHBlankDmaDest = (void *)&REG_WIN0H;
        } else {
            cursor = (int_vcount *)gHBlankScrollFront;
            gHBlankDmaDest = (void *)&REG_WIN0H;
        }
    } else {
        volatile winreg_t *reg;
        gHBlankDmaBytes = sizeof(REG_WIN0H);
        cursor = (int_vcount *)gHBlankScrollFront;

        // Required for match
        reg = &REG_WIN1H;
        if (bg & 1) {
            gHBlankDmaDest = (void *)reg;
        } else {
            gHBlankDmaDest = (void *)&REG_WIN0H;
        }
    }

    deltaX = (endX - startX);
    errorTerm = (endY - startY);
    deltaY = (endY - startY);

    majorStep = deltaX;
    absDx2 = ABS(majorStep) * 2;
    absDy2 = ABS(errorTerm) * 2;

    cursor = HBLANK_ROW_ADVANCE(cursor, startY * gHBlankDmaBytes);

    if (ABS(majorStep) > ABS(errorTerm)) {
        errorTerm = -majorStep;

        if (majorStep > 0) {
            cursor[1] = startX;

            for (majorStep = 0; majorStep < ABS(deltaX); majorStep++) {
                startX++;
                errorTerm += absDy2;

                if (errorTerm >= 0) {
                    errorTerm -= absDx2;
                    cursor[0] = startX;
                    cursor = HBLANK_ROW_ADVANCE(cursor, gHBlankDmaBytes);
                    cursor[1] = startX;
                }
            }
            cursor[0] = startX;
        } else {
            cursor[0] = startX;
            cursor++;

            for (majorStep = 0; majorStep < ABS(deltaX); majorStep++) {
                startX--;
                errorTerm += absDy2;

                if (errorTerm >= 0) {
                    errorTerm -= absDx2;
                    *cursor = startX;
                    cursor = ({
                        uintptr_t nextAddr = (gHBlankDmaBytes);
                        nextAddr += (uintptr_t)cursor;
                        (void *)(nextAddr - 1);
                    });
                    *cursor = startX;
#ifndef NON_MATCHING
                    asm("" : "=r"(cursor));
#endif
                    cursor++;
                }
            }
            *cursor = startX;
        }
    } else {
        errorTerm = -errorTerm;
        if (majorStep > 0) {
            for (majorStep = 0; majorStep < ABS(deltaY); majorStep++) {
                *cursor = startX + 1;
                cursor++;
                *cursor = startX;
                cursor = ({
                    uintptr_t nextAddr = (gHBlankDmaBytes);
                    nextAddr += (uintptr_t)cursor;
                    (void *)(nextAddr - 1);
                });

                errorTerm += absDx2;

                if (errorTerm >= 0) {
                    startX++;
                    errorTerm -= absDy2;
                }
            }
        } else {
            for (majorStep = 0; majorStep < ABS(deltaY); majorStep++) {
                *cursor = startX + 1;
                cursor++;
                *cursor = startX;

                cursor = ({
                    uintptr_t nextAddr = (gHBlankDmaBytes);
                    nextAddr += (uintptr_t)cursor;
                    (void *)(nextAddr - 1);
                });

                errorTerm += absDx2;

                if (errorTerm >= 0) {
                    startX--;
                    errorTerm -= absDy2;
                }
            }
        }
    }
}

void HBlankFx_FillWindowLeftOfLine(u8 bg, u8 startX, u8 startY, u8 endX, u8 endY, u8 leftBoundX)
{
    int_vcount *cursor;
    s16 deltaX, majorStep, errorTerm, deltaY, absDy2, absDx2;

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    if (bg >= 2) {
        gHBlankDmaBytes = sizeof(REG_WIN0H) * 2;

        if (bg & 1) {
            cursor = (int_vcount *)gHBlankScrollFront + sizeof(REG_WIN0H);
            gHBlankDmaDest = (void *)&REG_WIN0H;
        } else {
            cursor = (int_vcount *)gHBlankScrollFront;
            gHBlankDmaDest = (void *)&REG_WIN0H;
        }
    } else {
        volatile winreg_t *reg;
        gHBlankDmaBytes = sizeof(REG_WIN0H);
        cursor = (int_vcount *)gHBlankScrollFront;

        // Required for match
        reg = &REG_WIN1H;
        if (bg & 1) {
            gHBlankDmaDest = (void *)reg;
        } else {
            gHBlankDmaDest = (void *)&REG_WIN0H;
        }
    }

    deltaX = (endX - startX);
    errorTerm = (endY - startY);
    deltaY = (endY - startY);

    majorStep = deltaX;
    absDx2 = ABS(majorStep) * 2;
    absDy2 = ABS(errorTerm) * 2;

    cursor = HBLANK_ROW_ADVANCE(cursor, startY * gHBlankDmaBytes);

    if (ABS(majorStep) > ABS(errorTerm)) {
        errorTerm = -majorStep;

        if (majorStep > 0) {
            cursor[1] = leftBoundX;

            for (majorStep = 0; majorStep < ABS(deltaX); majorStep++) {
                startX++;
                errorTerm += absDy2;

                if (errorTerm >= 0) {
                    errorTerm = ((errorTerm << 16) >> 16) - absDx2;
                    cursor[0] = startX;
                    cursor = HBLANK_ROW_ADVANCE(cursor, gHBlankDmaBytes);
                    cursor[1] = leftBoundX;
                }
            }
            cursor[0] = startX;
        } else {
            cursor[0] = startX;
            cursor++;

            for (majorStep = 0; majorStep < ABS(deltaX); majorStep++) {
                startX--;
                errorTerm += absDy2;

                if (errorTerm >= 0) {
                    errorTerm -= absDx2;
                    *cursor = leftBoundX;
                    cursor = ({
                        uintptr_t nextAddr = (gHBlankDmaBytes);
                        nextAddr += (uintptr_t)cursor;
                        (void *)(nextAddr - 1);
                    });
                    *cursor = startX;
#ifndef NON_MATCHING
                    asm("" : "=r"(cursor));
#endif
                    cursor++;
                }
            }
            *cursor = leftBoundX;
        }

    } else {
        errorTerm = -errorTerm;
        if (majorStep > 0) {
            for (majorStep = 0; majorStep < ABS(deltaY); majorStep++) {
                *cursor = startX + 1;
                cursor++;
                *cursor = leftBoundX;
                cursor = ({
                    uintptr_t nextAddr = (gHBlankDmaBytes);
                    nextAddr += (uintptr_t)cursor;
                    (void *)(nextAddr - 1);
                });

                errorTerm += absDx2;

                if (errorTerm >= 0) {
                    startX++;
                    errorTerm -= absDy2;
                }
            }
        } else {
            for (majorStep = 0; majorStep < ABS(deltaY); majorStep++) {
                *cursor = startX + 1;
                cursor++;
                *cursor = leftBoundX;

                cursor = ({
                    uintptr_t nextAddr = (gHBlankDmaBytes);
                    nextAddr += (uintptr_t)cursor;
                    (void *)(nextAddr - 1);
                });

                errorTerm += absDx2;

                if (errorTerm >= 0) {
                    startX--;
                    errorTerm -= absDy2;
                }
            }
        }
    }
}

void HBlankFx_FillWindowRightOfLine(u8 bg, u8 startX, u8 startY, u8 endX, u8 endY, u8 rightBoundX)
{
    int_vcount *cursor;
    s16 deltaX, majorStep, errorTerm, deltaY, absDy2, absDx2;

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    if (bg >= 2) {
        gHBlankDmaBytes = sizeof(REG_WIN0H) * 2;

        if (bg & 1) {
            cursor = (int_vcount *)gHBlankScrollFront + sizeof(winreg_t);
            gHBlankDmaDest = (void *)&REG_WIN0H;
        } else {
            cursor = (int_vcount *)gHBlankScrollFront;
            gHBlankDmaDest = (void *)&REG_WIN0H;
        }
    } else {
        volatile winreg_t *reg;
        gHBlankDmaBytes = sizeof(REG_WIN0H);
        cursor = (int_vcount *)gHBlankScrollFront;

        // Required for match
        reg = &REG_WIN1H;
        if (bg & 1) {
            gHBlankDmaDest = (void *)reg;
        } else {
            gHBlankDmaDest = (void *)&REG_WIN0H;
        }
    }

    deltaX = (endX - startX);
    errorTerm = (endY - startY);
    deltaY = (endY - startY);

    majorStep = deltaX;
    absDx2 = ABS(majorStep) * 2;
    absDy2 = ABS(errorTerm) * 2;

    cursor = HBLANK_ROW_ADVANCE(cursor, startY * gHBlankDmaBytes);

    if (ABS(majorStep) > ABS(errorTerm)) {
        errorTerm = -majorStep;

        if (majorStep > 0) {
            cursor[1] = startX;

            for (majorStep = 0; majorStep < ABS(deltaX); majorStep++) {
                startX++;
                errorTerm += absDy2;

                if (errorTerm >= 0) {
                    errorTerm -= absDx2;
                    cursor[0] = rightBoundX;
                    cursor = HBLANK_ROW_ADVANCE(cursor, gHBlankDmaBytes);
                    cursor[1] = startX;
                }
            }
            cursor[0] = rightBoundX;
        } else {
            cursor[0] = rightBoundX;
            cursor++;

            for (majorStep = 0; majorStep < ABS(deltaX); majorStep++) {
                startX--;
                errorTerm += absDy2;

                if (errorTerm >= 0) {
                    errorTerm -= absDx2;
                    *cursor = startX;
                    cursor = ({
                        uintptr_t nextAddr = (gHBlankDmaBytes);
                        nextAddr += (uintptr_t)cursor;
                        (void *)(nextAddr - 1);
                    });
                    *cursor = rightBoundX;
#ifndef NON_MATCHING
                    asm("" : "=r"(cursor));
#endif
                    cursor++;
                }
            }
            *cursor = startX;
        }

    } else {
        errorTerm = -errorTerm;
        if (majorStep > 0) {
            for (majorStep = 0; majorStep < ABS(deltaY); majorStep++) {
                *cursor = rightBoundX;
                cursor++;
                *cursor = startX;
                cursor = ({
                    uintptr_t nextAddr = (gHBlankDmaBytes);
                    nextAddr += (uintptr_t)cursor;
                    (void *)(nextAddr - 1);
                });

                errorTerm += absDx2;

                if (errorTerm >= 0) {
                    startX++;
                    errorTerm -= absDy2;
                }
            }
        } else {
            for (majorStep = 0; majorStep < ABS(deltaY); majorStep++) {
                *cursor = rightBoundX;
                cursor++;
                *cursor = startX;

                cursor = ({
                    uintptr_t nextAddr = (gHBlankDmaBytes);
                    nextAddr += (uintptr_t)cursor;
                    (void *)(nextAddr - 1);
                });

                errorTerm += absDx2;

                if (errorTerm >= 0) {
                    startX--;
                    errorTerm -= absDy2;
                }
            }
        }
    }
}

void HBlankFx_FillWindowQuad(u8 bg, HBlankFxTriangleEdges *quad)
{
    s16 edgeDx[2];
    s16 edgeDy[2];
    s16 edgeError[2];
    s16 edgeAbsDx2[2];
    s16 edgeAbsDy2[2];
    int_vcount edgeX[2];
    int_vcount *cursor;
    int_vcount y;
    int_vcount maxVal;

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    if (bg > 1) {
        gHBlankDmaBytes = sizeof(REG_WIN0H) * 2;

        if (bg & 1) {
            cursor = &((int_vcount *)gHBlankScrollFront)[2];
            gHBlankDmaDest = (void *)&REG_WIN0H;
        } else {
            cursor = &((int_vcount *)gHBlankScrollFront)[0];
            gHBlankDmaDest = (void *)&REG_WIN0H;
        }
    } else {
        gHBlankDmaBytes = sizeof(REG_WIN0H);
        cursor = &((int_vcount *)gHBlankScrollFront)[0];

        if (bg & 1) {
            gHBlankDmaDest = (void *)&REG_WIN1H;
        } else {
            gHBlankDmaDest = (void *)&REG_WIN0H;
        }
    }

    edgeDx[0] = (quad->leftBottomX - quad->leftTopX);
    edgeDy[0] = (quad->leftBottomY - quad->leftTopY);
    edgeAbsDx2[0] = (ABS(edgeDx[0]) * 2);
    edgeAbsDy2[0] = (ABS(edgeDy[0]) * 2);
    edgeDx[1] = (quad->rightTopX - quad->leftTopX);
    edgeDy[1] = (quad->rightTopY - quad->leftTopY);
    edgeAbsDx2[1] = (ABS(edgeDx[1]) * 2);
    // TODO: Fake-match (swaps [sp+0x24]/[sp+0x28] spill slots)
    CODEGEN_BARRIER;
    edgeAbsDy2[1] = (ABS(edgeDy[1]) * 2);

    edgeX[1] = quad->leftTopX;
    edgeX[0] = quad->leftTopX;
    y = quad->leftTopY;
    cursor = HBLANK_ROW_ADVANCE(cursor, y * gHBlankDmaBytes);
    edgeError[0] = -edgeDy[0];
    edgeError[1] = -edgeDy[1];

    maxVal = MIN(quad->leftBottomY, quad->rightTopY);

    while (y < maxVal) {
        cursor[0] = edgeX[1];
        cursor[1] = edgeX[0];
        edgeError[0] += edgeAbsDx2[0];
        edgeError[1] += edgeAbsDx2[1];

        while (edgeError[0] >= 0) {
            if (edgeDx[0] > 0) {
                edgeX[0]++;
                edgeError[0] -= edgeAbsDy2[0];
            } else {
                if (edgeX[0] != 0)
                    edgeX[0]--;
                edgeError[0] -= edgeAbsDy2[0];
                if (edgeError[0] >= 0) {
                    cursor[1] = edgeX[0];
                }
            }
            CODEGEN_BARRIER;
        }

        while (edgeError[1] >= 0) {
            if (edgeDx[1] > 0) {
                edgeX[1]++;
                edgeError[1] -= edgeAbsDy2[1];
                if (edgeError[1] >= 0) {
                    cursor[0] = (edgeX[1] + 1);
                }
            } else {
                if (edgeX[1] != 0)
                    edgeX[1]--;
                edgeError[1] -= edgeAbsDy2[1];
            }
            CODEGEN_BARRIER;
        }

        cursor = HBLANK_ROW_ADVANCE(cursor, gHBlankDmaBytes);
        y++;
    }

    if (quad->leftBottomY != quad->rightTopY) {
        if (maxVal == quad->leftBottomY) {
            edgeDx[0] = quad->rightBottomX - quad->leftBottomX;
            edgeDy[0] = quad->rightBottomY - quad->leftBottomY;
            edgeAbsDx2[0] = (ABS(edgeDx[0]) * 2);
            edgeAbsDy2[0] = (ABS(edgeDy[0]) * 2);
            edgeError[0] = -edgeDy[0];
            edgeX[0] = quad->leftBottomX;
            maxVal = quad->rightTopY;

            while (y < maxVal) {
                cursor[0] = edgeX[1];
                cursor[1] = edgeX[0];
                edgeError[0] += edgeAbsDx2[0];
                edgeError[1] += edgeAbsDx2[1];

                while (edgeError[0] >= 0) {
                    if (edgeDx[0] > 0) {
                        edgeX[0]++;
                        edgeError[0] -= edgeAbsDy2[0];
                    } else {
                        if (edgeX[0] != 0)
                            edgeX[0]--;
                        edgeError[0] -= edgeAbsDy2[0];
                        if (edgeError[0] >= 0) {
                            cursor[1] = edgeX[0];
                        }
                    }
                    CODEGEN_BARRIER;
                }

                while (edgeError[1] >= 0) {
                    if (edgeDx[1] > 0) {
                        edgeX[1]++;
                        edgeError[1] -= edgeAbsDy2[1];
                        if (edgeError[1] >= 0) {
                            cursor[0] = (edgeX[1] + 1);
                        }
                    } else {
                        if (edgeX[1] != 0)
                            edgeX[1]--;
                        edgeError[1] -= edgeAbsDy2[1];
                    }
                    CODEGEN_BARRIER;
                }

                cursor = HBLANK_ROW_ADVANCE(cursor, gHBlankDmaBytes);
                y++;
            }

            edgeDx[1] = quad->rightBottomX - quad->rightTopX;
            edgeDy[1] = quad->rightBottomY - quad->rightTopY;
            edgeAbsDx2[1] = (ABS(edgeDx[1]) * 2);
            CODEGEN_BARRIER;
            edgeAbsDy2[1] = (ABS(edgeDy[1]) * 2);
            edgeError[1] = -edgeDy[1];
            edgeX[1] = quad->rightTopX;
            maxVal = quad->rightBottomY;
        } else {
            edgeDx[1] = quad->rightBottomX - quad->rightTopX;
            edgeDy[1] = quad->rightBottomY - quad->rightTopY;
            edgeAbsDx2[1] = (ABS(edgeDx[1]) * 2);
            CODEGEN_BARRIER;
            edgeAbsDy2[1] = (ABS(edgeDy[1]) * 2);
            edgeError[1] = -edgeDy[1];
            edgeX[1] = quad->rightTopX;
            maxVal = quad->leftBottomY;

            while (y < maxVal) {
                cursor[0] = edgeX[1];
                cursor[1] = edgeX[0];
                edgeError[0] += edgeAbsDx2[0];
                edgeError[1] += edgeAbsDx2[1];

                while (edgeError[0] >= 0) {
                    if (edgeDx[0] > 0) {
                        edgeX[0]++;
                        edgeError[0] -= edgeAbsDy2[0];
                    } else {
                        if (edgeX[0] != 0)
                            edgeX[0]--;
                        edgeError[0] -= edgeAbsDy2[0];
                        if (edgeError[0] >= 0) {
                            cursor[1] = edgeX[0];
                        }
                    }
                    CODEGEN_BARRIER;
                }

                while (edgeError[1] >= 0) {
                    if (edgeDx[1] > 0) {
                        edgeX[1]++;
                        edgeError[1] -= edgeAbsDy2[1];
                        if (edgeError[1] >= 0) {
                            cursor[0] = (edgeX[1] + 1);
                        }
                    } else {
                        if (edgeX[1] != 0)
                            edgeX[1]--;
                        edgeError[1] -= edgeAbsDy2[1];
                    }
                    CODEGEN_BARRIER;
                }

                cursor = HBLANK_ROW_ADVANCE(cursor, gHBlankDmaBytes);
                y++;
            }

            edgeDx[0] = quad->rightBottomX - quad->leftBottomX;
            edgeDy[0] = quad->rightBottomY - quad->leftBottomY;
            edgeAbsDx2[0] = (ABS(edgeDx[0]) * 2);
            edgeAbsDy2[0] = (ABS(edgeDy[0]) * 2);
            edgeError[0] = -edgeDy[0];
            edgeX[0] = quad->leftBottomX;
            maxVal = quad->rightBottomY;
        }
    } else {
        edgeDx[0] = quad->rightBottomX - quad->leftBottomX;
        edgeDy[0] = quad->rightBottomY - quad->leftBottomY;
        edgeAbsDx2[0] = (ABS(edgeDx[0]) * 2);
        edgeAbsDy2[0] = (ABS(edgeDy[0]) * 2);
        edgeError[0] = -edgeDy[0];
        edgeX[0] = quad->leftBottomX;
        edgeDx[1] = quad->rightBottomX - quad->rightTopX;
        edgeDy[1] = quad->rightBottomY - quad->rightTopY;
        edgeAbsDx2[1] = (ABS(edgeDx[1]) * 2);
        CODEGEN_BARRIER;
        edgeAbsDy2[1] = (ABS(edgeDy[1]) * 2);
        edgeError[1] = -edgeDy[1];
        edgeX[1] = quad->rightTopX;
        maxVal = quad->rightBottomY;
    }

    while (y < maxVal) {
        cursor[0] = edgeX[1];
        cursor[1] = edgeX[0];
        edgeError[0] += edgeAbsDx2[0];
        edgeError[1] += edgeAbsDx2[1];

        while (edgeError[0] >= 0) {
            if (edgeDx[0] > 0) {
                edgeX[0]++;
                edgeError[0] -= edgeAbsDy2[0];
            } else {
                if (edgeX[0] != 0)
                    edgeX[0]--;
                edgeError[0] -= edgeAbsDy2[0];
                if (edgeError[0] >= 0) {
                    cursor[1] = edgeX[0];
                }
            }
            CODEGEN_BARRIER;
        }

        while (edgeError[1] >= 0) {
            if (edgeDx[1] > 0) {
                edgeX[1]++;
                edgeError[1] -= edgeAbsDy2[1];
                if (edgeError[1] >= 0) {
                    cursor[0] = (edgeX[1] + 1);
                }
            } else {
                if (edgeX[1] != 0)
                    edgeX[1]--;
                edgeError[1] -= edgeAbsDy2[1];
            }
            CODEGEN_BARRIER;
        }

        cursor = HBLANK_ROW_ADVANCE(cursor, gHBlankDmaBytes);
        y++;
    }
}

void HBlankFx_FillWindowBetweenEdgesClamped(u8 bg, u8 *vertexCoords, s32 unused, s32 maxX)
{
    s16 edgeDx[2];
    s16 edgeDy[2] = { 1, 1 };
    s16 edgeError[2];
    s16 edgeAbsDx2[2] = { 0 };
    s16 edgeAbsDy2[2] = { 0 };
    u8 edgeX[2];
    s16 maxVal2;
    s32 absRightDy;
    u8 unusedEdgeX;
    u8 maxVal;
    u8 minVal;
    int_vcount *cursor;

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    if (bg >= 2) {
        gHBlankDmaBytes = sizeof(REG_WIN0H) * 2;

        if (bg & 1) {
            cursor = &((int_vcount *)gHBlankScrollFront)[2];
            gHBlankDmaDest = (void *)&REG_WIN0H;
        } else {
            cursor = &((int_vcount *)gHBlankScrollFront)[0];
            gHBlankDmaDest = (void *)&REG_WIN0H;
        }
    } else {
        gHBlankDmaBytes = sizeof(REG_WIN0H);
        cursor = &((int_vcount *)gHBlankScrollFront)[0];

        if (bg & 1) {
            gHBlankDmaDest = (void *)&REG_WIN1H;
        } else {
            gHBlankDmaDest = (void *)&REG_WIN0H;
        }
    }

    minVal = MIN(vertexCoords[1], vertexCoords[5]);
    maxVal = MAX(vertexCoords[1], vertexCoords[5]);

    cursor = HBLANK_ROW_ADVANCE(cursor, minVal * gHBlankDmaBytes);
    edgeDx[0] = (vertexCoords[2] - vertexCoords[0]);
    edgeDy[0] = (vertexCoords[3] - vertexCoords[1]);
    edgeAbsDx2[0] = (ABS(edgeDx[0]) * 2);
    edgeAbsDy2[0] = (ABS(edgeDy[0]) * 2);
    edgeDx[1] = (vertexCoords[6] - vertexCoords[4]);
    edgeDy[1] = (vertexCoords[7] - vertexCoords[5]);

    edgeAbsDx2[1] = (ABS(edgeDx[1]) * 2);
    absRightDy = ABS(edgeDy[1]);
    edgeAbsDy2[1] = (absRightDy * 2);
    edgeX[0] = vertexCoords[0];
    edgeX[1] = vertexCoords[4];
    edgeError[0] = -edgeDy[0];
    edgeError[1] = -edgeDy[1];

    if ((minVal != maxVal) && (vertexCoords[1] < vertexCoords[5])) {
        while (minVal < maxVal) {
            cursor[0] = maxX;
            cursor[1] = edgeX[0];
            edgeError[0] += edgeAbsDx2[0];

            while (edgeError[0] >= 0) {
                if (edgeDx[0] > 0) {
                    if (maxX > edgeX[0]) {
                        edgeX[0]++;
                    }
                    edgeError[0] -= edgeAbsDy2[0];
                } else {
                    if (edgeX[0] != 0) {
                        edgeX[0]--;
                    }

                    edgeError[0] -= edgeAbsDy2[0];
                    if (edgeError[0] >= 0) {
                        cursor[1] = edgeX[0];
                    }
                }
                CODEGEN_BARRIER;
            }

            cursor = HBLANK_ROW_ADVANCE(cursor, gHBlankDmaBytes);
            minVal++;
        }
    } else {
        while (minVal < maxVal) {
            cursor[0] = edgeX[1];
            cursor[1] = 0;
            edgeError[1] += edgeAbsDx2[1];
            if (edgeError[1] >= 0) {
                while (edgeError[1] >= 0) {
                    if (edgeDx[1] > 0) {
                        if (maxX > edgeX[1]) {
                            edgeX[1]++;
                        }

                        edgeError[1] -= edgeAbsDy2[1];
                        if (edgeError[1] >= 0) {
                            cursor[0] = (edgeX[1] + 1);
                        }
                    } else {
                        if (edgeX[1] != 0) {
                            edgeX[1]--;
                        }
                        edgeError[1] -= edgeAbsDy2[1];
                    }

                    CODEGEN_BARRIER;
                }
            }

            cursor = HBLANK_ROW_ADVANCE(cursor, gHBlankDmaBytes);
            minVal++;
        }
    }

    maxVal = MIN(vertexCoords[3], vertexCoords[7]);

    while (minVal < maxVal) {
        cursor[0] = edgeX[1];
        cursor[1] = edgeX[0];
        edgeError[0] += edgeAbsDx2[0];
        edgeError[1] += edgeAbsDx2[1];

        while (edgeError[0] >= 0) {
            if (edgeDx[0] > 0) {
                if (maxX > edgeX[0]) {
                    edgeX[0]++;
                }
                edgeError[0] -= edgeAbsDy2[0];
            } else {
                if (edgeX[0] != 0) {
                    edgeX[0]--;
                }

                edgeError[0] -= edgeAbsDy2[0];
                if (edgeError[0] >= 0) {
                    cursor[1] = edgeX[0];
                }
            }
            CODEGEN_BARRIER;
        }
        while (edgeError[1] >= 0) {
            if (edgeDx[1] > 0) {
                if (maxX > edgeX[1]) {
                    edgeX[1]++;
                }

                edgeError[1] -= edgeAbsDy2[1];
                if (edgeError[1] >= 0) {
                    cursor[0] = (edgeX[1] + 1);
                }
            } else {
                if (edgeX[1] != 0) {
                    edgeX[1]--;
                }
                edgeError[1] -= edgeAbsDy2[1];
            }
            CODEGEN_BARRIER;
        }

        cursor = HBLANK_ROW_ADVANCE(cursor, gHBlankDmaBytes);
        minVal++;
    }

    maxVal = MAX(vertexCoords[3], vertexCoords[7]);

    if (vertexCoords[3] <= vertexCoords[7]) {
        while (minVal < maxVal) {
            cursor[0] = edgeX[1];
            cursor[1] = 0;
            edgeError[1] += edgeAbsDx2[1];

            while (edgeError[1] >= 0) {
                if (edgeDx[1] > 0) {
                    if (maxX > edgeX[1]) {
                        edgeX[1]++;
                    }
                    edgeError[1] -= edgeAbsDy2[1];
                    if (edgeError[1] >= 0) {
                        cursor[0] = (edgeX[1] + 1);
                    }
                } else {
                    if (edgeX[1] != 0) {
                        edgeX[1]--;
                    }
                    edgeError[1] -= edgeAbsDy2[1];
                }
                CODEGEN_BARRIER;
            }

            cursor = HBLANK_ROW_ADVANCE(cursor, gHBlankDmaBytes);
            minVal++;
        }
    } else {
        while (minVal < maxVal) {
            cursor[0] = maxX;
            cursor[1] = edgeX[0];
            edgeError[0] += edgeAbsDx2[0];

            while (edgeError[0] >= 0) {
                if (edgeDx[0] > 0) {
                    if (maxX > edgeX[0]) {
                        edgeX[0]++;
                    }
                    edgeError[0] = (edgeError[0] - edgeAbsDy2[0]);
                } else {
                    if (edgeX[0] != 0) {
                        edgeX[0]--;
                    }
                    edgeError[0] -= edgeAbsDy2[0];
                    if (edgeError[0] >= 0) {
                        cursor[1] = edgeX[0];
                    }
                }
                CODEGEN_BARRIER;
            }

            cursor = HBLANK_ROW_ADVANCE(cursor, gHBlankDmaBytes);
            minVal++;
        }
    }
}

// When this function is called, the background layer that is
// "lightened" by spot lights is fully lit.
void HBlankFx_FillWindowBetweenEdges(u8 bg, HBlankFxTriangleEdges *quad)
{
    s16 edgeDx[2];
    s16 edgeDy[2] = { 1, 1 };
    s16 edgeError[2];
    s16 edgeAbsDx2[2] = { 0 };
    s16 edgeAbsDy2[2] = { 0 };
    int_vcount edgeX[2];
    int_vcount *cursor;
    int_vcount minVal;
    int_vcount maxVal;

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    if (bg >= 2) {
        gHBlankDmaBytes = sizeof(REG_WIN0H) * 2;

        if (bg & 1) {
            cursor = &((int_vcount *)gHBlankScrollFront)[2];
            gHBlankDmaDest = (void *)&REG_WIN0H;
        } else {
            cursor = &((int_vcount *)gHBlankScrollFront)[0];
            gHBlankDmaDest = (void *)&REG_WIN0H;
        }
    } else {
        gHBlankDmaBytes = sizeof(REG_WIN0H);
        cursor = &((int_vcount *)gHBlankScrollFront)[0];

        if (bg & 1) {
            gHBlankDmaDest = (void *)&REG_WIN1H;
        } else {
            gHBlankDmaDest = (void *)&REG_WIN0H;
        }
    }

    minVal = MIN(quad->leftTopY, quad->rightTopY);
    maxVal = MAX(quad->leftTopY, quad->rightTopY);

    cursor = HBLANK_ROW_ADVANCE(cursor, minVal * gHBlankDmaBytes);
    edgeDx[0] = (quad->leftBottomX - quad->leftTopX);
    edgeDy[0] = (quad->leftBottomY - quad->leftTopY);
    edgeAbsDx2[0] = (ABS(edgeDx[0]) * 2);
    edgeAbsDy2[0] = (ABS(edgeDy[0]) * 2);
    edgeDx[1] = (quad->rightBottomX - quad->rightTopX);
    edgeDy[1] = (quad->rightBottomY - quad->rightTopY);

    edgeAbsDx2[1] = (ABS(edgeDx[1]) * 2);
    edgeAbsDy2[1] = (ABS(edgeDy[1]) * 2);
    edgeX[0] = quad->leftTopX;
    edgeX[1] = quad->rightTopX;
    edgeError[0] = -edgeDy[0];
    edgeError[1] = -edgeDy[1];

    if ((minVal != maxVal) && (quad->leftTopY < quad->rightTopY)) {
        while (minVal < maxVal) {
            cursor[0] = DISPLAY_WIDTH;
            cursor[1] = edgeX[0];
            edgeError[0] += edgeAbsDx2[0];

            while (edgeError[0] >= 0) {
                if (edgeDx[0] > 0) {
                    edgeX[0]++;
                    edgeError[0] -= edgeAbsDy2[0];
                } else {
                    edgeX[0]--;

                    edgeError[0] -= edgeAbsDy2[0];
                    if (edgeError[0] >= 0) {
                        cursor[1] = edgeX[0];
                    }
                }
                CODEGEN_BARRIER;
            }

            cursor = HBLANK_ROW_ADVANCE(cursor, gHBlankDmaBytes);
            minVal++;
        }
    } else {
        while (minVal < maxVal) {
            cursor[0] = edgeX[1];
            cursor[1] = 0;
            edgeError[1] += edgeAbsDx2[1];
            if (edgeError[1] >= 0) {
                while (edgeError[1] >= 0) {
                    if (edgeDx[1] > 0) {
                        edgeX[1]++;

                        edgeError[1] -= edgeAbsDy2[1];
                        if (edgeError[1] >= 0) {
                            cursor[0] = (edgeX[1] + 1);
                        }
                    } else {
                        edgeX[1]--;
                        edgeError[1] -= edgeAbsDy2[1];
                    }

                    CODEGEN_BARRIER;
                }
            }

            cursor = HBLANK_ROW_ADVANCE(cursor, gHBlankDmaBytes);
            minVal++;
        }
    }

    maxVal = MIN(quad->leftBottomY, quad->rightBottomY);

    while (minVal < maxVal) {
        cursor[0] = edgeX[1];
        cursor[1] = edgeX[0];
        edgeError[0] += edgeAbsDx2[0];
        edgeError[1] += edgeAbsDx2[1];

        while (edgeError[0] >= 0) {
            if (edgeDx[0] > 0) {
                edgeX[0]++;
                edgeError[0] -= edgeAbsDy2[0];
            } else {
                edgeX[0]--;

                edgeError[0] -= edgeAbsDy2[0];
                if (edgeError[0] >= 0) {
                    cursor[1] = edgeX[0];
                }
            }
            CODEGEN_BARRIER;
        }

        while (edgeError[1] >= 0) {
            if (edgeDx[1] > 0) {
                edgeX[1]++;

                edgeError[1] -= edgeAbsDy2[1];
                if (edgeError[1] >= 0) {
                    cursor[0] = (edgeX[1] + 1);
                }
            } else {
                edgeX[1]--;
                edgeError[1] -= edgeAbsDy2[1];
            }
            CODEGEN_BARRIER;
        }

        cursor = HBLANK_ROW_ADVANCE(cursor, gHBlankDmaBytes);
        minVal++;
    }
}

// TODO: param2 might be horizontal
void HBlankFx_FillWindowCircle(u8 bg, u8 topY, u8 bottomY, s16 centerX, s16 centerY, u16 radius)
{
    int_vcount *cursor;
    s16 spanEdgeX;
    u16 radiusSq = (radius * radius);

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    if (bg >= 2) {
        gHBlankDmaBytes = 4;

        if (bg & 1) {
            cursor = &((int_vcount *)gHBlankScrollFront)[2];
            gHBlankDmaDest = (void *)&REG_WIN0H;
        } else {
            cursor = &((int_vcount *)gHBlankScrollFront)[0];
            gHBlankDmaDest = (void *)&REG_WIN0H;
        }
    } else {
        gHBlankDmaBytes = 2;
        cursor = &((int_vcount *)gHBlankScrollFront)[0];

        if (bg & 1) {
            gHBlankDmaDest = (void *)&REG_WIN1H;
        } else {
            gHBlankDmaDest = (void *)&REG_WIN0H;
        }
    }

    spanEdgeX = centerY;

    if ((spanEdgeX - topY) > radius) {
        topY = (centerY - radius);
    }

    if ((bottomY - spanEdgeX) > radius) {
        bottomY = (centerY + radius);
    }

    cursor += (gHBlankDmaBytes * topY);

    for (; topY < bottomY; topY++) {
        s16 num = topY - centerY;
        s16 sqrtRes;

        num = num * num;
        sqrtRes = Sqrt(radiusSq - num);

        spanEdgeX = centerX + sqrtRes;
        if (spanEdgeX < 0) {
            *cursor = 0;
            cursor++;
        } else if (spanEdgeX > DISPLAY_WIDTH) {
            *cursor = DISPLAY_WIDTH;
            cursor++;
        } else {
            *cursor = spanEdgeX;
            cursor++;
        }

        spanEdgeX = centerX - sqrtRes;
        if (spanEdgeX > DISPLAY_WIDTH) {
            *cursor = DISPLAY_WIDTH;
            cursor++;
        } else if (spanEdgeX < 0) {
            *cursor = 0;
            cursor++;
        } else {
            *cursor = spanEdgeX;
            cursor++;
        }

        cursor += (gHBlankDmaBytes - 2);
    }
}

void HBlankFx_FillBgSineWave(u8 bg, int_vcount minY, int_vcount maxY, u16 param3, u8 param4, u8 param5, u16 param6, u8 param7, u8 param8,
                      s16 param9, s16 param10)
{
    u16 *cursor;

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    gHBlankDmaDest = (void *)&((u8 *)&REG_BG0HOFS)[bg * 4];
    gHBlankDmaBytes = 4;

    cursor = &((u16 *)gHBlankScrollFront)[minY * 2];

    while (minY < maxY) {
        *cursor = (((SIN(param3 & TRIG_INDEX_MASK) * param4) >> 14) + param9) & 0x1FF;
        cursor++;
        *cursor = (((SIN(param6 & TRIG_INDEX_MASK) * param7) >> 14) + param10) & 0x1FF;
        cursor++;

        param3 += param5;
        param6 += param8;

        minY++;
    }
}

void HBlankFx_RepeatBgRow(u8 param0, int_vcount minY, int_vcount maxY, u16 param3, u16 param4)
{
    u16 *cursor;

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    gHBlankDmaDest = (void *)&((u8 *)&REG_BG0HOFS)[param0 * 4];
    gHBlankDmaBytes = 4;

    cursor = &((u16 *)gHBlankScrollFront)[minY * 2];

    param4 = (param4 - minY) & 0x1FF;
    param3 &= 0x1FF;

    while (minY < maxY) {
        *cursor = param3;
        cursor++;
        *cursor = param4--;
        cursor++;

        minY++;
    }
}

void HBlankFx_FillBgScroll(u8 bg, int_vcount minY, int_vcount maxY, u16 offsetEven, u16 offsetOdd)
{
    s32 fillVal;

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    gHBlankDmaDest = (void *)&((u8 *)&REG_BG0HOFS)[bg * 4];
    gHBlankDmaBytes = 4;

    if (minY < maxY) {
        fillVal = (offsetEven %= 512u) | ((offsetOdd % 512u) << 16);

        DmaFill32(3, fillVal, &((u16 *)gHBlankScrollFront)[minY * 2], (maxY - minY) * 4);
    }
}

void HBlankFx_FillBgAlternatingShift(u8 bg, int_vcount minY, int_vcount maxY, s16 param3, s8 param4, u16 param5, u16 param6)
{
    u16 *cursor;

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    gHBlankDmaDest = (void *)&((u8 *)&REG_BG0HOFS)[bg * 4];
    gHBlankDmaBytes = 4;

    cursor = &((u16 *)gHBlankScrollFront)[minY * 2];

    while (minY < maxY) {
        *cursor = (param3 + param5) & 0x1FF;
        cursor++;
        *cursor = param6;
        cursor++;

        param3 = -(param3 + param4);
        param4 = -param4;

        minY++;
    }
}

void HBlankFx_FillWindowRect(u8 bg, u8 param1, u8 param2, u8 param3, u8 param4)
{
    u8 *cursor;

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    if (bg >= 2) {
        gHBlankDmaBytes = 4;

        if (bg & 1) {
            cursor = &((u8 *)gHBlankScrollFront)[2];
            gHBlankDmaDest = (void *)&REG_WIN0H;
        } else {
            cursor = &((u8 *)gHBlankScrollFront)[0];
            gHBlankDmaDest = (void *)&REG_WIN0H;
        }
    } else {
        gHBlankDmaBytes = 2;
        cursor = &((u8 *)gHBlankScrollFront)[0];

        if (bg & 1) {
            gHBlankDmaDest = (void *)&REG_WIN1H;
        } else {
            gHBlankDmaDest = (void *)&REG_WIN0H;
        }
    }

    cursor += param2 * gHBlankDmaBytes;
    while (param2 < param4) {
#ifndef NON_MATCHING
        register u8 v asm("r0");
#else
        u8 v;
#endif
        u8 *p;
        *cursor = param3;
        cursor++;

        *cursor = param1;

        v = gHBlankDmaBytes;
#ifndef NON_MATCHING
        asm("add %0, %0, %2" : "=r"(p) : "r"(v), "r"(cursor));
#else
        p = v + cursor;
#endif
        cursor = p - 1;

        param2++;
    }
}

#if ((GAME_TITLE_ACTIVE == GAME_TITLE_SA1) || (GAME_TITLE_ACTIVE == GAME_TITLE_SA2))
void HBlankFx_FillAffineBgScaleRamp(u8 affineBg, int_vcount minY, int_vcount maxY)
{
    u16 *cursor;
    u16 affine;
    void **ptr;
    u32 bg = affineBg;

    gCoreFlags |= SYS_FLAG_HBLANK_BUFFER_COPY;

    ptr = &gHBlankDmaDest;

    bg *= 16;
#ifndef NON_MATCHING
    asm("sub %0, #0x20" ::"r"(bg));
#else
    bg -= 0x20;
#endif
    *ptr = (void *)(REG_ADDR_BG2PA + bg);

    gHBlankDmaBytes = 2;

    cursor = &((u16 *)gHBlankScrollFront)[minY];

#ifdef NON_MATCHING
    // assert(affineBg < AFFINE_BG_SLOTS);
#endif

    affine = gBgAffineParams[affineBg].pa;

    while (minY < maxY) {
        *cursor = affine + ((maxY - minY) * 4);

        cursor++;
        minY++;
    }
}
#endif

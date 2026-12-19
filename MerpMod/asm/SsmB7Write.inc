! SPDX-License-Identifier: GPL-3.0-or-later
! Shared SH-2E CAN B7 writer, byte-exact with the bench-tested A2TB handler.
! Entry r4 is unsigned 16-bit payload length (native service dispatcher ABI).
! MP_B7_* constants are emitted by DynamicRamtune.c from the selected target.
! Request addr24,count-1,data[1..56]; reply F7,count-1; NRC 13/22.
! No target helper/RAM addresses or entry trampolines belong in this file.
.if MP_B7_ENABLED
.section SvcWriteB7Code,"ax"
.align 2
.global _RamtuneWriteSvc, _RamtuneWriteSvcEnd
_RamtuneWriteSvc:
    mov.l r8,@-r15
    mov.l r9,@-r15
    mov.l r10,@-r15
    mov.l r11,@-r15
    mov.l r12,@-r15
    mov.l r13,@-r15
    mov.l r14,@-r15
    sts.l pr,@-r15
    add #-16,r15
    extu.w r4,r8
    mov #5,r0
    cmp/hs r0,r8
    bf .Lmp_b7_bad_length
    mov #60,r0
    cmp/hi r0,r8
    bt .Lmp_b7_bad_length

    mov.l .Lmp_b7_pool_rx,r5
    mov r8,r6
    mov #-73,r4
    extu.b r4,r4
    mov.l .Lmp_b7_pool_recv,r0
    jsr @r0
    nop

    mov.l .Lmp_b7_pool_rx,r10
    mov.b @r10+,r9
    extu.b r9,r9
    shll8 r9
    mov.b @r10+,r0
    extu.b r0,r0
    add r0,r9
    shll8 r9
    mov.b @r10+,r0
    extu.b r0,r0
    add r0,r9
    mov.b @r10+,r13
    extu.b r13,r13
    mov r13,r12
    add #1,r12
    mov r8,r0
    add #-4,r0
    cmp/eq r12,r0
    bf .Lmp_b7_bad_length

    mov.l .Lmp_b7_pool_lo,r0
    cmp/hs r0,r9
    bf .Lmp_b7_bad_window
    mov.l .Lmp_b7_pool_hi,r0
    cmp/hs r0,r9
    bt .Lmp_b7_bad_window
    mov r9,r1
    add r12,r1
    cmp/hs r1,r0
    bf .Lmp_b7_bad_window
    mov.l .Lmp_b7_pool_prefix,r0
    or r0,r9
.Lmp_b7_copy_loop:
    mov.b @r10+,r0
    mov.b r0,@r9
    add #1,r9
    dt r12
    bf .Lmp_b7_copy_loop

    mov.l .Lmp_b7_pool_tx,r5
    mov #-9,r0
    mov.b r0,@r5
    add #1,r5
    mov.b r13,@r5
    add #-1,r5
    mov.l .Lmp_b7_pool_count,r1
    mov #2,r0
    mov.w r0,@r1
    mov #-73,r4
    extu.b r4,r4
    mov #2,r6
    mov.l .Lmp_b7_pool_send,r0
    jsr @r0
    nop
    mov #-73,r4
    extu.b r4,r4
    mov.l .Lmp_b7_pool_trailer,r5
    mov #8,r6
    mov.l .Lmp_b7_pool_send,r0
    jsr @r0
    nop
    mov #-73,r0
    extu.b r0,r0
    mov.l r0,@r15
    mov.l .Lmp_b7_pool_count,r1
    mov.w @r1,r0
    extu.w r0,r0
    mov.l r0,@(4,r15)
    mov #0,r0
    mov.l r0,@(8,r15)
    mov.l r0,@(12,r15)
    mov.l .Lmp_b7_pool_final,r0
    jsr @r0
    mov r15,r4
    bra .Lmp_b7_epilogue
    nop
.Lmp_b7_bad_length:
    mov #19,r5
    bra .Lmp_b7_send_nrc
    nop
.Lmp_b7_bad_window:
    mov #34,r5
.Lmp_b7_send_nrc:
    mov #-73,r4
    extu.b r4,r4
    mov #2,r6
    mov.l .Lmp_b7_pool_nrc,r0
    jsr @r0
    nop
.Lmp_b7_epilogue:
    add #16,r15
    lds.l @r15+,pr
    mov.l @r15+,r14
    mov.l @r15+,r13
    mov.l @r15+,r12
    mov.l @r15+,r11
    mov.l @r15+,r10
    mov.l @r15+,r9
    rts
    mov.l @r15+,r8
.Lmp_b7_code_end:
.align 2
.Lmp_b7_pool_rx: .long MP_B7_RX_STAGING
.Lmp_b7_pool_tx: .long MP_B7_TX_BUFFER
.Lmp_b7_pool_count: .long MP_B7_TX_COUNT
.Lmp_b7_pool_prefix: .long MP_B7_RAM_PREFIX
.Lmp_b7_pool_lo: .long MP_B7_WINDOW_START
.Lmp_b7_pool_hi: .long MP_B7_WINDOW_END
.Lmp_b7_pool_recv: .long MP_B7_RECV
.Lmp_b7_pool_send: .long MP_B7_SEND
.Lmp_b7_pool_trailer: .long MP_B7_TRAILER
.Lmp_b7_pool_final: .long MP_B7_FINAL
.Lmp_b7_pool_nrc: .long MP_B7_NRC
_RamtuneWriteSvcEnd:
.endif

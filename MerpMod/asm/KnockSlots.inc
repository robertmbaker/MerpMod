! SPDX-License-Identifier: GPL-3.0-or-later
! A2TB000N E114 telemetry. Slot order is not a validated cylinder mapping.
.if MP_KNOCK_ENABLED
.section KnockDetectorHook,"ax"
.balign 4
.global _KnockHook, _KnockHookEnd
_KnockHook:
    mov.l .Lpublish_ptr,r1
    jmp @r1
    nop
    nop
.Lpublish_ptr: .long _KnockPublish
    nop
_KnockHookEnd:
    .word 0x7f08  ! Original B1D6 in alignment padding, excluded from MetaPatch.

.section KnockSlotCode,"ax"
.balign 4
.global _KnockReset, _KnockQualify, _KnockCountEdge, _KnockCodeEnd
! Enter through the existing MerpMod initializer pointer. Leave PR and
! arguments untouched. This is the only write to all four counts at once.
_KnockReset:
    mov.l counts,r1
    mov #0,r0
    mov.l r0,@r1
    mov.l decision,r1
    mov.b r0,@r1
    add #1,r1
    mov.b r0,@r1
    add #1,r1
    mov.b r0,@r1
    mov.l initializer,r1
    jmp @r1
    nop

! Replaces B1C8..B1D5 after fcmp/gt. R4 = &raw, R14 = &slot.
! T=1 means threshold > amplitude. Match both original paths including
! equality and unordered comparisons. Invalidate metadata BEFORE raw changes.
_KnockPublish:
    mov.l decision,r2
    mov #0,r1
    mov.b r1,@r2
    bt low
    mov #1,r3
    mov.b r3,@r4
    mov.b @r14,r1
    extu.b r1,r1
    mov #4,r3
    cmp/hs r3,r1
    bt unknown
    add #1,r1
    mov.b r1,@r2
unknown:
    mov #1,r3
    tst r3,r3
    bra resume
    nop
low:
    mov.b r1,@r4
resume:
    mov.l continuation,r1
    jmp @r1
    nop

! Called only by the ignition task. The original leaf at 28734 does
! not touch R5-R7. Retain its return pointer, R4 result and comparison T.
_KnockQualify:
    sts pr,r7
    mov.l decision,r6
    mov.b @r6,r6
    mov.l original_gate,r1
    jsr @r1
    nop
    lds r7,pr
    movt r5
    mov.l decision,r1
    mov.b @r1,r2
    cmp/eq r6,r2
    bf untagged
    mov #1,r3
    cmp/eq r3,r4
    bt qualified
untagged:
    mov #0,r6
qualified:
    add #1,r1
    mov.b r6,@r1
    mov #1,r3
    rts
    cmp/eq r3,r5

! Only the E114 increment call uses this literal. R4/R5 remain the
! original operands. Tail-call OEM 255C and preserve its return value.
_KnockCountEdge:
    mov.l qualified_tag,r1
    mov.b @r1,r2
    extu.b r2,r2
    add #-1,r2
    mov #4,r3
    cmp/hs r3,r2
    bt lost
    mov.l counts,r1
    bra bump
    add r2,r1
lost:
    add #1,r1
bump:
    mov.b @r1,r0
    add #1,r0
    mov.b r0,@r1
    mov.l original_add,r3
    jmp @r3
    nop

.balign 4
counts:        .long _knockSlotEdges
decision:      .long _pRamVariables+365
qualified_tag: .long _pRamVariables+366
initializer:   .long _Initializer
continuation:  .long MP_KNOCK_RESUME
original_gate: .long MP_KNOCK_GATE
original_add:  .long MP_KNOCK_ADD
_KnockCodeEnd:
.endif

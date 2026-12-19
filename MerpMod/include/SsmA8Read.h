/* SPDX-License-Identifier: GPL-3.0-or-later
 * Target-profiled enhanced A8 reader. Include after EcuHacks.h.
 */
#ifndef MERPMOD_SSM_A8_READ_H
#define MERPMOD_SSM_A8_READ_H
#ifndef A8_ENHANCED
#define A8_ENHANCED 0
#endif
#if A8_ENHANCED
#error "A8_ENHANCED needs the A8 reader source, which is not included in this repository"
#if !DYN_RAMTUNING
#error "A8_ENHANCED requires DYN_RAMTUNING"
#endif
#if (!defined(SSM_A8_TARGET_VALIDATED) || SSM_A8_TARGET_VALIDATED != 1) && \
    (!defined(SSM_PORT_TEST_BUILD) || SSM_PORT_TEST_BUILD != 1)
#error "A8_ENHANCED requires a validated A8 target profile or explicit SSM_PORT_TEST_BUILD=1"
#endif
#if !defined(SSM_A8_ROM_START) || !defined(SSM_A8_ROM_LIMIT) || \
    !defined(SSM_A8_RX_BASE) || !defined(SSM_A8_TX_HDR) || !defined(SSM_A8_TX_VALUES) || \
    !defined(SSM_A8_RECV) || !defined(SSM_A8_SEND) || !defined(SSM_A8_NRC) || \
    !defined(SSM_A8_FINAL) || !defined(SSM_A8_GETTERS) || \
    !defined(SSM_A8_ID_LIMIT) || !defined(SSM_A8_TRAILER)
#error "A8_ENHANCED target profile is incomplete"
#endif
#define SSM_A8_HANDLER_BYTES 372
#if (SSM_A8_ROM_START & 3) || \
    SSM_A8_ROM_LIMIT != SSM_A8_ROM_START + SSM_A8_HANDLER_BYTES || \
    SSM_A8_ROM_LIMIT > 0x01000000 || SSM_A8_ROM_START == 0
#error "A8_ENHANCED invalid in-place ROM span"
#endif
#if !SSM_A8_RECV || !SSM_A8_SEND || !SSM_A8_NRC || !SSM_A8_FINAL || \
    !SSM_A8_GETTERS || !SSM_A8_TRAILER || \
    (SSM_A8_RECV & 1) || (SSM_A8_SEND & 1) || (SSM_A8_NRC & 1) || \
    (SSM_A8_FINAL & 1) || (SSM_A8_GETTERS & 3) || \
    SSM_A8_RECV >= 0x01000000 || SSM_A8_SEND >= 0x01000000 || \
    SSM_A8_NRC >= 0x01000000 || SSM_A8_FINAL >= 0x01000000 || \
    SSM_A8_GETTERS >= 0x01000000 || SSM_A8_TRAILER >= 0x01000000 || \
    SSM_A8_ID_LIMIT <= 0 || SSM_A8_ID_LIMIT > 0x7FFF
#error "A8_ENHANCED invalid helper/table profile"
#endif
/* RX_BASE is the count scratch word; payload is received at RX_BASE+2.
 * TX_VALUES is the byte following the response header. These are not B7's
 * TX-count word or the unused TX_COUNT_W symbol in the original reconstruction.
 * Capacity/lifetime and worst-case expanded response safety require ABI review;
 * these checks are not a proof of scratch-buffer ownership.
 */
#if (SSM_A8_RX_BASE & 0xFFFF0001) != 0xFFFF0000 || \
    (SSM_A8_TX_HDR & 0xFFFF0000) != 0xFFFF0000 || \
    SSM_A8_TX_VALUES != SSM_A8_TX_HDR + 1 || \
    SSM_A8_RX_BASE < 0xFFFF3000 || SSM_A8_RX_BASE + 255 > 0xFFFFC000 || \
    SSM_A8_TX_HDR < 0xFFFF3000 || SSM_A8_TX_VALUES >= 0xFFFFC000
#error "A8_ENHANCED invalid RAM buffer profile"
#endif
extern void SsmA8ReadStart(void);
extern const unsigned char SsmA8ReadEnd[];
#endif
#endif

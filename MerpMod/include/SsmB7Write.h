/* SPDX-License-Identifier: GPL-3.0-or-later
 * Shared SH-2E CAN B7 writer configuration. Include after EcuHacks.h.
 * Addresses belong in the target header, never in the shared handler.
 */
#ifndef MERPMOD_SSM_B7_WRITE_H
#define MERPMOD_SSM_B7_WRITE_H

#ifndef SSM_B7_WRITE
#define SSM_B7_WRITE 0
#endif

#if SSM_B7_WRITE
#if !DYN_RAMTUNING || !RAM_PERSIST
#error "SSM_B7_WRITE requires DYN_RAMTUNING and RAM_PERSIST"
#endif
/* VALIDATED: bench tested. OFFLINE_CHECKED: passed tools/verify_port.py only.
 * Qualification builds must explicitly opt in; they do not mark a target either way. */
#if (!defined(SSM_B7_TARGET_VALIDATED) || SSM_B7_TARGET_VALIDATED != 1) && \
    (!defined(SSM_B7_OFFLINE_CHECKED) || SSM_B7_OFFLINE_CHECKED != 1) && \
    (!defined(SSM_PORT_TEST_BUILD) || SSM_PORT_TEST_BUILD != 1)
#error "SSM_B7_WRITE requires a validated target profile, SSM_B7_OFFLINE_CHECKED or explicit SSM_PORT_TEST_BUILD=1"
#endif
#if !defined(SSM_B7_ROM_START) || !defined(SSM_B7_ROM_LIMIT) || \
    !defined(SSM_B7_DISPATCH_PTR) || !defined(SSM_B7_ORIGINAL_HANDLER) || \
    !defined(SSM_B7_RAM_START) || !defined(SSM_B7_RAM_END) || \
    !defined(SSM_B7_RX_STAGING) || !defined(SSM_B7_TX_BUFFER) || \
    !defined(SSM_B7_TX_COUNT) || !defined(SSM_B7_WINDOW_START) || \
    !defined(SSM_B7_WINDOW_END) || !defined(SSM_B7_RECV) || \
    !defined(SSM_B7_SEND) || !defined(SSM_B7_NRC) || \
    !defined(SSM_B7_FINAL) || !defined(SSM_B7_TRAILER)
#error "SSM_B7_WRITE target profile is incomplete"
#endif

#define SSM_B7_HANDLER_BYTES 276
#define SSM_B7_MAX_WRITE_BYTES 56
#define SSM_B7_RAM_PREFIX 0xFF000000

#if (SSM_B7_ROM_START & 3) || (SSM_B7_DISPATCH_PTR & 3) || \
    (SSM_B7_ORIGINAL_HANDLER & 1) || SSM_B7_DISPATCH_PTR + 4 > 0x01000000 || \
    SSM_B7_ORIGINAL_HANDLER >= 0x01000000 || \
    SSM_B7_ROM_START + SSM_B7_HANDLER_BYTES > SSM_B7_ROM_LIMIT || \
    SSM_B7_ROM_LIMIT > 0x01000000
#error "SSM_B7_WRITE has invalid ROM placement or dispatch alignment"
#endif
#if SSM_B7_WINDOW_START >= SSM_B7_WINDOW_END || \
    SSM_B7_WINDOW_END != ((pRamHoleEnd + 1) & 0x00FFFFFF)
#error "SSM_B7_WRITE window must end at the reserved RAM-hole boundary"
#endif
#if SSM_B7_RAM_START > pRamHoleStart || SSM_B7_RAM_END < pRamHoleEnd || \
    SSM_B7_RX_STAGING < SSM_B7_RAM_START || \
    SSM_B7_RX_STAGING + SSM_B7_MAX_WRITE_BYTES + 4 > SSM_B7_RAM_END + 1 || \
    SSM_B7_TX_BUFFER < SSM_B7_RAM_START || SSM_B7_TX_BUFFER + 2 > SSM_B7_RAM_END + 1 || \
    SSM_B7_TX_COUNT < SSM_B7_RAM_START || SSM_B7_TX_COUNT + 2 > SSM_B7_RAM_END + 1
#error "SSM_B7_WRITE buffers/window must fit the target RAM bounds"
#endif
#if (SSM_B7_RX_STAGING & 0xFF000000) != SSM_B7_RAM_PREFIX || \
    (SSM_B7_TX_BUFFER & 0xFF000000) != SSM_B7_RAM_PREFIX || \
    (SSM_B7_TX_COUNT & 0xFF000000) != SSM_B7_RAM_PREFIX || \
    (SSM_B7_TX_COUNT & 1)
#error "SSM_B7_WRITE requires full RAM aliases and an aligned TX-count word"
#endif
#if !SSM_B7_RECV || !SSM_B7_SEND || !SSM_B7_NRC || !SSM_B7_FINAL || !SSM_B7_TRAILER || \
    (SSM_B7_RECV & 1) || (SSM_B7_SEND & 1) || (SSM_B7_NRC & 1) || \
    (SSM_B7_FINAL & 1) || SSM_B7_RECV >= 0x01000000 || \
    SSM_B7_SEND >= 0x01000000 || SSM_B7_NRC >= 0x01000000 || \
    SSM_B7_FINAL >= 0x01000000 || SSM_B7_TRAILER >= 0x01000000
#error "SSM_B7_WRITE helper addresses must be verified SH-2E ROM addresses"
#endif
#if !((SSM_B7_RX_STAGING + SSM_B7_MAX_WRITE_BYTES + 4 <= pRamHoleStart) || \
      (SSM_B7_RX_STAGING > pRamHoleEnd)) || \
    !((SSM_B7_TX_BUFFER + 2 <= pRamHoleStart) || (SSM_B7_TX_BUFFER > pRamHoleEnd)) || \
    !((SSM_B7_TX_COUNT + 2 <= pRamHoleStart) || (SSM_B7_TX_COUNT > pRamHoleEnd))
#error "SSM_B7_WRITE scratch buffers overlap the MerpMod RAM hole"
#endif

typedef char ssm_b7_requires_32bit_long[(sizeof(unsigned long) == 4) ? 1 : -1];
/* Current layout has a four-byte RamHole prefix before RamVariables. This
 * offset relation alone is not authoritative: verify_ssm_b7.py also checks
 * the actual linked ROMtoRAMArrayOffset and MaxDynRAMTables pointers.
 */
typedef char ssm_b7_window_layout_must_match[
    (((pRamHoleStart + __builtin_offsetof(RamVariables, MaxDynRAMTables)) & 0x00FFFFFF)
     == SSM_B7_WINDOW_START) ? 1 : -1];

extern void RamtuneWriteSvc(void);
extern const unsigned char RamtuneWriteSvcEnd[];
#endif
#endif

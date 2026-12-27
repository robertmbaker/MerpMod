// AZ1G202G addresses for SsmExtendedRead.c
// License: GPL-3.0-or-later

// Stock functions
#define sSsmXrReceive (0x0007BA82)
#define sSsmXrQueue (0x0007BA1E)
#define sSsmXrReject (0x0007767E)
#define sSsmXrFinish (0x0007B4EE)

// Stock tables
#define dSsmXrGetters (0x0005A870)
#define dSsmXrTrailer (0x0007A538)

// First identifier that is not a stock parameter, and end of flash
#define SSMXR_ID_LIMIT (0x00000350)
#define SSMXR_FLASH_END (0x00100000)

// A8 entry in the dispatch table, and the handler it holds in the stock ROM
#define hSsmXrDispatch (0x0007A5F8)
#define sSsmXrStockHandler (0x000790A0)

// RAM owned by the stock A8 handler (end is exclusive)
#define pSsmXrScratchStart (0xFFFFA1F0)
#define pSsmXrScratchEnd (0xFFFFA344)

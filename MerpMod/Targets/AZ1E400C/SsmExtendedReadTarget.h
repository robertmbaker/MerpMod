// AZ1E400C addresses for SsmExtendedRead.c
// License: GPL-3.0-or-later

// Stock functions
#define sSsmXrReceive (0x00078ADE)
#define sSsmXrQueue (0x00078A7A)
#define sSsmXrReject (0x0007468E)
#define sSsmXrFinish (0x0007854A)

// Stock tables
#define dSsmXrGetters (0x000586AC)
#define dSsmXrTrailer (0x0007759C)

// First identifier that is not a stock parameter, and end of flash
#define SSMXR_ID_LIMIT (0x00000350)
#define SSMXR_FLASH_END (0x00100000)

// A8 entry in the dispatch table, and the handler it holds in the stock ROM
#define hSsmXrDispatch (0x0007765C)
#define sSsmXrStockHandler (0x000760B0)

// RAM owned by the stock A8 handler (end is exclusive)
#define pSsmXrScratchStart (0xFFFF9FB4)
#define pSsmXrScratchEnd (0xFFFFA108)

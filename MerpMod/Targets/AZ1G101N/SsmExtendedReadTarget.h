// AZ1G101N addresses for SsmExtendedRead.c
// License: GPL-3.0-or-later

// Stock functions
#define sSsmXrReceive (0x00079AA2)
#define sSsmXrQueue (0x00079A3E)
#define sSsmXrReject (0x0007569E)
#define sSsmXrFinish (0x0007950E)

// Stock tables
#define dSsmXrGetters (0x0005958C)
#define dSsmXrTrailer (0x00078558)

// First identifier that is not a stock parameter, and end of flash
#define SSMXR_ID_LIMIT (0x00000350)
#define SSMXR_FLASH_END (0x00100000)

// A8 entry in the dispatch table, and the handler it holds in the stock ROM
#define hSsmXrDispatch (0x00078618)
#define sSsmXrStockHandler (0x000770C0)

// RAM owned by the stock A8 handler (end is exclusive)
#define pSsmXrScratchStart (0xFFFFA034)
#define pSsmXrScratchEnd (0xFFFFA188)

// AZ1G900C addresses for SsmExtendedRead.c
// License: GPL-3.0-or-later

// Stock functions
#define sSsmXrReceive (0x000799F2)
#define sSsmXrQueue (0x0007998E)
#define sSsmXrReject (0x0007559A)
#define sSsmXrFinish (0x0007945E)

// Stock tables
#define dSsmXrGetters (0x00059368)
#define dSsmXrTrailer (0x000784A8)

// First identifier that is not a stock parameter, and end of flash
#define SSMXR_ID_LIMIT (0x00000350)
#define SSMXR_FLASH_END (0x00100000)

// A8 entry in the dispatch table, and the handler it holds in the stock ROM
#define hSsmXrDispatch (0x00078568)
#define sSsmXrStockHandler (0x00076FBC)

// RAM owned by the stock A8 handler (end is exclusive)
#define pSsmXrScratchStart (0xFFFFA060)
#define pSsmXrScratchEnd (0xFFFFA1B4)

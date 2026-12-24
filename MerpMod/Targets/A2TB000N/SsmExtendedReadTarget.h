// A2TB000N addresses for SsmExtendedRead.c
// Copyright (C) 2026 Robert Baker. License: GPL-3.0-or-later

// Stock functions
#define sSsmXrReceive (0x00096842)
#define sSsmXrQueue (0x000967DE)
#define sSsmXrReject (0x000929D4)
#define sSsmXrFinish (0x000962AE)

// Stock tables
#define dSsmXrGetters (0x0006161C)
#define dSsmXrTrailer (0x00093FFC)

// First identifier that is not a stock parameter, and end of flash
#define SSMXR_ID_LIMIT (0x00000350)
#define SSMXR_FLASH_END (0x00100000)

// A8 entry in the dispatch table, and the handler it holds in the stock ROM
#define hSsmXrDispatch (0x00093F28)
#define sSsmXrStockHandler (0x000939D8)

// RAM owned by the stock A8 handler (end is exclusive)
#define pSsmXrScratchStart (0xFFFFA960)
#define pSsmXrScratchEnd (0xFFFFAAB4)

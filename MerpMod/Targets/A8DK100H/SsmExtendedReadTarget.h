// A8DK100H addresses for SsmExtendedRead.c
// Copyright (C) 2026 Robert Baker. License: GPL-3.0-or-later

// Stock functions
#define sSsmXrReceive (0x0007A9F2)
#define sSsmXrQueue (0x0007A98E)
#define sSsmXrReject (0x00076D28)
#define sSsmXrFinish (0x0007A45E)

// Stock tables
#define dSsmXrGetters (0x000567EC)
#define dSsmXrTrailer (0x000784B8)

// First identifier that is not a stock parameter, and end of flash
#define SSMXR_ID_LIMIT (0x00000350)
#define SSMXR_FLASH_END (0x00100000)

// A8 entry in the dispatch table, and the handler it holds in the stock ROM
#define hSsmXrDispatch (0x000783E4)
#define sSsmXrStockHandler (0x00077B90)

// RAM owned by the stock A8 handler (end is exclusive)
#define pSsmXrScratchStart (0xFFFF95F0)
#define pSsmXrScratchEnd (0xFFFF9744)

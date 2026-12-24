// A2UI001L addresses for SsmExtendedRead.c
// Copyright (C) 2026 Robert Baker. License: GPL-3.0-or-later

// Stock functions
#define sSsmXrReceive (0x00091F76)
#define sSsmXrQueue (0x00091F12)
#define sSsmXrReject (0x0008E16C)
#define sSsmXrFinish (0x000919E2)

// Stock tables
#define dSsmXrGetters (0x0005C664)
#define dSsmXrTrailer (0x0008F76C)

// First identifier that is not a stock parameter, and end of flash
#define SSMXR_ID_LIMIT (0x00000350)
#define SSMXR_FLASH_END (0x00100000)

// A8 entry in the dispatch table, and the handler it holds in the stock ROM
#define hSsmXrDispatch (0x0008F698)
#define sSsmXrStockHandler (0x0008F170)

// RAM owned by the stock A8 handler (end is exclusive)
#define pSsmXrScratchStart (0xFFFFA700)
#define pSsmXrScratchEnd (0xFFFFA854)

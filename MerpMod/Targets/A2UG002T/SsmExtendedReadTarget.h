// A2UG002T addresses for SsmExtendedRead.c
// Copyright (C) 2026 Robert Baker. License: GPL-3.0-or-later

// Stock functions
#define sSsmXrReceive (0x0007D7FA)
#define sSsmXrQueue (0x0007D796)
#define sSsmXrReject (0x00079CC0)
#define sSsmXrFinish (0x0007D266)

// Stock tables
#define dSsmXrGetters (0x00059A50)
#define dSsmXrTrailer (0x0007B2C0)

// First identifier that is not a stock parameter, and end of flash
#define SSMXR_ID_LIMIT (0x00000350)
#define SSMXR_FLASH_END (0x00100000)

// A8 entry in the dispatch table, and the handler it holds in the stock ROM
#define hSsmXrDispatch (0x0007B1EC)
#define sSsmXrStockHandler (0x0007ACC4)

// RAM owned by the stock A8 handler (end is exclusive)
#define pSsmXrScratchStart (0xFFFF9EF8)
#define pSsmXrScratchEnd (0xFFFFA04C)

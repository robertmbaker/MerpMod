// AZ1N100M addresses for SsmExtendedRead.c
// Copyright (C) 2026 Robert Baker. License: GPL-3.0-or-later

// 0xD7500 holds stock data in this ROM; see section SsmExtendedReadLocal in AZ1N100M.txt
#define SSMXR_ROM_START (0x000DC200)

// Stock functions
#define sSsmXrReceive (0x0008A8F2)
#define sSsmXrQueue (0x0008A88E)
#define sSsmXrReject (0x000862BE)
#define sSsmXrFinish (0x0008A35E)

// Stock tables
#define dSsmXrGetters (0x0006698C)
#define dSsmXrTrailer (0x000893BC)

// First identifier that is not a stock parameter, and end of flash
#define SSMXR_ID_LIMIT (0x00000350)
#define SSMXR_FLASH_END (0x00100000)

// A8 entry in the dispatch table, and the handler it holds in the stock ROM
#define hSsmXrDispatch (0x0008947C)
#define sSsmXrStockHandler (0x00087CF0)

// RAM owned by the stock A8 handler (end is exclusive)
#define pSsmXrScratchStart (0xFFFFA6C4)
#define pSsmXrScratchEnd (0xFFFFA818)

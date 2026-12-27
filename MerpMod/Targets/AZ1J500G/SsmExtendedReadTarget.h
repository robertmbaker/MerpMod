// AZ1J500G addresses for SsmExtendedRead.c
// Copyright (C) 2026 Robert Baker. License: GPL-3.0-or-later

// 0xD7500 holds stock data in this ROM; see section SsmExtendedReadLocal in AZ1J500G.txt
#define SSMXR_ROM_START (0x000D7C00)

// Stock functions
#define sSsmXrReceive (0x0007E9DE)
#define sSsmXrQueue (0x0007E97A)
#define sSsmXrReject (0x0007A4FA)
#define sSsmXrFinish (0x0007E44A)

// Stock tables
#define dSsmXrGetters (0x0005C71C)
#define dSsmXrTrailer (0x0007D4A8)

// First identifier that is not a stock parameter, and end of flash
#define SSMXR_ID_LIMIT (0x00000350)
#define SSMXR_FLASH_END (0x00100000)

// A8 entry in the dispatch table, and the handler it holds in the stock ROM
#define hSsmXrDispatch (0x0007D568)
#define sSsmXrStockHandler (0x0007BF2C)

// RAM owned by the stock A8 handler (end is exclusive)
#define pSsmXrScratchStart (0xFFFFA190)
#define pSsmXrScratchEnd (0xFFFFA2E4)

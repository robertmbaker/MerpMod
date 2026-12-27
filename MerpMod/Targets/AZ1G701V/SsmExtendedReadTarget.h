// AZ1G701V addresses for SsmExtendedRead.c
// Copyright (C) 2026 Robert Baker. License: GPL-3.0-or-later

// 0xD7500 holds stock data in this ROM; see section SsmExtendedReadLocal in AZ1G701V.txt
#define SSMXR_ROM_START (0x000D7C00)

// Stock functions
#define sSsmXrReceive (0x0008D1AE)
#define sSsmXrQueue (0x0008D14A)
#define sSsmXrReject (0x00088946)
#define sSsmXrFinish (0x0008CC1A)

// Stock tables
#define dSsmXrGetters (0x0005D714)
#define dSsmXrTrailer (0x0008BA34)

// First identifier that is not a stock parameter, and end of flash
#define SSMXR_ID_LIMIT (0x00000350)
#define SSMXR_FLASH_END (0x00100000)

// A8 entry in the dispatch table, and the handler it holds in the stock ROM
#define hSsmXrDispatch (0x0008BB00)
#define sSsmXrStockHandler (0x0008A4B8)

// RAM owned by the stock A8 handler (end is exclusive)
#define pSsmXrScratchStart (0xFFFFA77C)
#define pSsmXrScratchEnd (0xFFFFA8D0)

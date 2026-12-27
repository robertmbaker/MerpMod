// AZ1G301F addresses for SsmExtendedRead.c
// Copyright (C) 2026 Robert Baker. License: GPL-3.0-or-later

// 0xD7500 holds stock data in this ROM; see section SsmExtendedReadLocal in AZ1G301F.txt
#define SSMXR_ROM_START (0x000D8400)

// Stock functions
#define sSsmXrReceive (0x00075ECE)
#define sSsmXrQueue (0x00075E6A)
#define sSsmXrReject (0x00071AD2)
#define sSsmXrFinish (0x0007593A)

// Stock tables
#define dSsmXrGetters (0x000551E4)
#define dSsmXrTrailer (0x00074984)

// First identifier that is not a stock parameter, and end of flash
#define SSMXR_ID_LIMIT (0x00000350)
#define SSMXR_FLASH_END (0x00100000)

// A8 entry in the dispatch table, and the handler it holds in the stock ROM
#define hSsmXrDispatch (0x00074A44)
#define sSsmXrStockHandler (0x000734EC)

// RAM owned by the stock A8 handler (end is exclusive)
#define pSsmXrScratchStart (0xFFFF9F08)
#define pSsmXrScratchEnd (0xFFFFA05C)

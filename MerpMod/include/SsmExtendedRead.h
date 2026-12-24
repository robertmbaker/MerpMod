/*
	SSM service A8 replacement: parameter, flash and RAM reads.

	Copyright (C) 2026 Robert Baker

	This program is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.
*/

#ifndef __SSM_EXTENDED_READ__
#define __SSM_EXTENDED_READ__

/*
	Feature switch. Off unless the target header (or a -D option) sets it to 1.
	Include this file after EcuHacks.h so that the target header is seen first.
*/
#ifndef SSM_EXTENDED_READ
#define SSM_EXTENDED_READ 0
#endif

#if SSM_EXTENDED_READ

/* Found in Targets/<CALID>/. A target without this file is unsupported. */
#include "SsmExtendedReadTarget.h"

#if !defined(sSsmXrReceive) || !defined(sSsmXrQueue) || \
    !defined(sSsmXrReject) || !defined(sSsmXrFinish)
#error "SsmExtendedReadTarget.h: a stock SSM helper address is missing"
#endif
#if !defined(dSsmXrGetters) || !defined(dSsmXrTrailer)
#error "SsmExtendedReadTarget.h: a stock SSM table address is missing"
#endif
#if !defined(SSMXR_ID_LIMIT) || !defined(SSMXR_FLASH_END)
#error "SsmExtendedReadTarget.h: an identifier limit is missing"
#endif
#if !defined(hSsmXrDispatch) || !defined(sSsmXrStockHandler)
#error "SsmExtendedReadTarget.h: the A8 dispatch hook is missing"
#endif
#if !defined(pSsmXrScratchStart) || !defined(pSsmXrScratchEnd)
#error "SsmExtendedReadTarget.h: the scratch RAM range is missing"
#endif

/* Everything the feature adds to flash goes here; see LinkerScript.txt. */
#define SSMXR_CODE __attribute__ ((section ("SsmExtendedRead"),aligned(4)))

void SsmExtendedRead(unsigned long lengthArg) SSMXR_CODE;

/* First and last byte of the section, from LinkerScript.txt. Use the addresses only. */
extern const char SsmExtendedReadFirst[];
extern const char SsmExtendedReadLast[];

#endif
#endif

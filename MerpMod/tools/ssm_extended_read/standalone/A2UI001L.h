// A2UI001L target for a build that contains only the SSM extended read patch.
// Copyright (C) 2026 Robert Baker. License: GPL-3.0-or-later
//
// Every other MerpMod feature is left undefined, which the sources treat as off.
// MOD_VERSION equals the stock revision, so the calibration ID does not change.

#define ECU_IDENTIFIER 4B12785207
#define ECU_CALID_BASE A2UI
#define ECU_CALID_REV 001L
#define ECU_CALIBRATION_ID CONCAT(ECU_CALID_BASE, ECU_CALID_REV)
#define ECU_IDENTIFIER_CHARS (10)
#define ECU_CALIBRATION_CHARS (8)

#define MOD_VERSION 001L
#define MOD_YEAR 26
#define MOD_MONTH 12
#define MOD_DAY 24

#define dCalId (0x00002000)
#define dEcuId (0x000D2658)
#define pRamHoleStart (0xFFFFB500)

#ifndef SSM_EXTENDED_READ
#define SSM_EXTENDED_READ 1
#endif

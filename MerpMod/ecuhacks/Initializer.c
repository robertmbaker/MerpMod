/*
	Copyright (C) 2012-2013 Merrill A. Myers III merrillamyersiii@gmail.com

    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.
*/

#include "EcuHacks.h"

void (*MemoryResetHooked)() __attribute__ ((section ("RomHole_Functions"))) = (void(*)()) sMemoryReset;

#if defined(RAM_SETTINGS_CHECK) || defined(TIMING_POLF_OWN_HOOKS_ONLY)
void RefreshDerivedRam() ROMCODE __attribute__ ((optimize("Os")));
#endif

void Initializer()
{
	MemoryResetHooked();
#if RAM_PERSIST
	InitRamVariables();
#else
	ResetRamVariables();
#endif
#if defined(RAM_SETTINGS_CHECK) || defined(TIMING_POLF_OWN_HOOKS_ONLY)
	RefreshDerivedRam();
#endif

#if PROG_MODE
	//Check every init for test mode switch (entering OEM test mode)
	//If entering OEM test mode, disable programming mode to stop CEL flash
	if(TestTestModeSwitch())
	{
		pRamVariables.ProgModeStatus = ProgModeDisabled;
	}
	else
	{
		pRamVariables.ProgModeStatus = ProgModeEnabled;
	}
#endif

}

void ResetRamVariables()
{
	ClearRamVariables((long*)&pRamVariables, (long*)pRamHoleEnd);
	PopulateRamVariables();
}

// Persistent RAM is only valid for the image that wrote it. The ECU ID is the same in every
// build and tune of a target, so where the target names its ROM checksum word, use that:
// flashing any different image then loads that image's own defaults.
#ifdef dRomChecksum
#define RAM_IMAGE_ID (*(long*)dRomChecksum)
#else
#define RAM_IMAGE_ID (*(long*)dEcuId)
#endif

#ifdef RAM_SETTINGS_CHECK
// RAM keeps the settings and the RAM tuned tables between drives. A low battery can damage part
// of it, so they carry a checksum. EcuHacksMain adds up a small piece per call and stores the sum
// after each full pass; the initializer adds up everything at once and loads the defaults if it
// differs. The odd multiplier and pieces of at most 16 bits catch every error of one or two bits.
// Values the hacks calculate are not covered. A setting changed less than one pass before
// power is lost also gives the defaults. Damage while the ECU runs is not detected.
#if !RAM_PERSIST || !DYN_RAMTUNING || !defined(REVLIM_CLUTCH_SPEED_LIMITS)
#error "RAM_SETTINGS_CHECK needs RAM_PERSIST, DYN_RAMTUNING and REVLIM_CLUTCH_SPEED_LIMITS"
#endif

typedef struct { unsigned short offset, length; } RamCheckRange;
#define RAM_RANGE(first, last) { __builtin_offsetof(RamVariables, first), \
	__builtin_offsetof(RamVariables, last) + sizeof(((RamVariables*)0)->last) - __builtin_offsetof(RamVariables, first) }

// Add every new setting that persists here. Leave out what the hacks calculate themselves, for example
// ValetMode (UpdateFailSafes): it would load the defaults after a key cycle although nothing is damaged.
RamCheckRange RamCheckRanges[] __attribute__ ((section ("RomHole_Functions"))) =
{
	RAM_RANGE(MapSwitch, MapSwitch),         // 0: only while no input drives it
	RAM_RANGE(MapBlendRatio, MapBlendRatio), // 1: only while no input drives it
	RAM_RANGE(MapBlendingInputMode, FuelPressureInputMode),
	RAM_RANGE(FuelingLookupMAPLoad, AVCSLookupMAPLoad),
	RAM_RANGE(MafMode, MafMode),
	RAM_RANGE(RevLimMode, FlatFootShiftMode),
	RAM_RANGE(RedLineCut, LaunchControlHyst),
	RAM_RANGE(FlatFootShiftRpmThreshold, FlatFootShiftSpeedThreshold),
	RAM_RANGE(LCTimingMode, TimingHackEnabled),
	RAM_RANGE(LCTimingLock, LCTimingLock),
	RAM_RANGE(LCTimingRetardMultiplier, LCTimingRetardMultiplier),
	RAM_RANGE(LCFuelMode, PolfHackEnabled),
	RAM_RANGE(LCFuelLock, LCFuelEnrichMultiplier),
	RAM_RANGE(BoostHackEnable, BoostHackEnable)
};
#define RAM_RANGES (sizeof(RamCheckRanges) / sizeof(RamCheckRanges[0]))
#define RAM_TABLE_START ((unsigned short*)&pRamVariables.ROMtoRAMArrayOffset)
#define RAM_TABLE_END ((unsigned short*)(pRamHoleEnd + 1))
#define RAM_TABLE_WORDS 32 // 16 bit words per step
#define RAM_CHECK_STEPS 8  // per EcuHacksMain call (every 64 ms on A2TB000N): a full pass takes 10 calls

// Adds up one piece. Returns 1 when RamCheckRunning holds the sum of a full pass.
unsigned char RamCheckStep() ROMCODE __attribute__ ((optimize("Os")));
unsigned char RamCheckStep()
{
	unsigned char step = pRamVariables.SDInitFlag;
	unsigned long sum = pRamVariables.RamCheckRunning;
	unsigned char done = 0;

	if (step == 0)
		sum = RAM_IMAGE_ID;

	if (step < RAM_RANGES)
	{
		if (!((step == 0 && pRamVariables.MapSwitchingInputMode != MapSwitchingInputModeUndefined)
		|| (step == 1 && pRamVariables.MapBlendingInputMode != MapBlendingInputModeUndefined)))
		{
			unsigned char *p = (unsigned char*)&pRamVariables + RamCheckRanges[step].offset;
			unsigned char *end = p + RamCheckRanges[step].length;
			while (p < end)
				sum = (sum + *p++) * 31;
		}
	}
	else
	{
		unsigned short *p = RAM_TABLE_START + (step - RAM_RANGES) * RAM_TABLE_WORDS;
		unsigned short *end = p + RAM_TABLE_WORDS;
		if (end >= RAM_TABLE_END)
		{
			end = RAM_TABLE_END;
			done = 1;
		}
		while (p < end)
			sum = (sum + *p++) * 31;
	}
	pRamVariables.RamCheckRunning = sum;
	pRamVariables.SDInitFlag = done ? 0 : step + 1;
	return done;
}

void RamCheckUpdate() __attribute__ ((optimize("Os")));
void RamCheckUpdate()
{
	unsigned char n;
	for (n = 0; n < RAM_CHECK_STEPS; n++)
		if (RamCheckStep())
			pRamVariables.RamCheckSum = pRamVariables.RamCheckRunning;
}

unsigned long RamCheckAll() ROMCODE __attribute__ ((optimize("Os")));
unsigned long RamCheckAll()
{
	pRamVariables.SDInitFlag = 0;
	while (!RamCheckStep());
	return pRamVariables.RamCheckRunning;
}
#endif

#if defined(RAM_SETTINGS_CHECK) || defined(TIMING_POLF_OWN_HOOKS_ONLY)
// Values the stock code reads before the hacks calculate them for the first time.
void RefreshDerivedRam()
{
#ifdef RAM_SETTINGS_CHECK
	// Driven by an input, so not in the checksum. The comparison is also false for a bad float.
	if (!(pRamVariables.MapBlendRatio >= 0.0f && pRamVariables.MapBlendRatio <= 1.0f))
		pRamVariables.MapBlendRatio = DefaultMapBlendRatio;
	if (pRamVariables.MapSwitch < MapSwitch1 || pRamVariables.MapSwitch > MapSwitch3)
		pRamVariables.MapSwitch = DefaultMapSwitch;
	InjectorHack();
#endif
#ifdef TIMING_POLF_OWN_HOOKS_ONLY
	// The knock routine runs before TimingHack.
	pRamVariables.FBKCRetardValue = *dFBKCRetardValue;
	pRamVariables.FBKCRetardValueAlternate = *dFBKCRetardValueAlternate;
#endif
}
#endif

void InitRamVariables()
{
	if(pRamVariables.ECUIdentifier != RAM_IMAGE_ID || pRamVariables.HardResetFlag == HardResetFlagEnabled
#ifdef RAM_SETTINGS_CHECK
	|| pRamVariables.RamCheckSum != RamCheckAll()
#endif
	)
	{
		ResetRamVariables();
	}
}

void ClearRamVariables(long *start, long *end)
{
	long *pend = end;
	long *pointy = start;
	while(pointy < pend)
	{
		*pointy = 0x00000000;
		pointy++;
	}
}

void PopulateRamVariables()
{

#if CRUISE_CONTROL
pRamVariables.CruiseResumeLast = TestCruiseResumeSwitch();
pRamVariables.CruiseCoastLast = TestCruiseCoastSwitch();
#endif

#if INJECTOR_HACKS
	//Injector Scalar init to default
	pRamVariables.InjectorScaling = *InjectorScalingOem;
#endif

#if SWITCH_HACKS
	pRamVariables.MapSwitch = DefaultMapSwitch;
	pRamVariables.MapBlendRatio = DefaultMapBlendRatio;
	pRamVariables.MapSwitchingInputMode = DefaultMapSwitchingInputMode;
	pRamVariables.MapBlendingInputMode = DefaultMapBlendingInputMode;
	pRamVariables.WideBandLambdaInputMode = WideBandLambdaInputMode;
	pRamVariables.FuelPressureInputMode = FuelPressureInputMode;
	pRamVariables.MapBlendOutOfRangeCounter = MapBlendCount;
	pRamVariables.LeanBoostCounter = LeanBoostDelay;
	pRamVariables.FuelPressureDeltaCounter = FuelPressureDeltaDelay;
	pRamVariables.WideBandLambda = 0;
	pRamVariables.FuelPressure = 0;
#endif

#if CAN_HACKS
	pRamVariables.initFunctionRun = 0;
	pRamVariables.sdTimer = 0;
	
	pRamVariables.rEthanolCAN = 0;
	pRamVariables.tFuelCAN = 0;
	
#endif 

#if PROG_MODE
	pRamVariables.ProgModeCurrentMode = 1;
	pRamVariables.ProgModeValueFlashes = 0;
	pRamVariables.ValetMode = ValetModeDisabled;
#endif

#if REVLIM_HACKS
	//Revlimit mode init
	if (pRamVariables.RevLimMode == RevLimModeUndefined)
	{
		pRamVariables.RevLimMode = DefaultRevLimMode;
	}
	//Init revlimit cuts
	pRamVariables.FlatFootShiftMode = DefaultFlatFootShiftMode;
	pRamVariables.RedLineCut = DefaultRedLineCut;
	pRamVariables.RedLineHyst = DefaultRedLineHyst;
	pRamVariables.FlatFootShiftHyst = DefaultFlatFootShiftHyst;
	pRamVariables.FlatFootShiftAutoDelta = DefaultFlatFootShiftAutoDelta;
	pRamVariables.FlatFootShiftStaticDelta = DefaultFlatFootShiftStaticDelta;
	pRamVariables.LaunchControlSpeedMax = DefaultLaunchControlSpeedMax;
	pRamVariables.LaunchControlCut = DefaultLaunchControlCut;
	pRamVariables.LaunchControlHyst = DefaultLaunchControlHyst;
	pRamVariables.FlatFootShiftSpeedThreshold = DefaultFlatFootShiftSpeedThreshold;
	pRamVariables.FlatFootShiftRpmThreshold = DefaultFlatFootShiftRpmThreshold;
	pRamVariables.ClutchSwitchLast = *pClutchFlags & ClutchBitMask;
#if !AUTO_TRANS
	RevLimReset();
#endif
#endif

#if VIN_HACKS
	VinCheck();
#endif

#if SPARK_HACKS
	//Init spark cut
	*LCSparkEventsToCut = DefaultLCSparkEventsToCut;
	*LCSparkEventsCutFrom = DefaultLCSparkEventsCutFrom;
#endif

#if POLF_HACKS
	pRamVariables.PolfHackEnabled = DefaultPolfHackEnabled;
	if (pRamVariables.LCFuelMode == LCFuelModeUndefined)
	{
		pRamVariables.LCFuelMode = DefaultLCFuelMode;
	}
	pRamVariables.LCFuelLock = DefaultLCFuelLock;
	pRamVariables.LCFuelEnrichMultiplier = DefaultLCFuelEnrichMultiplier;
	pRamVariables.FuelingLookupMAPLoad = DefaultFuelingLookupMAPLoad;
#endif

#if TIMING_HACKS
	pRamVariables.TimingHackEnabled = DefaultTimingHackEnabled;

	if (pRamVariables.LCTimingMode == LCTimingModeUndefined)
	{
		pRamVariables.LCTimingMode = DefaultLCTimingMode;
	}
	pRamVariables.LCTimingLock = DefaultLCTimingLock;
	pRamVariables.LCTimingRetardMultiplier = DefaultLCTimingRetardMultiplier;
	pRamVariables.TimingLookupMAPLoad = DefaultTimingLookupMAPLoad;
#endif

#if BOOST_HACKS
	pRamVariables.BoostHackEnable = DefaultBoostHackEnable;
#endif

#if SD_HACKS
	pRamVariables.MafMode = DefaultMafMode;
#endif

#if AVCS_HACKS
	pRamVariables.AVCSLookupMAPLoad = DefaultAVCSLookupMAPLoad;
#endif
#if RAM_HOLE_SCANNER
	pRamVariables.ScannedAddress = (pRamHoleStart - 0xFFFF0000);
#endif

#if DYN_RAMTUNING
    unsigned long *p;
    p = (unsigned long*) ((char*) pRamHoleEnd + 1);
    while(--p >= &(pRamVariables.MaxDynRAMTables)){
        *p = 0x00000000;
    }
    pRamVariables.ROMtoRAMArrayOffset = (pRamVariables.MaxDynRAMTables - 1)<<2; //doesn't matter for 0 case
    pRamVariables.MaxDynRAMTables = 0;
#endif

pRamVariables.ECUIdentifier = RAM_IMAGE_ID;
pRamVariables.HardResetFlag = HardResetFlagDisabled;
#ifdef RAM_SETTINGS_CHECK
pRamVariables.RamCheckSum = RamCheckAll();
#endif

}

#if VIN_HACKS

void VinCheck()
{
	//Init VIN
}

#endif
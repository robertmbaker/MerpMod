//stock ROM image info
#define ECU_IDENTIFIER 7442594007
#define ECU_CALID_BASE AZ1J
#define ECU_CALID_REV 500G
#define ECU_CALIBRATION_ID CONCAT(ECU_CALID_BASE, ECU_CALID_REV)
#define ECU_IDENTIFIER_CHARS (10)
#define ECU_CALIBRATION_CHARS (8)
#define AUTO_TRANS 0
#define SD_DMAP 0

//mod info
#define MOD_VERSION AM16
#define MOD_YEAR 21
#define MOD_MONTH 01
#define MOD_DAY 31

// Not bench tested. The SSM A8 extended read is on by default. B7 write, push and
// RAM_PERSIST are built only in a qualification build (SSM_PORT_TEST_BUILD=1). See PORT_NOTES.md.
#if defined(SSM_PORT_TEST_BUILD) && SSM_PORT_TEST_BUILD == 1
#define PORT_QUALIFICATION 1
#else
#define PORT_QUALIFICATION 0
#endif
#define SSM_B7_TARGET_VALIDATED 0
#ifndef SSM_EXTENDED_READ
#define SSM_EXTENDED_READ 1 // on by default
#endif
#ifndef SSM_B7_WRITE
#define SSM_B7_WRITE PORT_QUALIFICATION
#endif
#ifndef RLIVETUNER_DYNAMIC_PUSH
#define RLIVETUNER_DYNAMIC_PUSH PORT_QUALIFICATION // H-CAN mailboxes 29/30, 0x642/0x643
#endif
#ifndef RAM_PERSIST
#define RAM_PERSIST PORT_QUALIFICATION // keep the live-tuning region across soft reset
#endif

// HACK CONFIGURATION
#define MEMORY_HACKS 1
#define VIN_HACKS 0
#define VIN_TEST_LOG 0
#define SWITCH_HACKS 1
#define SD_HACKS 1
#define REVLIM_HACKS 1
#define LC_ADJ_HACKS 1
#define PROG_MODE 1
#define SPARK_HACKS 0
#define CEL_HACKS 1
#define BOOST_HACKS 1
#define TIMING_HACKS 1
#define POLF_HACKS 1
#define PGWG_HACKS 1
#define INJECTOR_HACKS 1
#define E85_HACKS 1
#define AVCS_HACKS 0
#define CAN_HACKS 1
// Stock uses HCAN0 mailboxes 1-19 (19 receives ID 0x51B). Mailbox 20 is free.
#define CUSTOM_CAN_ECA_MB 20
#define CUSTOM_CAN_SPARE_MCS mcsInactive // unused slots leave their mailbox alone
#define DYN_RAMTUNING 1
#define RAM_HOLE_SCANNER 0

#define EXPECTED_MAF_SENSOR 3.487375f
#define EXPECTED_MAF_SD 3.73053f

/////////////////////
// NonSpecific Rom Info and Routines
/////////////////////

#define dCalId (0x00002004)
#define dEcuId (0x000D5310)
#define dRomHoleStart (0x000E1000)
// Highest stock application variable is FFFFA7C0. Boot code uses [B4E0,B800) for
// received messages; its stack starts at BFA0, so the hole ends below BF20.
#define pRamHoleStart (0xFFFFA7E0)
#define pRamHoleEnd (0xFFFFBEFF)
#define sPull2DFloat (0x000BE774)
#define sPull3DFloat (0x000BE828)

/////////////////////
// Switch Hacks
/////////////////////

#define pSiDrive ((unsigned char*)0xFFFF6186)
#define pTGVLeftVoltage ((unsigned short*)0xFFFF4046)
#define pTGVRightVoltage ((unsigned short*)0xFFFF403A)
#define pRearO2Voltage ((float*)0xFFFF43FC)
#define sShortToFloat (0x000BE4DC)
#define hPull2DTipInEnrich (0x35878)
#define tTipInEnrich (0x8C388)
#define tTipInEnrich2 (0x8C39C)
#define hPull2DCrankingFuel (0x2C03C)
#define tCrankingFuelA (0x8B924)
#define tCrankingFuelB (0x8B938)
#define tCrankingFuelC (0x8B94C)
#define tCrankingFuelD (0x8B960)
#define tCrankingFuelE (0x8B974)
#define tCrankingFuelF (0x8B988)
#define hPull3DStartupEnrich1 (0x2CEB4)
#define tStartupEnrich1Cruise (0x8C618)
#define tStartupEnrich1NonCruise (0x8C5FC)
#define hPull2DStartupEnrich2 (0x2CD44)
#define tStartupEnrich2_1A (0x8B9F8)
#define tStartupEnrich2_1B (0x8BA34)
#define tStartupEnrich2_2A (0x8BA5C)
#define tStartupEnrich2_2B (0x8BA98)
#define hPull2DStartupEnrich3 (0x2C9CC)
#define tStartupEnrich3_1A (0x8B99C)
#define tStartupEnrich3_1B (0x8B9B0)
#define tStartupEnrich3_2A (0x8B9C4)
#define tStartupEnrich3_2B (0x8B9D8)
#define hPull2DFrontO2Scaling (0x51BC8)
#define tFrontO2Scaling (0x8E1E8)
#define tIntakeTempCompensation (0x8CBC8)
#define hPull2DIntakeTempCompensation (0x3A7F8)

/////////////////////
// Rev Limit Hack
/////////////////////

#define hRevLimDelete (0x000440F8)
#define sRevLimStart (0x000363E0)
#define sRevLimEnd (0x00036420)
#define pFlagsRevLim ((unsigned char*)0xFFFF76FC)
#define RevLimBitMask (0x01)

/////////////////////
// Speed Density Hack
/////////////////////

#define hMafCalc (0x000049E8)
#define sMafCalc (0x0000498C)

/////////////////////
// Injector Hack
/////////////////////

#define dInjectorScaling ((float*)0x000C7DDC)
#define hInjectorScaling (0x0002C704)

/////////////////////
// Cel Hacks
/////////////////////

#define sCelTrigger (0x0007FA40)
#define hCelSignal (0x0007FAC4)
#define pCelSignalOem ((unsigned char*)0xFFFF9C12)

/////////////////////
// Boost Hacks
/////////////////////

#define hPullTargetBoost (0x00013F48)
#define hTableTargetBoost (0x00013F44)
#define tTargetBoost (0x0008A208)

/////////////////////
// WGDC Hacks
/////////////////////

#define hPullWgdc (0x0001440C)
#define hWgdc (0x00043BF8)
#define sWgdc (0x00013C94)
#define hTableWgdcInitial (0x00014408)
#define tWgdcInitial (0x0008A1EC)
#define hTableWgdcMax (0x00014428)
#define tWgdcMax (0x0008A1D0)

/////////////////////
// Primary Open Loop Fueling Hacks
/////////////////////

#define pPolf4Byte (0xFFFF73EC)
#define hPull3DPolf (0x00031658)
// The original 0x42C98/0x313F2 pair belongs to another routine.
#define hPolf (0x0004411C)
#define sPolf (0x00031404)
#define pPolfEnrich (0xFFFF73EC)
#define tPolfKcaAlt (0x0008C688)
#define hTablePolfKcaAlt (0x00031654)
#define tPolfKcaBLo (0x0008C6DC)
#define hTablePolfKcaBLo (0x0003166C)
#define tPolfKcaBHi (0x0008C6F8)
#define hTablePolfKcaBHi (0x00031670)

/////////////////////
// Timing Hacks
/////////////////////

#define hBaseTiming (0x000441E0)
#define pBaseTiming (0xFFFF791C)
#define sBaseTiming (0x0003A444)
#define hPull3DTiming (0x0003A6E4)
#define tBaseTimingPCruise (0x0008D204)
#define hTableBaseTimingPCruise (0x0003A6E0)
#define tBaseTimingPNonCruise (0x0008D220)
#define hTableBaseTimingPNonCruise (0x0003A6EC)
#define tBaseTimingRCruiseAvcs (0x0008D23C)
#define hTableBaseTimingRCruiseAvcs (0x0003A6E8)
#define tBaseTimingRNonCruiseAvcs (0x0008D258)
#define hTableBaseTimingRNonCruiseAvcs (0x0003A6F0)
#define pKcaIam (0xFFFF7C44)
#define hFBKCRetardValue (0x3E4B0)
#define dFBKCRetardValue ((float*)0xCE790)
#define hFBKCRetardValueAlternate (0x3E240)
#define dFBKCRetardValueAlternate ((float*)0xCE7A0)

/////////////////////
// AVCS Hacks
/////////////////////

#define tIntakeAVCSCruise (0x0008E784)
#define tIntakeAVCSNonCruise (0x0008E7A0)
#define tExhaustAVCSCruise (0x0008E848)
#define tExhaustAVCSNonCruise (0x0008E864)
#define hPull3DIntakeAVCS (0x00059AAC)
#define hPull3DExhaustAVCS (0x0005B3EC)

/////////////////////
// Spark Cut
/////////////////////


/////////////////////
// Flags-Signals
/////////////////////

#define pResumeFlags ((unsigned char*)0xFFFF622B)
#define ResumeBitMask ((unsigned char)0x01)
#define pCoastFlags ((unsigned char*)0xFFFF622A)
#define CoastBitMask ((unsigned char)0x01)
#define pBrakeFlags ((unsigned char*)0xFFFF622C)
#define BrakeBitMask ((unsigned char)0x01)
#define pClutchFlags ((unsigned char*)0xFFFF683B)
#define ClutchBitMask ((unsigned char)0x01)
#define pTestModeFlags ((unsigned char*)0xFFFF6818)
#define TestModeBitMask ((unsigned char)0x01)
#define pDefogFlags ((unsigned char*)0xFFFF6833)
#define DefogBitMask ((unsigned char)0x01)
// High byte of the stored-data marker word: AA55 = valid, 4055 = clear learned
// values at next start (stock writers 0x53E04 and 0x53E26).
#define pSSMResetByte ((unsigned char*)0xFFFF305A)

/////////////////////
// NonSpecific Engine params
/////////////////////

#define pFbkc1 ((unsigned char*)0xFFFF6ADD)
#define pFbkc4 ((float*)0xFFFF7BD4)
#define pIam1 ((unsigned char*)0xFFFF6ADF)
#define pIam4 ((float*)0xFFFF2DE4)
#define pEngineSpeed ((float*)0xFFFF688C)
#define pVehicleSpeed ((float*)0xFFFF6868)
#define pCoolantTemp ((float*)0xFFFF4140)
#define pAtmoPress ((float*)0xFFFF6B00)
#define pManifoldAbsolutePressure ((float*)0xFFFF6470)
#define pManifoldRelativePressure ((float*)0xFFFF6474)
#define pInjectorPulseWidth ((float*)0xFFFF77D0)
#define pInjectorLatency ((float*)0xFFFF6EC8)
#define pIntakeAirTemp ((float*)0xFFFF4128)
// Processed temperatures, not aliases for the raw sensor floats above.
#define pIntakeChargeTemp ((float*)0xFFFF65C0)
#define pEngineCoolantTemperature ((float*)0xFFFF65B4)
#define pMassAirFlow ((float*)0xFFFF40B4)
#define pMafSensorVoltage ((short*)0xFFFF4042)
#define pEngineLoad ((float*)0xFFFF664C)
#define pReqTorque ((float*)0xFFFF7F38)
#define pThrottlePlate ((float*)0xFFFF6540)
#define pCurrentGear ((unsigned char*)0xFFFF6A79)
#define pAf1Res ((float*)0xFFFF40C8)

/////////////////////
// OBD Experimental stuff
/////////////////////

#define pObdVinDirect ((unsigned char*)0xFFFF2004)

/////////////////////
// New Definitions
/////////////////////

#define dLoadSmoothingA (0x000C2A1C)
#define dLoadSmoothingB (0x000C2A18)
#define dLoadSmoothingAlt (0x000C2A14)
#define dLoadSmoothingFinal (0x000C2A28)

/////////////////////
// Memory Reset
/////////////////////

#define sMemoryReset (0x000100C0)
#define hMemoryReset (0x0000FB18)
#define pMemoryResetLimit (0xFFFFBF9F)
#define hMemoryResetLimit (0x00011A64)

/////////////////////
// Dynamic RAM Tuning
/////////////////////

#define hPull2DFloatRamInjectStart (0x000BE77C)
#define hPull2DFloatRamInjectEnd (0x000BE7A4)
#define hPull3DFloatRamInjectStart (0x000BE830)
#define hPull3DFloatRamInjectEnd (0x000BE854)

// SSM B7 RAM write. The A8 addresses are in SsmExtendedReadTarget.h.
#define SSM_B7_ROM_START 0x000D8000
#define SSM_B7_ROM_LIMIT 0x000D8114
#define SSM_B7_DISPATCH_PTR 0x0007D58C
#define SSM_B7_ORIGINAL_HANDLER 0x0007C168
#define SSM_B7_RAM_START 0xFFFF3000
#define SSM_B7_RAM_END 0xFFFFBFFF
#define SSM_B7_RX_STAGING 0xFFFFA192
#define SSM_B7_TX_BUFFER 0xFFFFA28F
#define SSM_B7_TX_COUNT 0xFFFFA2E4
// From ROMtoRAMArrayOffset (taken from the link) to one past pRamHoleEnd.
#define SSM_B7_WINDOW_START 0x00FFA954
#define SSM_B7_WINDOW_END 0x00FFBF00
#define SSM_B7_RECV 0x0007E9DE
#define SSM_B7_SEND 0x0007E97A
#define SSM_B7_NRC 0x0007A4FA
#define SSM_B7_FINAL 0x0007E44A
#define SSM_B7_TRAILER 0x0007D4A8

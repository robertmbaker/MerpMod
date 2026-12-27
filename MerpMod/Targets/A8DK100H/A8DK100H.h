//stock ROM image info
#define ECU_IDENTIFIER 4E52504007
#define ECU_CALID_BASE A8DK
#define ECU_CALID_REV 100H
#define ECU_CALIBRATION_ID CONCAT(ECU_CALID_BASE, ECU_CALID_REV)
#define ECU_IDENTIFIER_CHARS (10)
#define ECU_CALIBRATION_CHARS (8)
// Automatic: stock forces the automatic table set from the byte at C22B8 (0xAA). The legacy
// build had 0 here. See sRevLimEnd below: the stock rev limiter stays in charge.
#define AUTO_TRANS 1
#define SD_DMAP 0

//mod info
#define MOD_VERSION AM16
#define MOD_YEAR 26
#define MOD_MONTH 12
#define MOD_DAY 25

// HACK CONFIGURATION
#define MEMORY_HACKS 1
#define VIN_HACKS 0
#define VIN_TEST_LOG 0
#define SWITCH_HACKS 1
#define SD_HACKS 1
#define REVLIM_HACKS 1
#define LC_ADJ_HACKS 1
#define PROG_MODE 1
#define SPARK_HACKS 0 // spark-cut hook points are not located on this ROM
#define CEL_HACKS 1
#define BOOST_HACKS 1
#define TIMING_HACKS 1
#define POLF_HACKS 1
#define PGWG_HACKS 1
#define INJECTOR_HACKS 1
#define E85_HACKS 1
#define AVCS_HACKS 0
#define CAN_HACKS 1
#define DYN_RAMTUNING 1

// NOT BENCH TESTED: this ROM has passed offline checks only. The SSM A8 extended read, B7
// RAM write, Dynamic Push v2 and RAM persistence are on by default. See PORT_NOTES.md.
#ifndef RAM_PERSIST // preserve the reserved live-tuning region across soft reset
#define RAM_PERSIST 1
#endif
// Uses CustomCan mailboxes 29/30 (H-CAN 0x642 request / 0x643 data).
#ifndef RLIVETUNER_DYNAMIC_PUSH
#define RLIVETUNER_DYNAMIC_PUSH 1
#endif
#define RAM_HOLE_SCANNER 0

#define EXPECTED_MAF_SENSOR 3.301016f
#define EXPECTED_MAF_SD 3.73053f

/////////////////////
// NonSpecific Rom Info and Routines
/////////////////////

#define dCalId (0x00002000)
#define dEcuId (0x000CED94)
#define dRomHoleStart (0x000E1000)
// Stock application RAM ends with the byte at 9C4C (A2UI001L: AD38). Boot code
// uses [B4E0,B800) for received messages and a stack that starts at BFA0 and was
// seen down to BF20 on A2UI001L. A reset can change tables stored at B4E0-B7FF.
#define pRamHoleStart (0xFFFF9CA0)
#define pRamHoleEnd (0xFFFFBEFF)
#define sPull2DFloat (0x000020AC)
#define sPull3DFloat (0x00002160)

/////////////////////
// Switch Hacks
/////////////////////

// This ROM has no SI-Drive variable: pSiDrive stays undefined and the shared code skips it.
#define pTGVLeftVoltage ((unsigned short*)0xFFFF5C0E)
#define pTGVRightVoltage ((unsigned short*)0xFFFF5C10)
#define pRearO2Voltage ((float*)0xFFFF5CC4)
#define sShortToFloat (0x000025A4)
#define hPull2DTipInEnrich (0x00033240)
#define tTipInEnrich (0x00089CFC)
#define tTipInEnrich2 (0x00089CFC)
#define hPull2DCrankingFuel (0x0002B41C)
#define tCrankingFuelA (0x000897AC)
#define tCrankingFuelB (0x000897C0)
#define tCrankingFuelC (0x000897D4)
#define tCrankingFuelD (0x000897E8)
#define tCrankingFuelE (0x000897FC)
#define tCrankingFuelF (0x00089810)
#define hPull3DStartupEnrich1 (0x0002C050)
#define tStartupEnrich1Cruise (0x00089E78)
#define tStartupEnrich1NonCruise (0x00089E5C)
#define hPull2DStartupEnrich2 (0x0002BF24)
#define tStartupEnrich2_1A (0x00089880)
#define tStartupEnrich2_1B (0x000898A8)
#define tStartupEnrich2_2A (0x00089894)
#define tStartupEnrich2_2B (0x000898BC)
#define hPull2DStartupEnrich3 (0x0002BD48)
#define tStartupEnrich3_1A (0x00089830)
#define tStartupEnrich3_1B (0x00089844)
#define tStartupEnrich3_2A (0x00089858)
#define tStartupEnrich3_2B (0x0008986C)
#define hPull2DFrontO2Scaling (0x0000C138)
#define tFrontO2Scaling (0x0008B11C)
#define tIntakeTempCompensation (0x0008A2DC)
#define hPull2DIntakeTempCompensation (0x00038470)

/////////////////////
// Rev Limit Hack
/////////////////////

#define hRevLimDelete (0x000151A0)
#define sRevLimStart (0x00033DA0)
// SAFETY: with AUTO_TRANS 1 the shared RevLimCode() never sets or clears the fuel cut flag.
// RevLimHook() then continues here, so this must be the START of the stock limiter
// (33DA0-33DDB), or the engine has no rev limit. The limiter's exit is at 33DD6: do not
// use that value while AUTO_TRANS is 1.
#define sRevLimEnd (0x00033DA0)
#define pFlagsRevLim ((unsigned char*)0xFFFF7368)
#define RevLimBitMask (0x80)

/////////////////////
// Speed Density Hack
/////////////////////

#define hMafCalc (0x00008468)
#define sMafCalc (0x0000840C)

/////////////////////
// Injector Hack
/////////////////////

#define dInjectorScaling ((float*)0x000C7388)
#define hInjectorScaling (0x0002BB24)

/////////////////////
// Cel Hacks
/////////////////////

#define sCelTrigger (0x0007BCE4)
#define hCelSignal (0x0007BDFC)
#define pCelSignalOem ((unsigned char*)0xFFFF8F3A)

/////////////////////
// Boost Hacks
/////////////////////

// Stock boost and wastegate tables use throttle (6818) as X, not requested torque.
#define TARGETBOOST_THROTTLEPLATE 1
// Three stock tables exist in two sets. The set chosen when FF6ADE bit 0 is 1 (manual)
// holds 2x2 dummies here, so the hooks are on the automatic set (named by ECUFlash).
#define hPullTargetBoost (0x000185E8)
#define hTableTargetBoost (0x000185F0)
#define tTargetBoost (0x00088674)

/////////////////////
// WGDC Hacks
/////////////////////

#define hPullWgdc (0x00018A88)
#define hWgdc (0x00014D5C)
#define sWgdc (0x000180F8)
#define hTableWgdcInitial (0x00018A98)
#define tWgdcInitial (0x000885CC)
#define hTableWgdcMax (0x00018AE8)
#define tWgdcMax (0x00088604)

/////////////////////
// Primary Open Loop Fueling Hacks
/////////////////////

#define pPolf4Byte (0xFFFF71D4)
#define hPull3DPolf (0x00030AF8)
#define tPolf (0x00089ECC)
#define hTablePolf (0x00030B04)
#define hPolf (0x000151CC)
#define sPolf (0x000308C4)
#define pPolfEnrich (0xFFFF71D4)

/////////////////////
// Timing Hacks
/////////////////////

#define hBaseTiming (0x0001528C)
#define pBaseTiming (0xFFFF7528)
#define sBaseTiming (0x00037DCE)
#define hPull3DTiming (0x00037F38)
#define hTableBaseTiming (0x00037F3C)
// Single live timing table (8A628 next to it is a 2x2 dummy). The alias is only for a
// shared bench test that names the four-table layout; no hook uses it.
#define tBaseTimingPNonCruise tBaseTiming
#define tBaseTiming (0x0008A644)
#define pKcaIam (0xFFFF76C4)
#define hFBKCRetardValue (0x0003A6F8)
#define dFBKCRetardValue ((float*)0x000CAA78)
#define hFBKCRetardValueAlternate (0x0003A6D8)
#define dFBKCRetardValueAlternate ((float*)0x000CAA7C)

/////////////////////
// AVCS Hacks
/////////////////////


/////////////////////
// Spark Cut
/////////////////////


/////////////////////
// Flags-Signals
/////////////////////

// From the stock SSM switch getters: parameter 121 bits 5 (coast), 4 (resume),
// 3 (brake), 7 (clutch); 61 bit 5 (test mode); 64 bit 5 (rear defogger).
#define pResumeFlags ((unsigned char*)0xFFFF6566)
#define ResumeBitMask ((unsigned char)0x01)
#define pCoastFlags ((unsigned char*)0xFFFF6565)
#define CoastBitMask ((unsigned char)0x01)
#define pBrakeFlags ((unsigned char*)0xFFFF6567)
#define BrakeBitMask ((unsigned char)0x01)
#define pClutchFlags ((unsigned char*)0xFFFF6AE1)
#define ClutchBitMask ((unsigned char)0x80)
#define pTestModeFlags ((unsigned char*)0xFFFF6ADC)
#define TestModeBitMask ((unsigned char)0x20)
#define pDefogFlags ((unsigned char*)0xFFFF6ADF)
#define DefogBitMask ((unsigned char)0x20)
#define pSSMResetByte ((unsigned char*)0xFFFF2D5E)

/////////////////////
// NonSpecific Engine params
/////////////////////

#define pFbkc1 ((unsigned char*)0xFFFF6C64)
#define pFbkc4 ((float*)0xFFFF7680)
#define pIam1 ((unsigned char*)0xFFFF6C69)
#define pIam4 ((float*)0xFFFF2B0C)
#define pEngineSpeed ((float*)0xFFFF6B10)
#define pVehicleSpeed ((float*)0xFFFF6B00)
#define pCoolantTemp ((float*)0xFFFF5CB4)
#define pAtmoPress ((float*)0xFFFF8354)
#define pManifoldAbsolutePressure ((float*)0xFFFF6774)
#define pManifoldRelativePressure ((float*)0xFFFF6778)
#define pInjectorPulseWidth ((float*)0xFFFF73EC)
#define pInjectorLatency ((float*)0xFFFF7400)
#define pIntakeAirTemp ((float*)0xFFFF5CA4)
// Processed temperatures, proven from matching producer instruction streams.
// These are not aliases for the raw sensor floats above.
#define pIntakeChargeTemp ((float*)0xFFFF68B0)
#define pEngineCoolantTemperature ((float*)0xFFFF68A4)
#define pMassAirFlow ((float*)0xFFFF5CD8)
#define pMafSensorVoltage ((short*)0xFFFF5C02)
#define pEngineLoad ((float*)0xFFFF6924)
#define pReqTorque ((float*)0xFFFF7974)
// Final value (sensor fault fallback applied), as on A2UI001L. 6810 is its input.
#define pThrottlePlate ((float*)0xFFFF6818)
#define pCurrentGear ((unsigned char*)0xFFFF6C19)
#define pAf1Res ((float*)0xFFFF5F10)
#define pDeltaMap ((float*)0xFFFF6768)

/////////////////////
// OBD Experimental stuff
/////////////////////


/////////////////////
// New Definitions
/////////////////////

#define dLoadSmoothingA (0x000C247C)
#define dLoadSmoothingB (0x000C2480)
#define dLoadSmoothingFinal (0x000C248C)

/////////////////////
// Memory Reset
/////////////////////

#define sMemoryReset (0x0000FA6C)
#define hMemoryReset (0x0000DD28)
#define pMemoryResetLimit (0xFFFFBFBB)
#define hMemoryResetLimit (0x00012490)

/////////////////////
// Dynamic RAM Tuning
/////////////////////

#define hPull2DFloatRamInjectStart (0x000020B4)
#define hPull2DFloatRamInjectEnd (0x000020DC)
#define hPull3DFloatRamInjectStart (0x00002168)
#define hPull3DFloatRamInjectEnd (0x0000218C)

/////////////////////
// SSM services (both replace a dispatch pointer, see PORT_NOTES.md)
/////////////////////

// VALIDATED means bench tested; OFFLINE_CHECKED lets B7 build on offline checks alone.
#define SSM_B7_TARGET_VALIDATED 0
#define SSM_B7_OFFLINE_CHECKED 1
// A8 is SsmExtendedRead.c with SsmExtendedReadTarget.h.
#ifndef SSM_EXTENDED_READ
#define SSM_EXTENDED_READ 1
#endif
#ifndef SSM_B7_WRITE
#define SSM_B7_WRITE 1
#endif
#define SSM_B7_ROM_START 0x000FF9E0
#define SSM_B7_ROM_LIMIT 0x000FFAF8
#define SSM_B7_DISPATCH_PTR 0x00078408
#define SSM_B7_ORIGINAL_HANDLER 0x00077DDC
#define SSM_B7_RAM_START 0xFFFF3000
#define SSM_B7_RAM_END 0xFFFFBFFF
#define SSM_B7_RX_STAGING 0xFFFF95F2
#define SSM_B7_TX_BUFFER 0xFFFF96EF
// Stock B8 handler (77E18) stores its reply length here (77EDE) and reloads it (77EFA).
#define SSM_B7_TX_COUNT 0xFFFF9748
// Linked ROMtoRAMArrayOffset to hole end + 1; checked by the linker script and gate.
#define SSM_B7_WINDOW_START 0x00FF9E14
#define SSM_B7_WINDOW_END 0x00FFBF00
#define SSM_B7_RECV 0x0007A9F2
#define SSM_B7_SEND 0x0007A98E
#define SSM_B7_NRC 0x00076D28
#define SSM_B7_FINAL 0x0007A45E
#define SSM_B7_TRAILER 0x000784B8

//stock ROM image info
#define ECU_IDENTIFIER 4B52584207
#define ECU_CALID_BASE A2UG
#define ECU_CALID_REV 002T
#define ECU_CALIBRATION_ID CONCAT(ECU_CALID_BASE, ECU_CALID_REV)
#define ECU_IDENTIFIER_CHARS (10)
#define ECU_CALIBRATION_CHARS (8)
#define AUTO_TRANS 0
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

// NOT BENCH TESTED. The SSM A8 extended read is on by default. RAM persistence, SSM B7
// write and push logging are only built for qualification (SSM_PORT_TEST_BUILD=1). See PORT_NOTES.md.
#if defined(SSM_PORT_TEST_BUILD) && SSM_PORT_TEST_BUILD
#define PORT_FEATURE_DEFAULT 1
#else
#define PORT_FEATURE_DEFAULT 0
#endif
#ifndef RAM_PERSIST // preserve the reserved live-tuning region across soft reset
#define RAM_PERSIST PORT_FEATURE_DEFAULT
#endif
// Uses CustomCan mailboxes 29/30 (H-CAN 0x642 request / 0x643 data).
#ifndef RLIVETUNER_DYNAMIC_PUSH
#define RLIVETUNER_DYNAMIC_PUSH PORT_FEATURE_DEFAULT
#endif
#define RAM_HOLE_SCANNER 0

#define EXPECTED_MAF_SENSOR 3.388727f
#define EXPECTED_MAF_SD 3.73053f

/////////////////////
// NonSpecific Rom Info and Routines
/////////////////////

#define dCalId (0x00002000)
#define dEcuId (0x000D1528)
#define dRomHoleStart (0x000E1000)
// Stock application RAM ends with the byte at A530 (A2UI001L: AD38). Boot code
// uses [B4E0,B800) for received messages and a stack that starts at BFA0 and was
// seen down to BF20 on A2UI001L. A reset can change tables stored at B4E0-B7FF.
#define pRamHoleStart (0xFFFFA570)
#define pRamHoleEnd (0xFFFFBEFF)
#define sPull2DFloat (0x000020AC)
#define sPull3DFloat (0x00002160)

/////////////////////
// Switch Hacks
/////////////////////

#define pSiDrive ((unsigned char*)0xFFFF6666)
#define pTGVLeftVoltage ((unsigned short*)0xFFFF5C0E)
#define pTGVRightVoltage ((unsigned short*)0xFFFF5C10)
#define pRearO2Voltage ((float*)0xFFFF5CC4)
#define sShortToFloat (0x000025A4)
#define hPull2DTipInEnrich (0x0003633C)
#define tTipInEnrich (0x0008C978)
#define tTipInEnrich2 (0x0008C978)
#define hPull2DCrankingFuel (0x0002DF58)
#define tCrankingFuelA (0x0008C28C)
#define tCrankingFuelB (0x0008C2A0)
#define tCrankingFuelC (0x0008C2B4)
#define tCrankingFuelD (0x0008C2C8)
#define tCrankingFuelE (0x0008C2DC)
#define tCrankingFuelF (0x0008C2F0)
#define hPull3DStartupEnrich1 (0x0002EB1C)
#define tStartupEnrich1Cruise (0x0008CB18)
#define tStartupEnrich1NonCruise (0x0008CAFC)
#define hPull2DStartupEnrich2 (0x0002E9F8)
#define tStartupEnrich2_1A (0x0008C360)
#define tStartupEnrich2_1B (0x0008C388)
#define tStartupEnrich2_2A (0x0008C374)
#define tStartupEnrich2_2B (0x0008C39C)
#define hPull2DStartupEnrich3 (0x0002E828)
#define tStartupEnrich3_1A (0x0008C310)
#define tStartupEnrich3_1B (0x0008C324)
#define tStartupEnrich3_2A (0x0008C338)
#define tStartupEnrich3_2B (0x0008C34C)
#define hPull2DFrontO2Scaling (0x0000C0FC)
#define tFrontO2Scaling (0x0008E0FC)
#define tIntakeTempCompensation (0x0008D018)
#define hPull2DIntakeTempCompensation (0x0003BABC)

/////////////////////
// Rev Limit Hack
/////////////////////

#define hRevLimDelete (0x00015398)
#define sRevLimStart (0x00037174)
#define sRevLimEnd (0x000371A4)
#define pFlagsRevLim ((unsigned char*)0xFFFF7890)
#define RevLimBitMask (0x01)

/////////////////////
// Speed Density Hack
/////////////////////

#define hMafCalc (0x0000842C)
#define sMafCalc (0x000083D0)

/////////////////////
// Injector Hack
/////////////////////

#define dInjectorScaling ((float*)0x000C7A08)
#define hInjectorScaling (0x0002E638)

/////////////////////
// Cel Hacks
/////////////////////

#define sCelTrigger (0x0007EA90)
#define hCelSignal (0x0007EBA8)
#define pCelSignalOem ((unsigned char*)0xFFFF981E)

/////////////////////
// Boost Hacks
/////////////////////

#define hPullTargetBoost (0x00017B14)
#define hTableTargetBoost (0x00017B1C)
#define tTargetBoost (0x0008B014)
#define hTableTargetBoostAlt (0x00017B10)
#define tTargetBoostAlt (0x0008AFF8)

/////////////////////
// WGDC Hacks
/////////////////////

#define hPullWgdc (0x00017E68)
#define hWgdc (0x00014F24)
#define sWgdc (0x00017658)
#define hTableWgdcInitial (0x00017E6C)
#define tWgdcInitial (0x0008AFDC)
#define tWgdcInitialAlt (0x0008AFC0)
#define hTableWgdcMax (0x00017E9C)
#define tWgdcMax (0x0008AFA4)
#define tWgdcMaxAlt (0x0008AF88)

/////////////////////
// Primary Open Loop Fueling Hacks
/////////////////////

#define pPolf4Byte (0xFFFF7690)
#define hPull3DPolf (0x00033430)
#define tPolf (0x0008CBDC)
#define hTablePolf (0x0003343C)
#define hPolf (0x000153CC)
#define sPolf (0x000331E0)
#define pPolfEnrich (0xFFFF7690)

/////////////////////
// Timing Hacks
/////////////////////

#define hBaseTiming (0x0001548C)
#define pBaseTiming (0xFFFF7A8C)
#define sBaseTiming (0x0003B6CE)
#define hPull3DTiming (0x0003B894)
#define tBaseTimingPCruise (0x0008D40C)
#define hTableBaseTimingPCruise (0x0003B898)
#define tBaseTimingPNonCruise (0x0008D428)
#define hTableBaseTimingPNonCruise (0x0003B8A0)
#define tBaseTimingRCruiseAvcs (0x0008D444)
#define hTableBaseTimingRCruiseAvcs (0x0003B89C)
#define tBaseTimingRNonCruiseAvcs (0x0008D460)
#define hTableBaseTimingRNonCruiseAvcs (0x0003B8A4)
#define hSubKca (0x0003AF9C)
#define pKcaIam (0xFFFF7CA4)
#define hFBKCRetardValue (0x0003E3B0)
#define dFBKCRetardValue ((float*)0x000CC134)
#define hFBKCRetardValueAlternate (0x0003E158)
#define dFBKCRetardValueAlternate ((float*)0x000CC144)

/////////////////////
// AVCS Hacks
/////////////////////


/////////////////////
// Spark Cut
/////////////////////


/////////////////////
// Flags-Signals
/////////////////////

#define pResumeFlags ((unsigned char*)0xFFFF66F7)
#define ResumeBitMask ((unsigned char)0x01)
#define pCoastFlags ((unsigned char*)0xFFFF66F6)
#define CoastBitMask ((unsigned char)0x01)
#define pBrakeFlags ((unsigned char*)0xFFFF66F8)
#define BrakeBitMask ((unsigned char)0x01)
#define pClutchFlags ((unsigned char*)0xFFFF6CE5)
#define ClutchBitMask ((unsigned char)0x01)
#define pTestModeFlags ((unsigned char*)0xFFFF6CCA)
#define TestModeBitMask ((unsigned char)0x01)
#define pDefogFlags ((unsigned char*)0xFFFF6CDE)
#define DefogBitMask ((unsigned char)0x01)
#define pSSMResetByte ((unsigned char*)0xFFFF2E7E)

/////////////////////
// NonSpecific Engine params
/////////////////////

#define pFbkc1 ((unsigned char*)0xFFFF6F56)
#define pFbkc4 ((float*)0xFFFF7C40)
#define pIam1 ((unsigned char*)0xFFFF6F5B)
#define pIam4 ((float*)0xFFFF2C30)
#define pEngineSpeed ((float*)0xFFFF6D34)
#define pVehicleSpeed ((float*)0xFFFF6D08)
#define pCoolantTemp ((float*)0xFFFF5CB4)
#define pAtmoPress ((float*)0xFFFF6F70)
#define pManifoldAbsolutePressure ((float*)0xFFFF6970)
#define pManifoldRelativePressure ((float*)0xFFFF6974)
#define pInjectorPulseWidth ((float*)0xFFFF793C)
#define pInjectorLatency ((float*)0xFFFF7950)
#define pIntakeAirTemp ((float*)0xFFFF5CA4)
// Processed temperatures, proven from matching producer instruction streams.
// These are not aliases for the raw sensor floats above.
#define pIntakeChargeTemp ((float*)0xFFFF6AB0)
#define pEngineCoolantTemperature ((float*)0xFFFF6AA4)
#define pMassAirFlow ((float*)0xFFFF5CD8)
#define pMafSensorVoltage ((short*)0xFFFF5C02)
#define pEngineLoad ((float*)0xFFFF6B30)
#define pReqTorque ((float*)0xFFFF7F4C)
// Final value (sensor fault fallback applied), as on A2UI001L. The logger xml lists
// FF6A10 for this ECU: that is the input to this value, not the same variable.
#define pThrottlePlate ((float*)0xFFFF6A18)
#define pWgdc4 ((float*)0xFFFF6420)
#define pCurrentGear ((unsigned char*)0xFFFF6F09)
#define pAf1Res ((float*)0xFFFF5F10)
#define pDeltaMap ((float*)0xFFFF6964)

/////////////////////
// OBD Experimental stuff
/////////////////////


/////////////////////
// New Definitions
/////////////////////

#define dLoadSmoothingA (0x000C2DD8)
#define dLoadSmoothingB (0x000C2DD4)
#define dLoadSmoothingAlt (0x000C2DD0)
#define dLoadSmoothingFinal (0x000C2DE4)

/////////////////////
// Memory Reset
/////////////////////

#define sMemoryReset (0x0000FA30)
#define hMemoryReset (0x0000DCEC)
#define pMemoryResetLimit (0xFFFFBFBB)
#define hMemoryResetLimit (0x00012454)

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

#define SSM_B7_TARGET_VALIDATED 0
// A8 is SsmExtendedRead.c with SsmExtendedReadTarget.h.
#ifndef SSM_EXTENDED_READ
#define SSM_EXTENDED_READ 1 // on by default
#endif
#ifndef SSM_B7_WRITE
#define SSM_B7_WRITE PORT_FEATURE_DEFAULT
#endif
#define SSM_B7_ROM_START 0x000FF9E0
#define SSM_B7_ROM_LIMIT 0x000FFAF8
#define SSM_B7_DISPATCH_PTR 0x0007B210
#define SSM_B7_ORIGINAL_HANDLER 0x0007AF10
#define SSM_B7_RAM_START 0xFFFF3000
#define SSM_B7_RAM_END 0xFFFFBFFF
#define SSM_B7_RX_STAGING 0xFFFF9EFA
#define SSM_B7_TX_BUFFER 0xFFFF9FF7
// Stock B8 handler (7AF4C) stores its reply length here (7B012) and reloads it (7B02E).
#define SSM_B7_TX_COUNT 0xFFFFA050
// Linked ROMtoRAMArrayOffset to hole end + 1; checked by the linker script and gate.
#define SSM_B7_WINDOW_START 0x00FFA6E4
#define SSM_B7_WINDOW_END 0x00FFBF00
#define SSM_B7_RECV 0x0007D7FA
#define SSM_B7_SEND 0x0007D796
#define SSM_B7_NRC 0x00079CC0
#define SSM_B7_FINAL 0x0007D266
#define SSM_B7_TRAILER 0x0007B2C0

//stock ROM image info
#define ECU_IDENTIFIER 5C42504007
#define ECU_CALID_BASE AZ1G
#define ECU_CALID_REV 101N
#define ECU_CALIBRATION_ID CONCAT(ECU_CALID_BASE, ECU_CALID_REV)
#define ECU_IDENTIFIER_CHARS (10)
#define ECU_CALIBRATION_CHARS (8)
#define AUTO_TRANS 1
#define SD_DMAP 0

//mod info
#define MOD_VERSION AM16
#define MOD_YEAR 21
#define MOD_MONTH 01
#define MOD_DAY 31

// HACK CONFIGURATION
#define MEMORY_HACKS 1
#define VIN_HACKS 0
#define VIN_TEST_LOG 0
#define SWITCH_HACKS 1
#define SD_HACKS 1
#define REVLIM_HACKS 1 // see sRevLimEnd: the stock limiter stays in charge on this automatic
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
#define DYN_RAMTUNING 1
#define RAM_HOLE_SCANNER 0

// SSM A8 extended read, B7 RAM write, dynamic push v2 and RAM persistence have not
// been confirmed on hardware for this ROM. The A8 read is on by default; the others are built only
// for the offline qualification profile (SSM_PORT_TEST_BUILD=1). -D on the command line overrides.
#define SSM_B7_TARGET_VALIDATED 0
#ifndef SSM_PORT_TEST_BUILD
#define SSM_PORT_TEST_BUILD 0
#endif
#ifndef SSM_EXTENDED_READ
#define SSM_EXTENDED_READ 1
#endif
#ifndef SSM_B7_WRITE
#if SSM_PORT_TEST_BUILD
#define SSM_B7_WRITE 1
#else
#define SSM_B7_WRITE 0
#endif
#endif
// Uses H-CAN mailboxes 29/30 (IDs 0x642 request / 0x643 data).
#ifndef RLIVETUNER_DYNAMIC_PUSH
#if SSM_PORT_TEST_BUILD
#define RLIVETUNER_DYNAMIC_PUSH 1
#else
#define RLIVETUNER_DYNAMIC_PUSH 0
#endif
#endif
// Preserve the reserved live-tuning region across soft reset.
#ifndef RAM_PERSIST
#if SSM_PORT_TEST_BUILD
#define RAM_PERSIST 1
#else
#define RAM_PERSIST 0
#endif
#endif

#define EXPECTED_MAF_SENSOR 3.69385f
#define EXPECTED_MAF_SD 3.73053f

/////////////////////
// NonSpecific Rom Info and Routines
/////////////////////

#define dCalId (0x00002004)
#define dEcuId (0x000D4328)
#define dRomHoleStart (0x000E1D40)
// The stock application uses nothing from A690 up; its last object is the byte at A664.
// Boot code uses [B4E0,B800) for received messages, and its stack starts at BFA0
// (seen down to BF20 on A2UI001L), so the end stays below the stack.
#define pRamHoleStart (0xFFFFA690)
#define pRamHoleEnd (0xFFFFBEFF)
#define sPull2DFloat (0x000BE844)
#define sPull3DFloat (0x000BE8F8)

/////////////////////
// Switch Hacks
/////////////////////

#define pSiDrive ((unsigned char*)0xFFFF6166)
#define pTGVLeftVoltage ((unsigned short*)0xFFFF404A)
#define pTGVRightVoltage ((unsigned short*)0xFFFF403E)
#define pRearO2Voltage ((float*)0xFFFF43F8)
#define sShortToFloat (0x000BE5AC)
#define hPull2DTipInEnrich (0x000345D4)
#define tTipInEnrich (0x00086D74)
#define tTipInEnrich2 (0x00086D88)
#define hPull2DCrankingFuel (0x0002AEEC)
#define tCrankingFuelA (0x000862FC)
#define tCrankingFuelB (0x00086310)
#define tCrankingFuelC (0x00086324)
#define tCrankingFuelD (0x00086338)
#define tCrankingFuelE (0x0008634C)
#define tCrankingFuelF (0x00086360)
#define hPull3DStartupEnrich1 (0x0002BD64)
#define tStartupEnrich1Cruise (0x00087004)
#define tStartupEnrich1NonCruise (0x00086FE8)
#define hPull2DStartupEnrich2 (0x0002BBF4)
#define tStartupEnrich2_1A (0x000863D0)
#define tStartupEnrich2_1B (0x0008640C)
#define tStartupEnrich2_2A (0x00086434)
#define tStartupEnrich2_2B (0x00086470)
#define hPull2DStartupEnrich3 (0x0002B87C)
#define tStartupEnrich3_1A (0x00086374)
#define tStartupEnrich3_1B (0x00086388)
#define tStartupEnrich3_2A (0x0008639C)
#define tStartupEnrich3_2B (0x000863B0)
#define hPull2DFrontO2Scaling (0x000506B0)
#define tFrontO2Scaling (0x00088BF0)
#define hPull2DIntakeTempCompensation (0x000395DC)
#define tIntakeTempCompensation (0x00087604)

/////////////////////
// Rev Limit Hack
/////////////////////

#define hRevLimDelete (0x00042D1C)
#define sRevLimStart (0x000351C0)
// SAFETY: with AUTO_TRANS 1 the shared RevLimCode() never sets or clears the fuel cut
// flag. RevLimHook() then calls sRevLimEnd, which normally skips the stock limiter and
// would leave the engine with NO rev limit. Point it at the start of the stock routine
// instead, so the complete stock limiter (0x351C0-0x351FE) still runs. The stock limiter
// body really ends at 0x00035200; do not use that value while AUTO_TRANS is 1.
#define sRevLimEnd (0x000351C0)
#define pFlagsRevLim ((unsigned char*)0xFFFF7788)
#define RevLimBitMask (0x01)

/////////////////////
// Speed Density Hack
/////////////////////

#define hMafCalc (0x00004B10)
#define sMafCalc (0x00004AB4)

/////////////////////
// Injector Hack
/////////////////////

#define dInjectorScaling ((float*)0x000C74F0)
#define hInjectorScaling (0x0002B5B4)

/////////////////////
// Cel Hacks
/////////////////////

#define sCelTrigger (0x0007AAB4)
#define hCelSignal (0x0007AB8C)
#define pCelSignalOem ((unsigned char*)0xFFFF997E)

/////////////////////
// Boost Hacks
/////////////////////

#define hPullTargetBoost (0x00014218)
#define hTableTargetBoost (0x00014214)
#define tTargetBoost (0x00084C70)

/////////////////////
// WGDC Hacks
/////////////////////

#define hPullWgdc (0x000146FC)
#define hWgdc (0x00042848)
#define sWgdc (0x00013F64)
#define hTableWgdcInitial (0x000146F8)
#define tWgdcInitial (0x00084C54)
#define hTableWgdcMax (0x00014718)
#define tWgdcMax (0x00084C38)

/////////////////////
// Primary Open Loop Fueling Hacks
/////////////////////

#define pPolf4Byte (0xFFFF7478)
#define hPull3DPolf (0x00030300)
#define hPolf (0x00042D40)
#define sPolf (0x000300AC)
#define pPolfEnrich (0xFFFF7478)
#define tPolfKcaAlt (0x00087074)
#define hTablePolfKcaAlt (0x000302FC)
#define tPolfKcaBLo (0x000870C8)
#define hTablePolfKcaBLo (0x00030314)
#define tPolfKcaBHi (0x000870E4)
#define hTablePolfKcaBHi (0x00030318)

/////////////////////
// Timing Hacks
/////////////////////

#define hBaseTiming (0x00042E04)
#define pBaseTiming (0xFFFF79A8)
#define sBaseTiming (0x000391B2)
#define hPull3DTiming (0x000394C4)
#define tBaseTimingPCruise (0x00087D1C)
#define hTableBaseTimingPCruise (0x000394C0)
#define tBaseTimingPNonCruise (0x00087D38)
#define hTableBaseTimingPNonCruise (0x000394CC)
#define tBaseTimingRCruiseAvcs (0x00087D54)
#define hTableBaseTimingRCruiseAvcs (0x000394C8)
#define tBaseTimingRNonCruiseAvcs (0x00087D70)
#define hTableBaseTimingRNonCruiseAvcs (0x000394D0)
#define pKcaIam (0xFFFF7CD0)
#define hFBKCRetardValue (0x0003D2AC)
#define dFBKCRetardValue ((float*)0x000CDC34)
#define hFBKCRetardValueAlternate (0x0003D03C)
#define dFBKCRetardValueAlternate ((float*)0x000CDC44)

/////////////////////
// Spark Cut
/////////////////////


/////////////////////
// Flags-Signals
/////////////////////

#define pResumeFlags ((unsigned char*)0xFFFF61F3)
#define ResumeBitMask ((unsigned char)0x01)
#define pCoastFlags ((unsigned char*)0xFFFF61F2)
#define CoastBitMask ((unsigned char)0x01)
#define pBrakeFlags ((unsigned char*)0xFFFF61F4)
#define BrakeBitMask ((unsigned char)0x01)
#define pClutchFlags ((unsigned char*)0xFFFF67DB)
#define ClutchBitMask ((unsigned char)0x01)
#define pTestModeFlags ((unsigned char*)0xFFFF67B8)
#define TestModeBitMask ((unsigned char)0x01)
#define pDefogFlags ((unsigned char*)0xFFFF67D3)
#define DefogBitMask ((unsigned char)0x01)
// High byte of the stock SSM reset word (0xAA55 = armed, 0x4055 = reset request).
#define pSSMResetByte ((unsigned char*)0xFFFF2F9E)

/////////////////////
// NonSpecific Engine params
/////////////////////

#define pFbkc1 ((unsigned char*)0xFFFF6A69)
#define pFbkc4 ((float*)0xFFFF7C60)
#define pIam1 ((unsigned char*)0xFFFF6A6B)
#define pIam4 ((float*)0xFFFF2D1C)
#define pEngineSpeed ((float*)0xFFFF682C)
#define pVehicleSpeed ((float*)0xFFFF6808)
#define pCoolantTemp ((float*)0xFFFF413C)
#define pAtmoPress ((float*)0xFFFF6A88)
#define pManifoldAbsolutePressure ((float*)0xFFFF6438)
#define pManifoldRelativePressure ((float*)0xFFFF643C)
#define pInjectorPulseWidth ((float*)0xFFFF785C)
#define pInjectorLatency ((float*)0xFFFF6F64)
#define pIntakeAirTemp ((float*)0xFFFF4124)
// Processed temperatures used by the stock control code, not aliases of the raw sensor floats.
#define pIntakeChargeTemp ((float*)0xFFFF6588)
#define pEngineCoolantTemperature ((float*)0xFFFF657C)
#define pMassAirFlow ((float*)0xFFFF40B4)
#define pMafSensorVoltage ((short*)0xFFFF4046)
#define pEngineLoad ((float*)0xFFFF6610)
#define pReqTorque ((float*)0xFFFF7FC4)
#define pThrottlePlate ((float*)0xFFFF6508)
#define pCurrentGear ((unsigned char*)0xFFFF6A19)
#define pAf1Res ((float*)0xFFFF40C8)

/////////////////////
// OBD Experimental stuff
/////////////////////

#define pObdVinDirect ((unsigned char*)0xFFFF2004)

/////////////////////
// New Definitions
/////////////////////

#define dLoadSmoothingA (0x000C2D7C)
#define dLoadSmoothingB (0x000C2D78)
#define dLoadSmoothingAlt (0x000C2D74)
#define dLoadSmoothingFinal (0x000C2D88)

/////////////////////
// Memory Reset
/////////////////////

#define sMemoryReset (0x000102A4)
#define hMemoryReset (0x0000FC04)
#define pMemoryResetLimit (0xFFFFBF9F)
#define hMemoryResetLimit (0x00011C58)

/////////////////////
// Dynamic RAM Tuning
/////////////////////

#define hPull2DFloatRamInjectStart (0x000BE84C)
#define hPull2DFloatRamInjectEnd (0x000BE874)
#define hPull3DFloatRamInjectStart (0x000BE900)
#define hPull3DFloatRamInjectEnd (0x000BE924)

/////////////////////
// SSM B7 RAM write
/////////////////////

#define SSM_B7_ROM_START 0x000D7900
#define SSM_B7_ROM_LIMIT 0x000D7A14
#define SSM_B7_DISPATCH_PTR 0x0007863C
#define SSM_B7_ORIGINAL_HANDLER 0x000772FC
#define SSM_B7_RAM_START 0xFFFF3000
#define SSM_B7_RAM_END 0xFFFFBFFF
#define SSM_B7_RX_STAGING 0xFFFFA036
#define SSM_B7_TX_BUFFER 0xFFFFA133
#define SSM_B7_TX_COUNT 0xFFFFA188
// Linked dynamic registry (hole start + 0x174) to hole end + 1. The gate checks the ELF.
#define SSM_B7_WINDOW_START 0x00FFA804
#define SSM_B7_WINDOW_END 0x00FFBF00
#define SSM_B7_RECV 0x00079AA2
#define SSM_B7_SEND 0x00079A3E
#define SSM_B7_NRC 0x0007569E
#define SSM_B7_FINAL 0x0007950E
#define SSM_B7_TRAILER 0x00078558

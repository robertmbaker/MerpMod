//stock ROM image info
#define ECU_IDENTIFIER 7452584007
#define ECU_CALID_BASE AZ1G
#define ECU_CALID_REV 900C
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
#define dEcuId (0x000D47A0)
#define dRomHoleStart (0x000E2000)
// The stock application uses nothing from A6C0 up; its last object is the byte at A690.
// Boot code uses [B4E0,B800) for received messages, and its stack starts at BFA0
// (seen down to BF20 on A2UI001L), so the end stays below the stack.
#define pRamHoleStart (0xFFFFA6C0)
#define pRamHoleEnd (0xFFFFBEFF)
#define sPull2DFloat (0x000BE844)
#define sPull3DFloat (0x000BE8F8)

/////////////////////
// Switch Hacks
/////////////////////

#define pSiDrive ((unsigned char*)0xFFFF617E)
#define pTGVLeftVoltage ((unsigned short*)0xFFFF4046)
#define pTGVRightVoltage ((unsigned short*)0xFFFF403A)
#define pRearO2Voltage ((float*)0xFFFF43FC)
#define sShortToFloat (0x000BE5AC)
#define hPull2DTipInEnrich (0x000343E0)
#define tTipInEnrich (0x00086CBC)
#define tTipInEnrich2 (0x00086CD0)
#define hPull2DCrankingFuel (0x0002ACF8)
#define tCrankingFuelA (0x00086244)
#define tCrankingFuelB (0x00086258)
#define tCrankingFuelC (0x0008626C)
#define tCrankingFuelD (0x00086280)
#define tCrankingFuelE (0x00086294)
#define tCrankingFuelF (0x000862A8)
#define hPull3DStartupEnrich1 (0x0002BB70)
#define tStartupEnrich1Cruise (0x00086F4C)
#define tStartupEnrich1NonCruise (0x00086F30)
#define hPull2DStartupEnrich2 (0x0002BA00)
#define tStartupEnrich2_1A (0x00086318)
#define tStartupEnrich2_1B (0x00086354)
#define tStartupEnrich2_2A (0x0008637C)
#define tStartupEnrich2_2B (0x000863B8)
#define hPull2DStartupEnrich3 (0x0002B688)
#define tStartupEnrich3_1A (0x000862BC)
#define tStartupEnrich3_1B (0x000862D0)
#define tStartupEnrich3_2A (0x000862E4)
#define tStartupEnrich3_2B (0x000862F8)
#define hPull2DFrontO2Scaling (0x000504A8)
#define tFrontO2Scaling (0x00088B38)
#define hPull2DIntakeTempCompensation (0x000393E8)
#define tIntakeTempCompensation (0x00087524)

/////////////////////
// Rev Limit Hack
/////////////////////

#define hRevLimDelete (0x00042B28)
#define sRevLimStart (0x00034FCC)
#define sRevLimEnd (0x0003500C)
#define pFlagsRevLim ((unsigned char*)0xFFFF77A0)
#define RevLimBitMask (0x01)

/////////////////////
// Speed Density Hack
/////////////////////

#define hMafCalc (0x000049E8)
#define sMafCalc (0x0000498C)

/////////////////////
// Injector Hack
/////////////////////

#define dInjectorScaling ((float*)0x000C7688)
#define hInjectorScaling (0x0002B3C0)

/////////////////////
// Cel Hacks
/////////////////////

#define sCelTrigger (0x0007AA04)
#define hCelSignal (0x0007AADC)
#define pCelSignalOem ((unsigned char*)0xFFFF9996)

/////////////////////
// Boost Hacks
/////////////////////

#define hPullTargetBoost (0x00014024)
#define hTableTargetBoost (0x00014020)
#define tTargetBoost (0x00084BC0)

/////////////////////
// WGDC Hacks
/////////////////////

#define hPullWgdc (0x00014508)
#define hWgdc (0x00042654)
#define sWgdc (0x00013D70)
#define hTableWgdcInitial (0x00014504)
#define tWgdcInitial (0x00084BA4)
#define hTableWgdcMax (0x00014524)
#define tWgdcMax (0x00084B88)

/////////////////////
// Primary Open Loop Fueling Hacks
/////////////////////

#define pPolf4Byte (0xFFFF7490)
#define hPull3DPolf (0x0003010C)
#define hPolf (0x00042B4C)
#define sPolf (0x0002FEB8)
#define pPolfEnrich (0xFFFF7490)
#define tPolfKcaAlt (0x00086FBC)
#define hTablePolfKcaAlt (0x00030108)
#define tPolfKcaBLo (0x00087010)
#define hTablePolfKcaBLo (0x00030120)
#define tPolfKcaBHi (0x0008702C)
#define hTablePolfKcaBHi (0x00030124)

/////////////////////
// Timing Hacks
/////////////////////

#define hBaseTiming (0x00042C10)
#define pBaseTiming (0xFFFF79C0)
#define sBaseTiming (0x00038FBE)
#define hPull3DTiming (0x000392D0)
#define tBaseTimingPCruise (0x00087B68)
#define hTableBaseTimingPCruise (0x000392CC)
#define tBaseTimingPNonCruise (0x00087B84)
#define hTableBaseTimingPNonCruise (0x000392D8)
#define tBaseTimingRCruiseAvcs (0x00087BA0)
#define hTableBaseTimingRCruiseAvcs (0x000392D4)
#define tBaseTimingRNonCruiseAvcs (0x00087BBC)
#define hTableBaseTimingRNonCruiseAvcs (0x000392DC)
#define pKcaIam (0xFFFF7CE8)
#define hFBKCRetardValue (0x0003D0B8)
#define dFBKCRetardValue ((float*)0x000CE334)
#define hFBKCRetardValueAlternate (0x0003CE48)
#define dFBKCRetardValueAlternate ((float*)0x000CE344)

/////////////////////
// Spark Cut
/////////////////////


/////////////////////
// Flags-Signals
/////////////////////

#define pResumeFlags ((unsigned char*)0xFFFF620B)
#define ResumeBitMask ((unsigned char)0x01)
#define pCoastFlags ((unsigned char*)0xFFFF620A)
#define CoastBitMask ((unsigned char)0x01)
#define pBrakeFlags ((unsigned char*)0xFFFF620C)
#define BrakeBitMask ((unsigned char)0x01)
#define pClutchFlags ((unsigned char*)0xFFFF67F3)
#define ClutchBitMask ((unsigned char)0x01)
#define pTestModeFlags ((unsigned char*)0xFFFF67D0)
#define TestModeBitMask ((unsigned char)0x01)
#define pDefogFlags ((unsigned char*)0xFFFF67EB)
#define DefogBitMask ((unsigned char)0x01)
// High byte of the stock SSM reset word (0xAA55 = armed, 0x4055 = reset request).
#define pSSMResetByte ((unsigned char*)0xFFFF2FAA)

/////////////////////
// NonSpecific Engine params
/////////////////////

#define pFbkc1 ((unsigned char*)0xFFFF6A81)
#define pFbkc4 ((float*)0xFFFF7C78)
#define pIam1 ((unsigned char*)0xFFFF6A83)
#define pIam4 ((float*)0xFFFF2D28)
#define pEngineSpeed ((float*)0xFFFF6844)
#define pVehicleSpeed ((float*)0xFFFF6820)
#define pCoolantTemp ((float*)0xFFFF4140)
#define pAtmoPress ((float*)0xFFFF6AA0)
#define pManifoldAbsolutePressure ((float*)0xFFFF6450)
#define pManifoldRelativePressure ((float*)0xFFFF6454)
#define pInjectorPulseWidth ((float*)0xFFFF7874)
#define pInjectorLatency ((float*)0xFFFF6F7C)
#define pIntakeAirTemp ((float*)0xFFFF4128)
// Processed temperatures used by the stock control code, not aliases of the raw sensor floats.
#define pIntakeChargeTemp ((float*)0xFFFF65A0)
#define pEngineCoolantTemperature ((float*)0xFFFF6594)
#define pMassAirFlow ((float*)0xFFFF40B4)
#define pMafSensorVoltage ((short*)0xFFFF4042)
#define pEngineLoad ((float*)0xFFFF6628)
#define pReqTorque ((float*)0xFFFF7FDC)
#define pThrottlePlate ((float*)0xFFFF6520)
#define pCurrentGear ((unsigned char*)0xFFFF6A31)
#define pAf1Res ((float*)0xFFFF40C8)

/////////////////////
// OBD Experimental stuff
/////////////////////

#define pObdVinDirect ((unsigned char*)0xFFFF2004)

/////////////////////
// New Definitions
/////////////////////

#define dLoadSmoothingA (0x000C2C34)
#define dLoadSmoothingB (0x000C2C30)
#define dLoadSmoothingAlt (0x000C2C2C)
#define dLoadSmoothingFinal (0x000C2C40)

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

#define hPull2DFloatRamInjectStart (0x000BE84C)
#define hPull2DFloatRamInjectEnd (0x000BE874)
#define hPull3DFloatRamInjectStart (0x000BE900)
#define hPull3DFloatRamInjectEnd (0x000BE924)

/////////////////////
// SSM B7 RAM write
/////////////////////

#define SSM_B7_ROM_START 0x000D7900
#define SSM_B7_ROM_LIMIT 0x000D7A14
#define SSM_B7_DISPATCH_PTR 0x0007858C
#define SSM_B7_ORIGINAL_HANDLER 0x000771F8
#define SSM_B7_RAM_START 0xFFFF3000
#define SSM_B7_RAM_END 0xFFFFBFFF
#define SSM_B7_RX_STAGING 0xFFFFA062
#define SSM_B7_TX_BUFFER 0xFFFFA15F
#define SSM_B7_TX_COUNT 0xFFFFA1B4
// Linked dynamic registry (hole start + 0x174) to hole end + 1. The gate checks the ELF.
#define SSM_B7_WINDOW_START 0x00FFA834
#define SSM_B7_WINDOW_END 0x00FFBF00
#define SSM_B7_RECV 0x000799F2
#define SSM_B7_SEND 0x0007998E
#define SSM_B7_NRC 0x0007559A
#define SSM_B7_FINAL 0x0007945E
#define SSM_B7_TRAILER 0x000784A8

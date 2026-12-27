//stock ROM image info
#define ECU_IDENTIFIER 6E12786007
#define ECU_CALID_BASE AZ1G
#define ECU_CALID_REV 701V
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
// Stock uses HCAN0 mailboxes 1-18. Mailbox 19 is free.
#define CUSTOM_CAN_ECA_MB 19
#define CUSTOM_CAN_SPARE_MCS mcsInactive // unused slots leave their mailbox alone
#define DYN_RAMTUNING 1
#define RAM_HOLE_SCANNER 0

#define EXPECTED_MAF_SENSOR 3.69385f
#define EXPECTED_MAF_SD 3.73053f

/////////////////////
// NonSpecific Rom Info and Routines
/////////////////////

#define dCalId (0x00002004)
#define dEcuId (0x000D61A0)
#define dRomHoleStart (0x000E1000)
// Highest stock application variable is FFFFADAC. Boot code uses [B4E0,B800) for
// received messages; its stack starts at BFA0, so the hole ends below BF20.
#define pRamHoleStart (0xFFFFADD0)
#define pRamHoleEnd (0xFFFFBEFF)
#define sPull2DFloat (0x000BE844)
#define sPull3DFloat (0x000BE8F8)

/////////////////////
// Switch Hacks
/////////////////////

#define pSiDrive ((unsigned char*)0xFFFF6116)
#define pTGVLeftVoltage ((unsigned short*)0xFFFF4046)
#define pTGVRightVoltage ((unsigned short*)0xFFFF403A)
#define pRearO2Voltage ((float*)0xFFFF43FC)
#define sShortToFloat (0x000BE5AC)
#define hPull2DTipInEnrich (0x00038454)
#define tTipInEnrich (0x0009B4C4)
#define tTipInEnrich2 (0x0009B4D8)
#define hPull2DCrankingFuel (0x0002E268)
#define tCrankingFuelA (0x0009AA38)
#define tCrankingFuelB (0x0009AA4C)
#define tCrankingFuelC (0x0009AA60)
#define tCrankingFuelD (0x0009AA74)
#define tCrankingFuelE (0x0009AA88)
#define tCrankingFuelF (0x0009AA9C)
#define hPull3DStartupEnrich1 (0x0002F0E0)
#define tStartupEnrich1Cruise (0x0009B754)
#define tStartupEnrich1NonCruise (0x0009B738)
#define hPull2DStartupEnrich2 (0x0002EF70)
#define tStartupEnrich2_1A (0x0009AB0C)
#define tStartupEnrich2_1B (0x0009AB48)
#define tStartupEnrich2_2A (0x0009AB70)
#define tStartupEnrich2_2B (0x0009ABAC)
#define hPull2DStartupEnrich3 (0x0002EBF8)
#define tStartupEnrich3_1A (0x0009AAB0)
#define tStartupEnrich3_1B (0x0009AAC4)
#define tStartupEnrich3_2A (0x0009AAD8)
#define tStartupEnrich3_2B (0x0009AAEC)
#define hPull2DFrontO2Scaling (0x00054438)
#define tFrontO2Scaling (0x0009D324)
#define tIntakeTempCompensation (0x0009BD2C)
#define hPull2DIntakeTempCompensation (0x0003D494)

/////////////////////
// Rev Limit Hack
/////////////////////

#define hRevLimDelete (0x00046F70)
#define sRevLimStart (0x00039040)
#define sRevLimEnd (0x00039080)
#define pFlagsRevLim ((unsigned char*)0xFFFF7A70)
#define RevLimBitMask (0x01)

/////////////////////
// Speed Density Hack
/////////////////////

#define hMafCalc (0x000049E8)
#define sMafCalc (0x0000498C)

/////////////////////
// Injector Hack
/////////////////////

#define dInjectorScaling ((float*)0x000C8E54)
#define hInjectorScaling (0x0002E930)

/////////////////////
// Cel Hacks
/////////////////////

#define sCelTrigger (0x0008E210)
#define hCelSignal (0x0008E294)
#define pCelSignalOem ((unsigned char*)0xFFFFA1F2)

/////////////////////
// Boost Hacks
/////////////////////

#define hPullTargetBoost (0x00013684)
#define hTableTargetBoost (0x00013680)
#define tTargetBoost (0x000990B4)

/////////////////////
// WGDC Hacks
/////////////////////

#define hPullWgdc (0x00013B68)
#define hWgdc (0x00046954)
#define sWgdc (0x000133D0)
#define hTableWgdcInitial (0x00013B64)
#define tWgdcInitial (0x00099098)
#define hTableWgdcMax (0x00013B84)
#define tWgdcMax (0x0009907C)

/////////////////////
// Primary Open Loop Fueling Hacks
/////////////////////

#define pPolf4Byte (0xFFFF7760)
#define hPull3DPolf (0x00034144)
#define hPolf (0x00046F94)
#define sPolf (0x00033EF0)
#define pPolfEnrich (0xFFFF7760)
#define tPolfKcaAlt (0x0009B7C4)
#define hTablePolfKcaAlt (0x00034140)
#define tPolfKcaBLo (0x0009B818)
#define hTablePolfKcaBLo (0x00034158)
#define tPolfKcaBHi (0x0009B834)
#define hTablePolfKcaBHi (0x0003415C)

/////////////////////
// Timing Hacks
/////////////////////

#define hBaseTiming (0x00047058)
#define pBaseTiming (0xFFFF7C90)
#define sBaseTiming (0x0003D06A)
#define hPull3DTiming (0x0003D37C)
#define tBaseTimingPCruise (0x0009C370)
#define hTableBaseTimingPCruise (0x0003D378)
#define tBaseTimingPNonCruise (0x0009C38C)
#define hTableBaseTimingPNonCruise (0x0003D384)
#define tBaseTimingRCruiseAvcs (0x0009C3A8)
#define hTableBaseTimingRCruiseAvcs (0x0003D380)
#define tBaseTimingRNonCruiseAvcs (0x0009C3C4)
#define hTableBaseTimingRNonCruiseAvcs (0x0003D388)
#define pKcaIam (0xFFFF7FB8)
#define hFBKCRetardValue (0x00041164)
#define dFBKCRetardValue ((float*)0x000CFC54)
#define hFBKCRetardValueAlternate (0x00040EF4)
#define dFBKCRetardValueAlternate ((float*)0x000CFC64)

/////////////////////
// AVCS Hacks (off; these addresses are unused)
/////////////////////

#define tIntakeAVCSCruise (0x0009D7C4)
#define tIntakeAVCSNonCruise (0x0009D7E0)
#define hPull3DIntakeAVCS (0x0005C42C)

/////////////////////
// Spark Cut
/////////////////////


/////////////////////
// Flags-Signals
/////////////////////

#define pResumeFlags ((unsigned char*)0xFFFF61A3)
#define ResumeBitMask ((unsigned char)0x01)
#define pCoastFlags ((unsigned char*)0xFFFF61A2)
#define CoastBitMask ((unsigned char)0x01)
#define pBrakeFlags ((unsigned char*)0xFFFF61A4)
#define BrakeBitMask ((unsigned char)0x01)
#define pClutchFlags ((unsigned char*)0xFFFF679B)
#define ClutchBitMask ((unsigned char)0x01)
#define pTestModeFlags ((unsigned char*)0xFFFF6778)
#define TestModeBitMask ((unsigned char)0x01)
#define pDefogFlags ((unsigned char*)0xFFFF6793)
#define DefogBitMask ((unsigned char)0x01)
// High byte of the stored-data marker word: AA55 = valid, 4055 = clear learned
// values at next start (stock writers 0x569B0 and 0x569DE).
#define pSSMResetByte ((unsigned char*)0xFFFF32CA)

/////////////////////
// NonSpecific Engine params
/////////////////////

#define pFbkc1 ((unsigned char*)0xFFFF6A2C)
#define pFbkc4 ((float*)0xFFFF7F48)
#define pIam1 ((unsigned char*)0xFFFF6A2E)
#define pIam4 ((float*)0xFFFF3048)
#define pEngineSpeed ((float*)0xFFFF67EC)
#define pVehicleSpeed ((float*)0xFFFF67C8)
#define pCoolantTemp ((float*)0xFFFF4140)
#define pAtmoPress ((float*)0xFFFF6A4C)
#define pManifoldAbsolutePressure ((float*)0xFFFF63E8)
#define pManifoldRelativePressure ((float*)0xFFFF63EC)
#define pInjectorPulseWidth ((float*)0xFFFF7B44)
#define pInjectorLatency ((float*)0xFFFF71F0)
#define pIntakeAirTemp ((float*)0xFFFF4128)
// Processed temperatures, not aliases for the raw sensor floats above.
#define pIntakeChargeTemp ((float*)0xFFFF6538)
#define pEngineCoolantTemperature ((float*)0xFFFF652C)
#define pMassAirFlow ((float*)0xFFFF40B4)
#define pMafSensorVoltage ((short*)0xFFFF4042)
#define pEngineLoad ((float*)0xFFFF65D0)
#define pReqTorque ((float*)0xFFFF82AC)
// Value after the sensor-fault fallback. FFFF64B0 is the raw value before it.
#define pThrottlePlate ((float*)0xFFFF64B8)
#define pCurrentGear ((unsigned char*)0xFFFF69D9)
#define pAf1Res ((float*)0xFFFF40C8)

/////////////////////
// OBD Experimental stuff
/////////////////////

#define pObdVinDirect ((unsigned char*)0xFFFF2004)

/////////////////////
// New Definitions
/////////////////////

#define dLoadSmoothingA (0x000C2C78)
#define dLoadSmoothingB (0x000C2C74)
#define dLoadSmoothingAlt (0x000C2C70)
#define dLoadSmoothingFinal (0x000C2C84)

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

// SSM B7 RAM write. The A8 addresses are in SsmExtendedReadTarget.h.
#define SSM_B7_ROM_START 0x000D8000
#define SSM_B7_ROM_LIMIT 0x000D8114
#define SSM_B7_DISPATCH_PTR 0x0008BB24
#define SSM_B7_ORIGINAL_HANDLER 0x0008A6F4
#define SSM_B7_RAM_START 0xFFFF3000
#define SSM_B7_RAM_END 0xFFFFBFFF
#define SSM_B7_RX_STAGING 0xFFFFA77E
#define SSM_B7_TX_BUFFER 0xFFFFA87B
#define SSM_B7_TX_COUNT 0xFFFFA8D0
// From ROMtoRAMArrayOffset (taken from the link) to one past pRamHoleEnd.
#define SSM_B7_WINDOW_START 0x00FFAF44
#define SSM_B7_WINDOW_END 0x00FFBF00
#define SSM_B7_RECV 0x0008D1AE
#define SSM_B7_SEND 0x0008D14A
#define SSM_B7_NRC 0x00088946
#define SSM_B7_FINAL 0x0008CC1A
#define SSM_B7_TRAILER 0x0008BA34

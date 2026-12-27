//stock ROM image info
#define ECU_IDENTIFIER 8B32783107
#define ECU_CALID_BASE AZ1N
#define ECU_CALID_REV 100M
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
// Stock uses HCAN0 mailboxes 1-25. Mailbox 26 is free.
#define CUSTOM_CAN_ECA_MB 26
#define CUSTOM_CAN_SPARE_MCS mcsInactive // unused slots leave their mailbox alone
#define DYN_RAMTUNING 1
#define RAM_HOLE_SCANNER 0

#define EXPECTED_MAF_SENSOR 3.69385f
#define EXPECTED_MAF_SD 3.73053f

/////////////////////
// NonSpecific Rom Info and Routines
/////////////////////

#define dCalId (0x00002004)
#define dEcuId (0x000D9860)
#define dRomHoleStart (0x000DE000)
// Highest stock application variable is FFFFACF4. Boot code uses [B4E0,B800) for
// received messages; its stack starts at BFA0, so the hole ends below BF20.
#define pRamHoleStart (0xFFFFAD20)
#define pRamHoleEnd (0xFFFFBEFF)
#define sPull2DFloat (0x000BE9E8)
#define sPull3DFloat (0x000BEA9C)

/////////////////////
// Switch Hacks
/////////////////////

#define pSiDrive ((unsigned char*)0xFFFF60C2)
#define pTGVLeftVoltage ((unsigned short*)0xFFFF4046)
#define pTGVRightVoltage ((unsigned short*)0xFFFF403A)
#define pRearO2Voltage ((float*)0xFFFF4404)
#define sShortToFloat (0x000BE750)
#define hPull2DTipInEnrich (0x0003DEE0)
#define tTipInEnrich (0x00098DC8)
#define tTipInEnrich2 (0x00098DDC)
#define hPull2DCrankingFuel (0x00034494)
#define tCrankingFuelA (0x00098364)
#define tCrankingFuelB (0x00098378)
#define tCrankingFuelC (0x0009838C)
#define tCrankingFuelD (0x000983A0)
#define tCrankingFuelE (0x000983B4)
#define tCrankingFuelF (0x000983C8)
#define hPull3DStartupEnrich1 (0x0003530C)
#define tStartupEnrich1Cruise (0x00099058)
#define tStartupEnrich1NonCruise (0x0009903C)
#define hPull2DStartupEnrich2 (0x0003519C)
#define tStartupEnrich2_1A (0x00098438)
#define tStartupEnrich2_1B (0x00098474)
#define tStartupEnrich2_2A (0x0009849C)
#define tStartupEnrich2_2B (0x000984D8)
#define hPull2DStartupEnrich3 (0x00034E24)
#define tStartupEnrich3_1A (0x000983DC)
#define tStartupEnrich3_1B (0x000983F0)
#define tStartupEnrich3_2A (0x00098404)
#define tStartupEnrich3_2B (0x00098418)
#define hPull2DFrontO2Scaling (0x0005B7F8)
#define tFrontO2Scaling (0x0009AD78)
#define tIntakeTempCompensation (0x00099608)
#define hPull2DIntakeTempCompensation (0x00042FC4)

/////////////////////
// Rev Limit Hack
/////////////////////

#define hRevLimDelete (0x0004CBD4)
#define sRevLimStart (0x0003EAC8)
#define sRevLimEnd (0x0003EB08)
#define pFlagsRevLim ((unsigned char*)0xFFFF7B18)
#define RevLimBitMask (0x01)

/////////////////////
// Speed Density Hack
/////////////////////

#define hMafCalc (0x00004800)
#define sMafCalc (0x000047A4)

/////////////////////
// Injector Hack
/////////////////////

#define dInjectorScaling ((float*)0x000CB440)
#define hInjectorScaling (0x00034B5C)

/////////////////////
// Cel Hacks
/////////////////////

#define sCelTrigger (0x0008B954)
#define hCelSignal (0x0008B9D8)
#define pCelSignalOem ((unsigned char*)0xFFFFA0CA)

/////////////////////
// Boost Hacks
/////////////////////

#define hPullTargetBoost (0x00014318)
#define hTableTargetBoost (0x00014314)
#define tTargetBoost (0x0009644C)

/////////////////////
// WGDC Hacks
/////////////////////

#define hPullWgdc (0x00014628)
#define hWgdc (0x0004C678)
#define sWgdc (0x00013E50)
#define hTableWgdcInitial (0x00014624)
#define tWgdcInitial (0x00096430)
#define hTableWgdcMax (0x00014644)
#define tWgdcMax (0x00096414)

/////////////////////
// Primary Open Loop Fueling Hacks
/////////////////////

#define pPolf4Byte (0xFFFF7800)
#define hPull3DPolf (0x00039AD0)
#define hPolf (0x0004CBF8)
#define sPolf (0x0003987C)
#define pPolfEnrich (0xFFFF7800)
#define tPolfKcaAlt (0x000990C8)
#define hTablePolfKcaAlt (0x00039ACC)
#define tPolfKcaBLo (0x0009911C)
#define hTablePolfKcaBLo (0x00039AE4)
#define tPolfKcaBHi (0x00099138)
#define hTablePolfKcaBHi (0x00039AE8)

/////////////////////
// Timing Hacks
/////////////////////

#define hBaseTiming (0x0004CCBC)
#define pBaseTiming (0xFFFF7D3C)
#define sBaseTiming (0x00042C10)
#define hPull3DTiming (0x00042EB0)
#define tBaseTimingPCruise (0x00099C44)
#define hTableBaseTimingPCruise (0x00042EAC)
#define tBaseTimingPNonCruise (0x00099C60)
#define hTableBaseTimingPNonCruise (0x00042EB8)
#define tBaseTimingRCruiseAvcs (0x00099C7C)
#define hTableBaseTimingRCruiseAvcs (0x00042EB4)
#define tBaseTimingRNonCruiseAvcs (0x00099C98)
#define hTableBaseTimingRNonCruiseAvcs (0x00042EBC)
#define pKcaIam (0xFFFF8068)
#define hFBKCRetardValue (0x00046D54)
#define dFBKCRetardValue ((float*)0x000D1EB8)
#define hFBKCRetardValueAlternate (0x00046AE4)
#define dFBKCRetardValueAlternate ((float*)0x000D1EC8)

/////////////////////
// AVCS Hacks (off; these addresses are unused)
/////////////////////

#define tIntakeAVCSCruise (0x0009B314)
#define tIntakeAVCSNonCruise (0x0009B330)
#define tExhaustAVCSCruise (0x0009B3D8)
#define tExhaustAVCSNonCruise (0x0009B3F4)
#define hPull3DIntakeAVCS (0x000639CC)
#define hPull3DExhaustAVCS (0x0006532C)

/////////////////////
// Spark Cut
/////////////////////


/////////////////////
// Flags-Signals
/////////////////////

#define pResumeFlags ((unsigned char*)0xFFFF650F)
#define ResumeBitMask ((unsigned char)0x01)
#define pCoastFlags ((unsigned char*)0xFFFF650E)
#define CoastBitMask ((unsigned char)0x01)
#define pBrakeFlags ((unsigned char*)0xFFFF6510)
#define BrakeBitMask ((unsigned char)0x01)
#define pClutchFlags ((unsigned char*)0xFFFF6C5F)
#define ClutchBitMask ((unsigned char)0x01)
#define pTestModeFlags ((unsigned char*)0xFFFF6C3C)
#define TestModeBitMask ((unsigned char)0x01)
#define pDefogFlags ((unsigned char*)0xFFFF6C57)
#define DefogBitMask ((unsigned char)0x01)
// High byte of the stored-data marker word: AA55 = valid, 4055 = clear learned
// values at next start (stock writers 0x5DA48 and 0x5DA76).
#define pSSMResetByte ((unsigned char*)0xFFFF30EE)

/////////////////////
// NonSpecific Engine params
/////////////////////

#define pFbkc1 ((unsigned char*)0xFFFF6F15)
#define pFbkc4 ((float*)0xFFFF7FF8)
#define pIam1 ((unsigned char*)0xFFFF6F17)
#define pIam4 ((float*)0xFFFF2E70)
#define pEngineSpeed ((float*)0xFFFF6CB0)
#define pVehicleSpeed ((float*)0xFFFF6C8C)
#define pCoolantTemp ((float*)0xFFFF4144)
#define pAtmoPress ((float*)0xFFFF6F38)
#define pManifoldAbsolutePressure ((float*)0xFFFF67F0)
#define pManifoldRelativePressure ((float*)0xFFFF67F4)
#define pInjectorPulseWidth ((float*)0xFFFF7BF0)
#define pInjectorLatency ((float*)0xFFFF72DC)
#define pIntakeAirTemp ((float*)0xFFFF4128)
// Processed temperatures, not aliases for the raw sensor floats above.
#define pIntakeChargeTemp ((float*)0xFFFF6948)
#define pEngineCoolantTemperature ((float*)0xFFFF6934)
#define pMassAirFlow ((float*)0xFFFF40B4)
#define pMafSensorVoltage ((short*)0xFFFF4042)
#define pEngineLoad ((float*)0xFFFF69D8)
#define pReqTorque ((float*)0xFFFF8374)
// Value after the sensor-fault fallback. FFFF68B8 is the raw value before it.
#define pThrottlePlate ((float*)0xFFFF68C0)
#define pCurrentGear ((unsigned char*)0xFFFF6EA3)
#define pAf1Res ((float*)0xFFFF40C8)

/////////////////////
// OBD Experimental stuff
/////////////////////

#define pObdVinDirect ((unsigned char*)0xFFFF2004)

/////////////////////
// New Definitions
/////////////////////

#define dLoadSmoothingA (0x000C4D6C)
#define dLoadSmoothingB (0x000C4D68)
#define dLoadSmoothingAlt (0x000C4D64)
#define dLoadSmoothingFinal (0x000C4D78)

/////////////////////
// Memory Reset
/////////////////////

#define sMemoryReset (0x0000FFEC)
#define hMemoryReset (0x0000FA44)
#define pMemoryResetLimit (0xFFFFBF9F)
#define hMemoryResetLimit (0x00011A44)

/////////////////////
// Dynamic RAM Tuning
/////////////////////

#define hPull2DFloatRamInjectStart (0x000BE9F0)
#define hPull2DFloatRamInjectEnd (0x000BEA18)
#define hPull3DFloatRamInjectStart (0x000BEAA4)
#define hPull3DFloatRamInjectEnd (0x000BEAC8)

// SSM B7 RAM write. The A8 addresses are in SsmExtendedReadTarget.h.
#define SSM_B7_ROM_START 0x000DC800
#define SSM_B7_ROM_LIMIT 0x000DC914
#define SSM_B7_DISPATCH_PTR 0x000894A0
#define SSM_B7_ORIGINAL_HANDLER 0x00087F2C
#define SSM_B7_RAM_START 0xFFFF3000
#define SSM_B7_RAM_END 0xFFFFBFFF
#define SSM_B7_RX_STAGING 0xFFFFA6C6
#define SSM_B7_TX_BUFFER 0xFFFFA7C3
#define SSM_B7_TX_COUNT 0xFFFFA818
// From ROMtoRAMArrayOffset (taken from the link) to one past pRamHoleEnd.
#define SSM_B7_WINDOW_START 0x00FFAE94
#define SSM_B7_WINDOW_END 0x00FFBF00
#define SSM_B7_RECV 0x0008A8F2
#define SSM_B7_SEND 0x0008A88E
#define SSM_B7_NRC 0x000862BE
#define SSM_B7_FINAL 0x0008A35E
#define SSM_B7_TRAILER 0x000893BC

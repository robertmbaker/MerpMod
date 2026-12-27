//stock ROM image info
#define ECU_IDENTIFIER 5A04784207
#define ECU_CALID_BASE AZ1G
#define ECU_CALID_REV 301F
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
// No cruise lever switches in this ROM (see Flags-Signals), so no live launch adjust, and
// the PROG_MODE menu cannot change values. PROG_MODE stays on: the shared fail-safe and
// boost code needs its ValetMode variable to compile.
#define LC_ADJ_HACKS 0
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

#define EXPECTED_MAF_SENSOR 3.487375f
#define EXPECTED_MAF_SD 3.73053f

/////////////////////
// NonSpecific Rom Info and Routines
/////////////////////

#define dCalId (0x00002004)
#define dEcuId (0x000D569C)
#define dRomHoleStart (0x000E1000)
// Highest stock application variable is FFFFA538. Boot code uses [B4E0,B800) for
// received messages; its stack starts at BFA0, so the hole ends below BF20.
#define pRamHoleStart (0xFFFFA570)
#define pRamHoleEnd (0xFFFFBEFF)
#define sPull2DFloat (0x000BE714)
#define sPull3DFloat (0x000BE7C8)

/////////////////////
// Switch Hacks
/////////////////////

#define pSiDrive ((unsigned char*)0xFFFF611E)
#define pTGVLeftVoltage ((unsigned short*)0xFFFF404A)
#define pTGVRightVoltage ((unsigned short*)0xFFFF403E)
#define pRearO2Voltage ((float*)0xFFFF43F8)
#define sShortToFloat (0x000BE47C)
#define hPull2DTipInEnrich (0x0002EA78)
#define tTipInEnrich (0x00083100)
#define tTipInEnrich2 (0x00083114)
#define hPull2DCrankingFuel (0x00025444)
#define tCrankingFuelA (0x000826B0)
#define tCrankingFuelB (0x000826C4)
#define tCrankingFuelC (0x000826D8)
#define tCrankingFuelD (0x000826EC)
#define tCrankingFuelE (0x00082700)
#define tCrankingFuelF (0x00082714)
#define hPull3DStartupEnrich1 (0x000262BC)
#define tStartupEnrich1Cruise (0x00083390)
#define tStartupEnrich1NonCruise (0x00083374)
#define hPull2DStartupEnrich2 (0x0002614C)
#define tStartupEnrich2_1A (0x00082784)
#define tStartupEnrich2_1B (0x000827C0)
#define tStartupEnrich2_2A (0x000827E8)
#define tStartupEnrich2_2B (0x00082824)
#define hPull2DStartupEnrich3 (0x00025DD4)
#define tStartupEnrich3_1A (0x00082728)
#define tStartupEnrich3_1B (0x0008273C)
#define tStartupEnrich3_2A (0x00082750)
#define tStartupEnrich3_2B (0x00082764)
#define hPull2DFrontO2Scaling (0x0004AB38)
#define tFrontO2Scaling (0x00084F58)
#define tIntakeTempCompensation (0x00083940)
#define hPull2DIntakeTempCompensation (0x00033978)

/////////////////////
// Rev Limit Hack
/////////////////////

#define hRevLimDelete (0x0003CFEC)
#define sRevLimStart (0x0002F554)
#define sRevLimEnd (0x0002F594)
#define pFlagsRevLim ((unsigned char*)0xFFFF74AC)
#define RevLimBitMask (0x01)

/////////////////////
// Speed Density Hack
/////////////////////

#define hMafCalc (0x00004928)
#define sMafCalc (0x000048CC)

/////////////////////
// Injector Hack
/////////////////////

#define dInjectorScaling ((float*)0x000C7B94)
#define hInjectorScaling (0x00025B0C)

/////////////////////
// Cel Hacks
/////////////////////

#define sCelTrigger (0x00076EE0)
#define hCelSignal (0x00076FB8)
#define pCelSignalOem ((unsigned char*)0xFFFF9852)

/////////////////////
// Boost Hacks
/////////////////////

#define hPullTargetBoost (0x00013F4C)
#define hTableTargetBoost (0x00013F48)
#define tTargetBoost (0x0008105C)

/////////////////////
// WGDC Hacks
/////////////////////

#define hPullWgdc (0x00014410)
#define hWgdc (0x0003CB08)
#define sWgdc (0x00013C98)
#define hTableWgdcInitial (0x0001440C)
#define tWgdcInitial (0x00081040)
#define hTableWgdcMax (0x0001442C)
#define tWgdcMax (0x00081024)

/////////////////////
// Primary Open Loop Fueling Hacks
/////////////////////

#define pPolf4Byte (0xFFFF719C)
#define hPull3DPolf (0x0002A858)
#define hPolf (0x0003D010)
#define sPolf (0x0002A604)
#define pPolfEnrich (0xFFFF719C)
#define tPolfKcaAlt (0x00083400)
#define hTablePolfKcaAlt (0x0002A854)
#define tPolfKcaBLo (0x00083454)
#define hTablePolfKcaBLo (0x0002A86C)
#define tPolfKcaBHi (0x00083470)
#define hTablePolfKcaBHi (0x0002A870)

/////////////////////
// Timing Hacks
/////////////////////

#define hBaseTiming (0x0003D0D4)
#define pBaseTiming (0xFFFF76CC)
#define sBaseTiming (0x000335C4)
#define hPull3DTiming (0x00033864)
#define tBaseTimingPCruise (0x00083F88)
#define hTableBaseTimingPCruise (0x00033860)
#define tBaseTimingPNonCruise (0x00083FA4)
#define hTableBaseTimingPNonCruise (0x0003386C)
#define tBaseTimingRCruiseAvcs (0x00083FC0)
#define hTableBaseTimingRCruiseAvcs (0x00033868)
#define tBaseTimingRNonCruiseAvcs (0x00083FDC)
#define hTableBaseTimingRNonCruiseAvcs (0x00033870)
#define pKcaIam (0xFFFF7A00)
#define hFBKCRetardValue (0x00037618)
#define dFBKCRetardValue ((float*)0x000CE804)
#define hFBKCRetardValueAlternate (0x000373A8)
#define dFBKCRetardValueAlternate ((float*)0x000CE814)

/////////////////////
// AVCS Hacks (off; these addresses come from one source and are unused)
/////////////////////

#define tIntakeAVCSCruise (0x00085574)
#define tIntakeAVCSNonCruise (0x00085590)
#define tExhaustAVCSCruise (0x00085478)
#define tExhaustAVCSNonCruise (0x00085494)
#define hPull3DIntakeAVCS (0x0005255C)
#define hPull3DExhaustAVCS (0x00053EA8)

/////////////////////
// Spark Cut
/////////////////////


/////////////////////
// Flags-Signals
/////////////////////

// No cruise or brake switch flags: the stock getter for SSM parameter 0x121 reports
// those bits as constant 0. The brake is not checked by launch control.
#define pClutchFlags ((unsigned char*)0xFFFF659F)
#define ClutchBitMask ((unsigned char)0x01)
#define pTestModeFlags ((unsigned char*)0xFFFF657C)
#define TestModeBitMask ((unsigned char)0x01)
#define pDefogFlags ((unsigned char*)0xFFFF6597)
#define DefogBitMask ((unsigned char)0x01)
// High byte of the stored-data marker word: AA55 = valid, 4055 = clear learned
// values at next start (stock writers 0x4CD14 and 0x4CD3C).
#define pSSMResetByte ((unsigned char*)0xFFFF2F92)

/////////////////////
// NonSpecific Engine params
/////////////////////

#define pFbkc1 ((unsigned char*)0xFFFF682D)
#define pFbkc4 ((float*)0xFFFF7990)
#define pIam1 ((unsigned char*)0xFFFF682F)
#define pIam4 ((float*)0xFFFF2D10)
#define pEngineSpeed ((float*)0xFFFF65F0)
#define pVehicleSpeed ((float*)0xFFFF65CC)
#define pCoolantTemp ((float*)0xFFFF413C)
#define pAtmoPress ((float*)0xFFFF6850)
#define pManifoldAbsolutePressure ((float*)0xFFFF61DC)
#define pManifoldRelativePressure ((float*)0xFFFF61E0)
// Without injector latency, as in AZ1G202G. FFFF7570 is the same value plus latency.
#define pInjectorPulseWidth ((float*)0xFFFF7580)
#define pInjectorLatency ((float*)0xFFFF6C88)
#define pIntakeAirTemp ((float*)0xFFFF4124)
// Processed temperatures, not aliases for the raw sensor floats above.
#define pIntakeChargeTemp ((float*)0xFFFF632C)
#define pEngineCoolantTemperature ((float*)0xFFFF6320)
#define pMassAirFlow ((float*)0xFFFF40B4)
#define pMafSensorVoltage ((short*)0xFFFF4046)
#define pEngineLoad ((float*)0xFFFF63B4)
#define pReqTorque ((float*)0xFFFF7D00)
// Value after the sensor-fault fallback. FFFF62A4 is the raw value before it.
#define pThrottlePlate ((float*)0xFFFF62AC)
#define pCurrentGear ((unsigned char*)0xFFFF67DD)
#define pAf1Res ((float*)0xFFFF40C8)

/////////////////////
// OBD Experimental stuff
/////////////////////

#define pObdVinDirect ((unsigned char*)0xFFFF2004)

/////////////////////
// New Definitions
/////////////////////

#define dLoadSmoothingA (0x000C2E50)
#define dLoadSmoothingB (0x000C2E4C)
#define dLoadSmoothingAlt (0x000C2E48)
#define dLoadSmoothingFinal (0x000C2E5C)

/////////////////////
// Memory Reset
/////////////////////

#define sMemoryReset (0x000100BC)
#define hMemoryReset (0x0000FA1C)
#define pMemoryResetLimit (0xFFFFBF9F)
#define hMemoryResetLimit (0x00011A70)

/////////////////////
// Dynamic RAM Tuning
/////////////////////

#define hPull2DFloatRamInjectStart (0x000BE71C)
#define hPull2DFloatRamInjectEnd (0x000BE744)
#define hPull3DFloatRamInjectStart (0x000BE7D0)
#define hPull3DFloatRamInjectEnd (0x000BE7F4)

// SSM B7 RAM write. The A8 addresses are in SsmExtendedReadTarget.h.
#define SSM_B7_ROM_START 0x000D8800
#define SSM_B7_ROM_LIMIT 0x000D8914
#define SSM_B7_DISPATCH_PTR 0x00074A68
#define SSM_B7_ORIGINAL_HANDLER 0x00073728
#define SSM_B7_RAM_START 0xFFFF3000
#define SSM_B7_RAM_END 0xFFFFBFFF
#define SSM_B7_RX_STAGING 0xFFFF9F0A
#define SSM_B7_TX_BUFFER 0xFFFFA007
#define SSM_B7_TX_COUNT 0xFFFFA05C
// From ROMtoRAMArrayOffset (taken from the link) to one past pRamHoleEnd.
#define SSM_B7_WINDOW_START 0x00FFA6E4
#define SSM_B7_WINDOW_END 0x00FFBF00
#define SSM_B7_RECV 0x00075ECE
#define SSM_B7_SEND 0x00075E6A
#define SSM_B7_NRC 0x00071AD2
#define SSM_B7_FINAL 0x0007593A
#define SSM_B7_TRAILER 0x00074984

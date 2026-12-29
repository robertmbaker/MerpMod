//stock ROM image info
//#define ECU_IDENTIFIER 52125A5007
#define ECU_CALID_BASE A2TB
//#define ECU_CALID_REV 000N
//#define ECU_CALIBRATION_ID A2TB000N
//#define ECU_IDENTIFIER_CHARS (10)
//#define ECU_CALIBRATION_CHARS (8)
//#define AUTO_TRANS 0	
//#define SD_DMAP 0
//#define MOD_IDENTIFIER STRI(A2TB000N.MeRpMoD.Switch.Testing.v00.60.d16.11.17.1514)
#define MOD_ECUID 52125A5007
//#define MOD_DATE 14.10.17.15.58
#define ECU_IDENTIFIER_CHARS (10)
#define ECU_CALIBRATION_CHARS (8)
// This ROM's B7 dispatcher, helpers, scratch RAM and code pocket are verified.
#define SSM_B7_TARGET_VALIDATED 1
// SSM A8 reads: SsmExtendedRead.c. See SSM_EXTENDED_READ.md for its test status.
#ifndef SSM_EXTENDED_READ
#define SSM_EXTENDED_READ 1
#endif
// Only this target reserves CustomCan mailboxes 29/30 for dynamic push v1.
#define RLIVETUNER_DYNAMIC_PUSH 1
// Stock uses HCAN0 mailboxes 1-19; 19 receives ID 0x51B, which the ethanol sensor
// message (0x0EC) used to replace. Mailbox 20 is free.
#define CUSTOM_CAN_ECA_MB 20
// Clear the filter mask of every mailbox MerpMod sets up (SH7058 mailbox layout).
#define CUSTOM_CAN_CLEAR_MASK
#define CUSTOM_CAN_SPARE_MCS mcsInactive // unused slots leave their mailbox alone
// Nothing on this car reads the gauge messages 0x640 and 0x641, and RLiveTuner logs over 0x642/0x643.
// Remove this line to send them again (every 10 ms, mailboxes 27 and 28).
#define CUSTOM_CAN_BROADCAST_OFF
// Counts knock events per measurement slot. Experimental and off by default:
// it hooks the knock detector. See ecuhacks/KNOCK_SLOTS.md before enabling it.
#ifndef KNOCK_SLOT_RECORDER
#define KNOCK_SLOT_RECORDER 0
#endif
#define KNOCK_SLOT_GATE_PTR 0x000160EC
#define KNOCK_SLOT_GATE 0x00028734
#define KNOCK_SLOT_ADD_PTR 0x0004254C
#define KNOCK_SLOT_ADD 0x0000255C
#define KNOCK_SLOT_RESUME 0x0000B1D6
#include "Switch.h"
#define MOD_CONFIG Switch
#define MOD_BUILD Testing
#define MOD_RELEASE 0
#define ECU_CALIBRATION_ID A2TB000N
#define ECU_IDENTIFIER 52125A5007

#define AUTO_TRANS 0
#define SD_DMAP		0
					
#define ECU_IDENTIFIER_CHARS (10)
#define ECU_CALIBRATION_CHARS (8)
//#define MOD_CALIBRATION_ID	FFFFFFFF
#define MOD_ECU_IDENTIFIER FFFFFFFFFF

#define EXPECTED_MAF_SENSOR 3.388727f
#define EXPECTED_MAF_SD 3.73053f

//mod info
#define MOD_VERSION AM16
#define MOD_YEAR 25
#define MOD_MONTH 07
#define MOD_DAY 24

// HACK CONFIGURATION
/*#define MEMORY_HACKS 1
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
#define E85_HACKS 0
#define AVCS_HACKS 0
#define CAN_HACKS 1
#define RAM_PERSIST 1
#define DYN_RAMTUNING 1
#define RAM_HOLE_SCANNER 0*/

/////////////////////
// NonSpecific Rom Info and Routines
/////////////////////

#define dCalId (0x00002000)
#define dEcuId (0x000D3440)
// Main checksum word (0x2000-0xFFAF7), different for every build and tune
#define dRomChecksum (0x000FFB88)
// Checksum the persistent settings and RAM tuned tables, see Initializer.c
#define RAM_SETTINGS_CHECK
#define dRomHoleStart (0x000E1E30)
#define pRamHoleStart (0xFFFFAFB0)
// The boot code runs at every reset with its stack at 0xFFFFBFA0 and overwrites memory down to
// 0xFFFFBF40. RAM tables there would be lost, and the settings checksum would fail at every start.
#define pRamHoleEnd (0xFFFFBEFF)
#define sPull2DFloat (0x000020AC)
#define sPull3DFloat (0x00002160)

/////////////////////
// Switch Hacks
/////////////////////

#define pSiDrive ((unsigned char*)0xffff6637)   
#define pTGVLeftVoltage ((unsigned short*)0xFFFF5C0E)
#define pTGVRightVoltage ((unsigned short*)0xFFFF5C10)
#define pRearO2Voltage ((float*)0xFFFF5CC4)
#define sShortToFloat (0x000025A4)
#define hPull2DTipInEnrich (0x0003AA18)
#define tTipInEnrich (0x000A5F28)
#define tTipInEnrich2 (0x000A5F28)
#define hPull2DCrankingFuel (0x00031F00)  
#define tCrankingFuelA (0x000A583C)
#define tCrankingFuelB (0x000A5850)
#define tCrankingFuelC (0x000A5864)
#define tCrankingFuelD (0x000A5878)
#define tCrankingFuelE (0x000A588C)
#define tCrankingFuelF (0x000A58A0)
#define hPull3DStartupEnrich1 (0x00032AD0)
#define tStartupEnrich1Cruise (0x000A60D4)
#define tStartupEnrich1NonCruise (0x000A60B8)
#define hPull2DStartupEnrich2 (0x000329AC)
#define tStartupEnrich2_1A (0x000A5910)
#define tStartupEnrich2_1B (0x000A5924)
#define tStartupEnrich2_2A (0x000A5938)
#define tStartupEnrich2_2B (0x000A594C)
#define hPull2DStartupEnrich3 (0x000327DC)
#define tStartupEnrich3_1A (0x000A58C0)
#define tStartupEnrich3_1B (0x000A58D4)
#define tStartupEnrich3_2A (0x000A58E8)
#define tStartupEnrich3_2B (0x000A58FC)
#define hPull2DFrontO2Scaling (0x000C084)
#define tFrontO2Scaling (0x000A7768)

/////////////////////
// Rev Limit Hack
/////////////////////

#define hRevLimDelete (0x000160FC)
#define sRevLimStart (0x0003B898)
#define sRevLimEnd (0x0003B8C8)
#define pFlagsRevLim ((unsigned char*)0xFFFF7C60)
#define RevLimBitMask (0x01)
// Choose the limit from clutch and speed only, see RevLimiter.c. Uses the vehicle speed and
// the manifold pressure limit for fuel resume that suit the stock limiter on this ROM.
#define REVLIM_CLUTCH_SPEED_LIMITS
#define pRevLimVehicleSpeed ((float*)0xFFFF6E18)
#define dRevLimResumeMap ((float*)0x000C9BD0)

/////////////////////
// Speed Density Hack
/////////////////////

#define hMafCalc (0x000083B4)
#define sMafCalc (0x00008358)
// Timing Compensation A (IAT). 0x7FF0 / 0xA782C, used here before, is the intake
// temperature sensor scaling: hooking that breaks the IAT reading itself.
#define hPull2DIntakeTempCompensation (0x00040378)
#define tIntakeTempCompensation (0x000A65F0)
#define pEngineCoolantTemperature ((float*)0xffff6ba8)

/////////////////////
// Injector Hack
/////////////////////

#define dInjectorScaling ((float*)0x000C9658)
#define hInjectorScaling (0x000325EC)

/////////////////////
// Cel Hacks
/////////////////////
#define sCelTrigger (0x00097AD8)
#define hCelSignal (0x00097BF0)
#define pCelSignalOem ((unsigned char*)0xFFFFA27A)

/////////////////////
// Boost Hacks
/////////////////////

#define hPullTargetBoost (0x00017EE0)
#define hTableTargetBoost (0x00017EE8)
#define tTargetBoost (0x000A4170)
// Keep the table pointer stock, so target boost is current while the boost hack is off.
#define TARGETBOOST_KEEP_OEM_TABLE
#define hTableTargetBoostAlt (0x00017edc)
#define tTargetBoostAlt (0x000A4154)

/////////////////////
// WGDC Hacks
/////////////////////

#define hPullWgdc (0x00018234)
#define hWgdc (0x00015B70)
#define sWgdc (0x00017A24)
#define sJsrWgdcInitial (0x000180fe)
#define hTableWgdcInitial (0x00018238)
#define tWgdcInitial (0x000A4138)
#define tTableWgdcInitialAlt (0x000a411c)
#define hJsrWgdcMax (0x00018140)
#define hTableWgdcMax (0x00018268)
#define tWgdcMax (0x000A4100)
#define tWgdcMaxAlt (0x000a40e4)

/////////////////////
// Primary Open Loop Fueling Hacks
/////////////////////

#define pPolf4Byte (0xFFFF7A20)
#define hPull3DPolf (0x000374B8)
#define tPolf (0x000A6198)
#define hTablePolf (0x000374c4)
#define hJsrPolf (0x00037328)
#define hPolf (0x00016130)
#define sPolf (0x00037268)
#define pPolfEnrich (0xFFFF7A20)

/////////////////////
// Timing Hacks
/////////////////////

#define hBaseTiming (0x000161f0)
#define sBaseTiming (0x0003FF8A)
#define pBaseTiming (0xFFFF7E60)
#define hPull3DTiming (0x00040150)
// Keep the four table pointers below stock, so the OEM cruise/non-cruise blend and
// AVCS reference correction still work while the timing hack is off.
#define TIMING_KEEP_OEM_TABLES
// hBaseTiming and hPolf already call both hacks; do not run them again from EcuHacksMain.
#define TIMING_POLF_OWN_HOOKS_ONLY
#define hTableBaseTimingPCruise (0x00040154)
#define tBaseTimingPCruise (0x000A69E4)
#define hTableBaseTimingPNonCruise (0x0004015C)
#define tBaseTimingPNonCruise (0x000A6A00)
#define hTableBaseTimingRCruiseAvcs (0x00040158)
#define tBaseTimingRCruiseAvcs (0x000A6A1C)
#define hTableBaseTimingRNonCruiseAvcs (0x00040160)
#define tBaseTimingRNonCruiseAvcs (0x000A6A38)
#define hSubKca (0x0003f858)
#define pKcaIam (0xFFFF8078)
#define hFBKCRetardValue (0x00042C94)
#define dFBKCRetardValue ((float*)0x000CDFA8)
#define hFBKCRetardValueAlternate (0x00042A3C)
#define dFBKCRetardValueAlternate ((float*)0x000CDFB8)

/////////////////////
// AVCS Hacks
/////////////////////
#define tIntakeAVCSCruise (0x000a7c28)
#define tIntakeAVCSNonCruise (0x000a7c44)
#define hPull3DIntakeAVCS (0x0005acc0)
#define tIntakeAVCSNonCruiseCols (0x000d47c8)
#define tIntakeAVCSNonCruiseRows (0x000d4804)
#define tIntakeAVCSNonCruiseData (0x000d4844)

/////////////////////
// Spark Cut
/////////////////////
#define sSparkCutOcrStart (0x0000a7ea)
#define sSparkCutOcrEnd (0x0000a800)
#define sSparkCutGrStart (0x0000a85a)
#define sSparkCutGrEnd (0x0000a862)

/////////////////////
// Flags-Signals
/////////////////////

#define pResumeFlags ((unsigned char*)0xFFFF66FB)
#define ResumeBitMask ((unsigned char)0x01)
#define pCoastFlags ((unsigned char*)0xFFFF66FA)
#define CoastBitMask ((unsigned char)0x01)
#define pBrakeFlags ((unsigned char*)0xFFFF66FC)
#define BrakeBitMask ((unsigned char)0x01)
#define pClutchFlags ((unsigned char*)0xFFFF6DF5)
#define ClutchBitMask ((unsigned char)0x01)
#define pTestModeFlags ((unsigned char*)0xFFFF6DDA)
#define TestModeBitMask ((unsigned char)0x01)
#define pDefogFlags ((unsigned char*)0xffff6dee)
#define DefogBitMask ((unsigned char)0x01)
#define pSSMResetByte ((unsigned char*)0xFFFF31A6)

/////////////////////
// NonSpecific Engine params
/////////////////////

#define pFbkc1 ((unsigned char*)0xFFFF706A)
#define pFbkc4 ((float*)0xFFFF8014)
#define pIam1 ((unsigned char*)0xFFFF706F)
#define pIam4 ((float*)0xFFFF2F54)
#define pEngineSpeed ((float*)0xFFFF6E48)
#define pVehicleSpeed ((float*)0xFFFF6E1C)
#define pCoolantTemp ((float*)0xFFFF5CB4)
#define pAtmoPress ((float*)0xFFFF7084)
#define pManifoldAbsolutePressure ((float*)0xFFFF6A74)
#define pManifoldRelativePressure ((float*)0xFFFF6A78)
#define pInjectorPulseWidth ((float*)0xFFFF7D10)
#define pInjectorLatency ((float*)0xFFFF7D24)
#define pIntakeAirTemp ((float*)0xFFFF5CA4)
#define pIntakeChargeTemp ((float*)0xFFFF6BB4)
#define pMassAirFlow ((float*)0xffff5cd8)
#define pMafSensorVoltage ((short*)0xFFFF5C02)
#define pEngineLoad ((float*)0xffff6c40)
#define pReqTorque ((float*)0xFFFF8320)
#define pThrottlePlate ((float*)0xFFFF6B14)
#define pCurrentGear ((unsigned char*)0xFFFF701D)
#define pAf1Res ((float*)0xFFFF5F10)
#define pDeltaMap ((float*)0xffff6a68)

/////////////////////
// OBD Experimental stuff
/////////////////////

//#define pObdVinDirect ((unsigned char*)0xFFFF2004)

/////////////////////
// New Definitions
/////////////////////

#define dLoadSmoothingA (0x000C39C8)
#define dLoadSmoothingB (0x000C39C4)
#define dLoadSmoothingAlt (0x000C39C0)
#define dLoadSmoothingFinal (0x000C39D4)

/////////////////////
// Memory Reset
/////////////////////

#define sMemoryReset (0x0000F9B8)
#define hMemoryReset (0x0000DC74)
#define pMemoryResetLimit (0xFFFFBFBB)
#define hMemoryResetLimit (0x00012CDC)

////////////////////
// RAM Tuning
////////////////////
#define hPull2DFloatRamInjectStart (0x000020B4)
#define hPull2DFloatRamInjectEnd (0x000020DC)
#define hPull3DFloatRamInjectStart (0x00002168)
#define hPull3DFloatRamInjectEnd (0x0000218C)
// Native CAN B7 profile. Do not copy these addresses to another calibration.
#define SSM_B7_ROM_START 0x000EFB00
#define SSM_B7_ROM_LIMIT 0x000F0000
#define SSM_B7_DISPATCH_PTR 0x00093F4C
#define SSM_B7_ORIGINAL_HANDLER 0x00093C24
#define SSM_B7_RAM_START 0xFFFF3000
#define SSM_B7_RAM_END 0xFFFFBFFF
#define SSM_B7_RX_STAGING 0xFFFFA962
#define SSM_B7_TX_BUFFER 0xFFFFAA5F
#define SSM_B7_TX_COUNT 0xFFFFAAB8
#define SSM_B7_WINDOW_START 0x00FFB124
#define SSM_B7_WINDOW_END 0x00FFBF00
#define SSM_B7_RECV 0x00096842
#define SSM_B7_SEND 0x000967DE
#define SSM_B7_NRC 0x000929D4
#define SSM_B7_FINAL 0x000962AE
#define SSM_B7_TRAILER 0x00093FFC

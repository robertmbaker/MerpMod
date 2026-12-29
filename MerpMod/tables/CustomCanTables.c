#include "EcuHacks.h"

/////////////////
//Constants
/////////////////
#if CAN_HACKS
#if RLIVETUNER_DYNAMIC_PUSH
#include "DynamicPush.h"
#endif

unsigned short CANBusECAUpdateCount CANDATA = 45;
//temp
//CanMessageSetupStruct ccm00 CANDATA = {.id = 0x640,	.ext = 0,	.dlc = 8,	.bus = 0,	.mailBox = 27,	.mcs = mcsTrans, 	.nmc = 0, .rate =  10, .callback = 0};


//CanMessageSetupStruct ccm00 CANDATA = {.id = 0x506, .ext = 0,	.dlc = 3,	.bus = 0,	.mailBox = 19,	.mcs = mcsReceive, 	.nmc = 1, .rate =   0, .callback = (unsigned long)&raceGradeKeyPadCallback};
//CanMessageSetupStruct ccm04 CANDATA = {.id = 0x720,	.ext = 0,	.dlc = 8,	.bus = 0,	.mailBox = 23,	.mcs = mcsReceive, 	.nmc = 1, .rate =   0, .callback = (unsigned long)&canCallbackRamTune};
//CanMessageSetupStruct ccm06 CANDATA = {.id = 0x180, .ext = 1,	.dlc = 8,	.bus = 0,	.mailBox = 25,	.mcs = mcsReceive, 	.nmc = 1, .rate =   0, .callback = (unsigned long)&canCallbackAEMwideband};
//CanMessageSetupStruct ccm07 CANDATA = {.id = 0x190,	.ext = 0,	.dlc = 4,	.bus = 0,	.mailBox = 26,	.mcs = mcsReceive, 	.nmc = 1, .rate =   0, .callback = (unsigned long)&canCallbackMK3e85Packet};
//CanMessageSetupStruct *ccmGroup[8] CANDATA;// = {&ccm00,&ccm01,&ccm02,&ccm03,&ccm04,&ccm05,&ccm06,&ccm07};
//CanMessageSetupStruct ccm01 CANDATA = {.id = 0x0EC,	.ext = 0,	.dlc = 8,	.bus = 0,	.mailBox = 20,	.mcs = mcsReceive, 	.nmc = 1, .rate =   0, .callback = (unsigned long)&canCallbackECAPacket}; 


//CanMessageSetupStruct ccm00 CANDATA = {.id = 0x640, .ext = 0,	.dlc = 8,	.bus = 0,	.mailBox = 19,	.mcs = mcsTrans, 	.nmc = 0, .rate =   100, .callback = 0};
//CanMessageSetupStruct ccm02 CANDATA = {.id = 0x641, .ext = 0,	.dlc = 5,	.bus = 0,	.mailBox = 21,	.mcs = mcsTrans, 	.nmc = 0, .rate =   100, .callback = 0}; 


/* Mailboxes must be ones the stock ROM leaves alone; tools/verify_port.py checks.
   CUSTOM_CAN_ECA_MB: ethanol sensor receive (0x0EC).
   CUSTOM_CAN_SPARE_MCS: mcsInactive leaves the mailboxes of unused slots 1-7 untouched.
   CUSTOM_CAN_BROADCAST_OFF: do not send 0x640/0x641, and do not copy their values every ms. */
#ifdef CUSTOM_CAN_BROADCAST_OFF
#define CUSTOM_CAN_BROADCAST_MCS mcsInactive
#define CUSTOM_CAN_BROADCAST_RATE 0
#else
#define CUSTOM_CAN_BROADCAST_MCS mcsTrans
#define CUSTOM_CAN_BROADCAST_RATE 10
#endif
#ifndef CUSTOM_CAN_ECA_MB
#define CUSTOM_CAN_ECA_MB 19
#endif
#ifndef CUSTOM_CAN_SPARE_MCS
#define CUSTOM_CAN_SPARE_MCS mcsTrans
#endif

CanMessageSetupStruct ccm00 CANDATA = {.id = 0x0EC, .ext = 0,	.dlc = 8,	.bus = 0,	.mailBox = CUSTOM_CAN_ECA_MB,	.mcs = mcsReceive, 	.nmc = 1, .rate =   0, .callback = (unsigned long)&canCallbackECAPacket};
// Unused slots. Rate 0 = never sent; at 10 each put an empty frame with ID 000 on
// the bus every 10 ms, which also delayed Push frames.
CanMessageSetupStruct ccm01 CANDATA = {.id = 0x000,	.ext = 0,	.dlc = 0,	.bus = 0,	.mailBox = 20,	.mcs = CUSTOM_CAN_SPARE_MCS, 	.nmc = 0, .rate =  0, .callback = 0}; 
CanMessageSetupStruct ccm02 CANDATA = {.id = 0x000,	.ext = 0,	.dlc = 0,	.bus = 0,	.mailBox = 21,	.mcs = CUSTOM_CAN_SPARE_MCS, 	.nmc = 0, .rate =  0, .callback = 0}; 
CanMessageSetupStruct ccm03 CANDATA = {.id = 0x000,	.ext = 0,	.dlc = 0,	.bus = 0,	.mailBox = 22,	.mcs = CUSTOM_CAN_SPARE_MCS,    .nmc = 0, .rate =  0, .callback = 0}; 
CanMessageSetupStruct ccm04 CANDATA = {.id = 0x000,	.ext = 0,	.dlc = 0,	.bus = 0,	.mailBox = 23,	.mcs = CUSTOM_CAN_SPARE_MCS, 	.nmc = 0, .rate =  0, .callback = 0};
CanMessageSetupStruct ccm05 CANDATA = {.id = 0x000,	.ext = 0,	.dlc = 0,	.bus = 0,	.mailBox = 24,	.mcs = CUSTOM_CAN_SPARE_MCS, 	.nmc = 0, .rate =  0, .callback = 0};
CanMessageSetupStruct ccm06 CANDATA = {.id = 0x000, .ext = 0,	.dlc = 0,	.bus = 0,	.mailBox = 25,	.mcs = CUSTOM_CAN_SPARE_MCS, 	.nmc = 0, .rate =  0, .callback = 0};
CanMessageSetupStruct ccm07 CANDATA = {.id = 0x000,	.ext = 0,	.dlc = 0,	.bus = 0,	.mailBox = 26,	.mcs = CUSTOM_CAN_SPARE_MCS, 	.nmc = 0, .rate =  0, .callback = 0};
CanMessageSetupStruct ccm08 CANDATA = {.id = 0x640,	.ext = 0,	.dlc = 8,	.bus = 0,	.mailBox = 27,	.mcs = CUSTOM_CAN_BROADCAST_MCS, 	.nmc = 0, .rate = CUSTOM_CAN_BROADCAST_RATE, .callback = 0};
CanMessageSetupStruct ccm09 CANDATA = {.id = 0x641,	.ext = 0,	.dlc = 8,	.bus = 0,	.mailBox = 28,	.mcs = CUSTOM_CAN_BROADCAST_MCS, 	.nmc = 0, .rate = CUSTOM_CAN_BROADCAST_RATE, .callback = 0};
#if RLIVETUNER_DYNAMIC_PUSH
CanMessageSetupStruct ccm10 CANDATA = {.id = PUSH_REQUEST_ID, .dlc = 8, .mailBox = PUSH_RX_MB, .mcs = mcsReceiveBase, .nmc = 0};
CanMessageSetupStruct ccm11 CANDATA = {.id = PUSH_DATA_ID, .dlc = 8, .mailBox = PUSH_TX_MB, .mcs = mcsTrans};
#else
CanMessageSetupStruct ccm10 CANDATA = {.id = 0x000,	.ext = 0,	.dlc = 0,	.bus = 0,	.mailBox = 29,	.mcs = mcsTrans, 	.nmc = 0, .rate =  0, .callback = 0};
CanMessageSetupStruct ccm11 CANDATA = {.id = 0x000,	.ext = 0,	.dlc = 0,	.bus = 0,	.mailBox = 30,	.mcs = mcsTrans, 	.nmc = 0, .rate =  0, .callback = 0};
#endif

#if KNOCK_SLOT_RECORDER
// Replace the one-byte link placeholder and three alignment bytes.
unsigned char knockSlotEdges[4] __attribute__((section("RamHole"),aligned(4)));
#else
unsigned char dataLinkedInRam  __attribute__ ((section ("RamHole")));
#endif


//640: BBBB FFFF  //boost fuel press 
//641: cifo exxx //temps ethanol
//642:
//643:

/*
unsigned long cmDTaddr[cmDTCount] CANDATA = {
	(unsigned long)&pRamVariables.rgBackLight,(unsigned long)&pRamVariables.rgBackLight,
	(unsigned long)&pRamVariables.MasterInitFlag,
	(unsigned long)&pRamVariables.MapSwitch,
	(unsigned long)&pRamVariables.LCEngaged,
	(unsigned long)&pRamVariables.FFSEngaged,
	(unsigned long)&pRamVariables.TimingHackEnabled,
	(unsigned long)&pRamVariables.PolfOutputFP,
	(unsigned long)&pRamVariables.MafMode,
	(unsigned long)&pRamVariables.MapBlendRatio,
	(unsigned long)&pRamVariables.aemLambda,(unsigned long)&pRamVariables.aemOxygen,(unsigned long)&pRamVariables.aemDataValid,(unsigned long)&pRamVariables.aemSensorFault,
	(unsigned long)&pRamVariables.rEthanolCAN,(unsigned long)&pRamVariables.tFuelCAN};
*/


unsigned long cmDTaddr[cmDTCount] CANDATA = {
	(unsigned long)pManifoldRelativePressure, (unsigned long)&pRamVariables.FuelPressureDifferential,
	(unsigned long)pCoolantTemp,(unsigned long)pIntakeAirTemp,(unsigned long)&pRamVariables.tFuelCAN,(unsigned long)&pRamVariables.rEthanolCAN,
	(unsigned long)&pRamVariables.WideBandLambda,0,0,0,
	0,0,0,0,	
	0,0};


//format conversion prior to transmitting
// this controls whether the address table cmdtaddr is checked.
// it is also the input to the format conversion	
unsigned char cmDTtypeIn[cmDTCount] CANDATA = {
#ifdef CUSTOM_CAN_BROADCAST_OFF
	dtUndefined,dtUndefined,
	dtUndefined,dtUndefined,dtUndefined,dtUndefined,
	dtUndefined,dtUndefined,dtUndefined,dtUndefined,
#else
	dtFloat,dtFloat,
	dtFloat,dtFloat,dtChar,dtChar,
	dtFloat,dtUndefined,dtUndefined,dtUndefined,
#endif
	dtUndefined,dtUndefined,dtUndefined,dtUndefined,
	dtUndefined,dtUndefined};

unsigned char cmDTtypeOut[cmDTCount] CANDATA = {
	dtFloat,dtFloat,
	dtChar,dtChar,dtChar,dtChar,
	dtFloat,dtChar,dtChar,dtChar,
	dtChar,dtChar,dtChar,dtChar,
	dtChar,dtChar};
	
unsigned char cmDTccm[cmDTCount] CANDATA = {
	8,8,
	9,9,9,9,
	9,0,0,0,
	0,0,0,0,
	0,0};
	
unsigned char cmDTpos[cmDTCount] CANDATA = {
	0,4,
	0,1,2,3,
	4,0,0,0,
	0,0,0,0,
	0,0};
	
float cmDTscale[cmDTCount] CANDATA = {
	0,0,
	0,0,0,0,
	0,0,0,0,
	0,0,0,0,0,0};
	
float cmDToffset[cmDTCount] CANDATA = {
	0,0,
	0,0,0,0,
	0,0,0,0,
	0,0,0,0,0,0};

#endif
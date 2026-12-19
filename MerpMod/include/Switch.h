/*
	Copyright (C) 2012-2013 Merrill A. Myers III merrillamyersiii@gmail.com
	
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.
*/

// Switch Release configuration

///////////////////////////////
//		HACK CONFIGURATION	//
//////////////////////////////
							//
#define MEMORY_HACKS 1		//
#define VIN_HACKS 0			//
#define VIN_TEST_LOG 0		//
#define SWITCH_HACKS 1		//
#define SD_HACKS	1		//
#define REVLIM_HACKS 1		//
#define	LC_ADJ_HACKS 1		//
#define PROG_MODE 1			//
#define SPARK_HACKS 0		//
#define CEL_HACKS 1			// NOTE 2026-11-12: hook patch entry DISABLED in Metadata.c — hCelSignal 0x97BF0 pool slot feeds SSM scan code on 250724 base; applying it kills SSM-CAN comms. Code stays compiled for linking.
#define BOOST_HACKS 1		//
#define TIMING_HACKS 1		//
#define POLF_HACKS 1		//	
#define PGWG_HACKS 1		//
#define INJECTOR_HACKS 1	//
#define REQTORQUE_HACKS 0	//
#define E85_HACKS 1			//
#define AVCS_HACKS 0		//
#define CAN_HACKS 1			//
#define DUAL_FRONTO2_HACKS 0//
#define DUALMAF_HACKS 0		//
//////////////////////////////
							
//////////////////////////////
//		RAMTUNING FLAGS		//
//////////////////////////////
							//
#define RAM_PERSIST 1		//
#define DYN_RAMTUNING 1		//
// The enhanced A8 reader source is not part of this repository; see SsmA8Read.h.
#ifndef A8_ENHANCED
#define A8_ENHANCED 0
#endif
// B7 is opt-in by validated target capability; command-line 0 disables it.
#ifndef SSM_B7_WRITE
#if defined(SSM_B7_TARGET_VALIDATED) && SSM_B7_TARGET_VALIDATED && DYN_RAMTUNING
#define SSM_B7_WRITE 1
#else
#define SSM_B7_WRITE 0
#endif
#endif
#define RAM_HOLE_SCANNER 0  //
							//
//////////////////////////////	
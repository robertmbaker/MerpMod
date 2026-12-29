/*
	Copyright (C) 2017-2017 Johnny Lloyd Wall jlwall@gmail.com
	
    This program is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    This program is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.
*/


#include "EcuHacks.h"
#if CAN_HACKS
#if RLIVETUNER_DYNAMIC_PUSH
#include "DynamicPush.h"

/* SH7058 HCAN0 mailbox layout, hardware manual sections 16.3 and 16.5. */
#define PUSH_MB_ADDR(n) (0xFFFFD100UL + 0x20UL * (n))
#define PUSH_RX_BIT (1u << (PUSH_RX_MB - 16))
#define PUSH_TX_BIT (1u << (PUSH_TX_MB - 16))
#define PUSH_RXPR (*(volatile unsigned short *)0xFFFFD040UL)
#define PUSH_TXPR (*(volatile unsigned short *)0xFFFFD020UL)
#define PUSH_RFPR (*(volatile unsigned short *)0xFFFFD048UL)
#define PUSH_MBIMR (*(volatile unsigned short *)0xFFFFD050UL)

static short readPushSignal(unsigned char id) ROMCODE __attribute__((optimize("Os","no-jump-tables")));
static short readPushSignal(unsigned char id)
{
    /* Literal, typed sources only. Keep IDs and scales in sync with rt-core. */
    switch (id) {
    case 0: return 0;
    case 1: return push_quantize(*pEngineSpeed, 1.0f);
    case 2: return push_quantize(*pManifoldRelativePressure, 10.0f);
    case 3: return push_quantize(*pThrottlePlate, 100.0f);
    case 4: return push_quantize(*pCoolantTemp, 100.0f);
    case 5: return push_quantize(pRamVariables.WideBandLambda, 1000.0f);
    case 6: return *pCurrentGear;
    case 7: return push_quantize(pRamVariables.rEthanolCAN, 100.0f);
    case 8: return push_quantize(pRamVariables.FuelPressureDifferential, 10.0f);
    default: return PUSH_INVALID;
    }
}

#define PUSH2_CODE __attribute__((section("PushV2Code"),aligned(4),optimize("Os","no-jump-tables")))
/* Legacy reads stay byte-for-byte in their original section. Additional IDs
 * use only this ROM-resident, typed catalog; callers cannot supply addresses. */
#include "DynamicPushV2Read.h"
#define PUSH2_CHECK(id, expression, type, scale) \
    typedef char push2_type_##id[__builtin_types_compatible_p( \
        __typeof__(expression), PUSH2_CTYPE_##type) ? 1 : -1];
PUSH_V2_ADDITIONS(PUSH2_CHECK)
#undef PUSH2_CHECK
#define PUSH2_ENTRY(id, expression, type, scale) \
    { &(expression), scale, PUSH2_KIND_##type },
static const Push2Source push2Sources[] __attribute__((section("PushV2Data"))) = {
    PUSH_V2_ADDITIONS(PUSH2_ENTRY)
};
#undef PUSH2_ENTRY
typedef char push2_count_check[sizeof(push2Sources) == 8 * (PUSH_V2_ID_COUNT - 8) ? 1 : -1];

static short readPushV2Signal(unsigned char id) PUSH2_CODE;
static short readPushV2Signal(unsigned char id)
{
    if (id <= 8) return readPushSignal(id);
    if (id > PUSH_V2_ID_COUNT) return PUSH_INVALID;
    return push2_read(&push2Sources[id - 9]);
}

/* Only existing unused members and explicitly reclaimed padding are used.
 * The A2TB000N linked verifier compares the surrounding offsets and registry. */
#define PUSH2_OFF(member) __builtin_offsetof(RamVariables, member)
static const unsigned short push2Offsets[16] __attribute__((section("PushV2Data"))) = {
    PUSH2_OFF(blank0), PUSH2_OFF(blank1), PUSH2_OFF(blank2), PUSH2_OFF(randomTimer),
    PUSH2_OFF(ecuHacksMainCtr), PUSH2_OFF(swblank), PUSH2_OFF(SDempty), PUSH2_OFF(sdempty1),
    PUSH2_OFF(celunused), PUSH2_OFF(pushV2ProgPadding[0]), PUSH2_OFF(pushV2ProgPadding[1]),
    PUSH2_OFF(pushV2ProgPadding[2]), PUSH2_OFF(bhempty), PUSH2_OFF(bhempty1),
    PUSH2_OFF(bhempty2), PUSH2_OFF(pushV2RevPadding)
};
#undef PUSH2_OFF
#define PUSH2_WAIT_TX 0xffu /* Outside the sample scheduler's phase range. */

static int pushV2Tick(const unsigned char *request, unsigned short *selection,
                      unsigned short *ticks, volatile unsigned char *out) PUSH2_CODE;
static int pushV2Tick(const unsigned char *request, unsigned short *selection,
                      unsigned short *ticks, volatile unsigned char *out)
{
    PushV2 *state = &pRamVariables.pushV2.v;
    unsigned short *stage = &pRamVariables.pushV2Stage;
    unsigned char *bytes = (unsigned char *)&pRamVariables;
    if (*selection) { /* Existing v1 lease always wins over partial staging. */
        *stage = 0;
        return 0;
    }
    if (*stage) --*stage;
    /* Validate COMMIT even with a queued idle beacon. Keep the reconnect
     * barrier in MB30 and hold sequence/phase until it drains. */
    if (request && request[0] >= 0xd6 && request[0] <= 0xda &&
        (request[0] != 0xd9 || state->phase != PUSH2_WAIT_TX)) {
        int was_active = state->mode == PUSH2_ACTIVE;
        unsigned short lease = was_active ? *ticks : 0;
        if (push2_command(state, stage, &lease, request, bytes, push2Offsets, PUSH_V2_ID_COUNT) &&
            (was_active || state->mode == PUSH2_ACTIVE)) {
            *ticks = lease;
            if (!was_active) state->phase = PUSH2_WAIT_TX;
        }
    }
    if (state->mode == PUSH2_ACTIVE) {
        if (state->phase == PUSH2_WAIT_TX) {
            if (PUSH_TXPR & PUSH_TX_BIT) {
                /* RELEASE still works; RENEW cannot extend this wait. */
                if (!--*ticks) state->mode = 0;
                return 1;
            }
            state->phase = 0;
        }
        if (push2_step(state, ticks, PUSH_TXPR & PUSH_TX_BIT, out, readPushV2Signal, bytes, push2Offsets))
            PUSH_TXPR = PUSH_TX_BIT;
        if (!*ticks) state->mode = 0;
        return 1;
    }
    if (*ticks == 125 && !(PUSH_TXPR & PUSH_TX_BIT)) {
        volatile unsigned short *words = (volatile unsigned short *)out;
        words[0] = 0xD352;
        words[1] = 0x4C00 | PUSH2_BEACON_TAG;
        words[2] = (unsigned short)(PUSH_V2_CATALOG_KEY >> 16);
        words[3] = (unsigned short)PUSH_V2_CATALOG_KEY;
        PUSH_TXPR = PUSH_TX_BIT;
    }
    return 0;
}

static void dynamicPushTick(void) ROMCODE __attribute__((optimize("Os")));
static void dynamicPushTick(void)
{
    volatile unsigned short *rx = (volatile unsigned short *)PUSH_MB_ADDR(PUSH_RX_MB);
    volatile unsigned short *tx = (volatile unsigned short *)PUSH_MB_ADDR(PUSH_TX_MB);
    volatile unsigned char *in = (volatile unsigned char *)(PUSH_MB_ADDR(PUSH_RX_MB) + 8);
    volatile unsigned char *out = (volatile unsigned char *)(PUSH_MB_ADDR(PUSH_TX_MB) + 8);
    /* Reuse the reserved slots' timer words so existing RAM offsets do not move. */
    unsigned short *selection = &pRamVariables.ccmSendTimers[PUSH_RX_SLOT];
    unsigned short *ticks = &pRamVariables.ccmSendTimers[PUSH_TX_SLOT];
    unsigned char i, request[8], has_request = 0;
    /* RAM may persist across resets. Never send via a repurposed mailbox. */
    if ((rx[0] & 0x7FF4) != (PUSH_REQUEST_ID << 4) || (rx[2] & 0x0700) != 0x0200 ||
        tx[0] != (PUSH_DATA_ID << 4) || (tx[2] & 0x070F) != 8) {
        pRamVariables.initFunctionRun = 0;
        return;
    }
    if (PUSH_RXPR & PUSH_RX_BIT) {
        /* NMC=0 keeps the unread message stable until RXPR is cleared. */
        if ((rx[0] & 0x7FFC) == (PUSH_REQUEST_ID << 4) && (rx[2] & 0x0F) == 8) {
            for (i = 0; i < 8; ++i) request[i] = in[i];
            has_request = 1;
        }
        PUSH_RXPR = PUSH_RX_BIT;
    }
    PUSH_RFPR = PUSH_RX_BIT; /* Receive mode also matches RTR; never process it. */
    if (pushV2Tick(has_request ? request : 0, selection, ticks, out)) return;
    if (has_request) push_select(request, selection, ticks);
    if (*selection) {
        if (*ticks == 0) {
            *selection = 0; /* lease expired */
        } else {
            if (*ticks % PUSH_PERIOD == 0 && !(PUSH_TXPR & PUSH_TX_BIT)) {
                push_sample(out, *selection, readPushSignal((*selection >> 4) & 0x0F),
                            readPushSignal(*selection & 0x0F));
                PUSH_TXPR = PUSH_TX_BIT;
            }
            --*ticks;
        }
    } else if (*ticks == 0) {
        if (!(PUSH_TXPR & PUSH_TX_BIT)) {
            /* D0 / RLT / version 1 / allowlist mask / slots / period ms. */
            volatile unsigned short *words = (volatile unsigned short *)out;
            words[0] = 0xD052;
            words[1] = 0x4C54;
            words[2] = 0x01FF;
            words[3] = (2u << 8) | PUSH_PERIOD;
            PUSH_TXPR = PUSH_TX_BIT;
        }
        *ticks = PUSH_BEACON_PERIOD - 1;
    } else {
        --*ticks;
    }
}
#endif

void setupMailBoxStruct(CanMessageSetupStruct* cs)
{
	volatile unsigned short* ptr;	
	ptr = (volatile unsigned short*)(0xFFFFD100+ 0x800*(unsigned short)(cs->bus&0x01) + 0x20*(unsigned short)(cs->mailBox&0x1F));
#ifdef CUSTOM_CAN_CLEAR_MASK
	// Mailboxes are RAM, undefined after power on. A mask bit left at 1 makes the mailbox take other IDs,
	// and the hardware searches from mailbox 31 down, so it would take them from the stock mailboxes.
	ptr[2] = 0x0700; // inactive until the ID and mask are valid
	ptr[8] = 0;
	ptr[9] = 0;
#endif
	if(cs->ext == 0) //11-bit, not extended
		{
		ptr[0] = ((unsigned short)cs->id<<4)&0x7FF0;
		ptr[1] = 0;
		}
	else if(cs->ext == 1)
		{
		ptr[0]  = (unsigned short)(((unsigned long)cs->id>>16)&0x0003);
		ptr[0] += (unsigned short)(0x0004);
		ptr[0] += (unsigned short)(((unsigned long)cs->id>>14)&0x7FF0);
		ptr[1] = ((unsigned short)cs->id)&0xFFFF;
		}		
	ptr[2] = (((unsigned short)cs->mcs<<8)&0x700) + ((unsigned short)cs->dlc&0x0F);	
}

void updateCanDT(unsigned char dt)
{
	unsigned long addrtemp;
	CanMessageSetupStruct *ccmGroup = (CanMessageSetupStruct *)(&ccm00);
	if(cmDTaddr[dt] >= 0xFFFF0000)
	{		
		addrtemp = 0xFFFFD100;
		addrtemp += 0x800*(unsigned long)(ccmGroup[cmDTccm[dt]].bus&0x01);		
		addrtemp += 0x020*(unsigned long)(ccmGroup[cmDTccm[dt]].mailBox&0x1F);
		addrtemp += 0x08;
		addrtemp += (unsigned long)cmDTpos[dt]&0x07;	
		switch(cmDTtypeIn[dt])
		{
		case 1: 
			{
			unsigned char* ptrSource = (unsigned char*)cmDTaddr[dt];
			unsigned char* ptrSink = (unsigned char*)addrtemp;		
			ptrSink[0] = ptrSource[0];			
			}
			break;
		case 2: 
			{			
			if(((addrtemp%2) ==0) && ((cmDTaddr[dt]%2) ==0))
				{
				unsigned short* ptrSource = (unsigned short*)cmDTaddr[dt];
				unsigned short* ptrSink = (unsigned short*)addrtemp;	
				ptrSink[0] = ptrSource[0];
				}
			}
			break;		
		case 3: 
			{				
			if(((addrtemp%4) ==0) && ((cmDTaddr[dt]%4) ==0))
				{
				unsigned long* ptrSource = (unsigned long*)cmDTaddr[dt];
				unsigned long* ptrSink = (unsigned long*)addrtemp;
				ptrSink[0] = ptrSource[0];
				}
			}
			break;	
		case 4:
			switch(cmDTtypeOut[dt])
			{
				case 1: 
				{
					float var = *(float*)cmDTaddr[dt];
					if(cmDToffset[dt] != 0)
						var += cmDToffset[dt];
					if(cmDTscale[dt] != 0)
						var *= cmDTscale[dt];
					//unsigned char* ptrSource = (unsigned cha*)cmDTaddr[dt];
					unsigned char* ptrSink = (unsigned char*)addrtemp;		
					ptrSink[0] = limit_u8(var+0.5f);//ptrSource[0];			
				}
				break;
				case 2: 
				{			
					if(((addrtemp%2) ==0) && ((cmDTaddr[dt]%2) ==0))
					{
						float var = *(float*)cmDTaddr[dt];
						if(cmDToffset[dt] != 0)
							var += cmDToffset[dt];
						if(cmDTscale[dt] != 0)
							var *= cmDTscale[dt];
						//unsigned char* ptrSource = (unsigned cha*)cmDTaddr[dt];
						unsigned short* ptrSink = (unsigned short*)addrtemp;		
						ptrSink[0] = limit_u16(var+0.5f);//ptrSource[0];		
					}
				}
				break;		
				case 3: 
				{				
					if(((addrtemp%4) ==0) && ((cmDTaddr[dt]%4) ==0))
					{
						float var = *(float*)cmDTaddr[dt];
						if(cmDToffset[dt] != 0)
							var += cmDToffset[dt];
						if(cmDTscale[dt] != 0)
							var *= cmDTscale[dt];
						//unsigned char* ptrSource = (unsigned cha*)cmDTaddr[dt];
						unsigned long* ptrSink = (unsigned long*)addrtemp;		
						ptrSink[0] = limit_u32(var+0.5f);//ptrSource[0];		
					}
				}
				break;
				case 4: 
				{				
					if(((addrtemp%4) ==0) && ((cmDTaddr[dt]%4) ==0))
					{
						float* ptrSource = (float*)cmDTaddr[dt];
						float* ptrSink = (float*)addrtemp;
						ptrSink[0] = ptrSource[0];
						if(cmDToffset[0] != 0)
							ptrSink[0] += cmDToffset[0];
						if(cmDTscale[0] != 0)
							ptrSink[0] *= cmDTscale[0];
					}
				}
				break;
			}
			break;		
		default: 
			break;	
		}		
	}
}

void updateCanRaw(unsigned long addr, unsigned char type, unsigned char ccm, unsigned char bytePos)
{
	unsigned long addrtemp;
	CanMessageSetupStruct *ccmGroup = (CanMessageSetupStruct *)(&ccm00);
	if(addr >= 0xFFFF0000 || addr < 0x000FFFFF)
	{		
		addrtemp = 0xFFFFD100;
		addrtemp += 0x800*(unsigned long)(ccmGroup[ccm].bus&0x01);
		addrtemp += 0x020*(unsigned long)(ccmGroup[ccm].mailBox&0x1F);
		addrtemp += 0x08; //Move to Data Field
		addrtemp += (unsigned long)bytePos&0x07;	//Offset in Data Field
		switch(type)
		{
		case 1: 
			if(((addrtemp%1) ==0) && ((addr%1) ==0))
			{
				unsigned char* ptrSource = (unsigned char*)addr;
				unsigned char* ptrSink = (unsigned char*)addrtemp;		
				ptrSink[0] = ptrSource[0];			
			}
			break;
		case 2: 
			{				
			if(((addrtemp%2) ==0) && ((addr%2) ==0))
				{
				unsigned short* ptrSource = (unsigned short*)addr;
				unsigned short* ptrSink = (unsigned short*)addrtemp;
				ptrSink[0] = ptrSource[0];
				}
			}
			break;		
		case 3: 
			{			
			if(((addrtemp%4) ==0) && ((addr%4) ==0))
				{
				unsigned long* ptrSource = (unsigned long*)addr;
				unsigned long* ptrSink = (unsigned long*)addrtemp;	
				ptrSink[0] = ptrSource[0];
				}
			}
			break;				
		default: 
			break;	
		}		
	}
}

#if RLIVETUNER_DYNAMIC_PUSH
void sendCanMessage(unsigned char ccm) __attribute__((optimize("Os")));
#endif
void sendCanMessage(unsigned char ccm)
{
	unsigned short* ptr;
	unsigned char* ptrMB;	
	unsigned short tmp;
	CanMessageSetupStruct *ccmGroup = (CanMessageSetupStruct *)(&ccm00);
	ptrMB = (unsigned char*)(0xFFFFD100 + 0x800*(ccmGroup[ccm].bus&0x01) + 0x20*(ccmGroup[ccm].mailBox&0x1f) + 0x04);			
	if((ptrMB[0]&0x07) == 0x00) //Check if Mailbox is a TX
	{		
		if(ccmGroup[ccm].mailBox>=16)
			{
			tmp = (unsigned short)ccmGroup[ccm].mailBox-16;
			ptr = (unsigned short*)(0xFFFFD000 + 0x800*(ccmGroup[ccm].bus&0x01) + 0x20);	//This is 	TXPR1
			}
		else
			{
			tmp = (unsigned short)ccmGroup[ccm].mailBox;
			ptr = (unsigned short*)(0xFFFFD000 + 0x800*(ccmGroup[ccm].bus&0x01) + 0x22);	//This is 	TXPR0	
			}
#if RLIVETUNER_DYNAMIC_PUSH
        /* Same request bit as the legacy switch, with no duplicate dispatch table. */
        if (tmp < 16) ((volatile unsigned short *)ptr)[0] = returnShifter(tmp);
#else
		switch(tmp)
		{
			case  0: ptr[0] = 0x001; break;
			case  1: ptr[0] = 0x002; break;
			case  2: ptr[0] = 0x004; break;
			case  3: ptr[0] = 0x008; break;
			case  4: ptr[0] = 0x010; break;
			case  5: ptr[0] = 0x020; break;
			case  6: ptr[0] = 0x040; break;
			case  7: ptr[0] = 0x080; break;
			case  8: ptr[0] = 0x100; break;
			case  9: ptr[0] = 0x200; break;
			case 10: ptr[0] = 0x400; break;
			case 11: ptr[0] = 0x800; break;
			case 12: ptr[0] = 0x1000; break;
			case 13: ptr[0] = 0x2000; break;
			case 14: ptr[0] = 0x4000; break;
			case 15: ptr[0] = 0x8000; break;
			default: break;
		}
#endif
	}
}

unsigned short returnShifter(unsigned char c)
{	
	switch(c)
		{
		case  0: return 0x001; break;
		case  1: return 0x002; break;
		case  2: return 0x004; break;
		case  3: return 0x008; break;
		case  4: return 0x010; break;
		case  5: return 0x020; break;
		case  6: return 0x040; break;
		case  7: return 0x080; break;
		case  8: return 0x100; break;
		case  9: return 0x200; break;
		case 10: return 0x400; break;
		case 11: return 0x800; break;
		case 12: return 0x1000; break;
		case 13: return 0x2000; break;
		case 14: return 0x4000; break;
		case 15: return 0x8000; break;
		default: return 0;break;
		}
}

void recieveCanMessage(unsigned char ccm)
{
	unsigned short* ptr;
	unsigned char* ptrMB;	
	unsigned short tmp;
	CanMessageSetupStruct *ccmGroup = (CanMessageSetupStruct *)(&ccm00);
	ptrMB = (unsigned char*)(0xFFFFD100 + 0x800*(ccmGroup[ccm].bus&0x01) + 0x20*(ccmGroup[ccm].mailBox&0x1f) + 0x04);			
	if((ptrMB[0]&0x07) == 0x03) //Check if Mailbox is a TX
	{		
		if(ccmGroup[ccm].mailBox>=16)
		{
			tmp = (unsigned short)ccmGroup[ccm].mailBox-16;
			ptr = (unsigned short*)(0xFFFFD000 + 0x800*(ccmGroup[ccm].bus&0x01) + 0x40);	//This is 	RXPR1
		}
		else
		{
			tmp = (unsigned short)ccmGroup[ccm].mailBox;
			ptr = (unsigned short*)(0xFFFFD000 + 0x800*(ccmGroup[ccm].bus&0x01) + 0x42);	//This is 	RXPR0	
		}	
		if((ptr[0] & returnShifter(tmp)) >0)
		{		
			switch(tmp)
			{
				case  0: ptr[0] = 0x001; break;
				case  1: ptr[0] = 0x002; break;
				case  2: ptr[0] = 0x004; break;
				case  3: ptr[0] = 0x008; break;
				case  4: ptr[0] = 0x010; break;
				case  5: ptr[0] = 0x020; break;
				case  6: ptr[0] = 0x040; break;
				case  7: ptr[0] = 0x080; break;
				case  8: ptr[0] = 0x100; break;
				case  9: ptr[0] = 0x200; break;
				case 10: ptr[0] = 0x400; break;
				case 11: ptr[0] = 0x800; break;
				case 12: ptr[0] = 0x1000; break;
				case 13: ptr[0] = 0x2000; break;
				case 14: ptr[0] = 0x4000; break;
				case 15: ptr[0] = 0x8000; break;
				default: return; break;
			}
				
			if(ccmGroup[ccm].callback >0)
			{
				ptrMB = (unsigned char*)(0xFFFFD100 + 0x800*(ccmGroup[ccm].bus&0x01) + 0x20*(ccmGroup[ccm].mailBox&0x1f) + 0x08);		
				if(ccmGroup[ccm].callback%4 == 0) //Only call it if its U32 alligned
				{
					void (*callbackPtr)(unsigned char*) = (void*)ccmGroup[ccm].callback;
					(*callbackPtr)(ptrMB);					
				}
			}			
		}		
	}
}

unsigned long shC[24] CANDATA = {1,2,4,8,16,32,64,128,256,512,1024,2048,4096,8192,16384,32768,65536,131072,262144,524288,1048576,2097152,4192304,8388608};

void canCallbackECAPacket(unsigned char* data)
{

	if(!data[7])
	{
		pRamVariables.rEthanolCAN = data[0];
		pRamVariables.tFuelCAN = data[1]-40;	//0 to 165 for -40 to 125C
		pRamVariables.ethanolSensorFault = 0x00;
	}
	else
	{
		pRamVariables.ethanolSensorFault = 0x01;		
	}
	
//	pRamVariables.rEthanolCAN = 0x71; // data[0];
//	pRamVariables.tFuelCAN = 0x69; //data[1]-40;	//0 to 165 for -40 to 125C
	pRamVariables.CANBusECAUpdateCounter = CANBusECAUpdateCount;
}

void CANBusECAFailSafeCount()
{
	if(pRamVariables.CANBusECAUpdateCounter > 0) 
	{
		pRamVariables.CANBusECAUpdateCounter--;
		pRamVariables.FailSafeCANBusECAUpdateSwitch = 0;
	}
	else pRamVariables.FailSafeCANBusECAUpdateSwitch = 1;
}


/*
void canCallbackAEMwideband(unsigned char* data)
{
	pRamVariables.aemLambda = (float)(data[0]*256 + data[1])*0.0001;
	pRamVariables.aemOxygen = (float)(data[2]*256 + data[3])*0.001;
	pRamVariables.aemDataValid = (unsigned char)(data[6])>>7&0x01;
	pRamVariables.aemSensorFault = (unsigned char)(data[7])>>6&0x01;	
}


*/

////////////////////
// *** Setup Function to load Mailbox settings to CPU Can Mailboxes
//////////////////// 
#if RLIVETUNER_DYNAMIC_PUSH
/* Fit in the existing ROM hole without moving the reserved service pockets. */
void CanSetup() __attribute__((optimize("Os")));
void CustomCanService() __attribute__((optimize("Os")));
#endif
void CanSetup()
{
	unsigned char i = 0;
	CanMessageSetupStruct *ccmGroup = (CanMessageSetupStruct *)(&ccm00);	
#if RLIVETUNER_DYNAMIC_PUSH
    /* No local acceptance mask: match the selector's exact standard ID. */
    volatile unsigned short *rx = (volatile unsigned short *)PUSH_MB_ADDR(PUSH_RX_MB);
    PUSH_MBIMR |= PUSH_RX_BIT | PUSH_TX_BIT; /* Dedicated polled mailboxes. */
    rx[8] = 0; /* LAFM at mailbox byte offsets 0x10 and 0x12 */
    rx[9] = 0;
    PUSH_RXPR = PUSH_RX_BIT;
    pRamVariables.ccmSendTimers[PUSH_RX_SLOT] = 0;
    pRamVariables.ccmSendTimers[PUSH_TX_SLOT] = 0;
    pRamVariables.pushV2.alignment = 0;
    pRamVariables.pushV2Stage = 0;
    setupMailBoxStruct(&ccm10);
    setupMailBoxStruct(&ccm11);
#endif
	while(i< ccmCount
#if RLIVETUNER_DYNAMIC_PUSH
          && i < PUSH_RX_SLOT
#endif
    )
	{
		if(ccmGroup[i].mcs < 7)
		{
			setupMailBoxStruct(&ccmGroup[i]);
		}	
		i++;
	}
	pRamVariables.initFunctionRun = 1;	
}


////////////////////
// *** needs to be called every 1mSec
// Checks each Transmit slot to see if it needs to be sent
// Check every Receive slow to see if there is new data
// Calls the RX Callback in case it is configured to run
////////////////////
void CustomCanService()
{
	unsigned char i = 0;
	CanMessageSetupStruct *ccmGroup = (CanMessageSetupStruct *)(&ccm00);
	unsigned char* ptrMB = (unsigned char*)(0xFFFFD100 + 0x800*(ccmGroup[0].bus&0x01) + 0x20*(ccmGroup[0].mailBox&0x1f) + 0x04);		
	
	//Run Can Setup in Case the Init has not run, in case the first mailbox is not setup
	if((pRamVariables.initFunctionRun != 1) || (ccmGroup[0].mcs != (ptrMB[0]&0x07)))
	{
		CanSetup();
	}


	
	//Update all possible DataTransfers, stop when list is seen to be not configured	
	while(i<cmDTCount)
	{
		if(cmDTtypeIn[i] > 0) //update if a Type is defined
		{
			updateCanDT(i);
		}
		i++;
	}
	
	//Send all Possible Messages
	i=0;
	while(i<ccmCount
#if RLIVETUNER_DYNAMIC_PUSH
          && i < PUSH_RX_SLOT
#endif
    )
	{
		if((ccmGroup[i].mcs == mcsTrans) && (ccmGroup[i].rate>0)) //Send if MCS is set to 0, and has a periodic rate greater than 0
		{
			if(++pRamVariables.ccmSendTimers[i] >= ccmGroup[i].rate) //Send message once 1mSec timer has rolled up
			{
				sendCanMessage(i);
				pRamVariables.ccmSendTimers[i] = 0; //rest timer
			}
		}			
		else if(ccmGroup[i].mcs == mcsReceive) //recieve
		{
			recieveCanMessage(i);	
		}
		i++;
	}
#if RLIVETUNER_DYNAMIC_PUSH
    dynamicPushTick();
#endif
}
#endif
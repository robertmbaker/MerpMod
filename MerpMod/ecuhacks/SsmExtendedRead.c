/*
	SSM service A8 replacement: parameter, flash and RAM reads.

	Copyright (C) 2026 Robert Baker

	This program is free software: you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation, either version 3 of the License, or
	(at your option) any later version.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY; without even the implied warranty of
	MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
	GNU General Public License for more details.
*/

/*
	Request (after the service byte):  00  ID ID ID  [ID ID ID ...]
	Reply:                             E8  one byte per identifier

	Identifier            Value returned
	000000 .. ID_LIMIT-1  stock parameter getter
	ID_LIMIT .. FLASH_END-1  flash byte at that address
	FF0000 .. FFFFFF      byte at FFFF0000 + low 16 bits
	anything else         request refused

	Design notes and test procedure: SSM_EXTENDED_READ.md
*/

#include "EcuHacks.h"
#include "SsmExtendedRead.h"

#if SSM_EXTENDED_READ

#define SERVICE			0xA8u
#define POSITIVE_REPLY		0xE8
#define NRC_UNSUPPORTED		0x12u
#define NRC_BAD_LENGTH		0x13u
#define REJECT_AND_SEND		2u

#define ID_BYTES		3
#define MAX_VALUES		84
#define MAX_REQUEST		(1 + ID_BYTES * MAX_VALUES)
#define TRAILER_BYTES		8u

#define RAM_ID_FIRST		0xFF0000ul
#define RAM_ID_TO_ADDRESS	0xFF000000ul

/*
	The build uses no -O option for most files. That would cost stack and flash
	here, so ask for size optimisation function by function.
*/
#define XR_STATIC static __attribute__ ((optimize ("Os"))) SSMXR_CODE

typedef void (*ReceiveFn)(unsigned long service, unsigned char *dst, unsigned long count);
typedef void (*QueueFn)(unsigned long service, const unsigned char *src, unsigned long count);
typedef void (*RejectFn)(unsigned long service, unsigned long code, unsigned long mode);
typedef void (*FinishFn)(const unsigned long descriptor[4]);
typedef unsigned long (*GetterFn)(unsigned long id);

#define Receive		((ReceiveFn)sSsmXrReceive)
#define Queue		((QueueFn)sSsmXrQueue)
#define Reject		((RejectFn)sSsmXrReject)
#define Finish		((FinishFn)sSsmXrFinish)
#define Getters		((const GetterFn *)dSsmXrGetters)
#define Trailer		((const unsigned char *)dSsmXrTrailer)

/*
	Lives in the RAM the stock A8 handler used. The reply is built while
	identifiers are still being read, so the two buffers must not overlap.
*/
typedef struct
{
	unsigned char request[MAX_REQUEST];
	unsigned char reply[1 + MAX_VALUES];
} Workspace;

#define Work ((Workspace *)pSsmXrScratchStart)

/* Array size is negative, and compilation fails, if a claim is false. */
typedef char AssertWorkspaceFits
	[(sizeof(Workspace) <= pSsmXrScratchEnd - pSsmXrScratchStart) ? 1 : -1];
typedef char AssertIdRangesOrdered
	[(SSMXR_ID_LIMIT < SSMXR_FLASH_END && SSMXR_FLASH_END <= RAM_ID_FIRST) ? 1 : -1];

XR_STATIC unsigned long ReadId(const unsigned char *p)
{
	return ((unsigned long)p[0] << 16) | ((unsigned long)p[1] << 8) | p[2];
}

/* Returns 0 if the whole request is acceptable, otherwise the refusal code. */
XR_STATIC unsigned long CheckRequest(const unsigned char *request, unsigned long length)
{
	const unsigned char *p;
	const unsigned char *end;
	unsigned long remaining;
	unsigned long id;

	if (length > MAX_REQUEST || length < 1 + ID_BYTES)
		return NRC_BAD_LENGTH;

	/* Count down rather than use %, which would call into libgcc. */
	remaining = length - 1;
	do
	{
		if (remaining < ID_BYTES)
			return NRC_BAD_LENGTH;
		remaining -= ID_BYTES;
	} while (remaining != 0);

	if (request[0] != 0)
		return NRC_UNSUPPORTED;

	/* A valid length also limits the reply to MAX_VALUES bytes. */
	end = request + length;
	for (p = request + 1; p != end; p += ID_BYTES)
	{
		id = ReadId(p);
		if (id >= SSMXR_FLASH_END && id < RAM_ID_FIRST)
			return NRC_UNSUPPORTED;
	}

	return 0;
}

/* The identifier must already have passed CheckRequest. */
XR_STATIC unsigned char ReadValue(unsigned long id)
{
	if (id < SSMXR_ID_LIMIT)
		return (unsigned char)Getters[id](id);

	if (id >= RAM_ID_FIRST)
		id |= RAM_ID_TO_ADDRESS;

	return *(const volatile unsigned char *)id;
}

/* Called by the stock SSM dispatcher. Only the low 16 bits of the argument count. */
__attribute__ ((optimize ("Os"))) void SsmExtendedRead(unsigned long lengthArg)
{
	unsigned long length = lengthArg & 0xFFFF;
	unsigned long code;
	unsigned long descriptor[4];
	const unsigned char *p;
	const unsigned char *end;
	unsigned char *out;

	/* The payload must be collected even when it is about to be refused. */
	Receive(SERVICE, Work->request, length > MAX_REQUEST ? MAX_REQUEST : length);

	code = CheckRequest(Work->request, length);
	if (code != 0)
	{
		Reject(SERVICE, code, REJECT_AND_SEND);
		return;
	}

	out = Work->reply;
	*out++ = POSITIVE_REPLY;
	end = Work->request + length;
	for (p = Work->request + 1; p != end; p += ID_BYTES)
		*out++ = ReadValue(ReadId(p));

	descriptor[0] = SERVICE;
	descriptor[1] = out - Work->reply;
	descriptor[2] = 0;
	descriptor[3] = 0;

	Queue(SERVICE, Work->reply, descriptor[1]);
	Queue(SERVICE, Trailer, TRAILER_BYTES);
	Finish(descriptor);
}

#endif

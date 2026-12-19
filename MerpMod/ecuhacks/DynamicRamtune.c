/*
    Copyright (C) 2020 Shamit Som shamitsom@gmail.com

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
    NOTE:
    This file is used to define the data section of the assembly source
    file `DynamicRamtunePatch.s`. This file must be excluded from the build
    and compiled to assembly code with no debug information MANUALLY before
    building the rest of the project.

    In order to get the dynamic addresses for the RAM table headers as usable
    symbols in pure assembly code, they need to be determined in C as it is
    below, compiled with no debug information, and the resulting assembly file
    is then included in the assembly source file. Because it is included in
    the assembly source file, the compiled assembly from this file cannot
    be linked because that will result in multiply defined symbols.

    This is because there is no way (as far as I could tell...) to
    exclude HEW from linking the resulting assembly file unless it's excluded
    from the project, short of using custom makefiles.

    It is true that the assembly could be written with inline assembly in this
    file and then compiled, but it seems prudent  to avoid the extra overhead
    of the function call when using inline assembly in C. The extra cycles may
    not be a huge deal, but better to be safe when hacking time-critical
    systems...
*/

#include "EcuHacks.h"
#include "SsmB7Write.h"
#include "SsmA8Read.h"

#if DYN_RAMTUNING

unsigned long *pROMtoRAMArrayOffs ROMCODE_DATA = &(pRamVariables.ROMtoRAMArrayOffset);
unsigned long *pMaxRAMTables ROMCODE_DATA = &(pRamVariables.MaxDynRAMTables);

#endif
/* Basic file-scope asm is included before SsmB7Write.inc. Values are selected
 * by the target C header and validated by SsmB7Write.h; disabled targets emit
 * only MP_B7_ENABLED=0, so the shared assembly contributes no code. */
__asm__(".equ MP_B7_ENABLED, " STRI(SSM_B7_WRITE) "\n");
#if SSM_B7_WRITE
__asm__(".equ MP_B7_ROM_START, " STRI(SSM_B7_ROM_START) "\n");
__asm__(".equ MP_B7_ROM_LIMIT, " STRI(SSM_B7_ROM_LIMIT) "\n");
__asm__(".equ MP_B7_DISPATCH_PTR, " STRI(SSM_B7_DISPATCH_PTR) "\n");
__asm__(".equ MP_B7_ORIGINAL_HANDLER, " STRI(SSM_B7_ORIGINAL_HANDLER) "\n");
__asm__(".equ MP_B7_RX_STAGING, " STRI(SSM_B7_RX_STAGING) "\n");
__asm__(".equ MP_B7_TX_BUFFER, " STRI(SSM_B7_TX_BUFFER) "\n");
__asm__(".equ MP_B7_TX_COUNT, " STRI(SSM_B7_TX_COUNT) "\n");
__asm__(".equ MP_B7_RAM_PREFIX, " STRI(SSM_B7_RAM_PREFIX) "\n");
__asm__(".equ MP_B7_WINDOW_START, " STRI(SSM_B7_WINDOW_START) "\n");
__asm__(".equ MP_B7_WINDOW_END, " STRI(SSM_B7_WINDOW_END) "\n");
__asm__(".equ MP_B7_RECV, " STRI(SSM_B7_RECV) "\n");
__asm__(".equ MP_B7_SEND, " STRI(SSM_B7_SEND) "\n");
__asm__(".equ MP_B7_TRAILER, " STRI(SSM_B7_TRAILER) "\n");
__asm__(".equ MP_B7_FINAL, " STRI(SSM_B7_FINAL) "\n");
__asm__(".equ MP_B7_NRC, " STRI(SSM_B7_NRC) "\n");
#endif

__asm__(".equ MP_A8_ENABLED, " STRI(A8_ENHANCED) "\n");
#if A8_ENHANCED
__asm__(".equ MP_A8_ROM_START, " STRI(SSM_A8_ROM_START) "\n");
__asm__(".equ MP_A8_ROM_LIMIT, " STRI(SSM_A8_ROM_LIMIT) "\n");
__asm__(".equ MP_A8_RX_BASE, " STRI(SSM_A8_RX_BASE) "\n");
__asm__(".equ MP_A8_TX_HDR, " STRI(SSM_A8_TX_HDR) "\n");
__asm__(".equ MP_A8_TX_VALUES, " STRI(SSM_A8_TX_VALUES) "\n");
__asm__(".equ MP_A8_RECV, " STRI(SSM_A8_RECV) "\n");
__asm__(".equ MP_A8_SEND, " STRI(SSM_A8_SEND) "\n");
__asm__(".equ MP_A8_NRC, " STRI(SSM_A8_NRC) "\n");
__asm__(".equ MP_A8_FINAL, " STRI(SSM_A8_FINAL) "\n");
__asm__(".equ MP_A8_GETTERS, " STRI(SSM_A8_GETTERS) "\n");
__asm__(".equ MP_A8_ID_LIMIT, " STRI(SSM_A8_ID_LIMIT) "\n");
__asm__(".equ MP_A8_TRAILER, " STRI(SSM_A8_TRAILER) "\n");
#endif

/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
 *
 * Goal:    Motorola S1-9, S2-8, S3-7 loader.
 *          This tool allows to download a S format binary to the memory
 *          and to execute it.
 *          Here are the S format definitions:
 *
 *          - Everything is represented in ASCII.
 *
 *          - Block format:
 *              Block type:             2 chars.
 *              Length of the block:    an hex. number of 2 chars.
 *              Address:                an hex. number of 4, 6 or 8 chars.
 *              Data:                   an hex. 2n chars.
 *              Checksum:               an hex. number of 2 chars.
 *
 *          - Block type:
 *              "S1" data block for addresses coded over 16-bits
 *              "S2" data block for addresses coded over 24-bits
 *              "S3" data block for addresses coded over 32-bits
 *              "S7" end block for addresses coded over 32-bits
 *              "S8" end block for addresses coded over 24-bits
 *              "S9" end block for addresses coded over 16-bits
 *              !!! S0 & S5 are not supported but tolerated.
 */

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "kern/kern.h"
#include "led/led.h"
#include "linker.h"
#include "macros.h"
#include "macros_soc.h"
#include "modules.h"
#include "os_errors.h"
#include "serial/serial.h"
#include "system/system.h"
#include "text/text.h"
#include "types.h"

#ifdef CACHE_D_S
#include "cache.h"
#include "macros_core.h"
#endif

// uKOS-X specific (see the module.h)
// ==================================

// ----------------------------------I------------I-----------------------------------------I--------------I

STRG_LOC_CONST(aStrApplication[]) = "sloader      Motorola S1-9, S2-8, S3-7 loader.         (c) EFr-2027";
STRG_LOC_CONST(aStrHelp[])        = "Motorola S1-9, S2-8, S3-7 loader\n"
                                    "================================\n\n"

                                    "This tool downloads an executable code.\n"
                                    "The implementation of this loader does not support\n"
                                    "(but it tolerates) the S0 and S5 labels.\n\n"

                                    "Input format:  sloader [-run | -norun]\n"
                                    "Output format: [result]\n\n"

                                    "Module built on "__DATE__"  "__TIME__" (c) EFr-2027\n\n";

static  int32_t     prgm(uint32_t argc, const char_t *argv[]);

MODULE(
    // Module name (the first letter has to be upper case)
    Sloader,
    // Family (defined in the module.h)
    KID_FAM_CLI,
    // Module identifier (defined in the module.h)
    KNUM_S_LOADER,
    // Address of the initialisation code (early pre-init)
    nullptr,
    // Address of the code (prgm for tools, aStart for applications, nullptr for libraries)
    prgm,
    // Address of the clean code (clean the module)
    nullptr,
    // Revision string (major . minor)
    " 1.0",
    // Flags (BSHOW = visible with "man", BEXE_CONSOLE = executable, BCONFIDENTIAL = hidden)
    ((1U<<BSHOW) | (1U<<BEXE_CONSOLE)),
    // Execution cores
    0
);

// CLI tool specific
// =================

#define KNB_CHAR_BLINK  20U

enum : uint8_t {
        KERR_S_LOADER_NOT = 0U,
        KERR_S_LOADER_CHK,
        KERR_S_LOADER_BFU,
        KERR_S_LOADER_NOI,
        KERR_S_LOADER_FRA,
        KERR_S_LOADER_PAR,
        KERR_S_LOADER_OUM,
        KERR_S_LOADER_HEX,
};

enum : uint8_t {
        KRUN = 0U,
        KRUN_NO,
};

// Prototypes

static  int32_t     local_getCounter(uint8_t *counter, uint8_t *checksum);
static  int32_t     local_getAddress(uint8_t **address, uint8_t *counter, uint8_t *checksum, uint8_t sType);
static  int32_t     local_getData(const uint8_t *counter, uint8_t *checksum, uint8_t *address, uint32_t *size);
static  int32_t     local_getHexValue(uint8_t *value);
static  int32_t     local_getByte(uint8_t *byte);
static  bool        local_isApplication(int32_t (*code)(uint32_t argc, const char_t *argv[]));
static  void        local_syncCode(void);

/*
 * \brief Main entry point
 *
 */
static  int32_t prgm(uint32_t argc, const char_t *argv[]) {
                        uint8_t         *address = nullptr, byte = 0U, checksum, counter;
                        int32_t         status, error = KERR_S_LOADER_NOT, (*code)(uint32_t argc, const char_t *argv[]);
                        bool            terminate = false, equals, application;
                        uint8_t         run = KRUN;
                        uint32_t        size = 0U;
                        uKOS_header_t   ramHeader;
    [[maybe_unused]]    char_t          *dummy;

    (void)dprintf(KSYST, "S format Motorola loader mode; waiting for the code.\n");

// Verify if the user memory is available
// --------------------------------------

    if (system_reserve(KMODE_READ_WRITE, 0U) != KERR_SYSTEM_NOERR) {
        (void)dprintf(KSYST, "\nS: The user memory is busy.\n\n");
        return EXIT_OS_FAILURE;
    }

// The download overwrites the user memory: what it holds can no longer be run again

    system_sealUserApplication(nullptr);

    serial_reserve(KSYST, KMODE_READ, KWAIT_INFINITY);

// Analyse the command line
// ------------------------
//
// Example:
//
// sloader
// sloader -run
// sloader -norun
// sloader -sdcard sectorNumber (it is also -norun)
// sloader p0 p1 p2 ... px

    switch (argc) {
        case 2U: {
            text_checkAsciiBuffer(argv[1], "-norun",  &equals); if (equals) { run = KRUN_NO; }
            text_checkAsciiBuffer(argv[1], "-run",    &equals); if (equals) { run = KRUN;    }
            break;
        }

        default: {

// Make MISRA happy :-)

            break;
        }
    }

    while (!terminate) {

// Waiting for a header S1, S2, S3 or S7, S8, S9
//
// local_getByte() sets *byte to 0 before returning a framing, noise or parity
// error, so its status has to be tested here as it is everywhere else. Without
// that test a serial error while waiting for a record start spins forever - 0
// never equals 'S' - and the console can only be recovered with a reset. The
// type byte that follows needs the same care: a 0 there falls through to the
// default arm and sends the scan straight back to waiting for a mark.

        do {
            error = local_getByte(&byte);
        } while ((error == KERR_S_LOADER_NOT) && (byte != 'S'));

        if (error == KERR_S_LOADER_NOT) {
            error = local_getByte(&byte);
        }

        if (error != KERR_S_LOADER_NOT) {
            terminate = true;
            continue;
        }

        switch (byte) {
            case '1':
            case '2':
            case '3': {
                error = local_getCounter(&counter, &checksum);                 if (error != KERR_S_LOADER_NOT) { terminate = true; break; }
                error = local_getAddress(&address, &counter, &checksum, byte); if (error != KERR_S_LOADER_NOT) { terminate = true; break; }
                error = local_getData(&counter, &checksum, address, &size);    if (error != KERR_S_LOADER_NOT) { terminate = true; break; }
                break;
            }
            case '7':
            case '8':
            case '9': {
                error = local_getCounter(&counter, &checksum);                 if (error != KERR_S_LOADER_NOT) { terminate = true; break; }
                error = local_getAddress(&address, &counter, &checksum, byte); if (error != KERR_S_LOADER_NOT) { terminate = true; break; }
                error = local_getData(&counter, &checksum, address, &size);    if (error != KERR_S_LOADER_NOT) { terminate = true; break; }
                terminate = true;
                break;
            }
            default: {

// Make MISRA happy :-)

                break;
            }
        }
    }

// Terminated
// Waiting a bit to be sure that the flush
// operates when all the chars are received

    led_off(KLED_1);
    kern_suspendProcess(500U);
    serial_flush(KSYST);

    serial_release(KSYST, KMODE_READ);

    switch (error) {
        case KERR_S_LOADER_NOT: {
            (void)dprintf(KSYST, "\nS: download terminated.\n\n");
            system_setDownloadCodeAddress(address);
            system_getDownloadCodeAddress((void **)&code);

// Seal the application before anything touches it, so that the
// run tool can launch it again once it has ended

            application = local_isApplication(code);
            if (application) {
                system_sealUserApplication(address);
            }

            if (run == KRUN) {

// Jump only to an application built for this system: a terminator alone
// publishes the start of the user memory, and a signature left there by an
// earlier download used to be enough to jump to it anyway.
// Invalidate the header to prevent another execution, like after the reset
// if the automatic execution from a debugger is installed.

                if (application) {
                    ramHeader.oMemLocation    = KNO_MEM;
                    ramHeader.oStart          = nullptr;
                    ramHeader.oLnApplication  = 0U;
                    ramHeader.oModule         = nullptr;
                    memcpy((void *)linker_stUMemo, (const void *)&ramHeader, sizeof(ramHeader));
                    local_syncCode();

                    return (*code)(argc, argv);
                }

// Refused: nothing ran, so this is a failure, as in hexloader - it used to fall
// through and report success

                (void)dprintf(KSYST, "\nS: failed to find the application signature!\n");
                status = EXIT_OS_FAILURE;
                break;
            }
            status = EXIT_OS_SUCCESS_CLI;
            break;
        }
        case KERR_S_LOADER_OUM: { (void)dprintf(KSYST, "\nS: Download address out of memory.\n\n"); status = EXIT_OS_FAILURE; break; }
        case KERR_S_LOADER_CHK: { (void)dprintf(KSYST, "\nS: wrong checksum.\n\n");                 status = EXIT_OS_FAILURE; break; }
        case KERR_S_LOADER_BFU: { (void)dprintf(KSYST, "\nS: buffer full error.\n\n");              status = EXIT_OS_FAILURE; break; }
        case KERR_S_LOADER_NOI: { (void)dprintf(KSYST, "\nS: noise error.\n\n");                    status = EXIT_OS_FAILURE; break; }
        case KERR_S_LOADER_FRA: { (void)dprintf(KSYST, "\nS: framing error.\n\n");                  status = EXIT_OS_FAILURE; break; }
        case KERR_S_LOADER_PAR: { (void)dprintf(KSYST, "\nS: parity error.\n\n");                   status = EXIT_OS_FAILURE; break; }
        case KERR_S_LOADER_HEX: { (void)dprintf(KSYST, "\nS: not a hex digit.\n\n");               status = EXIT_OS_FAILURE; break; }
        default:                {                                                                   status = EXIT_OS_FAILURE; break; }
    }

// Nothing runs from the user memory on any path that reaches here - a failed
// download, a -norun one, a refused signature - so give it back; kept, it refused
// every later download until a reset. The path that starts the application has
// returned above and keeps it: the processes the application created may still
// be running from it after its aStart returns

    system_release(KMODE_READ_WRITE);
    return status;
}

// Local routines
// ==============

/*
 * \brief local_getByte
 *
 * - Read a Byte
 * - Try to read a burst of KSZ_BUFFER Bytes
 *
 */
static  int32_t local_getByte(uint8_t *byte) {
    #define KSZ_BUFFER  32U
            uint32_t    core;
    static  uint8_t     vBuffer[KNB_CORES][KSZ_BUFFER], vCptBlinkLED[KNB_CORES] = MCSET(0U);
    static  uint32_t    vI[KNB_CORES] = MCSET(0U), vSize[KNB_CORES] = MCSET(0U);

    core = GET_RUNNING_CORE;
    *byte = 0U;

    if (vSize[core] == 0U) {
        vI[core] = 0U;
        do {
            kern_switchFast();
            vSize[core] = KSZ_BUFFER;

            switch (serial_read(KSYST, &vBuffer[core][0], &vSize[core])) {
                case KERR_SERIAL_RBFUL: { return KERR_S_LOADER_BFU; }
                case KERR_SERIAL_ERNOI: { return KERR_S_LOADER_NOI; }
                case KERR_SERIAL_ERFRA: { return KERR_S_LOADER_FRA; }
                case KERR_SERIAL_ERPAR: { return KERR_S_LOADER_PAR; }
                default: {

// Make MISRA happy :-)

                    break;
                }
            }
        } while (vSize[core] == 0U);
    }

    if (vCptBlinkLED[core]++ >= KNB_CHAR_BLINK) {
        vCptBlinkLED[core] = 0U;
        led_toggle(KLED_1);
    }
    vSize[core]--;
    *byte = vBuffer[core][vI[core]];
    vI[core]++;
    return KERR_S_LOADER_NOT;
}

/*
 * \brief local_getHexValue
 *
 * - Read a hexa value (2 chars)
 * - Ex. 31 is read as '3' (0x33) and '1' (0x31) 2-bytes
 *
 */
static  int32_t local_getHexValue(uint8_t *value) {
                    uint8_t     byte;
                    int32_t     status;
    static  const   uint8_t     aTabAB[] = {
                                    0U,   1U,  2U,  3U,     // '0' '1' '2' '3'
                                    4U,   5U,  6U,  7U,     // '4' '5' '6' '7'
                                    8U,   9U,  0U,  0U,     // '8' '9' ':' ';'
                                    0U,   0U,  0U,  0U,     // '<' '=' '>' '?'
                                    0U,  10U, 11U, 12U,     // '@' 'A' 'B' 'C'
                                   13U,  14U, 15U,          // 'D' 'E' 'F'
                                };

    *value = 0U;
    status = local_getByte(&byte);
    if (status != KERR_S_LOADER_NOT) {
        return status;
    }

// A character that is not a hex digit is an error: it used to contribute 0,
// so only the record checksum stood between a corrupt stream and a bad load

    if       ((byte >= '0') && (byte <= '9'))                                      { *value = (uint8_t)(aTabAB[byte - (uint8_t)'0']<<4U);                            }
    else if (((byte >= 'A') && (byte <= 'F')) || ((byte >= 'a') && (byte <= 'f'))) { *value = (uint8_t)(aTabAB[(byte & (uint8_t)(~0x20U)) - (uint8_t)'0']<<4U);      }
    else                                                                             { return KERR_S_LOADER_HEX; }

    status = local_getByte(&byte);  if (status != KERR_S_LOADER_NOT) { return status; }
    if       ((byte >= '0') && (byte <= '9'))                                      { *value = *value + aTabAB[byte - (uint8_t)'0'];                       }
    else if (((byte >= 'A') && (byte <= 'F')) || ((byte >= 'a') && (byte <= 'f'))) { *value = *value + aTabAB[(byte & (uint8_t)(~0x20U)) - (uint8_t)'0']; }
    else                                                                             { return KERR_S_LOADER_HEX; }

    return KERR_S_LOADER_NOT;
}

/*
 * \brief local_getCounter
 *
 * - Read the counter field
 *
 */
static  int32_t local_getCounter(uint8_t *counter, uint8_t *checksum) {
    int32_t     status;

    status = local_getHexValue(counter);
    if (status != KERR_S_LOADER_NOT) {
        return status;
    }

    *checksum = *counter;
    return KERR_S_LOADER_NOT;
}

/*
 * \brief local_getAddress
 *
 * - Read the address field
 *
 */
static  int32_t local_getAddress(uint8_t **address, uint8_t *counter, uint8_t *checksum, uint8_t sType) {
    uint8_t     i, wide = 2, hexValue;
    int32_t     status;
    uintptr_t   stSegment, enSegment, offset = 0U;

    stSegment = (uintptr_t)linker_stUMemo;
    enSegment = (uintptr_t)linker_stUMemo + (uintptr_t)linker_lnUMemo;

    switch (sType) {
        case '1':
        case '9': { wide = 2U; break; }
        case '2':
        case '8': { wide = 3U; break; }
        case '3':
        case '7': { wide = 4U; break; }
        default: {

// Make MISRA happy :-)

            break;
        }
    }

// Build the address 16, 24 or 32-bit wide

    for (i = 0U; i < wide; i++) {
        status = local_getHexValue(&hexValue);
        if (status != KERR_S_LOADER_NOT) {
            return status;
        }

        offset = (offset<<8U) + (uintptr_t)hexValue;
        *checksum = (uint8_t)(*checksum + hexValue);
        (*counter)--;
    }

// Verify the "offset" is inside the UMemo
// - stSegment <= offset <= enSegment -> address = offset
// - stSegment >  offset >  enSegment -> address = stSegment + offset

    if ((offset >= stSegment) && (offset <= enSegment)) { *address = (uint8_t *)offset;               }
    else                                                { *address = (uint8_t *)(stSegment + offset); }

    status = (((uintptr_t)*address < stSegment) || ((uintptr_t)*address > enSegment)) ? KERR_S_LOADER_OUM : KERR_S_LOADER_NOT;
    return status;
}

/*
 * \brief local_getData
 *
 * - Read the data field
 *
 */
static  int32_t local_getData(const uint8_t *counter, uint8_t *checksum, uint8_t *address, uint32_t *size) {
    uint8_t     i, notChecksum, hexValue, *load;
    int32_t     status;

    load = address;
    for (i = 0U; i < (*counter - 1U); i++) {
        status = local_getHexValue(&hexValue);
        if (status != KERR_S_LOADER_NOT) {
            return status;
        }

        *load = hexValue;
        load++;
        *size = *size + 1U;
        *checksum = (uint8_t)(*checksum + hexValue);
    }

    status = local_getHexValue(&hexValue);
    if (status != KERR_S_LOADER_NOT) {
        return status;
    }

    notChecksum = (uint8_t)~(*checksum);
    if (hexValue != notChecksum) {
        return KERR_S_LOADER_CHK;
    }

    return KERR_S_LOADER_NOT;
}

/*
 * \brief local_syncCode
 *
 * - Make the memory hold the code that is about to run
 *   - the code was written through the data cache, where part of it may
 *     still sit, while its instructions are fetched from the memory behind
 *   - the instruction cache may still hold an application that ran earlier
 *     from the same addresses
 *
 */
static  void    local_syncCode(void) {

#ifdef CACHE_D_S
    PRIVILEGE_ELEVATE;
    cache_I_D_Sync_Add((const void *)linker_stUMemo, (int32_t)(uintptr_t)linker_lnUMemo);
    PRIVILEGE_RESTORE;
#endif
}

/*
 * \brief local_isApplication
 *
 * - Verify that the user memory holds the application the download announced
 *   (the same check as the run tool and hexloader make)
 *   - the header at the start of the user memory is marked KMEMU
 *   - the entry point it declares is the address of the terminator record
 *   - its length fits in the user memory
 *   - the system signature lies inside the application itself: a signature
 *     from another system means the entry points no longer match, and SRAM
 *     keeps its content across resets, so a stale copy may sit anywhere else
 *
 */
static  bool    local_isApplication(int32_t (*code)(uint32_t argc, const char_t *argv[])) {
            uKOS_header_t   header;
            size_t          ln, i = 0U;
    const   uint8_t         *ptr = (const uint8_t *)linker_stUMemo;
    const   char_t          *signature;

// A core without a user memory (its length is 0) has nothing to read there

    if ((uintptr_t)linker_lnUMemo < sizeof(header)) {
        return false;
    }

    memcpy(&header, (const void *)linker_stUMemo, sizeof(header));

    if ((code == nullptr) || (header.oMemLocation != KMEMU) || (header.oStart != code)) {
        return false;
    }

    if ((header.oLnApplication == 0U) || (header.oLnApplication > (uintptr_t)linker_lnUMemo)) {
        return false;
    }

    system_getSystemSignature(&signature);

    for (ln = (size_t)header.oLnApplication; ln > 0U; --ln) {
        if (*ptr == (uint8_t)signature[i]) {
            i++;
            if (*ptr == 0U) {
                return true;
            }

        }
        else {

// A mismatch may still be the first character of the signature

            i = (*ptr == (uint8_t)signature[0]) ? 1U : 0U;
        }
        ptr++;
    }
    return false;
}

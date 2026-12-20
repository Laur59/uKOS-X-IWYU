/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 * SPDX-FileCopyrightText: 2025-2026 Laurent von Allmen
 *
 * Dump of the record trace fifo and log buffer, for the crash and exit paths.
 */

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "cmns.h"
#include "macros_soc.h"
#include "private/private_record.h"
#include "private/private_recordDump.h"
#include "record.h"
#include "serial/serial.h"
#include "types.h"

// Prototypes

#ifndef NO_KERNEL_S
static  void    local_compose(const char_t *identifier, const char_t **idSpacer);
static  void    local_sendString(const char_t *text);

// Printed in place of a nullptr string (the text snprintf("%s") gave)

static  const   char_t  aNullString[] = "(null)";
#endif

/*
 * \brief record_printTrace
 *
 * - Display the user trace
 *
 */
[[gnu::noinline]]
void    record_printTrace(void) {

    #ifndef NO_KERNEL_S
    uint32_t    core, i;
    char_t      string[200 + 1];

    for (core = 0U; core < KNB_CORES; core++) {
        if (vRecord_NbTraceWrites[core] > 0) {
            (void)snprintf(&string[0], 200, "Logs core %1"PRIu32"\n", core);
            cmns_send(KDEF0, "      Time [us]  Parameter            Information\n\n");

            for (i = 0; i < vRecord_NbTraceWrites[core]; i++) {
                (void)snprintf(&string[0], 200U, "%12"PRIu64"-us  0x%016"PRIXPTR"    ",
                               vRecord_RTraceFifo[core]->oTimeStamp, vRecord_RTraceFifo[core]->oParameter);
                cmns_send(KDEF0, &string[0]);
                local_sendString(vRecord_RTraceFifo[core]->oMessage);
                cmns_send(KDEF0, "\n");

                vRecord_RTraceFifo[core]++;
                vRecord_RTraceFifo[core] = (vRecord_RTraceFifo[core] == &vRecord_traceFifo[core][KRECORD_SZ_TRACE_FIFO]) ?
                                           (&vRecord_traceFifo[core][0]) : vRecord_RTraceFifo[core];
            }
            cmns_send(KDEF0, "\n");
        }
    }
    #endif
}

/*
 * \brief record_printLog
 *
 * - Display the user log
 *
 */
[[gnu::noinline]]
void    record_printLog(void) {

    #ifndef NO_KERNEL_S
            uint32_t            core, i;
            char_t              string[200 + 1];
            uint64_t            olderTime;
            recordLogging_t     *rLogBuffer, *rOldLogBuffer;
            bool                terminate = false;
    const   char_t              *logCategory, *idSpacerI, *idSpacerF;

    for (core = 0U; core < KNB_CORES; core++) {
        if (vRecord_NbLogWrites[core] > 0U) {

            (void)snprintf(&string[0], 200U, "Logs core %1"PRIu32"\n", core);
            cmns_send(KDEF0, &string[0U]);

            cmns_send(KDEF0, "      Time [us]  Category          Process or ISR identifier            "
                             "Function                              Line   Information\n\n");

            if (vRecord_logBuffer[core][0].oTimeStamp > 0U) {
                while (!terminate) {
                    rLogBuffer    = &vRecord_logBuffer[core][0];
                    olderTime     = 0xFFFFFFFFFFFFFFFFU;
                    rOldLogBuffer = nullptr;

                    for (i = 0; i < KRECORD_SZ_LOG_BUF; i++) {

// Case where the buffer is not full

                        if (rLogBuffer->oTimeStamp == 0U) {
                            break;
                        }

// If there is an older table entry not marked yet

                        if ((rLogBuffer->oTimeStamp < olderTime) && (!rLogBuffer->oMark)) {
                            olderTime = rLogBuffer->oTimeStamp;
                            rOldLogBuffer = rLogBuffer;
                        }
                        rLogBuffer++;
                    }

// Verify if there is an entry to print
// Or terminate

                    if (rOldLogBuffer != nullptr) {
                        logCategory = "Unknown         ";
                        logCategory = (rOldLogBuffer->oLogCategory == KFATAL_SYSTEM)    ?
                                      "Fatal system    " : logCategory;
                        logCategory = (rOldLogBuffer->oLogCategory == KFATAL_KERNEL)    ?
                                      "Fatal kernel    " : logCategory;
                        logCategory = (rOldLogBuffer->oLogCategory == KFATAL_MANAGER)   ?
                                      "Fatal manager   " : logCategory;
                        logCategory = (rOldLogBuffer->oLogCategory == KFATAL_USER)      ?
                                      "Fatal user      " : logCategory;

                        logCategory = (rOldLogBuffer->oLogCategory == KERROR_SYSTEM)    ?
                                      "Error system    " : logCategory;
                        logCategory = (rOldLogBuffer->oLogCategory == KERROR_KERNEL)    ?
                                      "Error kernel    " : logCategory;
                        logCategory = (rOldLogBuffer->oLogCategory == KERROR_MANAGER)   ?
                                      "Error manager   " : logCategory;
                        logCategory = (rOldLogBuffer->oLogCategory == KERROR_USER)      ?
                                      "Error user      " : logCategory;

                        logCategory = (rOldLogBuffer->oLogCategory == KWARNING_SYSTEM)  ?
                                      "Warning system  " : logCategory;
                        logCategory = (rOldLogBuffer->oLogCategory == KWARNING_KERNEL)  ?
                                      "Warning kernel  " : logCategory;
                        logCategory = (rOldLogBuffer->oLogCategory == KWARNING_MANAGER) ?
                                      "Warning manager " : logCategory;
                        logCategory = (rOldLogBuffer->oLogCategory == KWARNING_USER)    ?
                                      "Warning user    " : logCategory;

                        logCategory = (rOldLogBuffer->oLogCategory == KINFO_SYSTEM)     ?
                                      "Info system     " : logCategory;
                        logCategory = (rOldLogBuffer->oLogCategory == KINFO_KERNEL)     ?
                                      "Info kernel     " : logCategory;
                        logCategory = (rOldLogBuffer->oLogCategory == KINFO_MANAGER)    ?
                                      "Info manager    " : logCategory;
                        logCategory = (rOldLogBuffer->oLogCategory == KINFO_USER)       ?
                                      "Info user       " : logCategory;

                        local_compose(rOldLogBuffer->oIdentifier, &idSpacerI);
                        local_compose(rOldLogBuffer->oFunction,   &idSpacerF);

                        (void)snprintf(&string[0], 200U, "%12"PRIu64"-us  %s  ",
                                       rOldLogBuffer->oTimeStamp, logCategory);
                        cmns_send(KDEF0, &string[0]);
                        local_sendString(rOldLogBuffer->oIdentifier);
                        cmns_send(KDEF0, "  ");
                        cmns_send(KDEF0, idSpacerI);
                        cmns_send(KDEF0, "  ");
                        local_sendString(rOldLogBuffer->oFunction);
                        cmns_send(KDEF0, "  ");
                        cmns_send(KDEF0, idSpacerF);
                        (void)snprintf(&string[0], 200U, "  %5"PRIu32"   ", rOldLogBuffer->oLineNumber);
                        cmns_send(KDEF0, &string[0]);
                        local_sendString(rOldLogBuffer->oMessage);
                        cmns_send(KDEF0, "\n");

                        rOldLogBuffer->oMark = true;
                    }
                    else {
                        terminate = true;
                    }
                }

// Give the marks back.
//
// This walks the live buffer rather than a copy, because it runs on the
// coredump path where the allocator cannot be relied on. oMark is therefore
// shared state, and leaving it set makes both this function and dumplog print
// nothing on a second look at the same records.

                for (i = 0U; i < KRECORD_SZ_LOG_BUF; i++) {
                    vRecord_logBuffer[core][i].oMark = false;
                }
            }
            cmns_send(KDEF0, "\n");
        }
        terminate = false;
    }
    #endif
}

#ifndef NO_KERNEL_S
/*
 * \brief local_compose
 *
 * - input:  "1234567"
 * - output: "     "
 * - to accommodate "1234567     "
 * -                "            "
 *
 * The identifier of an anonymous process is nullptr: local_sendString()
 * prints it as aNullString, so the spacer is computed for that text.
 *
 * \param[in]   *string     Ptr on a string (may be nullptr)
 * \param[out]  **spacer    Ptr on the final space
 *
 * \note This function does not return a value (None).
 *
 */
static  void    local_compose(const char_t *identifier, const char_t **idSpacer) {
    size_t  len;

// --------------------------------------|-------------------------------|---
//                                      "Process_to_count_the_number_xyztu";
    static  const   char_t  aSpacer[] = "                                 ";

    len = strlen((identifier != nullptr) ? identifier : aNullString);
    *idSpacer = (len <= (sizeof(aSpacer) - 1U)) ? (&aSpacer[len]) : (&aSpacer[0]);
}

/*
 * \brief local_sendString
 *
 * - Send a string that may live in external RAM
 *
 * In a HardFault the MPU is off, so the default memory map makes the FMC
 * SDRAM (0xA0000000-0xDFFFFFFF) Device memory, where an unaligned access
 * faults. snprintf("%s") copies its argument with memcpy, which in LLVM libc
 * uses unaligned word loads and stalled the dump inside the handler.
 * cmns_send() reads one byte at a time. nullptr prints as snprintf did.
 *
 */
static  void    local_sendString(const char_t *text) {

    cmns_send(KDEF0, (text != nullptr) ? text : aNullString);
}
#endif

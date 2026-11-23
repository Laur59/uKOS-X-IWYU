/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 * SPDX-FileCopyrightText: 2025-2026 Laurent von Allmen
 *
 * Goal:    startUp process; execute some important initialisations
 *          before jumping to the selected function.
 */

#include "startUp/startUp.h"

#include <inttypes.h>
#include <stdio.h>

#include "ip.h"
#include "kern/kern.h"
#include "macros.h"
#include "macros_core.h"
#include "modules.h"
#include "os_errors.h"
#include "serial/serial.h"
#include "serial_common.h"
#include "soc_reg.h"
#include "switch/switch.h"
#include "system/system.h"
#include "types.h"

// Bootstrap function table
// ------------------------

typedef struct  boot    boot_t;

struct  boot {
        const   char_t              *oFunction;         // Ptr on the function
                serialManager_t     oSerialManager;     // Default Serial Communication Manager
        const   char_t              **oArgV;            // Ptr on the arguments
                uint8_t             oArgC;              // Number of arguments
                uint8_t             oSW;                // Switch value
                uint8_t             oBaudrate;          // Baudrate
        };

static  const   char_t  *argv_cnsUrt0[] = { "console", "urt0" };
static  const   char_t  *argv_runDemoUrt0[] = { "runDemo", "urt0", "100000" };

static  const   boot_t  aFunction[] = {
                            { "console", KURT0, argv_cnsUrt0,     2U, 0x00U, KSERIAL_BAUDRATE_460800 },
                            { "runDemo", KURT0, argv_runDemoUrt0, 2U, 0x00U, KSERIAL_BAUDRATE_460800 },
                        };

#define KDEF_COMM       KURT0
#define KNB_FUNCTIONS   (sizeof(aFunction) / sizeof(boot_t))

// Module strings

// NOLINTNEXTLINE(misc-use-internal-linkage): Global constant declared in startUp.h
STRG_GLB_CONST(aStartUp_StrHelp[]) = "StartUp process\n"
                                     "===============\n\n"

                                     "StartUp switch action. The default settings are:\n"
                                     "460800-bit/s, 8-bits, 2-stop-bits, no parity.\n\n"

                                     "   SW3\n"
                                     "    0   KURT0, console     (460800-bit/s).\n"
                                     "    1   KURT0, runDemo     (460800-bit/s).\n\n";

STRG_LOC_CONST(aStrLogo[]) = STRG_LOGO;

/*
 * \brief stub_startUp_launch
 *
 */
void    stub_startUp_launch(void) {
            uint8_t         i;
            uint16_t        index;
            uint32_t        mode;
            bool            error = false;
            bool            flashMapped;
            urtxCnf_t       configureURTx;
            cdcxCnf_t       configureCDCx;
            proc_t          *process;
    const   uKOS_module_t   *module;
    const   char_t          *identifier, *signature;

// Configure by default all the Serial Communication Managers
// Set the default communication device (KSYST)

    switch_read(&mode);
    if (mode >= KNB_FUNCTIONS) {
        mode = 0U;
    }

    serial_setDefSerialManager(KDEF_COMM);

    configureURTx.oNBBits   = KSERIAL_NB_BITS_8;
    configureURTx.oStopBits = KSERIAL_STOPBITS_1;
    configureURTx.oParity   = KSERIAL_PARITY_NONE;
    configureURTx.oBaudRate = aFunction[mode].oBaudrate;
    configureURTx.oKernSync = ((uint32_t)1U<<(uint32_t)BSERIAL_SEMAPHORE_RX);
    configureCDCx.oKernSync = ((uint32_t)1U<<(uint32_t)BSERIAL_SEMAPHORE_RX);
    serial_configure(KURT0, &configureURTx);
    serial_configure(KCDC0, &configureCDCx);

// Bootstrap ...
// -------------

// Launch all the possible applications
// Determine the "i" index on the function table

    kern_getProcessRun(&process);
    for (i = 0U; i < (uint8_t)KNB_FUNCTIONS; i++) {
        if (aFunction[i].oSW == mode) {
            kern_setSerialForProcess(process, aFunction[i].oSerialManager);
        }
    }

    system_getSystemId(&identifier);
    system_getSystemSignature(&signature);

    (void)dprintf(KSYST, "%s", aStrLogo);
    (void)dprintf(KSYST, "Signature:\n%s\n\n", signature);
    (void)dprintf(KSYST, "%ssw = %"PRIu32"\n\n", identifier, mode);
    kern_suspendProcess(500U);

// runDemo reads the external flash, which only the FSBL of a flash boot maps
// (XSPI2 clocked and memory-mapped): in development boot (BOOT1 = 1) that
// read would hang the bus. SYSCFG BOOTSR cannot tell: it reads 0 by now.

    PRIVILEGE_ELEVATE;
    flashMapped = ((REG(RCC)->AHB5ENR & RCC_AHB5ENR_XSPI2EN) != 0U)
               && ((REG(XSPI2)->CR & XSPI_CR_FMODE) == XSPI_CR_FMODE);
    PRIVILEGE_RESTORE;

    for (i = 0U; i < (uint8_t)KNB_FUNCTIONS; i++) {
        if ((i == 0) || ((i > 0) && (mode == 0U) && flashMapped)) {

// The communication

            switch (aFunction[i].oSerialManager) {

// If the serial device is already configured,
// do not reconfigure it again.
// This avoids corrupting ongoing transfers.
//
//              case KURT0: { configureURTx.oBaudRate = aFunction[i].oBaudrate; serial_configure(KURT0, &configureURTx); break; }
                default: {

// Make MISRA happy :-)

                    break;
                }
            }

// The mode exist
// Found a module; execute it or error

            if (system_getModuleName(aFunction[i].oFunction, &index, &module) != KERR_SYSTEM_NOERR) {
                error = true;
            }

            if (error) {
                (void)dprintf(KSYST, "Module not found or user memory busy by a running application.\n\n");
                while (true) { kern_suspendProcess(1U); }
            }
            else {

                switch (module->oExecution(aFunction[i].oArgC, aFunction[i].oArgV)) {
                    case EXIT_OS_FAILURE_CRT0: {
                        (void)dprintf(KSYST, "Incompatible OS!!!\nReload the latest OS inside the target.\n");
                        break;
                    }
                    default: {

// Make MISRA happy :-)

                        break;
                    }
                }
            }
        }
    }
}

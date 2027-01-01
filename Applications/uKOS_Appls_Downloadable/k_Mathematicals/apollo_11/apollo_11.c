/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
 *
 * Goal:    Demo of a C application.
 *          This application shows how to operate with the uKOS-X uKernel.
 * Expected results:
 *          Serial terminal output
 *          uKOS-X > run
 *          Execute the downloaded application.
 *          Run the downloaded application...
 *
 *          uKOS interface for EigenMath (https://georgeweigt.github.io)
 *          uKOS-X > Package-352 for uKOS-X
 *          Built with 352 and 6d91121
 *
 *          g=9.81
 *          m=1000
 *          k=30
 *          v0=11000
 *          vh=c1*exp(-k*t/m)
 *          vp=m*g/k
 *          c1=v0-m*g/k
 *          v=vh+vp
 *          v
 *                       ┌        ┐
 *                       │   3    │
 *          v = 10673 exp│−╶───╴ t│ + 327
 *                       │  100   │
 *                       └        ┘
 *
 *          v=simplify(v)
 *          v
 *                       ┌        ┐
 *                       │   3    │
 *          v = 10673 exp│−╶───╴ t│ + 327
 *                       │  100   │
 *                       └        ┘
 *
 *          simplify(eval(v,t,0)-v0)
 *          0
 *
 *          simplify(d(v,t)+(k/m)*v-g)
 *          0
 *
 *          vlim=m*g/k
 *          vlim
 *          v    = 327
 *           lim
 *
 *          vkmh=3.6*vlim
 *          vkmh
 *          v    = 1177.2
 *           kmh
 *
 *          trace=0
 *          Time = 0 s, velocity = 11000
 *          ...
 *
 *          Time = 430 s, velocity = 327.027
 */

/*!
 * \file
 * \ingroup app_mathematic
 * \brief This application shows how to operate with the uKOS uKernel.
 *
 *          Launch 2 processes:
 *
 *          - P0: Every 1000-ms
 *                  - Toggle LED 1
 *
 *          - P1: Launch the EigenMath Process
 *                Every 100-ms
 *                  - Compute the terminal velocity of the Apollo 11 capsule during atmospheric reentry
 *
 */

#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "crt0.h"
#include "eigenMath.h"
#include "kern/kern.h"
#include "led/led.h"
#include "macros.h"
#include "macros_core.h"
#include "macros_core_stackFrame.h"
#include "memo/memo.h"
#include "modules.h"
#include "os_errors.h"
#include "record/record.h"
#include "serial/serial.h"
#include "types.h"

// uKOS-X specific (see the module.h)
// ==================================

// ----------------------------------I------------I-----------------------------------------I--------------I

STRG_LOC_CONST(aStrApplication[]) = "apollo_11 Example of how to use EIG.                   (c) EFr-2027";
STRG_LOC_CONST(aStrHelp[])        = "This is a romable C application\n"
                                    "===============================\n\n"

                                    "This user function module is a C written application.\n\n"

                                    "Input format:  apollo_11\n"
                                    "Output format: [result]\n\n"

                                    "Module built on "__DATE__"  "__TIME__" (c) EFr-2027\n\n";

// uKOS-X specific (see the module.h)
// ==================================

#ifdef ROMABLE_S

static  int32_t     prgm(uint32_t argc, const char_t *argv[]);

MODULE(
    Apollo_11,                          // Module name (the first letter has to be upper case)
    KID_FAM_CLI,                        // Family (defined in the module.h)
    KNUM_ROMABLE_0,                     // Module identifier (defined in the module.h)
    nullptr,                            // Address of the initialisation code (early pre-init)
    prgm,                               // Address of the code (prgm for tools, aStart for applications, nullptr for libraries)
    nullptr,                            // Address of the clean code (clean the module)
    " 1.0",                             // Revision string (major . minor)
    ((1u<<BSHOW) | (1u<<BEXE_CONSOLE)), // Flags (BSHOW = visible with "man", BEXE_CONSOLE = executable, BCONFIDENTIAL = hidden)
    0                                   // Execution cores
);

#else
MODULE(
    UserAppl,                           // Module name (the first letter has to be upper case)
    KID_FAM_APPLICATIONS,               // Family (defined in the module.h)
    KNUM_APPLICATION,                   // Module identifier (defined in the module.h)
    nullptr,                            // Address of the initialisation code (early pre-init)
    aStart,                             // Address of the code (prgm for tools, aStart for applications, nullptr for libraries)
    nullptr,                            // Address of the clean code (clean the module)
    " 1.0",                             // Revision string (major . minor)
    ((1u<<BSHOW) | (1u<<BEXE_CONSOLE)), // Flags (BSHOW = visible with "man", BEXE_CONSOLE = executable, BCONFIDENTIAL = hidden)
    0                                   // Execution cores
);
#endif

/*
 * \brief aProcess 0
 *
 * - P0: Every 1000-ms
 *          - Toggle LED 1
 *
 */
[[noreturn]]
static  void    aProcess_0([[maybe_unused]] const void *argument) {

    while (true) {
        kern_suspendProcess(1000u);
        led_toggle(KLED_1);
    }
}

/*
 * \brief aProcess 1
 *
 * - P1: Every 100-ms
 *          - Solve the differential equation of motion
 *          - Compute the terminal velocity of the Apollo 11 capsule
 *            during atmospheric reentry using a linear drag model
 *          - Compute the instantaneous velocity at 10-second intervals
 *
 */
[[noreturn]]
static  void    aProcess_1([[maybe_unused]] const void *argument) {
                    uint8_t             *memory;
                    size_t              size;
                    uint32_t            time = 0u;
                    eigenMathCnf_t      configure;
                    char_t              command[128];
                    char_t              *end;
                    float32_t           vCurrent_f;
                    float32_t           vOld_f = 0.0F;
    static  const   char_t              eiProgram[] =
                                            "trace=1\n"

                                            /* Physical parameters                          */
                                            /* g = 9.81 m/s^2, m = 5560 kg, k = 50 kg/s         */
                                            /* capsule atmospheric reentry speed v0 = 11000 m/s */

                                            "g=9.81\n"
                                            "m=5560\n"
                                            "k=50\n"
                                            "v0=11000\n"

                                            /* Newton's second law                          */
                                            /* Sum of forces = m.x''                        */
                                            /* m.g - k.v = m.x''                            */
                                            /*                                                  */
                                            /* First-order differential equation            */
                                            /* v = x'                                       */
                                            /* m.g - k.v = m.v'                             */
                                            /* v' + (k/m).v = g                             */
                                            /*                                                  */
                                            /* Homogeneous equation                             */
                                            /* vh' + (k/m).vh = 0                               */
                                            /*                                                  */
                                            /* Characteristic equation                          */
                                            /* r + k/m = 0; r = -k/m                            */
                                            /*                                                  */
                                            /* Homogeneous solution                             */
                                            /* vh = C1.e^(-k.t/m)                               */

                                            "vh=c1*exp(-k*t/m)\n"

                                            /* Particular solution                              */
                                            /* vp  = A                                          */
                                            /* vp' = 0                                          */
                                            /* vp' + (k/m).vp = g                               */
                                            /* 0 + (k/m).A = g; hence A = m.g/k                 */
                                            /* vp = m.g/k                                       */

                                            "vp=m*g/k\n"

                                            /* General solution                                 */
                                            /* v = vh + vp                                      */
                                            /* v = C1.e^(-k.t/m) + m.g/k                        */
                                            /*                                                  */
                                            /* Apply the initial condition v(0) = 11000         */
                                            /* 11000 = C1 + m.g/k; hence C1 = 11000 - m.g/k     */

                                            "c1=v0-m*g/k\n"

                                            /* Solution satisfying the initial condition        */
                                            /* v(t) = m.g/k + (v0 - m.g/k).e^(-k.t/m)           */

                                            "v=vh+vp\n"
                                            "v\n"
                                            "v=simplify(v)\n"
                                            "v\n"

                                            /* Verify the initial condition                     */
                                            /* v(0) - v0 = 0                                    */

                                            "simplify(eval(v,t,0)-v0)\n"

                                            /* Verify the differential equation                 */
                                            /* v' + (k/m).v - g = 0                             */

                                            "simplify(d(v,t)+(k/m)*v-g)\n"

                                            /* Compute the terminal velocity                */
                                            /* As t tends to infinity, e^(-k.t/m) tends to 0    */
                                            /* Therefore, v tends to m.g/k                      */
                                            /* vlim = m.g/k                                 */

                                            "vlim=m*g/k\n"
                                            "vlim\n"

                                            /* Convert the terminal velocity to km/h        */

                                            "vkmh=3.6*vlim\n"
                                            "vkmh\n"

                                            /* Disable the trace mode                       */

                                            "trace=0\n";

// Try to reserve the EIG memory segment

    size   = 10000u;
    memory = (uint8_t *)memo_malloc(KMEMO_ALIGN_8, (uint32_t)(size * sizeof(uint8_t)), "apollo_11");
    if (memory == nullptr) {
        LOG(KFATAL_USER, "Out of memory");
        exit(EXIT_OS_FAILURE);
    }

    configure.oSize   = size;
    configure.oMemory = memory;
    eigenMath_configure(&configure);

// Load the program

    EIGENMATH_COMPUTE(eiProgram);

// Compute the instantaneous velocity every 10 seconds

    while (true) {
        (void)dprintf(KSYST, "Time = %" PRIu32 " s, velocity = ", time);
        (void)snprintf(command, sizeof(command), "float(eval(v,t,%" PRIu32 "))\n", time);

        EIGENMATH_COMPUTE(command);

// EigenMath leaves the text of its last output in the configured memory:
// "11000\n\n" for a result (6 significant digits), "Stop: ...\n" for an error

        vCurrent_f = strtof((const char_t *)memory, &end);
        if (end == (const char_t *)memory) {
            LOG(KFATAL_USER, "EigenMath: no numerical result");
            exit(EXIT_OS_FAILURE);
        }

// Terminal velocity reached

        if (fabsf(vCurrent_f - vOld_f) < 0.01F) {
            break;
        }
        vOld_f = vCurrent_f;

        time += 10u;
        (void)kern_suspendProcess(100u);
    }

    memo_free(memory);
    exit(EXIT_OS_SUCCESS);
}

/*
 * \brief main
 *
 * - Initialise the used libraries
 * - Launch all the processes
 * - Kill the "main". At this moment only the launched processes are executed
 *
 */
MAIN_ENTRY(argc, argv[]) {
    proc_t  *process_0, *process_1;

// ---------------------------------I-----------------------------------------I--------------I

    STRG_LOC_CONST(aStrIden_0[]) = "Process_User_0";
    STRG_LOC_CONST(aStrText_0[]) = "Process user 0.                           (c) EFr-2027";
    STRG_LOC_CONST(aStrIden_1[]) = "Process_User_1";
    STRG_LOC_CONST(aStrText_1[]) = "Process user 1.                           (c) EFr-2027";

// Specifications for the processes

    PROCESS_STACKMALLOC(
        0,                                  // Index
        specification_0,                    // Specifications (just use specification_x)
        aStrText_0,                         // Info string (nullptr if anonymous)
        KKERN_SZ_STACK_XLIB,                // KKERN_SZ_STACK_xx Stack size (number of words (machine size). _XL Extra large, _LL Large, _MM Medium, _SS Small)
        aProcess_0,                         // Code of the process
        aStrIden_0,                         // Identifier (nullptr if anonymous)
        KSYST,                              // Default Serial Communication Manager (KDEF0, KURTx, KSYST, ...)
        KKERN_PRIORITY_LOW_14               // KKERN_PRIORITY_HIGH < Priority < KKERN_PRIORITY_LOW_14. KKERN_PRIORITY_LOW_15 is reserved for the idle process
    );

    PROCESS_STACKMALLOC(
        1,                                  // Index
        specification_1,                    // Specifications (just use specification_x)
        aStrText_1,                         // Info string (nullptr if anonymous)
        KKERN_SZ_STACK_EIG,                 // KKERN_SZ_STACK_xx Stack size (number of words (machine size). _XL Extra large, _LL Large, _MM Medium, _SS Small)
        aProcess_1,                         // Code of the process
        aStrIden_1,                         // Identifier (nullptr if anonymous)
        KSYST,                              // Default Serial Communication Manager (KDEF0, KURTx, KSYST, ...)
        KKERN_PRIORITY_MEDIUM_01            // KKERN_PRIORITY_HIGH < Priority < KKERN_PRIORITY_LOW_14. KKERN_PRIORITY_LOW_15 is reserved for the idle process
    );

    if (kern_createProcess(&specification_0, nullptr, &process_0) != KERR_KERN_NOERR) { LOG(KFATAL_USER, "Create proc"); return (EXIT_OS_FAILURE); }
    if (kern_createProcess(&specification_1, nullptr, &process_1) != KERR_KERN_NOERR) { LOG(KFATAL_USER, "Create proc"); return (EXIT_OS_FAILURE); }

    LOG(KINFO_USER, "Application launched");
    return (EXIT_OS_SUCCESS_CLI);
}

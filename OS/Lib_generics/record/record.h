/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Goal:    record manager.
 */

#pragma once

/*!
 * \addtogroup Lib_generics
 */
/**@{*/

/*!
 * \defgroup record Record
 *
 * \brief Record
 *
 * Record management
 *
 * @{
 */

#include <stdint.h>

#include "types.h"

// Modifiable in the makefile: depth of the fifo for the tracing

#ifndef KRECORD_SZ_LOG_BUF
#define KRECORD_SZ_LOG_BUF      200U
#endif

#ifndef KRECORD_SZ_TRACE_FIFO
#define KRECORD_SZ_TRACE_FIFO   200U
#endif

// Trace fifo & log buffer
// -----------------------

typedef struct  recordTracing   recordTracing_t;
typedef struct  recordLogging   recordLogging_t;

// Log categories

typedef enum : uint8_t {
            KFATAL_SYSTEM = 0x10U,                              // Fatal
            KFATAL_KERNEL = 0x11U,                              //
            KFATAL_MANAGER = 0x12U,                             //
            KFATAL_USER = 0x13U,                                //

            KERROR_SYSTEM = 0x20U,                              // Error
            KERROR_KERNEL = 0x21U,                              //
            KERROR_MANAGER = 0x22U,                             //
            KERROR_USER = 0x23U,                                //

            KWARNING_SYSTEM = 0x30U,                            // Warninig
            KWARNING_KERNEL = 0x31U,                            //
            KWARNING_MANAGER = 0x32U,                           //
            KWARNING_USER = 0x33U,                              //

            KINFO_SYSTEM = 0x40U,                               // Info
            KINFO_KERNEL = 0x41U,                               //
            KINFO_MANAGER = 0x42U,                              //
            KINFO_USER = 0x43U,                                 //
} recordLogCategory_t;

// Logs macro

#define LOG(cat, msg)           ((void)record_log((cat), __LINE__, __func__, (msg)))

// Prototypes

#ifdef __cplusplus
extern  "C" {
#endif

/*!
 * \brief Trace the code with a parameter
 *
 * Call example in C:
 *
 * \code{.c}
 *    record_trace(“Program call the routine _xyz\n”, 0x55);
 *    _xyz();
 *
 *    record_trace(“Program write\n”, 0x24);
 * \endcode
 *
 * \param[in]   *message            Ptr on the message
 * \param[in]   parameter           Parameter
 * \return      KERR_RECORD_NOERR   OK
 * \return      KERR_RECORD_SYCNA   System call not available
 *
 */
extern  int32_t record_trace(const char_t *message, uintptr_t parameter);

/*!
 * \brief Log trace
 *
 * Call example in C:
 *
 * \code{.c}
 *    record_log(KFATAL_SYSTEM, __LINE__, __fnct__, “Privilege violation”);
 *    _xyz();
 *
 *    The macro LOG allow to write
 *    LOG(“Privilege violation”);
 *
 * \endcode
 *
 * \param[in]   logCategory         Log category
 * \param[in]   lineNumber          Line number (__LINE__)
 * \param[in]   *function           Ptr on the function (__func__)
 * \param[in]   *message            Ptr on the message
 * \return      KERR_RECORD_NOERR   OK
 * \return      KERR_RECORD_SYCNA   System call not available
 *
 */
extern  int32_t record_log(recordLogCategory_t logCategory, uint32_t lineNumber, const char_t *function, const char_t *message);

#ifdef __cplusplus
}
#endif

/**@}*/
/**@}*/

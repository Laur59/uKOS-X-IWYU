/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Goal:    microPython library.
 *          uKOS-X interface for EigenMath.
 */

#pragma once

#include    <stddef.h>
#include    <stdint.h>

#include    "types.h"

/*!
 * \addtogroup Third_Parties
 */
/**@{*/

/*!
 * \defgroup eigenMath EigenMath
 *
 * \brief EigenMath
 *
 * EigenMath management
 *
 * @{
 */

// eigenMath access macros
// -----------------------

#define EIGENMATH_CMDLINE       eigenMath_exchangeData(nullptr);
#define EIGENMATH_COMPUTE(x)    eigenMath_exchangeData(x);

// Configuration structure
// -----------------------

typedef struct  eigenMathCnf        eigenMathCnf_t;

struct eigenMathCnf {
            size_t      oSize;                              // Size of the memory
            uint8_t     *oMemory;                           // Ptr on the memory location
};

// Prototypes

#if (defined(__cplusplus))
extern  "C" {
#endif

/*!
 * \brief Configure the eigenMath manager
 *
 * Call example in C:
 *
 * \code{.c}
 * int32_t           status;
 * eigenMathCnf_t    configure;
 *
 *    configure.oSize = 90000;
 *    configure.oMemory = (uint8_t *)memo_malloc(KMEMO_ALIGN_8, configure.oSize, "eigenMath");
 *    if (configure.oMemory == 0) {
 *        exit(EXIT_OS_FAILURE);
 *    }
 *
 *    status = eigenMath_configure(&configure);
 * \endcode
 *
 * \param[in]   *configure              Ptr on the configuration buffer
 * \return      KERR_EIGENMATH_NOERR    OK
 *
 */
extern  int32_t eigenMath_configure(eigenMathCnf_t *configure);


/*!
 * \brief Exchange data with the eigenMath manager
 *
 * Call example in C:
 *
 * \code{.c}
 *          int32_t    status;
 * const    char_t     myRoutine [] = "d(x^3)\n";
 *
 *    status = eigenMath_exchangeData(myRoutine);
 * \endcode
 *
 * \param[in]   *eigenProgram           Ptr on the ascii script / program
 * \return      KERR_EIGENMATH_NOERR    OK
 *
 */
extern  int32_t eigenMath_exchangeData(const char_t *eigenProgram);

#if (defined(__cplusplus))
}
#endif

/**@}*/
/**@}*/

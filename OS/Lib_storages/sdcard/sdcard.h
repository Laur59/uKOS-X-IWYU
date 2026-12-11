/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2026 Edo. Franzi
 *
 * Goal:    sdcard manager.
 */

#pragma once

#include <stdint.h>

#include "storage/storage.h"
#include "types.h"

/*!
 * \addtogroup Lib_storages
 */
/**@{*/

/*!
 * \defgroup sdcard Sdcard
 *
 * \brief Sdcard
 *
 * Sdcard management
 *
 * @{
 */

// Semaphores
// ----------

#define KSDCARD_MUTEX_RESERVE   "Reserve_sdcard"

// Sizes

#define KSDCARD_SZ_SECTOR               512U                    // Sector size in bytes
#define KSDCARD_MAX_SECTORS_PER_CALL    128U                    // Max. number of sectors per call

// sdcard parameters structure
// ---------------------------

typedef struct  sdcardSpecifications    sdcard_specification_t;

struct sdcardSpecifications {
            uint64_t    oSize;                                  // Sdcard size in Bytes
            uint32_t    oSerialNumber;                          // Sdcard Serial Number
            uint16_t    oVoltage;                               // Sdcard Voltage
            uint8_t     oManufacturer;                          // Sdcard Manufacturer ID
            uint32_t    oSpeed;                                 // Sdcard Speed in bit/s
            uint8_t     oProductName[5 + 1];                    // Sdcard Product Name
            uint8_t     oCapacityStatus;                        // Sdcard Capacity Status
};

// Voltages

enum {
            KSDCARD_V_27_28     = 0x001U,                       // Supported voltage  2.7 to 2.8V
            KSDCARD_V_28_29     = 0x002U,                       // Supported voltage  2.8 to 2.9V
            KSDCARD_V_29_30     = 0x004U,                       // Supported voltage  2.9 to 3.0V
            KSDCARD_V_30_31     = 0x008U,                       // Supported voltage  3.0 to 3.1V
            KSDCARD_V_31_32     = 0x010U,                       // Supported voltage  3.1 to 3.2V
            KSDCARD_V_32_33     = 0x020U,                       // Supported voltage  3.2 to 3.3V
            KSDCARD_V_33_34     = 0x040U,                       // Supported voltage  3.3 to 3.4V
            KSDCARD_V_34_35     = 0x080U,                       // Supported voltage  3.4 to 3.5V
            KSDCARD_V_35_36     = 0x100U,                       // Supported voltage  3.5 to 3.6V
};

// Provider ids

enum : uint8_t {
            KSDCARD_PANASONIC   = 0x0001U,                      // Panasonic
            KSDCARD_TOSHIBA     = 0x0002U,                      // Toshiba
            KSDCARD_SANDISK     = 0x0003U,                      // Sandisk
            KSDCARD_SAMSUNG     = 0x001BU,                      // Samsung
            KSDCARD_ADATA       = 0x001DU,                      // Adata
            KSDCARD_PHISON      = 0x0027U,                      // Phison
            KSDCARD_LEXAR       = 0x0028U,                      // Lexar
            KSDCARD_SILICONPWR  = 0x0031U,                      // Silicon PWR
            KSDCARD_KINGSTON    = 0x0041U,                      // Kingston
            KSDCARD_TRANSCEND   = 0x0074U,                      // Transcend
            KSDCARD_PATRIOT     = 0x0076U,                      // Patriot
            KSDCARD_SONY        = 0x0082U,                      // Sony
};

// Card versions

enum : uint8_t {
            KSDCARD_CT_MMC      = 0x01U,                        // MMC sdcard Ver 3 (not supported)
            KSDCARD_CT_SD1      = 0x02U,                        // SDC sdcard Ver 1 (not supported)
            KSDCARD_CT_SD2      = 0x04U,                        // SDC sdcard Ver 2
            KSDCARD_CT_BLOCK    = 0x08U,                         // Block addressing
};

// Prototypes

#ifdef __cplusplus
extern  "C" {
#endif

#define SDCARD_reserve  sdcard_reserve
#define SDCARD_release  sdcard_release

extern  int32_t stub_sdcard_init(void);
extern  int32_t stub_sdcard_initialise(sdcard_specification_t *specification);
extern  int32_t stub_sdcard_isPresent(void);
extern  int32_t stub_sdcard_read(const sdcard_specification_t *specification, uint8_t *buffer, uint8_t nbSectors, uint32_t sector);
extern  int32_t stub_sdcard_write(const sdcard_specification_t *specification, const uint8_t *buffer, uint8_t nbSectors, uint32_t sector);
extern  int32_t stub_sdcard_ioctl(storageIoctl_t command, void *buffer);

/*!
 * \brief Reserve the sdcard manager
 *
 * Call example in C:
 *
 * \code{.c}
 * int32_t    status;
 *
 *    status = sdcard_reserve(KMODE_READ_WRITE, 1234U);
 *    ....
 *    sdcard_xyz();
 *    ....
 *    status = sdcard_release(KMODE_READ_WRITE);
 * \endcode
 *
 * \param[in]   reserveMode         Any mode
 * \param[in]   timeout             Timeout (1-ms of resolution)
 *                                  KWAIT_INFINITY, waiting forever
 *                                  KWAIT_REMAINING_TIMEOUT, waiting for the remaining timeout
 * \return      KERR_STORAGE_NOERR  The manager is reserved
 * \return      KERR_STORAGE_GEERR  General error
 * \return      KERR_STORAGE_CHBSY  The manager is busy
 *
 */
extern  int32_t sdcard_reserve(reserveMode_t reserveMode, uint32_t timeout);

/*!
 * \brief Release the sdcard manager
 *
 * Call example in C:
 *
 * \code{.c}
 * int32_t    status;
 *
 *    status = sdcard_release(KMODE_READ_WRITE);
 * \endcode
 *
 * \param[in]   reserveMode         Any mode
 * \return      KERR_STORAGE_NOERR  OK
 * \return      KERR_STORAGE_GEERR  General error
 * \return      KERR_STORAGE_CAREL  Cannot release the manager
 *
 */
extern  int32_t sdcard_release(reserveMode_t reserveMode);

/*!
 * \brief Initialise the sdcard
 *
 * Call example in C:
 *
 * \code{.c}
 * int32_t                   status;
 * sdcard_specification_t    sdcard;
 *
 *    status = sdcard_initialise(&sdcard);
 *    if (status != KERR_STORAGE_NOERR) {
 *        exit(EXIT_OS_FAILURE);
 *    }
 *
 *    if (sdcard.oCapacityStatus == KSDCARD_CT_SD1) sdcard = "sdcard V.1";
 *    else                                          sdcard = "sdcard V.2";
 * \endcode
 *
 * \param[in]   *specification      Ptr on the sdcard specification
 * \return      KERR_STORAGE_NOERR  OK
 * \return      KERR_STORAGE_GEERR  General error
 * \return      KERR_STORAGE_NODEV  No sdcard
 * \return      KERR_STORAGE_CANRE  sdcard not recognised
 *
 */
extern  int32_t sdcard_initialise(sdcard_specification_t *specification);

/*!
 * \brief Is the sdcard present
 *
 * Call example in C:
 *
 * \code{.c}
 * int32_t    status;
 *
 *    status = sdcard_isPresent();
 * \endcode
 *
 * \return      KERR_STORAGE_NOERR  OK
 * \return      KERR_STORAGE_GEERR  General error
 * \return      KERR_STORAGE_NODEV  No sdcard
 *
 */
extern  int32_t sdcard_isPresent(void);

/*!
 * \brief Read 1 or more sectors from the sdcard
 *
 * Call example in C:
 *
 * \code{.c}
 * #define    KNB_BYTES    53423
 *
 * int32_t    status;
 * int8_t     readBuffer[KNB_BYTES];
 *
 *    status = sdcard_read(&readBuffer[], KNB_BYTES, 5);
 *    if (status != KERR_STORAGE_NOERR) {
 *        exit(EXIT_OS_FAILURE);
 *    }
 * \endcode
 *
 * \param[in]   *buffer             Ptr on the buffer
 * \param[in]   size                Number of bytes to read
 * \param[in]   sector              Start sector
 * \return      KERR_STORAGE_NOERR  OK
 * \return      KERR_STORAGE_GEERR  General error
 * \return      KERR_STORAGE_NODEV  No sdcard
 * \return      KERR_STORAGE_CANRE  sdcard not recognised
 * \return      KERR_STORAGE_LNBU0  The number of sectors is = 0
 * \return      KERR_STORAGE_TRANT  Transfer not terminated
 *
 */
extern  int32_t sdcard_read(uint8_t *buffer, uint32_t size, uint32_t sector);

/*!
 * \brief Write 1 or more sectors to the sdcard
 *
 * Call example in C:
 *
 * \code{.c}
 * #define    KNB_BYTES    53423
 *
 *          int32_t    status;
 * const    int8_t     writeBuffer[KNB_BYTES];
 *
 *    status = sdcard_write(&writeBuffer[], KNB_BYTES, 5);
 *    if (status != KERR_STORAGE_NOERR) {
 *        exit(EXIT_OS_FAILURE);
 *    }
 * \endcode
 *
 * \param[in]   *buffer             Ptr on the buffer
 * \param[in]   size                Number of bytes to write
 * \param[in]   sector              Start sector
 * \return      KERR_STORAGE_NOERR  OK
 * \return      KERR_STORAGE_GEERR  General error
 * \return      KERR_STORAGE_NODEV  No sdcard
 * \return      KERR_STORAGE_CANRE  sdcard not recognised
 * \return      KERR_STORAGE_LNBU0  The number of sectors is = 0
 * \return      KERR_STORAGE_TRANT  Transfer not terminated
 *
 */
extern  int32_t sdcard_write(const uint8_t *buffer, uint32_t size, uint32_t sector);

/*!
 * \brief Get some storage parameters by ioctl
 *
 * Call example in C:
 *
 * \code{.c}
 * uint8_t    buffer[10];
 *
 * int32_t    status;
 *
 *    status = sdcard_ioctl(KGET_BLOCK_SIZE, buffer);
 *    if (status != KERR_STORAGE_NOERR) {
 *        exit(EXIT_OS_FAILURE);
 *    }
 * \endcode
 *
 * \param[in]   command             Command
 * \param[in]   *buffer             Ptr on the buffer
 * \return      KERR_STORAGE_NOERR  OK
 * \return      KERR_STORAGE_GEERR  General error
 *
 */
extern  int32_t sdcard_ioctl(storageIoctl_t command, void *buffer);

#ifdef __cplusplus
}
#endif

/**@}*/
/**@}*/

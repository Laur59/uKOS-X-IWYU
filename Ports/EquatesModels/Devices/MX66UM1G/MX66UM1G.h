/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
 *
 * Goal:    Flash MX66UM1G equates.
 *
 *          Notes: _xSPI_   usually available for spi, quad spi, octo spi, hexa spi
 *                 _QSPI_   available for quad spi
 *                 _OSPI_   available for octo spi
 *                 _HSPI_   available for hexa spi
 */

#pragma once

// Memory structure

#define KFLASH_xSPI_SZ_FLASH                (128U * 1024U * 1024U)                          // FLASH size
#define KFLASH_xSPI_SZ_SECTOR               4096U                                           // Sector size
#define KFLASH_xSPI_NB_SECTOR               (KFLASH_xSPI_SZ_FLASH / KFLASH_xSPI_SZ_SECTOR)  // Number of sectors
#define KFLASH_xSPI_SZ_PAGE                 256U                                            // Page size
#define KFLASH_xSPI_NB_PAGE                 (KFLASH_xSPI_SZ_FLASH / KFLASH_xSPI_SZ_PAGE)    // Number of pages
#define KFLASH_xSPI_SZ_BLOC                 65536U                                          // Bloc size
#define KFLASH_xSPI_NB_BLOC                 (KFLASH_xSPI_SZ_FLASH / KFLASH_xSPI_SZ_BLOC)    // Number of blocs

// Commands for the chip MX66UM1G

#define KFLASH_xSPI_CMD_WRITE_STATUS        0x01U                                           // FLASH write status command
#define KFLASH_xSPI_CMD_WRITE               0x02U                                           // FLASH write command (pages of 256 bytes)
#define KFLASH_xSPI_CMD_READ                0x03U                                           // FLASH read command
#define KFLASH_xSPI_CMD_WRITE_DISABLE       0x04U                                           // FLASH write disable command
#define KFLASH_xSPI_CMD_READ_STATUS         0x05U                                           // FLASH read status command
#define KFLASH_xSPI_CMD_WRITE_ENABLE        0x06U                                           // FLASH write enable command
#define KFLASH_xSPI_CMD_ERASE_SECTOR        0x20U                                           // FLASH erase sector command
#define KFLASH_xSPI_CMD_ERASE_BLOC          0xD8U                                           // FLASH erase bloc command
#define KFLASH_xSPI_CMD_ERASE_BULK          0xC7U                                           // FLASH bulk erase command

// Extension OCTO

#define KFLASH_OSPI_CMD_READ_STATUS         0x05FAU                                         // FLASH read status 2 command
#define KFLASH_OSPI_CMD_WRITE_STATUS        0x01FEU                                         // FLASH write status 2 command
#define KFLASH_OSPI_CMD_READ                0xEC13U                                         // FLASH read quad command
#define KFLASH_OSPI_CMD_WRITE               0x12EDU                                         // FLASH write quad command (pages of 256 bytes)
#define KFLASH_OSPI_CMD_WRITE_ENABLE        0x06F9U                                         // FLASH write enable command
#define KFLASH_OSPI_CMD_ERASE_SECTOR        0x21DEU                                         // FLASH erase sector command

// Status bits for the chip MX66UM1G

#define BFLASH_xSPI_BUSY                    0U                                              // Erase or write in progress
#define BFLASH_xSPI_WEL                     1U                                              // Write enable latch
#define BFLASH_xSPI_BP0                     2U                                              // Block protect block 0
#define BFLASH_xSPI_BP1                     3U                                              // Block protect block 1
#define BFLASH_xSPI_BP2                     4U                                              // Block protect block 2
#define BFLASH_xSPI_BP2                     5U                                              // Block protect block 2

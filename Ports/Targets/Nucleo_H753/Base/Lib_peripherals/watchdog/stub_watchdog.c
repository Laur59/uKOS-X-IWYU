/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
 * SPDX-FileCopyrightText: 2025-2027 Laurent von Allmen
 *
 * Nucleo_H753 – Connect the watchdog manager to the watchdog device.
 */

// Connect the physical device to the logical manager
// --------------------------------------------------

#define model_watchdog_arm  stub_watchdog_arm

#include "model_watchdog.c_inc"

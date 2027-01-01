/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
 * SPDX-FileCopyrightText: 2026-2027 Laurent von Allmen
 *
 * Contract between the timerQueue application and its board specific stubs.
 */

#pragma once

// Provided by the board stub, used by the application

extern  void    stub_intr_timer_init(void);

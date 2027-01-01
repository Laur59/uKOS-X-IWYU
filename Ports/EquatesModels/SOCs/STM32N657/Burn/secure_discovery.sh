#!/usr/bin/env zsh
# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
# SPDX-FileCopyrightText: 2026-2027 Laurent von Allmen
#
# Goal:     script for burning the arm flash via the stm32programmer.
#           script mainly generated with chatgpt.
#           This is for discovery boards.
#
# Usage:
#           ./secure_discovery.sh
#
#           The ST-Link used is the one whose firmware reports the board
#           name STM32N6570-DK, so a Nucleo_N657 may stay attached.

emulate -L zsh
setopt ERR_EXIT NO_UNSET PIPE_FAIL

SCRIPT_PATH="${0:A:h}"
PATH_UKOS_X_PACKAGE="${SCRIPT_PATH:A:h:h:h:h:h}"

BOOT="FSBL"
APPL="FLASH"
readonly BOARD_NAME='STM32N6570-DK'

if [ -f "${PATH_UKOS_X_PACKAGE}/Third_Parties/STM32/STM32N6/Library/fsbl/fsbl_discovery.noSignature" ]; then
    cp -f "${PATH_UKOS_X_PACKAGE}/Third_Parties/STM32/STM32N6/Library/fsbl/fsbl_discovery.noSignature" "${SCRIPT_PATH}/fsbl_discovery.noSignature"
    cp -f "${SCRIPT_PATH}/fsbl_discovery.noSignature" "${BOOT}.bin"

elif [ -f "${SCRIPT_PATH}/fsbl_discovery.noSignature" ]; then
    cp -f "${SCRIPT_PATH}/fsbl_discovery.noSignature" "${BOOT}.bin"

else
    echo "You need to build the fsbl.bin"
    exit 1
fi

STM32_PROGRAMMER_CLI="${STM32_PROGRAMMER_CLI:-/Applications/STMicroelectronics/STM32Cube/STM32CubeProgrammer/STM32CubeProgrammer.app/Contents/Resources/bin/STM32_Programmer_CLI}"
if [[ ! -x "${STM32_PROGRAMMER_CLI}" ]]; then
 print -u2 "Error: STM32_Programmer_CLI not found."
 print -u2 "Install STM32CubeProgrammer, or set STM32_PROGRAMMER_CLI to its full path:"
 print -u2 "  export STM32_PROGRAMMER_CLI=/path/to/STM32_Programmer_CLI"
 exit 1
fi

STM32_PROGRAMMER_BIN=${STM32_PROGRAMMER_CLI:h}
STM32_PROGRAMMER_SIG="${STM32_PROGRAMMER_BIN}/STM32_SigningTool_CLI"

if [[ ! -x "${STM32_PROGRAMMER_SIG}" ]]; then
    print -u2 "Error: STM32_SigningTool_CLI not found at ${STM32_PROGRAMMER_SIG}"
    exit 1
fi

# Select the ST-Link of this board by the board name its firmware reports

source "${SCRIPT_PATH}/find_probe.zsh"

find_probe

"${STM32_PROGRAMMER_SIG}" -s -bin "${BOOT}.bin" -nk -of 0x80000000 -t fsbl -o "${BOOT}-trusted.bin" -hv 2.3 -dump "${BOOT}-trusted.bin" -align
"${STM32_PROGRAMMER_SIG}" -s -bin "${APPL}.bin" -nk -of 0x80000000 -t fsbl -o "${APPL}-trusted.bin" -hv 2.3 -dump "${APPL}-trusted.bin" -align

chmod +w "${BOOT}-trusted.bin" "${APPL}-trusted.bin"

# Reset through the ST-Link's NRST first. In development boot (BOOT1 = 1)
# the core then waits in the boot ROM with the debug port open: a running
# image refuses a hot-plug attach while idle sleeps in WFI, and gets in the
# external loader's way when awake. The connection under reset reports an
# error by design (the ROM does not run anything for it); it is ignored.

"${STM32_PROGRAMMER_CLI}" -c port=SWD sn="${SN}" mode=UR reset=HWrst ap=1 > /dev/null 2>&1 || true
sleep 1

"${STM32_PROGRAMMER_CLI}" -c port=SWD sn="${SN}" mode=HOTPLUG ap=1 -el "${STM32_PROGRAMMER_BIN}/ExternalLoader/MX66UW1G45G_STM32N6570-DK.stldr" -e all
"${STM32_PROGRAMMER_CLI}" -c port=SWD sn="${SN}" mode=HOTPLUG ap=1 -el "${STM32_PROGRAMMER_BIN}/ExternalLoader/MX66UW1G45G_STM32N6570-DK.stldr" -d "${BOOT}-trusted.bin" 0x70000000 -v
"${STM32_PROGRAMMER_CLI}" -c port=SWD sn="${SN}" mode=HOTPLUG ap=1 -el "${STM32_PROGRAMMER_BIN}/ExternalLoader/MX66UW1G45G_STM32N6570-DK.stldr" -d "${APPL}-trusted.bin" 0x70100000 -v

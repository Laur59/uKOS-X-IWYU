#!/usr/bin/env zsh
# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026-2027 Laurent von Allmen
#
# STM32N657 – Load FLASH.bin into the SRAM of a board in development boot and start it.
#
# Usage:
#           ./ram_load.sh <board name> <artefacts directory>
#
#           <board name> is what the ST-Link firmware reports: NUCLEO-N657X0-Q
#           or STM32N6570-DK. SN=<serial> in the environment skips the probe
#           search; RAMLOAD_VERBOSE=1 prints the programmer's whole output.
#
# The board must stay in development boot (BOOT1 = 1: JP2 on 2-3 on the
# Nucleo, SW1 on the Discovery). The boot ROM then opens SWD and waits, so no
# jumper moves between builds. The image is linked at 0x34000400 and runs from
# the SRAM; FLASH.hex is not used, it sits 0x400 lower for the signed images.
#
# The reset is a hardware one, through the ST-Link's NRST, by connecting under
# reset: a core whose bus hangs (a read of the external flash, which only the
# FSBL of a flash boot maps) leaves access port 1 unreachable, so a reset over
# SWD would not get through. The image is then started as a reset would start
# it: VTOR, MSP and PC from its own vector table. Nothing survives a power-off;
# "cmake --build build --target burn" writes a persistent image for a real
# flash boot, which needs BOOT1 = 0.

emulate -L zsh
setopt ERR_EXIT NO_UNSET PIPE_FAIL

if (( $# != 2 )); then
    print -u2 "Usage: ${0:t} <board name> <artefacts directory>"
    exit 2
fi

SCRIPT_PATH="${0:A:h}"
readonly BOARD_NAME="$1"
readonly IMAGE="${2:A}/FLASH.bin"
readonly BASE=0x34000400

STM32_PROGRAMMER_CLI="${STM32_PROGRAMMER_CLI:-/Applications/STMicroelectronics/STM32Cube/STM32CubeProgrammer/STM32CubeProgrammer.app/Contents/Resources/bin/STM32_Programmer_CLI}"
if [[ ! -x "${STM32_PROGRAMMER_CLI}" ]]; then
    print -u2 "Error: STM32_Programmer_CLI not found."
    print -u2 "Install STM32CubeProgrammer, or set STM32_PROGRAMMER_CLI to its full path:"
    print -u2 "  export STM32_PROGRAMMER_CLI=/path/to/STM32_Programmer_CLI"
    exit 1
fi

if [[ ! -f "${IMAGE}" ]]; then
    print -u2 "Error: no ${IMAGE}; build the variant first."
    exit 1
fi

# The initial stack pointer and the reset handler, words 0 and 1 of the
# vector table at the start of the image

words=($(od -An -tx4 -N8 "${IMAGE}"))
msp=$(printf '0x%08X' $(( 16#${words[1]} )))
entry=$(printf '0x%08X' $(( 16#${words[2]} & ~1 )))

if [[ -n "${SN:-}" ]]; then
    print "ST-Link ${SN} (${BOARD_NAME})"
else
    source "${SCRIPT_PATH}/find_probe.zsh"
    find_probe
fi

verbose=${RAMLOAD_VERBOSE:-0}
strip() { sed $'s/\e\\[[0-9;]*m//g'; }

reset_out=$("${STM32_PROGRAMMER_CLI}" -c port=SWD sn="${SN}" mode=UR reset=HWrst ap=1 2>&1 | strip) || true
(( verbose )) && print -r -- "${reset_out}"
sleep 1

load_out=$("${STM32_PROGRAMMER_CLI}" -c port=SWD sn="${SN}" mode=HOTPLUG ap=1 \
    -halt -w "${IMAGE}" ${BASE} -v \
    -w32 0xE000ED08 ${BASE} \
    -coreReg MSP=${msp} PC=${entry} XPSR=0x01000000 \
    -run 2>&1 | strip) || true
(( verbose )) && print -r -- "${load_out}"

if [[ "${load_out}" != *'verified successfully'* ]]; then
    (( verbose )) || print -u2 -r -- "${load_out}"
    print -u2 "Error: loading ${IMAGE} into the SRAM failed; is the board in development boot (BOOT1 = 1)?"
    exit 1
fi

print "Loaded ${IMAGE:t} at ${BASE}, started at ${entry} (MSP ${msp})"

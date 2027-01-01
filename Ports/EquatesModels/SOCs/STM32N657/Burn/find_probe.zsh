# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2026-2027 Laurent von Allmen
#
# STM32N657 – Select the ST-Link of one board; sourced by the Burn scripts.
#
# find_probe sets SN to the serial number of the ST-Link whose firmware
# reports BOARD_NAME, using STM32_PROGRAMMER_CLI; both must be set by the
# caller. Both N657 boards report the same device, so the device name cannot
# tell them apart. "-l st" only enumerates the probes: it connects to no
# target, so no attached board is reset. Only the probe list is parsed: the
# UART section after it repeats "Board Name" and "ST-LINK SN" for every
# ST-Link VCOM port, name first. Exits on no match or several.

find_probe() {
    local listing line sn='' in_list=0
    local -a probes matches

    listing=$("${STM32_PROGRAMMER_CLI}" -l st 2>&1 | sed $'s/\e\\[[0-9;]*m//g') || true

    for line in "${(@f)listing}"; do
        if [[ "${line}" == *'ST-LINK Probes List'* ]]; then
            in_list=1
        elif (( ! in_list )); then
            continue
        elif [[ "${line}" =~ '^(-----|=====)' ]]; then
            break
        elif [[ "${line}" =~ 'ST-LINK SN *: *([^[:space:]]+)' ]]; then
            sn="${match[1]}"
        elif [[ "${line}" =~ 'Board Name *: *([^[:space:]]+)' ]]; then
            probes+=("${sn}  ${match[1]}")
            if [[ "${match[1]}" == "${BOARD_NAME}" ]]; then
                matches+=("${sn}")
            fi
        fi
    done

    if (( ${#matches} == 1 )); then
        SN="${matches[1]}"
        print "ST-Link ${SN} (${BOARD_NAME})"
        return 0
    fi

    if (( ${#matches} == 0 )); then
        print -u2 "Error: no ST-Link reports the board name ${BOARD_NAME}."
    else
        print -u2 "Error: several ST-Links report the board name ${BOARD_NAME}: ${matches[*]}"
    fi
    if (( ${#probes} == 0 )); then
        print -u2 "No ST-Link detected."
    else
        print -u2 "Connected ST-Links:"
        printf '  %s\n' "${probes[@]}" >&2
    fi
    exit 1
}

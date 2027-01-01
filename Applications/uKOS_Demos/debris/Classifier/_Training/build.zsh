#!/usr/bin/env zsh
# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
#
# Goal:     Create the TF model

emulate -L zsh
setopt ERR_EXIT NO_UNSET PIPE_FAIL EXTENDED_GLOB

readonly PATH_UKOS_X_PACKAGE="${0:A:h:h:h:h:h:h}"
readonly MODEL_FILE=NN_model

if [[ ! -f "DB_L_file.txt" && ! -f "DB_V_file.txt" ]]; then
	print -u2 "Create first files DB_L_file.txt and DB_V_file.txt"
	exit 1
fi

TFLITE_PYENV="${PATH_UKOS_X_PACKAGE}/Third_Parties/Tflite-micro/Construction/Pyenv/Tflite_Pyenv"

if [[ ! -d "${TFLITE_PYENV:-}" ]]; then
	print -u2 "No virtual Python environment found"
	exit 1
fi
source "${TFLITE_PYENV}/bin/activate"

python3 NN_model.py --model_file ${MODEL_FILE}.tflite --mode full 2>"${MODEL_FILE}_warnings.log"

deactivate
rm -f -- NN_model_warnings.log(.L0N)

xxd "${MODEL_FILE}.tflite" > "${MODEL_FILE}.xxd"

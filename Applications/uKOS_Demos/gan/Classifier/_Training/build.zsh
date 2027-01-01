#!/usr/bin/env zsh
# SPDX-License-Identifier: MIT
# SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
#
# Goal:     Create the TF model

emulate -L zsh
setopt ERR_EXIT NO_UNSET PIPE_FAIL EXTENDED_GLOB

readonly PATH_UKOS_X_PACKAGE="${0:A:h:h:h:h:h:h}"
readonly MODEL_FILE=NN_model

TFLITE_PYENV="${PATH_UKOS_X_PACKAGE}/Third_Parties/Tflite-micro/Construction/Pyenv/Tflite_Pyenv"

if [[ ! -d "${TFLITE_PYENV:-}" ]]; then
    print "No Python virual environment found: ${TFLITE_PYENV}"
    exit 1
fi
source "${TFLITE_PYENV}/bin/activate"

# First, load the image dataset

if [[ ! -d "DB_faces" ]]; then
    echo "DB_faces does not exist, create a new set"
    python3 DB_Creator.py
fi

python3 NN_model.py --model_file "${MODEL_FILE}.tflite" --mode full 2>"${MODEL_FILE}_warnings.log"

# The int8 converter writes this line straight to stderr, whatever the log level.
# Remove it, then the log itself if nothing else was reported.
sed -i '' '/^fully_quantize: /d' "${MODEL_FILE}_warnings.log"
rm -f -- "${MODEL_FILE}_warnings.log"(.L0N)

xxd "${MODEL_FILE}.tflite" > "${MODEL_FILE}.xxd"

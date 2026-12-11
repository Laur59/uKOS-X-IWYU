/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 Laurent von Allmen
 *
 * Host unit tests for the class_Py network as trained on this machine.
 *
 * The demo's network.c_inc is not tracked: build.sh in
 * Applications/uKOS_Appls_Downloadable/l_MLPs/class_Py/_Training generates it
 * from DB_Creator.py's datasets with OS/Lib_neurals/mlpn/backprop.py. This
 * suite runs that file through the real mlpn.c, so it checks the training
 * scripts rather than mlpn.c, whose arithmetic test_mlpn.c pins over a frozen
 * copy of the weights.
 *
 * Nothing here is frozen from a run: the assertions are derived from the labels
 * in config.py and hold for any correctly trained network, so a retrain leaves
 * the suite green and a broken training pipeline turns it red. CMake builds the
 * suite only when network.c_inc exists.
 */

#include    <stdbool.h>
#include    <stdint.h>

#include    "mlpn/mlpn.h"
#include    "os_errors.h"
#include    "types.h"
#include    "ukos_test.h"

#include    "network.c_inc"
#include    "class_Py_validation.c_inc"

// Every validation sample goes to its class with more than 95% of the
// probability mass. The training target is 98% (KGOOD in config.py); the margin
// leaves room for another numpy or another seed without letting a network that
// merely scrapes in pass.

TEST(mlpn_the_trained_class_py_network_classifies_its_validation_set) {

    ukos_t_begin("UTC0");
    local_checkValidationSet(0.95F);
}

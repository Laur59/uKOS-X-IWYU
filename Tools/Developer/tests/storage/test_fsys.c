/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2026 Laurent von Allmen
 *
 * Host unit tests for OS/Lib_storages/fsys/fsys.c, over a recording model.
 *
 * Storage tier, manager half. fsys.c is a thin shell: every one of its eleven
 * entry points elevates, makes sure the per-core API mutex exists, locks it,
 * calls the model's stub_fsys_<op>(), unlocks and restores. The work is in the
 * model, which the FatFs suite (test_fsys_fatfs.c) covers. What this suite
 * pins is the shell itself, against storage/double/model_fsys.c_inc:
 *
 *   1. dispatch - each entry point reaches its own stub, with the arguments
 *      untouched (pointer identity, not equal contents) and the stub's status
 *      returned unchanged, success or not;
 *   2. the lock - the stub runs with "Protect_Fsys_API" held by the caller, and
 *      it is released afterwards on every path;
 *   3. the context - privileged, with interrupts ENABLED (the model does disk
 *      I/O), and with both pairs balanced on return;
 *   4. initialisation - the mutex is created once per core, and a failed
 *      creation is a panic.
 *
 * The real kernel mutexes are linked, so "held" means what it means on a
 * target: counter below zero and an owner. Pairing and order only, never
 * effect - read port/README.md for what the privilege and interrupt doubles
 * cannot prove.
 */

#include    <mach-o/dyld.h>
#include    <spawn.h>
#include    <stdbool.h>
#include    <stdint.h>
#include    <stdio.h>
#include    <stdlib.h>
#include    <string.h>
#include    <sys/wait.h>
#include    <unistd.h>

#include    "exit_codes.h"
#include    "fsys/fsys.h"
#include    "kern/kern.h"
#include    "kern/private/private_mutexes.h"
#include    "kern/private/private_processes.h"
#include    "modules.h"
#include    "os_errors.h"
#include    "record/record.h"
#include    "serial/serial.h"
#include    "types.h"
#include    "ukos_double_fsys.h"
#include    "ukos_fakes_kernenv.h"
#include    "ukos_test.h"

extern  const   uKOS_module_t   aFsys_Specifications;
extern  char                    **environ;

#define KPANIC_CHILD_ENV    "UKOS_FSYS_PANIC_CHILD"

#if defined(PRIVILEGED_USER_S)
#define KPRIV_OPEN          1
#else
#define KPRIV_OPEN          0
#endif

static  proc_t      vRunning;
static  fsysFile_t  *const vFile = (fsysFile_t *)(uintptr_t)0x1000U;    // never dereferenced by the double
static  uint8_t     vBuffer[16];
static  uint32_t    vSize;

/*
 * \brief Fixture
 *
 * The kernel mutex table is initialised once per process, not per test: fsys.c
 * keeps its mutex handle in a static that survives between tests, and
 * re-initialising the table under it would hand that slot to the next creator.
 *
 */
static  void    local_setup(void) {
    static  bool    vTableReady = false;

    ukos_t_begin("UTC0");

    (void)memset(&vRunning, 0, sizeof(vRunning));
    ukos_fake_setRunningProcess(&vRunning);

    if (!vTableReady) {
        mutexes_init();
        vTableReady = true;
    }

    (void)memset(&g_fsysDouble, 0, sizeof(g_fsysDouble));
}

/*
 * \brief The mutex fsys.c created, or nullptr
 *
 */
static  const   mutx_t  *local_apiMutex(uint32_t *nbFound) {
    const   mutx_t  *found = nullptr;

    *nbFound = 0U;
    for (uint32_t i = 0U; i < KKERN_NB_MUTEXES; i++) {
        const   mutx_t  *slot = &vKern_mutx[0][i];

        if ((slot->oIdentifier != nullptr) && (strcmp(slot->oIdentifier, "Protect_Fsys_API") == 0)) {
            found = slot;
            (*nbFound)++;
        }
    }
    return found;
}

/*
 * \brief Every elevate restored, nesting allowed
 *
 * ukos_fake_privilegeBalanced() also forbids nesting, which is right for a
 * single kernel call and wrong here: fsys.c elevates and then calls
 * kern_lockMutex(), which elevates again. The real kern_setPrivilegeMode()
 * counts that nesting (oNestedPrivilege, privileges.c), so what matters is that
 * the depth never goes negative and ends at zero.
 *
 */
static  bool    local_privilegeNested(void) {
    int32_t     depth = 0;

    for (uint32_t i = 0U; i < g_kernenv.oPrivTraceLen; i++) {
        depth += (g_kernenv.oPrivTrace[i] == KPROC_PRIVILEGED) ? 1 : -1;
        if (depth < 0) {
            return false;
        }
    }
    return (g_kernenv.oNbElevate == g_kernenv.oNbRestorePriv);
}

// One row per entry point
// =======================

typedef struct {
    const   char            *oName;
            ukos_fsysOp_t   oOp;
} op_t;

static  const   op_t    vOps[] = {
    { "mkfs",    KUKOS_FSYS_MKFS    }, { "mount", KUKOS_FSYS_MOUNT }, { "unmount", KUKOS_FSYS_UNMOUNT },
    { "mkdir",   KUKOS_FSYS_MKDIR   }, { "open",  KUKOS_FSYS_OPEN  }, { "close",   KUKOS_FSYS_CLOSE   },
    { "read",    KUKOS_FSYS_READ    }, { "write", KUKOS_FSYS_WRITE }, { "rm",      KUKOS_FSYS_RM      },
    { "dir",     KUKOS_FSYS_DIR     }, { "tree",  KUKOS_FSYS_TREE  }
};

#define KNB_OPS     (sizeof(vOps) / sizeof(vOps[0]))

static  const   char_t  vDevice[] = "/flash0";
static  const   char_t  vPath[]   = "/dir/file.txt";
static  const   char_t  vMode[]   = "w+";

/*
 * \brief Call one entry point with recognisable arguments
 *
 */
static  int32_t local_call(ukos_fsysOp_t op) {

    vSize = (uint32_t)sizeof(vBuffer);

    switch (op) {
        case KUKOS_FSYS_MKFS:    { return fsys_mkfs(vDevice);                          }
        case KUKOS_FSYS_MOUNT:   { return fsys_mount(vDevice);                         }
        case KUKOS_FSYS_UNMOUNT: { return fsys_unmount(vDevice);                       }
        case KUKOS_FSYS_MKDIR:   { return fsys_mkdir(vDevice, vPath);                  }
        case KUKOS_FSYS_OPEN:    { return fsys_open(vDevice, vPath, vMode, vFile);     }
        case KUKOS_FSYS_CLOSE:   { return fsys_close(vFile);                           }
        case KUKOS_FSYS_READ:    { return fsys_read(vFile, &vBuffer[0], &vSize);       }
        case KUKOS_FSYS_WRITE:   { return fsys_write(vFile, &vBuffer[0], &vSize);      }
        case KUKOS_FSYS_RM:      { return fsys_rm(vDevice, vPath);                     }
        case KUKOS_FSYS_DIR:     { return fsys_dir(vDevice, KURT0);                    }
        case KUKOS_FSYS_TREE:    { return fsys_tree(vDevice, KURT0);                   }
        case KUKOS_FSYS_NONE:
        default:                 { return INT32_MIN;                                   }
    }
}

/*
 * \brief The arguments each entry point should have handed to its stub
 *
 */
static  void    local_expectArguments(ukos_fsysOp_t op, const ukos_fsysCall_t *call) {

    switch (op) {
        case KUKOS_FSYS_MKFS:
        case KUKOS_FSYS_MOUNT:
        case KUKOS_FSYS_UNMOUNT: {
            EXPECT_EQ_PTR(call->oDevice, vDevice);
            break;
        }
        case KUKOS_FSYS_MKDIR:
        case KUKOS_FSYS_RM: {
            EXPECT_EQ_PTR(call->oDevice, vDevice);
            EXPECT_EQ_PTR(call->oArg1,   vPath);
            break;
        }
        case KUKOS_FSYS_OPEN: {
            EXPECT_EQ_PTR(call->oDevice, vDevice);
            EXPECT_EQ_PTR(call->oArg1,   vPath);
            EXPECT_EQ_PTR(call->oArg2,   vMode);
            EXPECT_EQ_PTR(call->oArg3,   vFile);
            break;
        }
        case KUKOS_FSYS_CLOSE: {
            EXPECT_EQ_PTR(call->oArg1, vFile);
            break;
        }
        case KUKOS_FSYS_READ:
        case KUKOS_FSYS_WRITE: {
            EXPECT_EQ_PTR(call->oArg1, vFile);
            EXPECT_EQ_PTR(call->oArg2, &vBuffer[0]);
            EXPECT_EQ_PTR(call->oArg3, &vSize);
            break;
        }
        case KUKOS_FSYS_DIR:
        case KUKOS_FSYS_TREE: {
            EXPECT_EQ_PTR(call->oDevice, vDevice);
            EXPECT_EQ_U((uintptr_t)call->oArg1, (uintptr_t)KURT0);
            break;
        }
        case KUKOS_FSYS_NONE:
        default: {
            EXPECT_TRUE(false);
            break;
        }
    }
}

// ============================================================================
// Module metadata
// ============================================================================

TEST(fsys_module_metadata) {

    local_setup();

    EXPECT_EQ_U(aFsys_Specifications.oIdModule,
                (((uint32_t)KID_FAM_STORAGE << 24U) | ((uint32_t)KNUM_FSYS << 8U) | (uint32_t)(uint8_t)'_'));
    EXPECT_EQ_U(aFsys_Specifications.oFlag, (1U << BSHOW));
    EXPECT_EQ_PTR(aFsys_Specifications.oExecution, nullptr);
    EXPECT_EQ_PTR(aFsys_Specifications.oInit,      nullptr);
}

// ============================================================================
// Dispatch
// ============================================================================

TEST(fsys_every_entry_point_reaches_its_own_stub) {

    for (uint32_t i = 0U; i < KNB_OPS; i++) {
        local_setup();

        EXPECT_EQ_I(local_call(vOps[i].oOp), KERR_FSYS_NOERR);
        EXPECT_EQ_U(g_fsysDouble.oNbCalls, 1U);
        EXPECT_EQ_U(g_fsysDouble.oLast.oOp, vOps[i].oOp);
        local_expectArguments(vOps[i].oOp, &g_fsysDouble.oLast);
    }
}

TEST(fsys_returns_the_stub_status_unchanged) {
    static  const   int32_t vRcs[] = { KERR_FSYS_NOFIL, KERR_FSYS_IOERR, KERR_FSYS_VOLBY, INT32_MIN, 1 };

    for (uint32_t i = 0U; i < KNB_OPS; i++) {
        for (uint32_t j = 0U; j < (sizeof(vRcs) / sizeof(vRcs[0])); j++) {
            local_setup();
            g_fsysDouble.oRc = vRcs[j];

            EXPECT_EQ_I(local_call(vOps[i].oOp), vRcs[j]);
        }
    }
}

// The manager adds nothing on the way through: no copy of the path, no length
// clamp. Whatever the stub writes through *size is what the caller sees, which
// is what makes the model's partial-transfer counts reach the application.

TEST(fsys_read_and_write_hand_the_size_pointer_through) {

    local_setup();
    (void)local_call(KUKOS_FSYS_READ);
    EXPECT_EQ_PTR(g_fsysDouble.oLast.oArg3, &vSize);
    EXPECT_EQ_U(vSize, sizeof(vBuffer));

    local_setup();
    (void)local_call(KUKOS_FSYS_WRITE);
    EXPECT_EQ_PTR(g_fsysDouble.oLast.oArg3, &vSize);
}

// ============================================================================
// The API mutex
// ============================================================================

TEST(fsys_every_stub_runs_under_the_api_mutex) {
    const   mutx_t      *mutex;
            uint32_t    nbFound;

    for (uint32_t i = 0U; i < KNB_OPS; i++) {
        local_setup();
        (void)local_call(vOps[i].oOp);

        mutex = local_apiMutex(&nbFound);
        EXPECT_NE_PTR(mutex, nullptr);
        EXPECT_EQ_PTR(g_fsysDouble.oLast.oMutex, mutex);
        EXPECT_TRUE(g_fsysDouble.oLast.oMutexHeld);
        EXPECT_EQ_I(g_fsysDouble.oLast.oMutexCounter, -1);
    }
}

TEST(fsys_releases_the_mutex_on_success_and_on_error) {
    static  const   int32_t vRcs[] = { KERR_FSYS_NOERR, KERR_FSYS_GEERR };
    const   mutx_t      *mutex;
            uint32_t    nbFound;

    for (uint32_t j = 0U; j < (sizeof(vRcs) / sizeof(vRcs[0])); j++) {
        for (uint32_t i = 0U; i < KNB_OPS; i++) {
            local_setup();
            g_fsysDouble.oRc = vRcs[j];
            (void)local_call(vOps[i].oOp);

            mutex = local_apiMutex(&nbFound);
            EXPECT_NE_PTR(mutex, nullptr);
            if (mutex != nullptr) {
                EXPECT_EQ_I(mutex->oCounter, 0);
                EXPECT_EQ_PTR(mutex->oOwner, nullptr);
                EXPECT_EQ_U(mutex->oList.oNbElements, 0U);
            }
        }
    }
}

TEST(fsys_creates_the_api_mutex_once) {
            uint32_t    nbFound;
            uint16_t    nbBefore;

    local_setup();
    (void)local_call(KUKOS_FSYS_MOUNT);
    nbBefore = vKern_nbMutx[0];

    for (uint32_t i = 0U; i < KNB_OPS; i++) {
        (void)local_call(vOps[i].oOp);
    }

    (void)local_apiMutex(&nbFound);
    EXPECT_EQ_U(nbFound, 1U);
    EXPECT_EQ_U(vKern_nbMutx[0], nbBefore);
}

// ============================================================================
// Execution context
// ============================================================================

// The model formats, mounts and transfers sectors: it must run with interrupts
// enabled. local_init() masks them only around the one-time creation.

TEST(fsys_every_stub_runs_privileged_with_interrupts_enabled) {

    for (uint32_t i = 0U; i < KNB_OPS; i++) {
        local_setup();
        (void)local_call(vOps[i].oOp);

        EXPECT_EQ_I(g_fsysDouble.oLast.oPrivilegeOpen, KPRIV_OPEN);
        EXPECT_EQ_U(g_fsysDouble.oLast.oIntDepth, 0U);
    }
}

TEST(fsys_privilege_and_interrupts_balance_on_every_path) {
    static  const   int32_t vRcs[] = { KERR_FSYS_NOERR, KERR_FSYS_NOOPE };

    for (uint32_t j = 0U; j < (sizeof(vRcs) / sizeof(vRcs[0])); j++) {
        for (uint32_t i = 0U; i < KNB_OPS; i++) {
            local_setup();
            g_fsysDouble.oRc = vRcs[j];
            (void)local_call(vOps[i].oOp);

            EXPECT_TRUE(local_privilegeNested());
            EXPECT_TRUE(ukos_fake_interruptsBalanced());
            EXPECT_EQ_U(g_kernenv.oDepth, 0U);
        }
    }
}

// ============================================================================
// A failed initialisation is a panic
// ============================================================================

// local_init() ends in exit(EXIT_OS_PANIC) when the mutex cannot be created.
// That arm runs only once per process - the "already initialised" flag is a
// static - so it is driven in a child: this binary again, with --only the
// helper below and an environment variable that arms it. The helper fills the
// mutex table, calls fsys_mount(), and reports from an atexit() handler what
// was logged on the way out.

static  void    local_reportLog(void) {

    (void)printf("LOG %u %s\n", (unsigned)g_kernenv.oLastLogCategory,
                 (g_kernenv.oLastLogMessage != nullptr) ? g_kernenv.oLastLogMessage : "-");
    (void)fflush(stdout);
}

TEST(fsys_panic_child) {
    mutx_t      *mutex;

    if (getenv(KPANIC_CHILD_ENV) == nullptr) {
        return;                                         // inert outside the child
    }

    local_setup();
    while (kern_createMutex(nullptr, &mutex) == KERR_KERN_NOERR) {
    }

    (void)atexit(local_reportLog);
    (void)fsys_mount(vDevice);
    _exit(99);                                          // the panic did not happen
}

TEST(fsys_mutex_creation_failure_panics) {
            char                path[4096];
            uint32_t            size = (uint32_t)sizeof(path);
            int                 fds[2];
            int                 status = 0;
            pid_t               pid;
            char                output[256] = { 0 };
            ssize_t             n;
            char                *const argv[] = { path, (char *)"--only", (char *)"fsys_panic_child", nullptr };
            posix_spawn_file_actions_t  actions;

    local_setup();

    EXPECT_EQ_I(_NSGetExecutablePath(&path[0], &size), 0);
    EXPECT_EQ_I(pipe(fds), 0);
    EXPECT_EQ_I(setenv(KPANIC_CHILD_ENV, "1", 1), 0);

    (void)posix_spawn_file_actions_init(&actions);
    (void)posix_spawn_file_actions_adddup2(&actions, fds[1], STDOUT_FILENO);
    (void)posix_spawn_file_actions_addclose(&actions, fds[0]);

    EXPECT_EQ_I(posix_spawn(&pid, &path[0], &actions, nullptr, argv, environ), 0);

    (void)posix_spawn_file_actions_destroy(&actions);
    (void)unsetenv(KPANIC_CHILD_ENV);
    (void)close(fds[1]);

    size_t  len = 0U;

    while ((n = read(fds[0], &output[len], sizeof(output) - 1U - len)) > 0) {
        len += (size_t)n;
    }
    (void)close(fds[0]);
    EXPECT_TRUE(len > 0U);
    EXPECT_EQ_I(waitpid(pid, &status, 0), pid);

    EXPECT_TRUE(WIFEXITED(status));
    EXPECT_EQ_I(WEXITSTATUS(status), EXIT_OS_PANIC);

    char    expected[64];

    (void)snprintf(expected, sizeof(expected), "LOG %u fsys: create mutx\n", (unsigned)KFATAL_MANAGER);
    EXPECT_TRUE(strstr(&output[0], expected) != nullptr);
}

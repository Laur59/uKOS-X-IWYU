/*
 * SPDX-License-Identifier: MIT
 * SPDX-FileCopyrightText: 2025-2027 Edo. Franzi
 *
 * Goal:    mlpn manager.
 */

#include "mlpn.h"

#include <float.h>
#include <math.h>
#include <stdint.h>

#if __has_include(<sys/cdefs.h>)
#include <sys/cdefs.h>   // for __restrict (a compiler builtin; header absent under LLVM libc)
#endif

#include "macros.h"
#include "modules.h"
#include "os_errors.h"
#include "types.h"

// __ARM_FEATURE_MVE Bit 0 indicates whether Helium integer instructions are available
// __ARM_FEATURE_MVE Bit 1 indicates whether Helium floating-point instructions are available
//
// 0 indicates that Helium is not available
// 1 indicates that only the Helium integer intrinsics are available
// 3 indicates that both the Helium integer and floating-point intrinsics are available

#if (defined(__ARM_FEATURE_MVE) && (__ARM_FEATURE_MVE >= 3))
#include <arm_mve.h>
#endif

#ifdef __clang__
#define NEURAL_OPTIMIZE

#else
#define NEURAL_OPTIMIZE     [[gnu::optimize("O3,inline,aggressive-loop-optimizations,unroll-loops")]]
#endif

#ifdef CONFIG_MAN_MLPN_S

// uKOS-X specific (see the module.h)
// ==================================

// ----------------------------------I------------I-----------------------------------------I--------------I

STRG_LOC_CONST(aStrApplication[]) = "mlpn         Mlpn manager.                             (c) EFr-2027";
STRG_LOC_CONST(aStrHelp[])        = "mlpn manager\n"
                                    "============\n\n"

                                    "This manager ...\n\n"

                                    "Module built on "__DATE__"  "__TIME__" (c) EFr-2027\n\n";

MODULE(
    // Module name (the first letter has to be upper case)
    Mlpn,
    // Family (defined in the module.h)
    KID_FAM_NEURALS,
    // Module identifier (defined in the module.h)
    KNUM_MLPN,
    // Address of the initialisation code (early pre-init)
    nullptr,
    // Address of the code (prgm for tools, aStart for applications, nullptr for libraries)
    nullptr,
    // Address of the clean code (clean the module)
    nullptr,
    // Revision string (major . minor)
    " 1.0",
    // Flags (BSHOW = visible with "man", BEXE_CONSOLE = executable, BCONFIDENTIAL = hidden)
    (1U<<BSHOW),
    // Execution cores
    0
);

// Library specific
// ================

#define KMLPN_BIAS  1.0F            // bias

// Prototypes

static  void    local_init(void);
static  void    local_initialiseLayer(mlpnLayer_t *layer);
static  bool    local_isLayerValid(const mlpnLayer_t *layer);
static  void    local_computeLayer(mlpnLayer_t *layer);
static  void    local_nonLinear_tan0(const float32_t *w_f, const float32_t *x_f, float32_t *a_f, float32_t *y_f, uint32_t nbInput, uint32_t nbOutput);
static  void    local_nonLinear_tan1(const float32_t *w_f, const float32_t *x_f, float32_t *a_f, float32_t *y_f, uint32_t nbInput, uint32_t nbOutput);
static  void    local_nonLinear_tan2(const float32_t *w_f, const float32_t *x_f, float32_t *a_f, float32_t *y_f, uint32_t nbInput, uint32_t nbOutput);
static  void    local_nonLinear_tan3(const float32_t *w_f, const float32_t *x_f, float32_t *a_f, float32_t *y_f, uint32_t nbInput, uint32_t nbOutput);
static  void    local_nonLinear_relu(const float32_t *w_f, const float32_t *x_f, float32_t *a_f, float32_t *y_f, uint32_t nbInput, uint32_t nbOutput);
static  void    local_nonLinear_line(const float32_t *w_f, const float32_t *x_f, float32_t *a_f, float32_t *y_f, uint32_t nbInput, uint32_t nbOutput);
static  void    local_nonLinear_smax(const float32_t *w_f, const float32_t *x_f, float32_t *a_f, float32_t *y_f, uint32_t nbInput, uint32_t nbOutput);

/*
 * \brief Configure the mlpn manager
 *
 * Call example in C:
 *
 * \code{.c}
 * // Layer 1: 3 inputs + the bias, 5 neurons
 *
 * #define    KMLPN_L1_NB_IN     (3 + 1)                  // 3 inputs + the bias
 * #define    KMLPN_L1_NB_OUT    5                        // 5 outputs
 *
 * static                  float32_t          vInput_L1[KMLPN_L1_NB_IN];
 * static                  float32_t          vActivation_L1[KMLPN_L1_NB_OUT];
 * static                  float32_t          vOutput_L1[KMLPN_L1_NB_OUT + 1];
 * static     const        float32_t          vWeight_L1[KMLPN_L1_NB_OUT][KMLPN_L1_NB_IN] = {
 *                                                { -0.7654f,  1.3442f,  4.6543f,  3.1234f },
 *                                                {  0.2654f, -5.3442f,  1.6543f,  8.1234f },
 *                                                {  0.3654f,  6.3442f, -2.6543f,  7.1234f },
 *                                                {  0.4654f, -7.3442f,  6.6543f,  3.1234f },
 *                                                {  0.5654f, -6.3442f,  4.6543f,  1.1234f }
 *                                            };
 *
 * // A layer is not const: mlpnNetwork_t holds non-const mlpnLayer_t pointers.
 * // mlpn_configure writes the bias (the last entry) of each input vector
 *
 * static                  mlpnLayer_t        aLayer_L1 = {
 *                                                KMLPN_TAN0,
 *                                                KMLPN_L1_NB_IN,
 *                                                KMLPN_L1_NB_OUT,
 *                                                &vInput_L1[0],
 *                                                &vActivation_L1[0],
 *                                                &vOutput_L1[0],
 *                                                &vWeight_L1[0][0]
 *                                            };
 *
 * // Layer 2: the 5 outputs of layer 1 + the bias, 2 neurons
 *
 * #define    KMLPN_L2_NB_IN     (KMLPN_L1_NB_OUT + 1)    // 5 inputs + the bias
 * #define    KMLPN_L2_NB_OUT    2                        // 2 outputs
 *
 * static                  float32_t          vActivation_L2[KMLPN_L2_NB_OUT];
 * static                  float32_t          vOutput_L2[KMLPN_L2_NB_OUT + 1];
 * static     const        float32_t          vWeight_L2[KMLPN_L2_NB_OUT][KMLPN_L2_NB_IN] = {
 *                                                { -0.3654f, 6.3442f },
 *                                                { 0.4654f,  7.3432f },
 *                                                { 0.3654f,  9.3482f },
 *                                                { 0.4654f,  8.3442f },
 *                                                { 0.5684f,  3.3472f },
 *                                                { 0.0654f,  2.3442f }
 *                                            };
 *
 * static     const        mlpnLayer_t        aLayer_L2 = {
 *                                                KMLPN_TAN0,
 *                                                KMLPN_L2_NB_IN,
 *                                                KMLPN_L2_NB_OUT,
 *                                                &vOutput_L1[0],
 *                                                &vActivation_L2[0],
 *                                                &vOutput_L2[0],
 *                                                &vWeight_L2[0][0]
 *                                            };
 *
 * // The full network
 *
 * #define    KMLPN_NB_LAYERS    2                        // 2 layers
 *
 * static     const        mlpnNetwork_t      aNetwork = {
 *                                                KMLPN_NB_LAYERS,
 *                                                &aLayer_L1,
 *                                                &aLayer_L2,
 *                                                nullptr,
 *                                                nullptr,
 *                                                nullptr
 *                                            };
 *
 *    status = mlpn_configure(&aNetwork);
 * \endcode
 *
 * \param[in]   *network        Ptr on the network description
 * \return      KERR_MLPN_NOERR OK
 * \return      KERR_MLPN_GEERR General error (a layer count outside 1..5, a null layer)
 * \return      KERR_MLPN_CNERR Configuration error (an unknown non-linear function, no input or
 *                              no output, a null vector or weight matrix); nothing is written
 *
 */
int32_t mlpn_configure(const mlpnNetwork_t *network) {
    mlpnLayer_t     *layers[5];
    uint32_t        i;

    local_init();

    layers[0] = network->oLayer_L1;
    layers[1] = network->oLayer_L2;
    layers[2] = network->oLayer_L3;
    layers[3] = network->oLayer_L4;
    layers[4] = network->oLayer_L5;

    if ((network->oNBLayer < 1U) || (network->oNBLayer > 5U)) {
        return KERR_MLPN_GEERR;
    }

// Every layer is checked before any is initialised, so a refused network is
// left untouched. The contents were never checked: an oNBInput of 0 made
// local_initialiseLayer() write oInput[0xFFFFFFFF], and a null vector or weight
// pointer was only found by mlpn_compute() dereferencing it

    for (i = 0U; i < network->oNBLayer; i++) {
        if (layers[i] == nullptr) {
            return KERR_MLPN_GEERR;
        }

    }
    for (i = 0U; i < network->oNBLayer; i++) {
        if (!local_isLayerValid(layers[i])) {
            return KERR_MLPN_CNERR;
        }

    }
    for (i = 0U; i < network->oNBLayer; i++) {
        local_initialiseLayer(layers[i]);
    }
    return KERR_MLPN_NOERR;
}

/*
 * \brief Compute the network
 *
 * Call example in C:
 *
 * \code{.c}
 * // Compute the network
 *
 *    vInput_L1[0] = accelerationX;
 *    vInput_L1[1] = accelerationY;
 *    vInput_L1[2] = accelerationZ;
 *
 *    status = mlpn_compute(&aNetwork);
 *
 *    (void)dprintf(KSYST, "Activation %.3f %.3f, Output %.3f %.3f\n", (double)vActivation_L2[0],
 *                                                                      (double)vActivation_L2[1],
 *                                                                      (double)vOutput_L2[0],
 *                                                                      (double)vOutput_L2[1]);
 * \endcode
 *
 * \param[in]   *network        Ptr on the network description
 * \return      KERR_MLPN_NOERR OK
 * \return      KERR_MLPN_GEERR General error
 *
 */
int32_t mlpn_compute(const mlpnNetwork_t *network) {

    local_init();

// Compute all the layers

    switch (network->oNBLayer) {
        case 1U: {
            if (network->oLayer_L1 == nullptr) { return KERR_MLPN_GEERR; }
            local_computeLayer(network->oLayer_L1);
            break;
        }
        case 2U: {
            if (network->oLayer_L1 == nullptr) { return KERR_MLPN_GEERR; }
            if (network->oLayer_L2 == nullptr) { return KERR_MLPN_GEERR; }
            local_computeLayer(network->oLayer_L1);
            local_computeLayer(network->oLayer_L2);
            break;
        }
        case 3U: {
            if (network->oLayer_L1 == nullptr) { return KERR_MLPN_GEERR; }
            if (network->oLayer_L2 == nullptr) { return KERR_MLPN_GEERR; }
            if (network->oLayer_L3 == nullptr) { return KERR_MLPN_GEERR; }
            local_computeLayer(network->oLayer_L1);
            local_computeLayer(network->oLayer_L2);
            local_computeLayer(network->oLayer_L3);
            break;
        }
        case 4U: {
            if (network->oLayer_L1 == nullptr) { return KERR_MLPN_GEERR; }
            if (network->oLayer_L2 == nullptr) { return KERR_MLPN_GEERR; }
            if (network->oLayer_L3 == nullptr) { return KERR_MLPN_GEERR; }
            if (network->oLayer_L4 == nullptr) { return KERR_MLPN_GEERR; }
            local_computeLayer(network->oLayer_L1);
            local_computeLayer(network->oLayer_L2);
            local_computeLayer(network->oLayer_L3);
            local_computeLayer(network->oLayer_L4);
            break;
        }
        case 5U: {
            if (network->oLayer_L1 == nullptr) { return KERR_MLPN_GEERR; }
            if (network->oLayer_L2 == nullptr) { return KERR_MLPN_GEERR; }
            if (network->oLayer_L3 == nullptr) { return KERR_MLPN_GEERR; }
            if (network->oLayer_L4 == nullptr) { return KERR_MLPN_GEERR; }
            if (network->oLayer_L5 == nullptr) { return KERR_MLPN_GEERR; }
            local_computeLayer(network->oLayer_L1);
            local_computeLayer(network->oLayer_L2);
            local_computeLayer(network->oLayer_L3);
            local_computeLayer(network->oLayer_L4);
            local_computeLayer(network->oLayer_L5);
            break;
        }
        default: { return KERR_MLPN_GEERR; }
    }
    return KERR_MLPN_NOERR;
}

// Local routines
// ==============

/*
 * \brief local_init
 *
 * - This function initialises the manager and
 *   has to be called at least once
 *
 */
static  void    local_init(void) {

}

/*
 * \brief local_isLayerValid
 *
 * - A layer mlpn_configure() can initialise and mlpn_compute() can run: a known
 *   non-linear function, at least one input (the bias) and one output, and all
 *   four vectors present
 *
 */
static  bool    local_isLayerValid(const mlpnLayer_t *layer) {

    if (layer->oNonLinear > (uint32_t)KMLPN_SMAX)                   { return false; }
    if ((layer->oNBInput == 0U) || (layer->oNBOutput == 0U))        { return false; }
    if ((layer->oInput  == nullptr) || (layer->oActivation == nullptr)) { return false; }
    if ((layer->oOutput == nullptr) || (layer->oWeight     == nullptr)) { return false; }
    return true;
}

/*
 * \brief local_initialiseLayer
 *
 * - This function initialise a full NN layer
 *
 */
static  void    local_initialiseLayer(mlpnLayer_t *layer) {

    layer->oInput[layer->oNBInput - 1U] = KMLPN_BIAS;
}

/*
 * \brief local_computeLayer
 *
 * - This function compute a full NN layer
 *   !!! The layer computing is limited to :
 *       16536 number of inputs
 *       16536 number of outputs
 *
 *   y = f(W . x)
 *
 */

// Dot product: Helium FP (MVE) if available (with unroll x2 (8 floats per iteration))

#if (defined(__ARM_FEATURE_MVE) && (__ARM_FEATURE_MVE >= 3))
[[gnu::always_inline]]
static  inline  float32_t   local_hadd_f32x4(float32x4_t v_f) {
    float32_t   tmp_f[4];

    vstrwq_f32(tmp_f, v_f);
    return (tmp_f[0] + tmp_f[1] + tmp_f[2] + tmp_f[3]);
}
#endif

[[gnu::always_inline]]
static  inline  float32_t   local_dot_f32(const float32_t * __restrict w_f, const float32_t * __restrict x_f, uint16_t n) {

    #if (defined(__ARM_FEATURE_MVE) && (__ARM_FEATURE_MVE >= 3))
    float32x4_t     acc0_f = vdupq_n_f32(0.0F);
    float32x4_t     acc1_f = vdupq_n_f32(0.0F);
    uint16_t        i = 0U, rem;

    w_f = (const float32_t *)__builtin_assume_aligned(w_f, 16);
    x_f = (const float32_t *)__builtin_assume_aligned(x_f, 16);

// 8 floats per iteration

    for (i = 0U; (uint16_t)(i + 8U) <= n; i = (uint16_t)(i + 8U)) {
        float32x4_t     w0 = vldrwq_f32(&w_f[i + 0U]);
        float32x4_t     x0 = vldrwq_f32(&x_f[i + 0U]);
        acc0_f = vfmaq_f32(acc0_f, w0, x0);

        float32x4_t     w1 = vldrwq_f32(&w_f[i + 4U]);
        float32x4_t     x1 = vldrwq_f32(&x_f[i + 4U]);
        acc1_f = vfmaq_f32(acc1_f, w1, x1);
    }

// Remaining: 0..7 floats, managed in 2 predictive blocs of 4

    rem = (uint16_t)(n - i);
    if (rem != 0U) {

// bloc 0..3

        mve_pred16_t    p0 = vctp32q((uint32_t)rem);
        float32x4_t     wR0 = vldrwq_z_f32(&w_f[i], p0);
        float32x4_t     xR0 = vldrwq_z_f32(&x_f[i], p0);

        acc0_f = vfmaq_m_f32(acc0_f, wR0, xR0, p0);

// bloc 4..7 (if rem > 4)

        if (rem > 4U) {
            mve_pred16_t    p1 = vctp32q((uint32_t)(rem - 4U));
            float32x4_t     wR1 = vldrwq_z_f32(&w_f[i + 4U], p1);
            float32x4_t     xR1 = vldrwq_z_f32(&x_f[i + 4U], p1);

            acc1_f = vfmaq_m_f32(acc1_f, wR1, xR1, p1);
        }
    }

// Reduction

    return local_hadd_f32x4(vaddq_f32(acc0_f, acc1_f));

    #else
    float32_t   p = 0.0F;
    uint16_t    i;

    for (i = 0U; i < n; i++) {
        p += w_f[i] * x_f[i];
    }
    return p;
    #endif

}

static  void    local_computeLayer(mlpnLayer_t *layer) {

    switch (layer->oNonLinear) {
        default:
        case KMLPN_TAN0: { local_nonLinear_tan0(&layer->oWeight[0], &layer->oInput[0], &layer->oActivation[0], &layer->oOutput[0], layer->oNBInput, layer->oNBOutput); break; }
        case KMLPN_TAN1: { local_nonLinear_tan1(&layer->oWeight[0], &layer->oInput[0], &layer->oActivation[0], &layer->oOutput[0], layer->oNBInput, layer->oNBOutput); break; }
        case KMLPN_TAN2: { local_nonLinear_tan2(&layer->oWeight[0], &layer->oInput[0], &layer->oActivation[0], &layer->oOutput[0], layer->oNBInput, layer->oNBOutput); break; }
        case KMLPN_TAN3: { local_nonLinear_tan3(&layer->oWeight[0], &layer->oInput[0], &layer->oActivation[0], &layer->oOutput[0], layer->oNBInput, layer->oNBOutput); break; }
        case KMLPN_RELU: { local_nonLinear_relu(&layer->oWeight[0], &layer->oInput[0], &layer->oActivation[0], &layer->oOutput[0], layer->oNBInput, layer->oNBOutput); break; }
        case KMLPN_LINE: { local_nonLinear_line(&layer->oWeight[0], &layer->oInput[0], &layer->oActivation[0], &layer->oOutput[0], layer->oNBInput, layer->oNBOutput); break; }
        case KMLPN_SMAX: { local_nonLinear_smax(&layer->oWeight[0], &layer->oInput[0], &layer->oActivation[0], &layer->oOutput[0], layer->oNBInput, layer->oNBOutput); break; }
    }
}

/*
 * \brief local_nonLinear_tan0
 *
 * - This is the libm tanh function
 *
 */
NEURAL_OPTIMIZE
static  void    local_nonLinear_tan0(const float32_t *w_f, const float32_t *x_f, float32_t *a_f, float32_t *y_f, uint32_t nbInput, uint32_t nbOutput) {
    uint32_t    j;

// For one neuron compute the activation
// Activation = Matrix - vector multiplication (Wi . xi)
// Output = non-linear f(Activation)

    for (j = 0U; j < nbOutput; j++) {
        a_f[j] = local_dot_f32(w_f, x_f, (uint16_t)nbInput);
        y_f[j] = tanhf(a_f[j]);

// Next neuron, next weight set

        w_f = &w_f[nbInput];
    }
}

/*
 * \brief local_nonLinear_tan1
 *
 * - This is a fast approximation of the tanh function
 *
 *   The approximation is based on the Lambert's continued factions
 *
 *                        x
 *   tanh(x) ~= ------------------------
 *                          x^2
 *              1 + --------------------
 *                            x^2
 *                  3 + ----------------
 *                              x^2
 *                      5 + ------------
 *                                x^2
 *                          7 + --------
 *                          ............
 *
 *   If we consider only 7 division, we can rewrite in this way
 *
 *           x^7 + 378 x^5 + 17325 x^3 + 135135 x        a
 *   tanh ~= --------------------------------------   = ---
 *           28 x^6 + 3150 x 4 + 62370 x^2 + 135135      b
 *
 *      a  = (((x^2 + 378) x^2 + 17325) x^2 + 135135) x
 *      b  = ((28 x^2 + 3150) x^2 + 62370) x^2 + 135135
 *
 */
[[gnu::always_inline]]
static  inline  float32_t   local_tan1(float32_t p) {
    float32_t   s, a_f, b;

    if (p < -3.0F) { return (-1.0F); }
    if (p > +3.0F) { return (+1.0F); }
    s = p * p;
    a_f = (((((s + 378.0F) * s) + 17325.0F) * s) + 135135.0F) * p;
    b = (((((28.0F * s) + 3150.0F) * s) + 62370.0F) * s) + 135135.0F;
    return (a_f / b);
}

NEURAL_OPTIMIZE
static void local_nonLinear_tan1(const float32_t *w_f, const float32_t *x_f, float32_t *a_f, float32_t *y_f, uint32_t nbInput, uint32_t nbOutput) {
    uint32_t    j;

// For one neuron compute the activation
// Activation = Matrix - vector multiplication (Wi . xi)
// Output = non-linear f(Activation)

    for (j = 0U; j < nbOutput; j++) {
        a_f[j] = local_dot_f32(w_f, x_f, (uint16_t)nbInput);
        y_f[j] = local_tan1(a_f[j]);

// Next neuron, next weight set

        w_f = &w_f[nbInput];
    }
}

/*
 * \brief local_nonLinear_tan2
 *
 * - This is a fast rational approximation of the tanh function
 *
 *   tanh(p) = -1, if p <= -3
 *   tanh(p) = +1, if p >= +3
 *   tanh(p) = p (27 + p^2) / (27 + 9 p^2), otherwise
 *
 */
[[gnu::always_inline]]
static  inline  float32_t   local_tan2(float32_t p) {
    float32_t   p2, num, den;

    if (p <= -3.0F) { return (-1.0F); }
    if (p >= +3.0F) { return (+1.0F); }

    p2 = p * p;
    num = p * (27.0F + p2);
    den = 27.0F + (9.0F * p2);
    return (num / den);
}

NEURAL_OPTIMIZE
static  void    local_nonLinear_tan2(const float32_t *w_f, const float32_t *x_f, float32_t *a_f, float32_t *y_f, uint32_t nbInput, uint32_t nbOutput) {
    uint32_t    j;

// For one neuron compute the activation
// Activation = Matrix - vector multiplication (Wi . xi)
// Output = non-linear f(Activation)

    for (j = 0U; j < nbOutput; j++) {
        a_f[j] = local_dot_f32(w_f, x_f, (uint16_t)nbInput);
        y_f[j] = local_tan2(a_f[j]);

// Next neuron, next weight set

        w_f = &w_f[nbInput];
    }
}

/*
 * \brief local_nonLinear_tan3
 *
 * - This is a very fast linear approximation of the tanh function
 *
 *   tanh(p) = -1, if p <= -1
 *   tanh(p) = +1, if p >= +1
 *   tanh(p) =  p, if (p > -1) && (p < +1)
 *
 */
[[gnu::always_inline]]
static  inline  float32_t   local_tan3(float32_t p) {

    if (p <= -1.0F) { return (-1.0F); }
    if (p >= +1.0F) { return (+1.0F); }
    return p;
}

NEURAL_OPTIMIZE
static  void    local_nonLinear_tan3(const float32_t *w_f, const float32_t *x_f, float32_t *a_f, float32_t *y_f, uint32_t nbInput, uint32_t nbOutput) {
    uint32_t    j;

// For one neuron compute the activation
// Activation = Matrix - vector multiplication (Wi . xi)
// Output = non-linear f(Activation)

    for (j = 0U; j < nbOutput; j++) {
        a_f[j] = local_dot_f32(w_f, x_f, (uint16_t)nbInput);
        y_f[j] = local_tan3(a_f[j]);

// Next neuron, next weight set

        w_f = &w_f[nbInput];
    }
}

/*
 * \brief local_nonLinear_relu
 *
 * - This is a very fast relu function
 *
 *   relu(p) = 0, if p <= 0
 *   relu(p) = p, if p > 0
 *
 */
[[gnu::always_inline]]
static  inline  float32_t   local_relu(float32_t p) {

    if (p <= 0.0F) { return 0.0F; }
    return p;
}

NEURAL_OPTIMIZE
static  void    local_nonLinear_relu(const float32_t *w_f, const float32_t *x_f, float32_t *a_f, float32_t *y_f, uint32_t nbInput, uint32_t nbOutput) {
    uint32_t    j;

// For one neuron compute the activation
// Activation = Matrix - vector multiplication (Wi . xi)
// Output = non-linear f(Activation)

    for (j = 0U; j < nbOutput; j++) {
        a_f[j] = local_dot_f32(w_f, x_f, (uint16_t)nbInput);
        y_f[j] = local_relu(a_f[j]);

// Next neuron, next weight set

        w_f = &w_f[nbInput];
    }
}

/*
 * \brief local_nonLinear_line
 *
 * - This is a very fast linear function
 *
 *   line(p) = p
 *
 */
NEURAL_OPTIMIZE
static  void    local_nonLinear_line(const float32_t *w_f, const float32_t *x_f, float32_t *a_f, float32_t *y_f, uint32_t nbInput, uint32_t nbOutput) {
    uint32_t    j;

// For one neuron compute the activation
// Activation = Matrix - vector multiplication (Wi . xi)
// Output = non-linear f(Activation)

    for (j = 0U; j < nbOutput; j++) {
        a_f[j] = local_dot_f32(w_f, x_f, (uint16_t)nbInput);
        y_f[j] = a_f[j];

// Next neuron, next weight set

        w_f = &w_f[nbInput];
    }
}

/*
 * \brief local_nonLinear_smax
 *
 * - This is a very fast softmax function
 *
 *               e^(pj-max(p))
 *   smax(p) = ----------------
 *             Sum(e^(pj-max(pj)))
 *
 *   e^x can be replaced by 2^(x.(log2(e)))
 *
 *   an IEEE-754 (32 bits) number is represented by:
 *
 *   [ sign | exponent (8 bits) | mantissa (23 bits) ]
 *   float ~ 2^exponent x (1 + mantissa)
 *
 *   So, exponent = x.log2(e)
 *   Now we need to scale log2(e) @ the bit 23-position.
 *   First constant: log2(e).2^23 = 12102203
 *
 *   The exponent bias: 127.2^23 = 1064866805
 *
 */
[[gnu::always_inline]]
static  inline  float32_t   local_exp(float32_t p) {
    union { float f; int32_t i; } u;

    u.i = (int32_t)(12102203.0F * p) + 1064866805;
    return u.f;
}

NEURAL_OPTIMIZE
static  void    local_nonLinear_smax(const float32_t *w_f, const float32_t *x_f, float32_t *a_f, float32_t *y_f, uint32_t nbInput, uint32_t nbOutput) {
    uint32_t    j;
    float32_t   max = -FLT_MAX, sum = 0.0F;

// First compute the activation vector and the max value

    for (j = 0U; j < nbOutput; j++) {
        a_f[j] = local_dot_f32(w_f, x_f, (uint16_t)nbInput);
        if (a_f[j] > max) { max = a_f[j]; }

// Next neuron, next weight set

        w_f = &w_f[nbInput];
    }

// Second compute the new activation vector e^(pj-max(p)) & the sum(e^(pj-max(pj)))

    for (j = 0U; j < nbOutput; j++) {
        a_f[j] = local_exp(a_f[j] - max);
        sum = sum + a_f[j];
    }

// Third normalise (give the probability)

    for (j = 0U; j < nbOutput; j++) {
        y_f[j] = a_f[j] / sum;
    }
}

#endif

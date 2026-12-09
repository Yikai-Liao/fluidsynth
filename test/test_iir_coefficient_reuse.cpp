#include "test.h"
#include "fluid_iir_filter.h"
#include <algorithm>
#include <cfloat>
#include <cmath>

/* Compare smoothed coefficients with a fresh calculation at the final state. */
static void check_smoothing(fluid_iir_sincos_t *table, fluid_real_t cutoff_step,
                            fluid_real_t q_step)
{
    fluid_iir_filter_t filter = {};
    filter.type = FLUID_IIR_LOWPASS;
    filter.sincos_table = table;
    filter.last_fres = 6000.25;
    filter.last_q = 0.707;
    filter.fres_incr = cutoff_step;
    filter.fres_incr_count = cutoff_step != 0 ? FLUID_BUFSIZE : 0;
    filter.q_incr = q_step;
    filter.q_incr_count = q_step != 0 ? FLUID_BUFSIZE : 0;
    fluid_iir_filter_t bypass = {};
    fluid_real_t samples[FLUID_BUFSIZE] = {};
    fluid_iir_filter_apply(&filter, &bypass, samples, FLUID_BUFSIZE);

    fluid_iir_filter_t expected = filter;
    expected.fres = filter.last_fres;
    expected.filter_startup = 1;
    fluid_iir_filter_calc(&expected, FRES_MAX, 0);
    const IIR_COEFF_T actual[] = {filter.a1, filter.a2, filter.b02, filter.b1};
    const IIR_COEFF_T reference[] = {expected.a1, expected.a2, expected.b02, expected.b1};
    for(int i = 0; i < 4; ++i)
    {
        /* The IIR Release build permits floating-point reassociation. */
        TEST_ASSERT(std::abs(actual[i] - reference[i])
                    <= 8 * FLT_EPSILON * std::max(1.0f, std::abs(reference[i])));
    }
    TEST_ASSERT(filter.fres_incr_count == 0 && filter.q_incr_count == 0);
}

int main()
{
    fluid_iir_sincos_t table[SINCOS_TAB_SIZE];
    fluid_iir_filter_init_table(table, 44100);
    check_smoothing(table, 0.005, 0); // First step must initialize coefficients.
    check_smoothing(table, 0.04, 0); // Cutoff crosses table entries.
    check_smoothing(table, 2, 0); // Large steps bypass coefficient reuse.
    check_smoothing(table, 0, 0.01); // Q changes without a cutoff change.
    check_smoothing(table, 0.04, 0.01);

    /* Verify 4-sample steady-state block matches scalar TPT and RBJ biquad LTI response,
     * and high-Q single-block cutoff sweep stays bounded without transient spikes. */
    for(int hp = 0; hp < 2; ++hp)
    {
        fluid_iir_filter_t f_blk = {}, f_scl = {}, bypass = {};
        f_blk.type = hp ? FLUID_IIR_HIGHPASS : FLUID_IIR_LOWPASS;
        f_blk.sincos_table = table;
        f_blk.fres = 7200.0f;
        f_blk.last_q = 4.0f;
        f_blk.filter_startup = 1;
        f_blk.amp = 1.0f;
        f_blk.amp_incr = 0.002f;
        fluid_iir_filter_calc(&f_blk, 13000.0f, 0.0f);
        f_scl = f_blk;

        const signed idx = (7200 - FRES_MIN) / CENTS_STEP;
        const double sw = table[idx].sin, cw = table[idx].cos, q = 4.0;
        const double a0 = 1.0 + sw / (2.0 * q), gain = 1.0 / std::sqrt(q);
        const double b1_rbj = ((hp ? -(1.0 + cw) : (1.0 - cw)) / a0) * gain;
        const double b02_rbj = (hp ? -0.5 : 0.5) * b1_rbj;
        const double a1_rbj = (-2.0 * cw) / a0, a2_rbj = (1.0 - sw / (2.0 * q)) / a0;
        double h1 = 0.0, h2 = 0.0;

        fluid_real_t buf_b[FLUID_BUFSIZE], buf_s[FLUID_BUFSIZE];
        for(int i = 0; i < FLUID_BUFSIZE; ++i)
        {
            buf_b[i] = buf_s[i] = (i == 0) ? 1.0f : 0.25f * std::sin(0.3 * i);
        }
        fluid_iir_filter_apply(hp ? &bypass : &f_blk, hp ? &f_blk : &bypass, buf_b, FLUID_BUFSIZE);
        for(int i = 0; i < FLUID_BUFSIZE; ++i)
        {
            fluid_iir_filter_apply(hp ? &bypass : &f_scl, hp ? &f_scl : &bypass, &buf_s[i], 1);
            const double x = (i == 0) ? 1.0 : 0.25 * std::sin(0.3 * i);
            const double w = x - a1_rbj * h1 - a2_rbj * h2;
            const double y = (b02_rbj * (w + h2) + b1_rbj * h1) * (hp ? 1.0 : (1.0 + 0.002 * i));
            h2 = h1; h1 = w;
            TEST_ASSERT(std::abs(double(buf_b[i]) - double(buf_s[i])) < 2e-5);
            TEST_ASSERT(std::abs(double(buf_b[i]) - y) < 2e-5);
        }
    }
    {
        fluid_iir_filter_t sweep = {}, bypass = {};
        sweep.type = FLUID_IIR_LOWPASS;
        sweep.sincos_table = table;
        sweep.fres = 12500.0f;
        sweep.last_q = 32.0f;
        sweep.filter_startup = 1;
        sweep.amp = 1.0f;
        fluid_iir_filter_calc(&sweep, 13000.0f, 0.0f);
        fluid_iir_filter_calc(&sweep, 13000.0f, -9500.0f);
        TEST_ASSERT(sweep.fres_incr_count == FLUID_BUFSIZE);
        fluid_real_t buf[FLUID_BUFSIZE];
        for(int i = 0; i < FLUID_BUFSIZE; ++i) { buf[i] = (i & 1) ? 0.5f : -0.5f; }
        fluid_iir_filter_apply(&sweep, &bypass, buf, FLUID_BUFSIZE);
        for(int i = 0; i < FLUID_BUFSIZE; ++i) { TEST_ASSERT(std::abs(buf[i]) < 4.0f); }
    }
    return 0;
}

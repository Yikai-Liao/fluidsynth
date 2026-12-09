#include "test.h"
#include "rvoice/fluid_rev_dattorro.h"
#include <cmath>
#include <cstring>

static float read_tap_scalar(const fluid_reverb_delay_line<float> &delay, int tap)
{
    int index = delay.line_out + tap;
    if(index >= delay.size())
    {
        index -= delay.size();
    }
    return delay.line[index];
}

/* Scalar sample-by-sample Dattorro reference matching the block implementation. */
static void process_scalar_ref(fluid_revmodel_dattorro &rev, bool mix,
                               const fluid_real_t *in, fluid_real_t *left_out, fluid_real_t *right_out)
{
    const float trim = 0.6f;
    const float decay = static_cast<float>(rev.decay);
    for(int i = 0; i < FLUID_BUFSIZE; ++i)
    {
        float pre = rev.predelay.process(static_cast<float>(in[i]) * trim);
        float split = rev.predelay.damping.process(pre);
        for(int j = 0; j < 4; ++j)
        {
            split = rev.input_ap[j].process(split);
        }

        float left = split + decay * rev.tank_delay[3].get_last_output();
        left = rev.tank_ap[0].process(left);
        left = rev.tank_delay[0].process(left);
        left = rev.tank_ap[1].process(decay * rev.tank_delay[0].damping.process(left));
        rev.tank_delay[1].process(left);

        float right = split + decay * rev.tank_delay[1].get_last_output();
        right = rev.tank_ap[2].process(right);
        right = rev.tank_delay[2].process(right);
        right = rev.tank_ap[3].process(decay * rev.tank_delay[2].damping.process(right));
        rev.tank_delay[3].process(right);

        float out_left = read_tap_scalar(rev.tank_delay[2], rev.taps[0])
                         + read_tap_scalar(rev.tank_delay[2], rev.taps[1])
                         - read_tap_scalar(rev.tank_ap[3].delay, rev.taps[2])
                         + read_tap_scalar(rev.tank_delay[3], rev.taps[3])
                         - read_tap_scalar(rev.tank_delay[0], rev.taps[4])
                         - read_tap_scalar(rev.tank_ap[1].delay, rev.taps[5])
                         - read_tap_scalar(rev.tank_delay[1], rev.taps[6]);

        float out_right = read_tap_scalar(rev.tank_delay[0], rev.taps[7])
                          + read_tap_scalar(rev.tank_delay[0], rev.taps[8])
                          - read_tap_scalar(rev.tank_ap[1].delay, rev.taps[9])
                          + read_tap_scalar(rev.tank_delay[1], rev.taps[10])
                          - read_tap_scalar(rev.tank_delay[2], rev.taps[11])
                          - read_tap_scalar(rev.tank_ap[3].delay, rev.taps[12])
                          - read_tap_scalar(rev.tank_delay[3], rev.taps[13]);

        fluid_real_t mix_left = out_left * rev.wet1 + out_right * rev.wet2;
        fluid_real_t mix_right = out_right * rev.wet1 + out_left * rev.wet2;
        if(mix)
        {
            left_out[i] += mix_left;
            right_out[i] += mix_right;
        }
        else
        {
            left_out[i] = mix_left;
            right_out[i] = mix_right;
        }
    }
}

/* Verify bit-identical output against scalar recurrence across boundary rates and state changes. */
int main(void)
{
    const fluid_real_t sample_rates[] = {1.0, 1000.0, 8000.0, 17660.0, 17665.0, 44100.0, 192000.0};

    for(int s = 0; s < static_cast<int>(FLUID_N_ELEMENTS(sample_rates)); ++s)
    {
        fluid_revmodel_dattorro dut(sample_rates[s]);
        fluid_revmodel_dattorro ref(sample_rates[s]);
        dut.set(FLUID_REVMODEL_SET_ALL, 0.75, 0.35, 0.85, 0.9);
        ref.set(FLUID_REVMODEL_SET_ALL, 0.75, 0.35, 0.85, 0.9);

        fluid_real_t in[FLUID_BUFSIZE];
        fluid_real_t dut_l[FLUID_BUFSIZE], dut_r[FLUID_BUFSIZE];
        fluid_real_t ref_l[FLUID_BUFSIZE], ref_r[FLUID_BUFSIZE];

        for(int b = 0; b < 160; ++b)
        {
            if(b == 60)
            {
                dut.set(FLUID_REVMODEL_SET_ROOMSIZE | FLUID_REVMODEL_SET_DAMPING, 0.45, 0.7, 0.0, 0.0);
                ref.set(FLUID_REVMODEL_SET_ROOMSIZE | FLUID_REVMODEL_SET_DAMPING, 0.45, 0.7, 0.0, 0.0);
            }
            else if(b == 100)
            {
                dut.reset();
                ref.reset();
            }
            else if(b == 120)
            {
                dut.set(FLUID_REVMODEL_SET_WIDTH | FLUID_REVMODEL_SET_LEVEL, 0.0, 0.0, 0.25, 0.6);
                ref.set(FLUID_REVMODEL_SET_WIDTH | FLUID_REVMODEL_SET_LEVEL, 0.0, 0.0, 0.25, 0.6);
            }

            bool mix = ((b & 1) != 0);
            bool active = (b < 40) || (b >= 100 && b < 130);
            for(int i = 0; i < FLUID_BUFSIZE; ++i)
            {
                int idx = b * FLUID_BUFSIZE + i;
                in[i] = active ? static_cast<fluid_real_t>(0.4 * std::sin(idx * 0.17) - 0.2 * std::cos(idx * 0.31)) : 0;
                dut_l[i] = ref_l[i] = mix ? static_cast<fluid_real_t>(0.05 * (i - 32)) : static_cast<fluid_real_t>(1.0);
                dut_r[i] = ref_r[i] = mix ? static_cast<fluid_real_t>(-0.05 * (i - 32)) : static_cast<fluid_real_t>(-1.0);
            }

            if(mix)
            {
                dut.processmix(in, dut_l, dut_r);
            }
            else
            {
                dut.processreplace(in, dut_l, dut_r);
            }
            process_scalar_ref(ref, mix, in, ref_l, ref_r);

            TEST_ASSERT(std::memcmp(dut_l, ref_l, sizeof(dut_l)) == 0);
            TEST_ASSERT(std::memcmp(dut_r, ref_r, sizeof(dut_r)) == 0);
        }
    }
    return EXIT_SUCCESS;
}

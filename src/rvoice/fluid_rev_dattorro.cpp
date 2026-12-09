/******************************************************************************
 * FluidSynth - A Software Synthesizer
 *
 * Copyright (C) 2003  Peter Hanappe and others.
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public License
 * as published by the Free Software Foundation; either version 2.1 of
 * the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Lesser General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library; if not, see
 * <https://www.gnu.org/licenses/>.
 */

#include "fluid_rev_dattorro.h"
#include <algorithm>
#include <stdexcept>


// fluidsynth's convenience wet scale factor
constexpr float DATTORRO_SCALE_WET_WIDTH = 0.2f;
// === Reverbation default parameters, table 1 ===
// He trims all inputs by 0.6
constexpr float DATTORRO_TRIM = 0.6f;
// Decorrelates incoming signal
constexpr float DATTORRO_INPUT_DIFFUSION1 = 0.75f;
constexpr float DATTORRO_INPUT_DIFFUSION2 = 0.625f;
// Controls density of tail
constexpr float DATTORRO_DECAY_DIFFUSION1 = 0.7f;
// Decorrelates tank signals
constexpr float DATTORRO_DECAY_DIFFUSION2 = 0.5f;
// The length of the predelay doesn't seem to be specified in the paper?!
constexpr float DATTORRO_PREDELAY_S = 4.0f / 1000.0f;
 // base sample rate used by the Dattorro paper
constexpr double DATTORRO_SAMPLE_RATE = 29761.0 /*Hz*/;

// See delay times in seconds as shown in the flow chart of figure 1
constexpr double DATTORRO_DELAY_S[] =
{
    142 / DATTORRO_SAMPLE_RATE, 107 / DATTORRO_SAMPLE_RATE, // input diffusion 1
    379 / DATTORRO_SAMPLE_RATE, 277 / DATTORRO_SAMPLE_RATE, // input diffusion 2
    672 / DATTORRO_SAMPLE_RATE, // decay diffusion 1, left tank
    4453 / DATTORRO_SAMPLE_RATE, // delay between decay diffusions in left tank
    1800 / DATTORRO_SAMPLE_RATE, // decay diffusion 2, left tank
    3720 / DATTORRO_SAMPLE_RATE, // delay between left decay diffusion 2 to right diffusion 1
    908 / DATTORRO_SAMPLE_RATE, // decay diffusion 1, right tank
    4217 / DATTORRO_SAMPLE_RATE, // delay between decay diffusions in right tank
    2656 / DATTORRO_SAMPLE_RATE, // decay diffusion 2, right tank
    3163 / DATTORRO_SAMPLE_RATE // delay between right decay diffusion 2 to left diffusion 1
};

// Output tap positions in seconds as shown in table 2
constexpr float DATTORRO_TAP_S[] =
{
    // left taps
     266 / DATTORRO_SAMPLE_RATE,
    2974 / DATTORRO_SAMPLE_RATE,
    1913 / DATTORRO_SAMPLE_RATE,
    1996 / DATTORRO_SAMPLE_RATE,
    1990 / DATTORRO_SAMPLE_RATE,
     187 / DATTORRO_SAMPLE_RATE,
    1066 / DATTORRO_SAMPLE_RATE,

    // right taps
     353 / DATTORRO_SAMPLE_RATE,
    3627 / DATTORRO_SAMPLE_RATE,
    1228 / DATTORRO_SAMPLE_RATE,
    2673 / DATTORRO_SAMPLE_RATE,
    2111 / DATTORRO_SAMPLE_RATE,
     335 / DATTORRO_SAMPLE_RATE,
     121 / DATTORRO_SAMPLE_RATE
};

static int fluid_dattorro_seconds_to_samples(float seconds, fluid_real_t sample_rate)
{
    int length = static_cast<int>(seconds * sample_rate + 0.5f);
    return std::max(length, 1); // prevent zero length delay lines
}

/* Write samples[0..n) into a delay line, updating cursor and last_output. */
static inline void fluid_dattorro_write_delay(fluid_reverb_delay_line<float> &delay,
                                              const float *FLUID_RESTRICT samples, int n)
{
    const int size = delay.size();
    int pos = delay.line_out;
    float last = delay.get_last_output();
    for(int i = 0; i < n; )
    {
        const int chunk = std::min(n - i, size - pos);
        last = delay.line[pos + chunk - 1];
        std::copy_n(samples + i, chunk, delay.line.data() + pos);
        i += chunk;
        pos = (pos + chunk == size) ? 0 : pos + chunk;
    }
    delay.set_single_tap_position(pos);
    delay.set_last_output(last);
}

/* Process a contiguous block through a Schroeder allpass filter. */
static inline void fluid_dattorro_allpass_block(fluid_reverb_allpass<float> &ap,
                                                float *FLUID_RESTRICT samples, int n)
{
    const int size = ap.delay.size();
    const float fb = ap.get_feedback();
    int pos = ap.delay.line_out;
    for(int i = 0; i < n; )
    {
        const int chunk = std::min(n - i, size - pos);
        float *FLUID_RESTRICT buf = ap.delay.line.data() + pos;
        for(int j = 0; j < chunk; ++j)
        {
            const float delayed = buf[j];
            const float delay_in = samples[i + j] + delayed * fb;
            samples[i + j] = delayed - delay_in * fb;
            buf[j] = delay_in;
        }
        i += chunk;
        pos = (pos + chunk == size) ? 0 : pos + chunk;
    }
    ap.set_index(pos);
    ap.set_last_output(samples[n - 1]);
}

/* Accumulate a scaled contiguous span from a delay line into out[0..n). */
static inline void fluid_dattorro_add_delay(const fluid_reverb_delay_line<float> &delay,
                                            float scale, float *FLUID_RESTRICT out, int n)
{
    const int size = delay.size();
    int pos = delay.line_out;
    for(int i = 0; i < n; )
    {
        const int chunk = std::min(n - i, size - pos);
        const float *FLUID_RESTRICT buf = delay.line.data() + pos;
        for(int j = 0; j < chunk; ++j)
        {
            out[i + j] += scale * buf[j];
        }
        i += chunk;
        pos = (pos + chunk == size) ? 0 : pos + chunk;
    }
}

/* Sum 7 output taps for one channel over common contiguous spans. */
static inline void fluid_dattorro_sum_taps(const fluid_reverb_delay_line<float> *const *delays,
                                           const int *taps, float *FLUID_RESTRICT out, int n)
{
    for(int off = 0; off < n; )
    {
        const float *p[7];
        int chunk = n - off;
        for(int t = 0; t < 7; ++t)
        {
            const int size = delays[t]->size();
            int start = delays[t]->line_out + taps[t] + 1 - n + off;
            start = (start < 0) ? start + size : ((start >= size) ? start - size : start);
            p[t] = delays[t]->line.data() + start;
            chunk = std::min(chunk, size - start);
        }
        for(int i = 0; i < chunk; ++i)
        {
            out[off + i] = p[0][i] + p[1][i] - p[2][i] + p[3][i] - p[4][i] - p[5][i] - p[6][i];
        }
        off += chunk;
    }
}

fluid_revmodel_dattorro::fluid_revmodel_dattorro(fluid_real_t sample_rate)
    : roomsize(0.0f),
      damp(0.0f),
      level(0.0f),
      wet1(0.0f),
      wet2(0.0f),
      width(0.0f),
      bandwidth(0.9999f),
      decay(0.5f),
      cached_sample_rate(sample_rate)
{
    if(sample_rate <= 0.0f)
    {
        throw std::invalid_argument("Sample rate must be positive");
    }
    setup();
}

fluid_revmodel_dattorro::~fluid_revmodel_dattorro() = default;

void fluid_revmodel_dattorro::setup()
{
    predelay.set_buffer(fluid_dattorro_seconds_to_samples(DATTORRO_PREDELAY_S, cached_sample_rate));

    for(int i = 0; i < 4; ++i)
    {
        input_ap[i].set_buffer(fluid_dattorro_seconds_to_samples(DATTORRO_DELAY_S[i], cached_sample_rate));
    }
    input_ap[0].set_feedback(DATTORRO_INPUT_DIFFUSION1);
    input_ap[1].set_feedback(DATTORRO_INPUT_DIFFUSION1);
    input_ap[2].set_feedback(DATTORRO_INPUT_DIFFUSION2);
    input_ap[3].set_feedback(DATTORRO_INPUT_DIFFUSION2);

    for(int i = 0; i < 4; ++i)
    {
        tank_ap[i].set_buffer(fluid_dattorro_seconds_to_samples(DATTORRO_DELAY_S[4 + i * 2], cached_sample_rate));
        tank_delay[i].set_buffer(fluid_dattorro_seconds_to_samples(DATTORRO_DELAY_S[5 + i * 2], cached_sample_rate));
    }
    tank_ap[0].set_feedback(DATTORRO_DECAY_DIFFUSION1);
    tank_ap[1].set_feedback(DATTORRO_DECAY_DIFFUSION2);
    tank_ap[2].set_feedback(DATTORRO_DECAY_DIFFUSION1);
    tank_ap[3].set_feedback(DATTORRO_DECAY_DIFFUSION2);

    for(size_t i = 0; i < taps.size(); ++i)
    {
        taps[i] = fluid_dattorro_seconds_to_samples(DATTORRO_TAP_S[i], cached_sample_rate);
    }

    reset();
}

void fluid_revmodel_dattorro::update()
{
    fluid_real_t wet = level / (1.0f + width * DATTORRO_SCALE_WET_WIDTH);
    wet1 = wet * (width / 2.0f + 0.5f);
    wet2 = wet * ((1.0f - width) / 2.0f);
    decay = 0.2f + roomsize * 0.78f;
    /* Keep a1 = 1 - b0 so the one-pole filters maintain unity DC gain. */
    predelay.damping.set_ff_coeff(bandwidth);
    tank_delay[0].damping.set_fb_coeff(damp);
    tank_delay[2].damping.set_fb_coeff(damp);
}

void fluid_revmodel_dattorro::processmix(const fluid_real_t *in, fluid_real_t *left_out, fluid_real_t *right_out)
{
    process<true>(in, left_out, right_out);
}

void fluid_revmodel_dattorro::processreplace(const fluid_real_t *in, fluid_real_t *left_out, fluid_real_t *right_out)
{
    process<false>(in, left_out, right_out);
}

template<bool MIX>
void fluid_revmodel_dattorro::process(const fluid_real_t *in, fluid_real_t *left_out, fluid_real_t *right_out)
{
    /* When the shortest delay fits a full block, every delay and tap gap also does. */
    const int n = (input_ap[1].delay.size() >= FLUID_BUFSIZE && predelay.size() >= FLUID_BUFSIZE)
                  ? FLUID_BUFSIZE : 1;
    const fluid_reverb_delay_line<float> *tap_delays[14] =
    {
        &tank_delay[2], &tank_delay[2], &tank_ap[3].delay, &tank_delay[3], &tank_delay[0], &tank_ap[1].delay, &tank_delay[1],
        &tank_delay[0], &tank_delay[0], &tank_ap[1].delay, &tank_delay[1], &tank_delay[2], &tank_ap[3].delay, &tank_delay[3]
    };
    float left[FLUID_BUFSIZE];
    float right[FLUID_BUFSIZE];
    const float decay_gain = static_cast<float>(decay);
    auto bw_lpf = predelay.damping;
    auto damp_l = tank_delay[0].damping;
    auto damp_r = tank_delay[2].damping;

    for(int off = 0; off < FLUID_BUFSIZE; off += n)
    {
        for(int i = 0; i < n; ++i)
        {
            left[i] = bw_lpf.process(predelay.process(static_cast<float>(in[off + i]) * DATTORRO_TRIM));
        }
        for(int i = 0; i < 4; ++i)
        {
            fluid_dattorro_allpass_block(input_ap[i], left, n);
        }

        std::copy_n(left, n, right);
        fluid_dattorro_add_delay(tank_delay[1], decay_gain, right, n);
        left[0] += decay_gain * tank_delay[3].get_last_output();
        fluid_dattorro_add_delay(tank_delay[3], decay_gain, left + 1, n - 1);

        fluid_dattorro_allpass_block(tank_ap[0], left, n);
        fluid_dattorro_allpass_block(tank_ap[2], right, n);
        for(int i = 0; i < n; ++i)
        {
            left[i] = decay_gain * damp_l.process(tank_delay[0].process(left[i]));
            right[i] = decay_gain * damp_r.process(tank_delay[2].process(right[i]));
        }

        fluid_dattorro_allpass_block(tank_ap[1], left, n);
        fluid_dattorro_write_delay(tank_delay[1], left, n);
        fluid_dattorro_allpass_block(tank_ap[3], right, n);
        fluid_dattorro_write_delay(tank_delay[3], right, n);

        fluid_dattorro_sum_taps(tap_delays, taps.data(), left, n);
        fluid_dattorro_sum_taps(tap_delays + 7, taps.data() + 7, right, n);

        for(int i = 0; i < n; ++i)
        {
            fluid_real_t mix_left = left[i] * wet1 + right[i] * wet2;
            fluid_real_t mix_right = right[i] * wet1 + left[i] * wet2;
            if(MIX)
            {
                left_out[off + i] += mix_left;
                right_out[off + i] += mix_right;
            }
            else
            {
                left_out[off + i] = mix_left;
                right_out[off + i] = mix_right;
            }
        }
    }

    predelay.damping = bw_lpf;
    tank_delay[0].damping = damp_l;
    tank_delay[2].damping = damp_r;
}

void fluid_revmodel_dattorro::reset()
{
    if(predelay.has_buffer())
    {
        predelay.fill_buffer(0.0f);
        predelay.set_single_tap_position(0);
    }

    for(int i = 0; i < 4; ++i)
    {
        if(input_ap[i].has_buffer())
        {
            input_ap[i].fill_buffer(0.0f);
            input_ap[i].set_index(0);
        }
        input_ap[i].set_last_output(0.0f);

        if(tank_ap[i].has_buffer())
        {
            tank_ap[i].fill_buffer(0.0f);
            tank_ap[i].set_index(0);
        }
        tank_ap[i].set_last_output(0.0f);

        if(tank_delay[i].has_buffer())
        {
            tank_delay[i].fill_buffer(0.0f);
            tank_delay[i].set_single_tap_position(0);
        }
        tank_delay[i].set_last_output(0.0f);
    }

    predelay.damping.buffer = 0.0f;
    tank_delay[0].damping.buffer = 0.0f;
    tank_delay[2].damping.buffer = 0.0f;
}

void fluid_revmodel_dattorro::set(int set, fluid_real_t roomsize, fluid_real_t damping,
                                  fluid_real_t width, fluid_real_t level)
{
    if(set & FLUID_REVMODEL_SET_ROOMSIZE)
    {
        fluid_clip(roomsize, 0.0f, 1.0f);
        this->roomsize = roomsize;
    }

    if(set & FLUID_REVMODEL_SET_DAMPING)
    {
        fluid_clip(damping, 0.0f, 1.0f);
        this->damp = damping;
    }

    if(set & FLUID_REVMODEL_SET_WIDTH)
    {
        fluid_clip(width, 0.0f, 100.0f);
        this->width = width;
    }

    if(set & FLUID_REVMODEL_SET_LEVEL)
    {
        fluid_clip(level, 0.0f, 1.0f);
        this->level = level;
    }

    update();
}

int fluid_revmodel_dattorro::samplerate_change(fluid_real_t sample_rate)
{
    FLUID_LOG(FLUID_ERR, "Dattorro reverb: sample rate change is not supported");
    return FLUID_FAILED;
}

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
#include <utility>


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

static int fluid_dattorro_seconds_to_samples(float seconds, fluid_real_t sample_rate)
{
    int length = static_cast<int>(seconds * sample_rate + 0.5f);
    return std::max(length, 1); // prevent zero length delay lines
}

/* Return the contiguous span from a cursor-relative offset within one ring. */
template<typename delay_t>
static auto fluid_dattorro_delay_span(delay_t &delay, int offset)
{
    const int size = delay.size();
    const int position = delay.line_out + offset;
    const int index = position < size ? position : position - size;
    return std::pair{delay.line.data() + index, size - index};
}

/* Pair samples with the delay line and return the next cursor. */
template<typename operation_t>
static int fluid_dattorro_apply_delay(fluid_reverb_delay_line<float> &delay, float *samples,
                                     int sample_count, operation_t apply)
{
    for(int processed = 0; processed < sample_count;)
    {
        const auto [delayed, available] = fluid_dattorro_delay_span(delay, processed);
        const int span_count = std::min(sample_count - processed, available);
        for(int i = 0; i < span_count; ++i)
        {
            apply(samples[processed + i], delayed[i]);
        }
        processed += span_count;
    }
    const int next_position = delay.line_out + sample_count;
    return next_position < delay.size() ? next_position : next_position - delay.size();
}

/* Exchange the input block with the delayed block. */
static void fluid_dattorro_delay_block(fluid_reverb_delay_line<float> &delay, float *samples, int sample_count)
{
    const int next_position = fluid_dattorro_apply_delay(delay, samples, sample_count, [](float &input, float &delayed)
    {
        std::swap(input, delayed);
    });
    delay.set_single_tap_position(next_position);
    delay.set_last_output(samples[sample_count - 1]);
}

/* Apply a Schroeder allpass to a block. */
static void fluid_dattorro_allpass_block(fluid_reverb_allpass<float> &allpass, float *samples, int sample_count)
{
    const float feedback = allpass.get_feedback();
    const int next_position = fluid_dattorro_apply_delay(allpass.delay, samples, sample_count, [feedback](float &input, float &delayed)
    {
        const float delay_input = input + delayed * feedback;
        input = delayed - delay_input * feedback;
        delayed = delay_input;
    });
    allpass.set_index(next_position);
    allpass.set_last_output(samples[sample_count - 1]);
}

/* Bind the output taps in Table 2 to their delay lines. */
inline std::array<fluid_revmodel_dattorro::output_tap, 2 * fluid_revmodel_dattorro::taps_per_channel>
fluid_revmodel_dattorro::output_taps() const
{
    return {{
        // Left output
        {&tank_delay[2],     266 / DATTORRO_SAMPLE_RATE},
        {&tank_delay[2],    2974 / DATTORRO_SAMPLE_RATE},
        {&tank_ap[3].delay, 1913 / DATTORRO_SAMPLE_RATE},
        {&tank_delay[3],    1996 / DATTORRO_SAMPLE_RATE},
        {&tank_delay[0],    1990 / DATTORRO_SAMPLE_RATE},
        {&tank_ap[1].delay,  187 / DATTORRO_SAMPLE_RATE},
        {&tank_delay[1],    1066 / DATTORRO_SAMPLE_RATE},
        // Right output
        {&tank_delay[0],     353 / DATTORRO_SAMPLE_RATE},
        {&tank_delay[0],    3627 / DATTORRO_SAMPLE_RATE},
        {&tank_ap[1].delay, 1228 / DATTORRO_SAMPLE_RATE},
        {&tank_delay[1],    2673 / DATTORRO_SAMPLE_RATE},
        {&tank_delay[2],    2111 / DATTORRO_SAMPLE_RATE},
        {&tank_ap[3].delay,  335 / DATTORRO_SAMPLE_RATE},
        {&tank_delay[3],     121 / DATTORRO_SAMPLE_RATE}
    }};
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

    max_block_size = std::min(FLUID_BUFSIZE, predelay.size());
    for(int i = 0; i < 4; ++i)
    {
        input_ap[i].set_buffer(fluid_dattorro_seconds_to_samples(DATTORRO_DELAY_S[i], cached_sample_rate));
        max_block_size = std::min(max_block_size, input_ap[i].delay.size());
    }
    input_ap[0].set_feedback(DATTORRO_INPUT_DIFFUSION1);
    input_ap[1].set_feedback(DATTORRO_INPUT_DIFFUSION1);
    input_ap[2].set_feedback(DATTORRO_INPUT_DIFFUSION2);
    input_ap[3].set_feedback(DATTORRO_INPUT_DIFFUSION2);

    for(int i = 0; i < 4; ++i)
    {
        tank_ap[i].set_buffer(fluid_dattorro_seconds_to_samples(DATTORRO_DELAY_S[4 + i * 2], cached_sample_rate));
        tank_delay[i].set_buffer(fluid_dattorro_seconds_to_samples(DATTORRO_DELAY_S[5 + i * 2], cached_sample_rate));
        max_block_size = std::min({max_block_size, tank_ap[i].delay.size(), tank_delay[i].size()});
    }
    tank_ap[0].set_feedback(DATTORRO_DECAY_DIFFUSION1);
    tank_ap[1].set_feedback(DATTORRO_DECAY_DIFFUSION2);
    tank_ap[2].set_feedback(DATTORRO_DECAY_DIFFUSION1);
    tank_ap[3].set_feedback(DATTORRO_DECAY_DIFFUSION2);

    const auto taps = output_taps();
    for(int i = 0; i < 2 * taps_per_channel; ++i)
    {
        const int size = taps[i].delay->size();
        // The scalar readout uses the cursor after advancing by one sample.
        tap_offsets[i] = 1 + fluid_dattorro_seconds_to_samples(taps[i].time_seconds, cached_sample_rate);
        const int offset = tap_offsets[i] % size;
        // Offset zero reads the current write. Older taps must stay outside the write window.
        if(offset != 0)
        {
            max_block_size = std::min({max_block_size, offset, size - offset});
        }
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
    for(int offset = 0; offset < FLUID_BUFSIZE; offset += max_block_size)
    {
        const int sample_count = std::min(max_block_size, FLUID_BUFSIZE - offset);
        process_block<MIX>(in + offset, left_out + offset, right_out + offset, sample_count);
    }
}

/* Process the input diffusion, tank stages and output taps for one block. */
template<bool MIX>
void fluid_revmodel_dattorro::process_block(const fluid_real_t *in, fluid_real_t *left_out, fluid_real_t *right_out,
                                          int sample_count)
{
    float left[FLUID_BUFSIZE];
    float right[FLUID_BUFSIZE];
    auto bandwidth_filter = predelay.damping;
    float last_delayed_sample = 0.0f;
    const int next_position = fluid_dattorro_apply_delay(predelay, left, sample_count, [&](float &sample, float &delayed)
    {
        last_delayed_sample = delayed;
        sample = bandwidth_filter.process(delayed);
        delayed = static_cast<float>(*in++) * DATTORRO_TRIM;
    });
    predelay.set_single_tap_position(next_position);
    predelay.set_last_output(last_delayed_sample);
    predelay.damping = bandwidth_filter;
    for(auto &allpass : input_ap)
    {
        fluid_dattorro_allpass_block(allpass, left, sample_count);
    }

    const float decay_gain = static_cast<float>(decay);
    // The left tank reads the preceding right output. The right tank reads the current left output.
    const auto add_feedback = [decay_gain](float &input, float delayed)
    {
        input += decay_gain * delayed;
    };
    std::copy_n(left, sample_count, right);
    fluid_dattorro_apply_delay(tank_delay[1], right, sample_count, add_feedback);
    add_feedback(left[0], tank_delay[3].get_last_output());
    fluid_dattorro_apply_delay(tank_delay[3], left + 1, sample_count - 1, add_feedback);

    const auto process_tank_stage = [&](int stage)
    {
        fluid_dattorro_allpass_block(tank_ap[stage], left, sample_count);
        fluid_dattorro_allpass_block(tank_ap[stage + 2], right, sample_count);
        fluid_dattorro_delay_block(tank_delay[stage], left, sample_count);
        fluid_dattorro_delay_block(tank_delay[stage + 2], right, sample_count);
    };
    process_tank_stage(0);

    auto left_damping = tank_delay[0].damping;
    auto right_damping = tank_delay[2].damping;
    for(int i = 0; i < sample_count; ++i)
    {
        left[i] = decay_gain * left_damping.process(left[i]);
        right[i] = decay_gain * right_damping.process(right[i]);
    }
    tank_delay[0].damping = left_damping;
    tank_delay[2].damping = right_damping;

    process_tank_stage(1);

    const auto taps = output_taps();
    const auto sum_channel_taps = [&](float *out, int first_tap)
    {
        int offset = 0;
        while(offset < sample_count)
        {
            const float *tap_samples[taps_per_channel];
            int span_count = sample_count - offset;
            // End the span at the first tap that wraps.
            for(int i = 0; i < taps_per_channel; ++i)
            {
                const int tap_index = first_tap + i;
                const auto [samples, length] =
                    fluid_dattorro_delay_span(*taps[tap_index].delay, tap_offsets[tap_index] - sample_count + offset);
                tap_samples[i] = samples;
                span_count = std::min(span_count, length);
            }
            for(int i = 0; i < span_count; ++i)
            {
                out[offset + i] = tap_samples[0][i] + tap_samples[1][i] - tap_samples[2][i] + tap_samples[3][i]
                                  - tap_samples[4][i] - tap_samples[5][i] - tap_samples[6][i];
            }
            offset += span_count;
        }
    };
    sum_channel_taps(left, 0);
    sum_channel_taps(right, taps_per_channel);

    for(int i = 0; i < sample_count; ++i)
    {
        const fluid_real_t mix_left = left[i] * wet1 + right[i] * wet2;
        const fluid_real_t mix_right = right[i] * wet1 + left[i] * wet2;
        left_out[i] = MIX ? left_out[i] + mix_left : mix_left;
        right_out[i] = MIX ? right_out[i] + mix_right : mix_right;
    }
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

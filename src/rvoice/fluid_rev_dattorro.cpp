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

/* Locate the start and contiguous length of a delay-line window. */
template<typename Delay>
static auto fluid_dattorro_window(Delay &delay, int offset)
{
    const int size = delay.size();
    const int start = delay.line_out + offset;
    const int index = start < size ? start : start - size;
    return std::pair{delay.line.data() + index, size - index};
}

/* Pair a block with a circular-buffer window, split at the wrap. */
template<typename Delay, typename Apply>
static void fluid_dattorro_transform(Delay &delay, int offset, float *block, int count, Apply apply)
{
    const auto [tail, length] = fluid_dattorro_window(delay, offset);
    const int first = std::min(count, length);
    for(int i = 0; i < first; ++i)
    {
        apply(block[i], tail[i]);
    }
    auto *head = delay.line.data();
    for(int i = first; i < count; ++i)
    {
        apply(block[i], head[i - first]);
    }
}

/* Transform input and delayed samples, then advance the delay cursor. */
template<typename Apply>
static void fluid_dattorro_process_delay(fluid_reverb_delay_line<float> &delay,
                                        float *block, int count, Apply apply)
{
    fluid_dattorro_transform(delay, 0, block, count, apply);
    const int next = delay.line_out + count;
    delay.set_single_tap_position(next < delay.size() ? next : next - delay.size());
}

static void fluid_dattorro_delay_block(fluid_reverb_delay_line<float> &delay, float *block, int count)
{
    fluid_dattorro_process_delay(delay, block, count, [](float &input, float &delayed)
    {
        std::swap(input, delayed);
    });
    delay.set_last_output(block[count - 1]);
}

static void fluid_dattorro_allpass_block(fluid_reverb_allpass<float> &ap, float *block, int count)
{
    const float feedback = ap.get_feedback();
    fluid_dattorro_process_delay(ap.delay, block, count, [feedback](float &input, float &delayed)
    {
        const float next = input + delayed * feedback;
        input = delayed - next * feedback;
        delayed = next;
    });
    ap.set_last_output(block[count - 1]);
}

static void fluid_dattorro_damp_block(fluid_reverb_delay_damping<float> &state,
                                     float *block, int count, float gain)
{
    auto damping = state;
    for(int i = 0; i < count; ++i)
    {
        block[i] = gain * damping.process(block[i]);
    }
    state = damping;
}

std::array<const fluid_reverb_delay_line<float> *, 14> fluid_revmodel_dattorro::tap_sources() const
{
    return {{&tank_delay[2], &tank_delay[2], &tank_ap[3].delay, &tank_delay[3],
             &tank_delay[0], &tank_ap[1].delay, &tank_delay[1],
             &tank_delay[0], &tank_delay[0], &tank_ap[1].delay, &tank_delay[1],
             &tank_delay[2], &tank_ap[3].delay, &tank_delay[3]}};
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

    block_size = std::min(FLUID_BUFSIZE, predelay.size());
    for(int i = 0; i < 4; ++i)
    {
        input_ap[i].set_buffer(fluid_dattorro_seconds_to_samples(DATTORRO_DELAY_S[i], cached_sample_rate));
        block_size = std::min(block_size, input_ap[i].delay.size());
    }
    input_ap[0].set_feedback(DATTORRO_INPUT_DIFFUSION1);
    input_ap[1].set_feedback(DATTORRO_INPUT_DIFFUSION1);
    input_ap[2].set_feedback(DATTORRO_INPUT_DIFFUSION2);
    input_ap[3].set_feedback(DATTORRO_INPUT_DIFFUSION2);

    for(int i = 0; i < 4; ++i)
    {
        tank_ap[i].set_buffer(fluid_dattorro_seconds_to_samples(DATTORRO_DELAY_S[4 + i * 2], cached_sample_rate));
        tank_delay[i].set_buffer(fluid_dattorro_seconds_to_samples(DATTORRO_DELAY_S[5 + i * 2], cached_sample_rate));
        block_size = std::min({block_size, tank_ap[i].delay.size(), tank_delay[i].size()});
    }
    tank_ap[0].set_feedback(DATTORRO_DECAY_DIFFUSION1);
    tank_ap[1].set_feedback(DATTORRO_DECAY_DIFFUSION2);
    tank_ap[2].set_feedback(DATTORRO_DECAY_DIFFUSION1);
    tank_ap[3].set_feedback(DATTORRO_DECAY_DIFFUSION2);

    const auto sources = tap_sources();
    for(size_t i = 0; i < taps.size(); ++i)
    {
        taps[i] = fluid_dattorro_seconds_to_samples(DATTORRO_TAP_S[i], cached_sample_rate);
        const int size = sources[i]->size();
        // Tap offsets are relative to the cursor after advancing by one frame.
        int age = size - 1 - taps[i];
        if(age < 0)
        {
            age += size;
        }
        if(age > 0)
        {
            // Keep the old tap window clear of this block's writes on both sides of the wrap.
            block_size = std::min({block_size, age, size - age});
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
    for(int i = 0; i < FLUID_BUFSIZE; i += block_size)
    {
        process_block<MIX>(in + i, left_out + i, right_out + i, std::min(block_size, FLUID_BUFSIZE - i));
    }
}

template<bool MIX>
void fluid_revmodel_dattorro::process_block(const fluid_real_t *in, fluid_real_t *left_out, fluid_real_t *right_out,
                                          int count)
{
    float left[FLUID_BUFSIZE];
    float right[FLUID_BUFSIZE];
    for(int i = 0; i < count; ++i)
    {
        left[i] = static_cast<float>(in[i]) * DATTORRO_TRIM;
    }
    fluid_dattorro_delay_block(predelay, left, count);
    fluid_dattorro_damp_block(predelay.damping, left, count, 1.0f);
    for(auto &ap : input_ap)
    {
        fluid_dattorro_allpass_block(ap, left, count);
    }

    const float gain = static_cast<float>(decay);
    // The right tank takes the current left output. The left takes the preceding right output.
    auto feed = [gain](float &input, float delayed) { input += gain * delayed; };
    std::copy_n(left, count, right);
    fluid_dattorro_transform(tank_delay[1], 0, right, count, feed);
    feed(left[0], tank_delay[3].get_last_output());
    fluid_dattorro_transform(tank_delay[3], 0, left + 1, count - 1, feed);

    auto process_tank = [&](int first, float *block)
    {
        fluid_dattorro_allpass_block(tank_ap[first], block, count);
        fluid_dattorro_delay_block(tank_delay[first], block, count);
        fluid_dattorro_damp_block(tank_delay[first].damping, block, count, gain);
        fluid_dattorro_allpass_block(tank_ap[first + 1], block, count);
        fluid_dattorro_delay_block(tank_delay[first + 1], block, count);
    };
    process_tank(0, left);
    process_tank(2, right);

    const auto sources = tap_sources();
    auto read_channel = [&](float *out, int first_tap)
    {
        int offset = 0;
        while(offset < count)
        {
            const float *tap[7];
            int span = count - offset;
            for(int i = 0; i < 7; ++i)
            {
                const int j = first_tap + i;
                const auto [samples, length] = fluid_dattorro_window(*sources[j], 1 + taps[j] - count + offset);
                tap[i] = samples;
                span = std::min(span, length);
            }
            for(int i = 0; i < span; ++i)
            {
                out[offset + i] = tap[0][i] + tap[1][i] - tap[2][i] + tap[3][i]
                                  - tap[4][i] - tap[5][i] - tap[6][i];
            }
            offset += span;
        }
    };
    read_channel(left, 0);
    read_channel(right, 7);

    for(int i = 0; i < count; ++i)
    {
        fluid_real_t mix_left = left[i] * wet1 + right[i] * wet2;
        fluid_real_t mix_right = right[i] * wet1 + left[i] * wet2;

        if(MIX)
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

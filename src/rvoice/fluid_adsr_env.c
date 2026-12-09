/* FluidSynth - A Software Synthesizer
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

#include "fluid_adsr_env.h"

DECLARE_FLUID_RVOICE_FUNCTION(fluid_adsr_env_set_data)
{
    fluid_adsr_env_t *env = obj;
    fluid_adsr_env_section_t section = param[0].i;
    unsigned int count = param[1].i;
    fluid_real_t coeff = param[2].real;
    fluid_real_t increment = param[3].real;
    fluid_real_t min = param[4].real;
    fluid_real_t max = param[5].real;

    /* Rescale remaining blocks from current env->val when an active linear
     * decay or release stage is modulated in-flight, avoiding early cutoff. */
    if(section == (fluid_adsr_env_section_t)env->section
            && (section == FLUID_VOICE_ENVDECAY || section == FLUID_VOICE_ENVRELEASE))
    {
        if(!(env->val > min))
        {
            count = 0;
            env->count = 0;
        }
        else if(increment < 0.0f)
        {
            const fluid_real_t max_blocks = (fluid_real_t)(1 << 30);
            fluid_real_t blocks = (env->val - min) / (-increment);
            count = (blocks < max_blocks) ? ((unsigned int)((int)blocks) + 1U) : (unsigned int)INT_MAX;
            env->count = 0;
        }
    }

    env->data[section].count = count;
    env->data[section].coeff = coeff;
    env->data[section].increment = increment;
    env->data[section].min = min;
    env->data[section].max = max;
}


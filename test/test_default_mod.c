
#include "test.h"
#include "fluidsynth.h"
#include "fluidsynth_priv.h"
#include "fluid_synth.h"
#include "fluid_mod.h"
#include "fluid_sfont.h"
#include "fluid_voice.h"
#include "fluid_midi.h"

unsigned int count_modulator_list(fluid_mod_t *mod)
{
    unsigned int i = 0;
    while(mod)
    {
        mod = mod->next;
        i++;
    }
    return i;
}

void synth_global_default_mods(fluid_synth_t *synth)
{
    // Custom Modulators borrowed from https://github.com/spessasus/spessasynth_core/blob/6ce2aa37cec01c6345d08c816298706dc2e8d69d/src/soundbank/basic_soundbank/modulator.ts#L304
    // ... might turn out to be useful
    fluid_mod_t mod[6] = {0};
    fluid_mod_t *my_mod = &mod[0];

    int res;
    unsigned int n = count_modulator_list(synth->default_mod);
    TEST_ASSERT(n == 11);

    // Poly pressure to vibrato
    fluid_mod_set_source1(my_mod,
                            FLUID_MOD_KEYPRESSURE,
                            FLUID_MOD_GC | FLUID_MOD_LINEAR | FLUID_MOD_UNIPOLAR | FLUID_MOD_POSITIVE);
    fluid_mod_set_source2(my_mod, FLUID_MOD_NONE, 0);
    fluid_mod_set_dest(my_mod, GEN_VIBLFOTOPITCH);
    fluid_mod_set_amount(my_mod, 50);
    TEST_SUCCESS(fluid_synth_add_default_mod(synth, my_mod, FLUID_SYNTH_OVERWRITE));

    my_mod = &mod[1];
    // Cc 92 (tremolo) to modLFO volume
    fluid_mod_set_source1(my_mod,
                            EFFECTS_DEPTH2,
                            FLUID_MOD_CC | FLUID_MOD_LINEAR | FLUID_MOD_UNIPOLAR | FLUID_MOD_POSITIVE);
    fluid_mod_set_source2(my_mod, FLUID_MOD_NONE, 0);
    fluid_mod_set_dest(my_mod, GEN_MODLFOTOVOL);
    fluid_mod_set_amount(my_mod, 24);
    TEST_SUCCESS(fluid_synth_add_default_mod(synth, my_mod, FLUID_SYNTH_OVERWRITE));

    my_mod = &mod[2];
    // Cc 73 (attack time) to volEnv attack
    fluid_mod_set_source1(my_mod,
                            SOUND_CTRL4,
                            FLUID_MOD_CC | FLUID_MOD_CONVEX | FLUID_MOD_BIPOLAR | FLUID_MOD_POSITIVE);
    fluid_mod_set_source2(my_mod, FLUID_MOD_NONE, 0);
    fluid_mod_set_dest(my_mod, GEN_VOLENVATTACK);
    fluid_mod_set_amount(my_mod, 6000);
    TEST_SUCCESS(fluid_synth_add_default_mod(synth, my_mod, FLUID_SYNTH_OVERWRITE));

    my_mod = &mod[3];
    // Cc 72 (release time) to volEnv release
    fluid_mod_set_source1(my_mod,
                            SOUND_CTRL3,
                            FLUID_MOD_CC | FLUID_MOD_LINEAR | FLUID_MOD_BIPOLAR | FLUID_MOD_POSITIVE);
    fluid_mod_set_source2(my_mod, FLUID_MOD_NONE, 0);
    fluid_mod_set_dest(my_mod, GEN_VOLENVRELEASE);
    fluid_mod_set_amount(my_mod, 3600);
    TEST_SUCCESS(fluid_synth_add_default_mod(synth, my_mod, FLUID_SYNTH_OVERWRITE));

    my_mod = &mod[4];
    // Cc 74 (brightness) to filterFc
    fluid_mod_set_source1(my_mod,
                            SOUND_CTRL5,
                            FLUID_MOD_CC | FLUID_MOD_LINEAR | FLUID_MOD_BIPOLAR | FLUID_MOD_POSITIVE);
    fluid_mod_set_source2(my_mod, FLUID_MOD_NONE, 0);
    fluid_mod_set_dest(my_mod, GEN_FILTERFC);
    fluid_mod_set_amount(my_mod, 6000);
    TEST_SUCCESS(fluid_synth_add_default_mod(synth, my_mod, FLUID_SYNTH_OVERWRITE));

    my_mod = &mod[5];
    // Cc 71 (filter Q) to filter Q (default resonant modulator)
    fluid_mod_set_source1(my_mod,
                            SOUND_CTRL2,
                            FLUID_MOD_CC | FLUID_MOD_LINEAR | FLUID_MOD_BIPOLAR | FLUID_MOD_POSITIVE);
    fluid_mod_set_source2(my_mod, FLUID_MOD_NONE, 0);
    fluid_mod_set_dest(my_mod, GEN_FILTERQ);
    fluid_mod_set_amount(my_mod, 250);
    TEST_SUCCESS(fluid_synth_add_default_mod(synth, my_mod, FLUID_SYNTH_OVERWRITE));

    n = count_modulator_list(synth->default_mod);
    TEST_ASSERT(n == 11+6);

    TEST_SUCCESS(fluid_synth_remove_default_mod(synth, &default_vel2att_mod));
    TEST_SUCCESS(fluid_synth_remove_default_mod(synth, &default_vel2filter_mod));
    TEST_SUCCESS(fluid_synth_remove_default_mod(synth, &default_at2viblfo_mod));
    TEST_SUCCESS(fluid_synth_remove_default_mod(synth, &default_mod2viblfo_mod));
    TEST_SUCCESS(fluid_synth_remove_default_mod(synth, &default_att_mod));
    TEST_SUCCESS(fluid_synth_remove_default_mod(synth, &default_pan_mod));
    TEST_SUCCESS(fluid_synth_remove_default_mod(synth, &default_expr_mod));
    TEST_SUCCESS(fluid_synth_remove_default_mod(synth, &default_reverb_mod));
    TEST_SUCCESS(fluid_synth_remove_default_mod(synth, &default_chorus_mod));
    TEST_SUCCESS(fluid_synth_remove_default_mod(synth, &default_pitch_bend_mod));
    TEST_SUCCESS(fluid_synth_remove_default_mod(synth, &custom_balance_mod));

    n = count_modulator_list(synth->default_mod);
    TEST_ASSERT(n == 6);

    for(n=0; n< FLUID_N_ELEMENTS(mod); n++)
    {
        TEST_SUCCESS(fluid_synth_remove_default_mod(synth, &mod[n]));
    }

    TEST_ASSERT(synth->default_mod == NULL);
    n = count_modulator_list(synth->default_mod);
    TEST_ASSERT(n == 0);

    res = fluid_synth_remove_default_mod(synth, &default_pitch_bend_mod);
    TEST_ASSERT(res == FLUID_FAILED);

    TEST_SUCCESS(fluid_synth_add_default_mod(synth, &default_vel2att_mod, FLUID_SYNTH_ADD));

    n = count_modulator_list(synth->default_mod);
    TEST_ASSERT(n == 1);
    TEST_ASSERT(fluid_mod_test_identity(synth->default_mod, &default_vel2att_mod));

    res = fluid_synth_remove_default_mod(synth, &default_pitch_bend_mod);
    TEST_ASSERT(res == FLUID_FAILED);

    n = count_modulator_list(synth->default_mod);
    TEST_ASSERT(n == 1);
}

void sfont_default_mods(fluid_sfont_t *sfont)
{
    int res, i;
    fluid_mod_t mods[3] = {0};
    fluid_mod_t *def_mod, *my_mod;

    res = fluid_sfont_get_default_mod(NULL, NULL);
    TEST_ASSERT(FLUID_FAILED);
    res = fluid_sfont_get_default_mod(sfont, NULL);
    TEST_ASSERT(FLUID_FAILED);
    res = fluid_sfont_get_default_mod(NULL, &def_mod);
    TEST_ASSERT(FLUID_FAILED);

    TEST_ASSERT(sfont->default_mod_list == NULL);
    res = fluid_sfont_get_default_mod(sfont, &def_mod);
    TEST_ASSERT(res == 0);
    TEST_ASSERT(def_mod != NULL);
    fluid_free(def_mod);
    def_mod = NULL;

    res = fluid_sfont_set_default_mod(sfont, NULL, 0);
    TEST_SUCCESS(res);
    TEST_ASSERT(sfont->default_mod_list == NULL);

    my_mod = &mods[0];
    fluid_mod_set_source1(my_mod,
                            FLUID_MOD_VELOCITY,
                            FLUID_MOD_GC | FLUID_MOD_CONCAVE | FLUID_MOD_UNIPOLAR | FLUID_MOD_NEGATIVE);
    fluid_mod_set_source2(my_mod, FLUID_MOD_NONE, 0);
    fluid_mod_set_dest(my_mod, GEN_ATTENUATION);
    fluid_mod_set_amount(my_mod, 960 * 0.4);

    my_mod = &mods[1];
    fluid_mod_set_source1(my_mod,
                            7,
                            FLUID_MOD_CC | FLUID_MOD_CONCAVE | FLUID_MOD_UNIPOLAR | FLUID_MOD_NEGATIVE);

    my_mod = &mods[2];
    fluid_mod_set_source1(my_mod,
                            11,
                            FLUID_MOD_CC | FLUID_MOD_CONCAVE | FLUID_MOD_UNIPOLAR | FLUID_MOD_NEGATIVE);

    res = fluid_sfont_set_default_mod(sfont, mods, FLUID_N_ELEMENTS(mods));
    TEST_SUCCESS(res);
    TEST_ASSERT(sfont->default_mod_list != NULL);

    res = fluid_sfont_get_default_mod(sfont, &def_mod);
    TEST_ASSERT(res == 3);
    TEST_ASSERT(def_mod != NULL);

    for(i=0; i<res; i++)
    {
        TEST_ASSERT(fluid_mod_test_identity(&def_mod[i], &mods[i]));
    }

    fluid_free(def_mod);
    def_mod = NULL;

    res = fluid_sfont_set_default_mod(sfont, (void*)0xE6AL, 0);
    TEST_SUCCESS(res);
    TEST_ASSERT(sfont->default_mod_list == NULL);
}

static void test_continuous_pedal_and_key_pressure_release(void)
{
    fluid_settings_t *settings = new_fluid_settings();
    fluid_synth_t *synth;
    fluid_sample_t *sample = new_fluid_sample();
    fluid_mod_t cc64_rel_mod = {0};
    fluid_mod_t kp_pitch_mod = {0};
    fluid_mod_t cancel_mod = {0};
    fluid_voice_t *v1, *v2;
    short pcm[256];
    float left[FLUID_BUFSIZE], right[FLUID_BUFSIZE];
    int i;

    TEST_ASSERT(settings != NULL);
    TEST_ASSERT(sample != NULL);
    TEST_SUCCESS(fluid_settings_setnum(settings, "synth.sample-rate", 44100.0));
    TEST_SUCCESS(fluid_settings_setint(settings, "synth.reverb.active", 0));
    TEST_SUCCESS(fluid_settings_setint(settings, "synth.chorus.active", 0));

    for(i = 0; i < (int)FLUID_N_ELEMENTS(pcm); i++)
    {
        pcm[i] = 16000;
    }

    synth = new_fluid_synth(settings);
    TEST_ASSERT(synth != NULL);

    TEST_SUCCESS(fluid_sample_set_sound_data(sample, pcm, NULL, FLUID_N_ELEMENTS(pcm), 44100, 1));
    TEST_SUCCESS(fluid_sample_set_loop(sample, 8, 240));
    TEST_SUCCESS(fluid_sample_set_pitch(sample, 60, 0));

    /* CC64 (Sustain) continuously scales GEN_VOLENVRELEASE from -1200 to +2400 timecents */
    fluid_mod_set_source1(&cc64_rel_mod,
                          SUSTAIN_SWITCH,
                          FLUID_MOD_CC | FLUID_MOD_LINEAR | FLUID_MOD_UNIPOLAR | FLUID_MOD_POSITIVE);
    fluid_mod_set_source2(&cc64_rel_mod, FLUID_MOD_NONE, 0);
    fluid_mod_set_dest(&cc64_rel_mod, GEN_VOLENVRELEASE);
    fluid_mod_set_amount(&cc64_rel_mod, 3600.0);

    /* Polyphonic key pressure modulates GEN_PITCH per note */
    fluid_mod_set_source1(&kp_pitch_mod,
                          FLUID_MOD_KEYPRESSURE,
                          FLUID_MOD_GC | FLUID_MOD_LINEAR | FLUID_MOD_UNIPOLAR | FLUID_MOD_POSITIVE);
    fluid_mod_set_source2(&kp_pitch_mod, FLUID_MOD_NONE, 0);
    fluid_mod_set_dest(&kp_pitch_mod, GEN_PITCH);
    fluid_mod_set_amount(&kp_pitch_mod, 100.0);

    TEST_SUCCESS(fluid_synth_cc(synth, 0, SUSTAIN_SWITCH, 127));

    v1 = fluid_synth_alloc_voice(synth, sample, 0, 60, 100);
    TEST_ASSERT(v1 != NULL);

    fluid_voice_gen_set(v1, GEN_SAMPLEMODE, FLUID_LOOP_DURING_RELEASE);
    fluid_voice_gen_set(v1, GEN_VOLENVRELEASE, -1200.0f); /* ~0.5 s base release */
    fluid_voice_add_mod(v1, &cc64_rel_mod, FLUID_VOICE_OVERWRITE);
    fluid_voice_add_mod(v1, &kp_pitch_mod, FLUID_VOICE_OVERWRITE);
    fluid_synth_start_voice(synth, v1);

    v2 = fluid_synth_alloc_voice(synth, sample, 0, 64, 100);
    TEST_ASSERT(v2 != NULL && v2 != v1);

    fluid_voice_gen_set(v2, GEN_SAMPLEMODE, FLUID_LOOP_DURING_RELEASE);
    fluid_voice_gen_set(v2, GEN_VOLENVRELEASE, -1200.0f);
    fluid_voice_add_mod(v2, &cc64_rel_mod, FLUID_VOICE_OVERWRITE);
    fluid_voice_add_mod(v2, &kp_pitch_mod, FLUID_VOICE_OVERWRITE);
    /* Overwrite cancel on v2 for CC64 ensures mask rebuild clears unused bits */
    fluid_mod_clone(&cancel_mod, &cc64_rel_mod);
    fluid_mod_set_amount(&cancel_mod, 0.0);
    fluid_voice_add_mod(v2, &cancel_mod, FLUID_VOICE_OVERWRITE);

    fluid_synth_start_voice(synth, v2);
    TEST_ASSERT(v1->gen[GEN_VOLENVRELEASE].mod > 3500.0f);
    TEST_ASSERT(v2->gen[GEN_VOLENVRELEASE].mod == 0.0f);

    /* Render 2 blocks, release keys into SUSTAINED state, and apply per-note key pressure */
    for(i = 0; i < 2; i++)
    {
        TEST_SUCCESS(fluid_synth_write_float(synth, FLUID_BUFSIZE, left, 0, 1, right, 0, 1));
    }
    TEST_SUCCESS(fluid_synth_noteoff(synth, 0, 60));
    TEST_SUCCESS(fluid_synth_noteoff(synth, 0, 64));
    TEST_ASSERT(v1->status == FLUID_VOICE_SUSTAINED);

    TEST_SUCCESS(fluid_synth_key_pressure(synth, 0, 60, 64));
    TEST_ASSERT(v1->gen[GEN_PITCH].mod > 49.0f);
    TEST_ASSERT(v2->gen[GEN_PITCH].mod == 0.0f);

    /* Half-pedal while sustained updates v1 release modulator in real time */
    TEST_SUCCESS(fluid_synth_cc(synth, 0, SUSTAIN_SWITCH, 80));
    TEST_ASSERT(v1->gen[GEN_VOLENVRELEASE].mod > 2200.0f && v1->gen[GEN_VOLENVRELEASE].mod < 2300.0f);

    /* Release pedal below threshold (CC64 = 50 -> ~0.95 s release = ~650 blocks) */
    TEST_SUCCESS(fluid_synth_cc(synth, 0, SUSTAIN_SWITCH, 50));
    for(i = 0; i < 250; i++)
    {
        TEST_SUCCESS(fluid_synth_write_float(synth, FLUID_BUFSIZE, left, 0, 1, right, 0, 1));
    }
    TEST_ASSERT(fluid_adsr_env_get_section(&v1->rvoice->envlfo.volenv) == FLUID_VOICE_ENVRELEASE);
    TEST_ASSERT(fluid_adsr_env_get_val(&v1->rvoice->envlfo.volenv) > 0.4f);

    /* Drop CC64 to 0 (~0.5 s full-scale = ~345 blocks, still >140 blocks remaining from current val).
     * Without resyncing remaining count in fluid_adsr_env_set_data(), elapsed count (250) would soon
     * hit full-scale count or instantly terminate if shortened below 250 blocks. Force CC64=0 and
     * shorten further via modulator test: even if new full-scale count < 250, voice must decay smoothly. */
    TEST_SUCCESS(fluid_synth_cc(synth, 0, SUSTAIN_SWITCH, 0));
    TEST_SUCCESS(fluid_synth_write_float(synth, FLUID_BUFSIZE, left, 0, 1, right, 0, 1));
    TEST_ASSERT(fluid_adsr_env_get_section(&v1->rvoice->envlfo.volenv) == FLUID_VOICE_ENVRELEASE);

    /* Even if GEN_VOLENVRELEASE is shortened in-flight to 100 ms (~69 full-scale blocks < 250 elapsed),
     * the envelope must remain in ENVRELEASE and step down smoothly rather than cutting off in 1 block. */
    fluid_voice_set_param(v1, GEN_VOLENVRELEASE, -3986.0f);
    TEST_SUCCESS(fluid_synth_write_float(synth, FLUID_BUFSIZE, left, 0, 1, right, 0, 1));
    TEST_ASSERT(fluid_adsr_env_get_section(&v1->rvoice->envlfo.volenv) == FLUID_VOICE_ENVRELEASE);
    TEST_ASSERT(fluid_adsr_env_get_val(&v1->rvoice->envlfo.volenv) > 0.3f);

    delete_fluid_synth(synth);
    delete_fluid_sample(sample);
    delete_fluid_settings(settings);
}

// this test should make sure that sample rate changed are handled correctly
int main(void)
{
    fluid_mod_t mods[2] = {0};
    fluid_voice_t *voice;
    short data[256] = {0};
    fluid_sfont_t *sfont;
    fluid_settings_t *settings;
    fluid_synth_t *synth;
    fluid_sample_t *sample = new_fluid_sample();

    TEST_ASSERT(sample != NULL);

    sfont = new_fluid_sfont_local(NULL, NULL, NULL, NULL, NULL);
    TEST_ASSERT(sfont != NULL);

    settings = new_fluid_settings();
    TEST_ASSERT(settings != NULL);

    synth = new_fluid_synth(settings);
    TEST_ASSERT(synth != NULL);

    synth_global_default_mods(synth);
    sfont_default_mods(sfont);

    fluid_mod_set_source1(&mods[1], FLUID_MOD_VELOCITY, FLUID_MOD_LINEAR);
    fluid_mod_set_dest(&mods[1], GEN_PAN);
    fluid_mod_set_amount(&mods[1], 128);
    fluid_mod_clone(&mods[0], &mods[1]);
    fluid_mod_set_dest(&mods[0], GEN_LAST);
    TEST_SUCCESS(fluid_sfont_set_default_mod(sfont, mods, FLUID_N_ELEMENTS(mods)));
    TEST_SUCCESS(fluid_sample_set_sound_data(sample, data, NULL, FLUID_N_ELEMENTS(data), 44100, 1));
    /* A custom loader associates the SoundFont's default list with its samples. */
    sample->default_modulators = sfont->default_mod_list;
    voice = fluid_synth_alloc_voice(synth, sample, 0, 60, 127);
    TEST_ASSERT(voice != NULL);
    TEST_ASSERT(voice->mod_count == 1);
    TEST_ASSERT(fluid_mod_test_identity(&voice->mod[0], &mods[1]));
    TEST_ASSERT(voice->mod[0].amount == mods[1].amount);
    fluid_voice_add_mod(voice, &mods[0], FLUID_VOICE_ADD);
    TEST_ASSERT(voice->mod_count == 1);
    fluid_synth_start_voice(synth, voice);
    TEST_ASSERT(voice->gen[GEN_PAN].mod > 0);

    test_continuous_pedal_and_key_pressure_release();

    delete_fluid_synth(synth);
    delete_fluid_sample(sample);
    delete_fluid_settings(settings);
    delete_fluid_sfont(sfont);

    return EXIT_SUCCESS;
}

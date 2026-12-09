
#include "test.h"
#include "fluidsynth.h"
#include "fluidsynth_priv.h"
#include "fluid_synth.h"
#include "fluid_voice.h"
#include "fluid_chan.h"
#include "fluid_sfont.h"
#include "fluid_defsfont.h"

/* fluid_voice_calculate_pitch is not declared in the header, forward declare it here */
fluid_real_t fluid_voice_calculate_pitch(fluid_voice_t *voice, int key);

/* Test for https://github.com/FluidSynth/fluidsynth/issues/1773
 *
 * The sample fine tune (pitchadj) should NOT influence the pitch calculated
 * by fluid_voice_calculate_pitch(). Between fluidsynth 1.1.0 and 2.5.x, when GEN_SCALETUNE is set to
 * a value other than 100, pitchadj incorrectly affects the result.
 *
 * root_pitch is set to: origpitch * 100 - pitchadj  (i.e. root_pitch_cents - pitchadj)
 *
 * With the current (buggy) code:
 *   pitch = SCALETUNE * (key - root_pitch/100) + root_pitch
 *         = SCALETUNE * (key - (root_pitch_cents - a)/100) + (root_pitch_cents - a)
 *
 * When SCALETUNE == 100, pitchadj cancels out: pitch = key*100
 * When SCALETUNE != 100, pitchadj does NOT cancel out, which is incorrect.
 *
 * The correct formula should exclude pitchadj from the pitch calculation:
 *   pitch = SCALETUNE * (key - root_pitch_cents/100) + root_pitch_cents
 *
 * pitchadj is already accounted for separately in rvoice.dsp.root_pitch_hz.
 */

int main(void)
{
    fluid_settings_t *settings = new_fluid_settings();
    fluid_synth_t *synth = new_fluid_synth(settings);
    fluid_voice_t *voice;
    fluid_sample_t sample;
    int origpitch;
    int key;
    fluid_real_t root_pitch_cents;
    fluid_real_t pitch_no_adj_100, pitch_with_adj_100;
    fluid_real_t pitch_no_adj_50, pitch_with_adj_50;

    /* Zero-initialize to ensure clean state */
    FLUID_MEMSET(&sample, 0, sizeof(sample));

    /* Set up channel with no tuning (the common case) */
    voice = synth->voice[0];
    FLUID_MEMSET(voice->gen, 0, sizeof(voice->gen));
    FLUID_MEMSET(voice->mod, 0, sizeof(voice->mod));
    voice->channel = synth->channel[0];
    voice->sample = &sample;

    /* Use middle C (MIDI key 60) as the root key, and test with key 64 (E4) */
    sample.origpitch = origpitch = 60;       /* sample root key in MIDI note number */
    sample.pitchadj = 220;        /* sample fine tune in cents, i.e. must be correct by 20 cents sharp */
    sample.samplerate = 44100; // must be set to avoid div by zero
    key = 60;             /* the MIDI key to calculate pitch for */

    /* root_pitch_cents is the root pitch in cents without fine tune */
    root_pitch_cents = origpitch * 100.0f;

    voice->gen[GEN_KEYNUM].val = key;
    voice->gen[GEN_OVERRIDEROOTKEY].val = -1;
    /*
     * Test 1: With default SCALETUNE=100, pitchadj does not affect pitch (it cancels out)
     */
    voice->gen[GEN_SCALETUNE].val = 100;

    /* Force calculate pitch without pitchadj */
    voice->root_key = root_pitch_cents;
    pitch_no_adj_100 = fluid_voice_calculate_pitch(voice, key);

    /* Calculate pitch */
    fluid_voice_update_param(voice, GEN_OVERRIDEROOTKEY); /* This sets voice.root_key = root_pitch_cents - pitchadj in faulty fluidsynth */
    pitch_with_adj_100 = fluid_voice_calculate_pitch(voice, key);

    /* With SCALETUNE=100, both should give the same result: key*100 = 6400 */
    FLUID_LOG(FLUID_INFO,
              "SCALETUNE=100: pitch_no_adj=%.4f, pitch_with_adj=%.4f (expected both %.4f)",
              pitch_no_adj_100, pitch_with_adj_100, (fluid_real_t)(key * 100));
    TEST_ASSERT(pitch_no_adj_100 == pitch_with_adj_100);
    TEST_ASSERT(pitch_no_adj_100 == (key * 100.f));

    /*
     * Test 2: With non-default SCALETUNE=50, pitchadj should still NOT affect pitch.
     *         This test demonstrates the bug: the assertion will FAIL with current code.
     */
    voice->gen[GEN_SCALETUNE].val = 50;

    /* Force calculate pitch without pitchadj */
    voice->root_key = root_pitch_cents;
    pitch_no_adj_50 = fluid_voice_calculate_pitch(voice, key);
    /* Calculate pitch */
    fluid_voice_update_param(voice, GEN_OVERRIDEROOTKEY); /* This sets voice.root_key = root_pitch_cents - pitchadj in faulty fluidsynth */
    pitch_with_adj_50 = fluid_voice_calculate_pitch(voice, key);

    FLUID_LOG(FLUID_INFO,
              "SCALETUNE=50: pitch_no_adj=%.4f, pitch_with_adj=%.4f (should both be equal, diff %.4f)",
              pitch_no_adj_50, pitch_with_adj_50, pitch_with_adj_50 - pitch_no_adj_50);

    /* This assertion demonstrates the bug: with SCALETUNE != 100,
     * pitchadj incorrectly influences the calculated pitch.
     * The difference is: pitchadj * (SCALETUNE/100 - 1) = 20 * (50/100 - 1) = -10 */
    TEST_ASSERT(pitch_no_adj_50 == pitch_with_adj_50);
    TEST_ASSERT(pitch_no_adj_50 == 6000);

    /*
     * Test 3: With non-default SCALETUNE=50, pitchadj should still NOT affect pitch.
     *         This test demonstrates the bug: the assertion will FAIL with current code.
     */
    voice->gen[GEN_SCALETUNE].val = 50;
    voice->gen[GEN_KEYNUM].val = key = origpitch / 2;

    /* Force calculate pitch without pitchadj */
    voice->root_key = root_pitch_cents;
    pitch_no_adj_50 = fluid_voice_calculate_pitch(voice, key);
    /* Calculate pitch */
    fluid_voice_update_param(voice, GEN_OVERRIDEROOTKEY); /* This sets voice.root_key = root_pitch_cents - pitchadj in faulty fluidsynth */
    pitch_with_adj_50 = fluid_voice_calculate_pitch(voice, key);

    FLUID_LOG(FLUID_INFO,
              "SCALETUNE=50: pitch_no_adj=%.4f, pitch_with_adj=%.4f (should both be equal, diff %.4f)",
              pitch_no_adj_50, pitch_with_adj_50, pitch_with_adj_50 - pitch_no_adj_50);

    TEST_ASSERT(pitch_no_adj_50 == pitch_with_adj_50);
    TEST_ASSERT(pitch_no_adj_50 == 4500);

    /*
     * Test 4
     */
    voice->gen[GEN_SCALETUNE].val = 200;
    voice->root_key = root_pitch_cents;
    pitch_no_adj_50 = fluid_voice_calculate_pitch(voice, key);
    fluid_voice_update_param(voice, GEN_OVERRIDEROOTKEY);
    pitch_with_adj_50 = fluid_voice_calculate_pitch(voice, key);

    FLUID_LOG(FLUID_INFO,
              "SCALETUNE=50: pitch_no_adj=%.4f, pitch_with_adj=%.4f (should both be equal, diff %.4f)",
              pitch_no_adj_50, pitch_with_adj_50, pitch_with_adj_50 - pitch_no_adj_50);
    TEST_ASSERT(pitch_no_adj_50 == pitch_with_adj_50);
    TEST_ASSERT(pitch_no_adj_50 == 0);

    delete_fluid_synth(synth);
    delete_fluid_settings(settings);

    /* Test 5: SF2.04 section 7.10 stereo sample pair right-channel pitch authority & ABA safety */
    {
        /* Build a minimal in-memory SF2 with reciprocal Left (idx 0) <-> Right (idx 1) samples
         * containing identical waveform data, preset 0 (L-then-R zones) and preset 1 (R-then-L zones). */
        unsigned char buf[2048];
        size_t sz = 0;
        size_t riff_size_off, sdta_size_off, pdta_size_off;
        int i, sfid;

        #define PUT_B(v) do { buf[sz++] = (unsigned char)((v) & 0xFF); } while(0)
        #define PUT_W(v) do { unsigned int _w = (unsigned int)(v); PUT_B(_w); PUT_B(_w >> 8); } while(0)
        #define PUT_D(v) do { unsigned int _d = (unsigned int)(v); PUT_W(_d); PUT_W(_d >> 16); } while(0)
        #define PUT_FOURCC(s) do { FLUID_MEMCPY(buf + sz, (s), 4); sz += 4; } while(0)
        #define PUT_NAME20(s) do { \
            size_t _l = FLUID_STRLEN(s); \
            FLUID_MEMSET(buf + sz, 0, 20); \
            FLUID_MEMCPY(buf + sz, (s), _l > 19 ? 19 : _l); \
            sz += 20; \
        } while(0)

        PUT_FOURCC("RIFF");
        riff_size_off = sz;
        PUT_D(0);
        PUT_FOURCC("sfbk");

        /* LIST INFO */
        PUT_FOURCC("LIST");
        PUT_D(4 + 8 + 4 + 8 + 6);
        PUT_FOURCC("INFO");
        PUT_FOURCC("ifil");
        PUT_D(4);
        PUT_W(2);
        PUT_W(4);
        PUT_FOURCC("INAM");
        PUT_D(6);
        FLUID_MEMCPY(buf + sz, "Test\0\0", 6);
        sz += 6;

        /* LIST sdta: 2 identical 128-frame waveforms + 46 zero guard frames each */
        PUT_FOURCC("LIST");
        sdta_size_off = sz;
        PUT_D(0);
        PUT_FOURCC("sdta");
        PUT_FOURCC("smpl");
        PUT_D(2 * (128 + 46) * 2);
        for(i = 0; i < 2; i++)
        {
            int n;
            for(n = 0; n < 128; n++)
            {
                int val = ((n & 15) - 8) * 1800;
                PUT_W((unsigned short)(short)val);
            }
            for(n = 0; n < 46; n++)
            {
                PUT_W(0);
            }
        }
        {
            unsigned int sdta_sz = (unsigned int)(sz - sdta_size_off - 4);
            buf[sdta_size_off] = (unsigned char)(sdta_sz & 0xFF);
            buf[sdta_size_off + 1] = (unsigned char)((sdta_sz >> 8) & 0xFF);
            buf[sdta_size_off + 2] = (unsigned char)((sdta_sz >> 16) & 0xFF);
            buf[sdta_size_off + 3] = (unsigned char)((sdta_sz >> 24) & 0xFF);
        }

        /* LIST pdta */
        PUT_FOURCC("LIST");
        pdta_size_off = sz;
        PUT_D(0);
        PUT_FOURCC("pdta");

        /* phdr: Preset 0 (LR), Preset 1 (RL), EOP (3 * 38 bytes) */
        PUT_FOURCC("phdr");
        PUT_D(3 * 38);
        PUT_NAME20("StereoLR"); PUT_W(0); PUT_W(0); PUT_W(0); PUT_D(0); PUT_D(0); PUT_D(0);
        PUT_NAME20("StereoRL"); PUT_W(1); PUT_W(0); PUT_W(1); PUT_D(0); PUT_D(0); PUT_D(0);
        PUT_NAME20("EOP");      PUT_W(0); PUT_W(0); PUT_W(2); PUT_D(0); PUT_D(0); PUT_D(0);

        /* pbag: 3 * 4 bytes */
        PUT_FOURCC("pbag");
        PUT_D(3 * 4);
        PUT_W(0); PUT_W(0);
        PUT_W(1); PUT_W(0);
        PUT_W(2); PUT_W(0);

        /* pmod: 1 * 10 bytes */
        PUT_FOURCC("pmod");
        PUT_D(10);
        for(i = 0; i < 10; i++) { PUT_B(0); }

        /* pgen: 3 * 4 bytes (GEN_INSTRUMENT = 41) */
        PUT_FOURCC("pgen");
        PUT_D(3 * 4);
        PUT_W(GEN_INSTRUMENT); PUT_W(0);
        PUT_W(GEN_INSTRUMENT); PUT_W(1);
        PUT_W(0); PUT_W(0);

        /* inst: Inst 0 (LR), Inst 1 (RL), EOI (3 * 22 bytes) */
        PUT_FOURCC("inst");
        PUT_D(3 * 22);
        PUT_NAME20("InstLR"); PUT_W(0);
        PUT_NAME20("InstRL"); PUT_W(2);
        PUT_NAME20("EOI");    PUT_W(4);

        /* ibag: 2 zones for Inst 0, 2 zones for Inst 1 + terminal (5 * 4 bytes) */
        PUT_FOURCC("ibag");
        PUT_D(5 * 4);
        PUT_W(0);  PUT_W(0); /* Inst 0 Zone L: gens 0..3 */
        PUT_W(4);  PUT_W(0); /* Inst 0 Zone R: gens 4..10 */
        PUT_W(11); PUT_W(0); /* Inst 1 Zone R: gens 11..17 */
        PUT_W(18); PUT_W(0); /* Inst 1 Zone L: gens 18..21 */
        PUT_W(22); PUT_W(0);

        /* imod: 1 * 10 bytes */
        PUT_FOURCC("imod");
        PUT_D(10);
        for(i = 0; i < 10; i++) { PUT_B(0); }

        /* igen: 23 * 4 bytes. Left has divergent finetune (+43) & samplemode=1;
         * Right has finetune (-19), viblfoToPitch (65), modenvToPitch (90), modenvAttack (-3000). */
        PUT_FOURCC("igen");
        PUT_D(23 * 4);
        /* Inst 0 Left (0..3) */
        PUT_W(GEN_PAN);        PUT_W((unsigned short)(short)-500);
        PUT_W(GEN_FINETUNE);   PUT_W(43);
        PUT_W(GEN_SAMPLEMODE); PUT_W(1);
        PUT_W(GEN_SAMPLEID);   PUT_W(0);
        /* Inst 0 Right (4..10) */
        PUT_W(GEN_PAN);           PUT_W(500);
        PUT_W(GEN_FINETUNE);      PUT_W((unsigned short)(short)-19);
        PUT_W(GEN_VIBLFOTOPITCH); PUT_W(65);
        PUT_W(GEN_MODENVTOPITCH); PUT_W(90);
        PUT_W(GEN_MODENVATTACK);  PUT_W((unsigned short)(short)-3000);
        PUT_W(GEN_SAMPLEMODE);    PUT_W(1);
        PUT_W(GEN_SAMPLEID);      PUT_W(1);
        /* Inst 1 Right (11..17) */
        PUT_W(GEN_PAN);           PUT_W(500);
        PUT_W(GEN_FINETUNE);      PUT_W((unsigned short)(short)-19);
        PUT_W(GEN_VIBLFOTOPITCH); PUT_W(65);
        PUT_W(GEN_MODENVTOPITCH); PUT_W(90);
        PUT_W(GEN_MODENVATTACK);  PUT_W((unsigned short)(short)-3000);
        PUT_W(GEN_SAMPLEMODE);    PUT_W(1);
        PUT_W(GEN_SAMPLEID);      PUT_W(1);
        /* Inst 1 Left (18..21) */
        PUT_W(GEN_PAN);        PUT_W((unsigned short)(short)-500);
        PUT_W(GEN_FINETUNE);   PUT_W(43);
        PUT_W(GEN_SAMPLEMODE); PUT_W(1);
        PUT_W(GEN_SAMPLEID);   PUT_W(0);
        /* Terminal */
        PUT_W(0); PUT_W(0);

        /* shdr: Sample 0 (LEFT, link=1, pitchadj=+25), Sample 1 (RIGHT, link=0, pitchadj=-11), EOS (3 * 46 bytes) */
        PUT_FOURCC("shdr");
        PUT_D(3 * 46);
        PUT_NAME20("LeftSmp");
        PUT_D(0); PUT_D(128); PUT_D(16); PUT_D(112); PUT_D(44100);
        PUT_B(60); PUT_B(25); PUT_W(1); PUT_W(FLUID_SAMPLETYPE_LEFT);

        PUT_NAME20("RightSmp");
        PUT_D(174); PUT_D(174 + 128); PUT_D(174 + 16); PUT_D(174 + 112); PUT_D(44100);
        PUT_B(60); PUT_B((unsigned char)(signed char)-11); PUT_W(0); PUT_W(FLUID_SAMPLETYPE_RIGHT);

        PUT_NAME20("EOS");
        PUT_D(0); PUT_D(0); PUT_D(0); PUT_D(0); PUT_D(0);
        PUT_B(0); PUT_B(0); PUT_W(0); PUT_W(0);

        {
            unsigned int pdta_sz = (unsigned int)(sz - pdta_size_off - 4);
            unsigned int riff_sz = (unsigned int)(sz - 8);
            buf[pdta_size_off] = (unsigned char)(pdta_sz & 0xFF);
            buf[pdta_size_off + 1] = (unsigned char)((pdta_sz >> 8) & 0xFF);
            buf[pdta_size_off + 2] = (unsigned char)((pdta_sz >> 16) & 0xFF);
            buf[pdta_size_off + 3] = (unsigned char)((pdta_sz >> 24) & 0xFF);
            buf[riff_size_off] = (unsigned char)(riff_sz & 0xFF);
            buf[riff_size_off + 1] = (unsigned char)((riff_sz >> 8) & 0xFF);
            buf[riff_size_off + 2] = (unsigned char)((riff_sz >> 16) & 0xFF);
            buf[riff_size_off + 3] = (unsigned char)((riff_sz >> 24) & 0xFF);
        }

        /* Verify both L-then-R (prog 0) and R-then-L (prog 1) zone layouts */
        {
            int prog;
            for(prog = 0; prog < 2; prog++)
            {
                fluid_settings_t *st = new_fluid_settings();
                fluid_synth_t *sy;
                float lbuf[FLUID_BUFSIZE], rbuf[FLUID_BUFSIZE];
                int blk, s;
                char path_buf[64];

                FLUID_SNPRINTF(path_buf, sizeof(path_buf), "stereo_lock_test_%d.sf2", prog);
                {
                    FILE *fp = fopen(path_buf, "wb");
                    TEST_ASSERT(fp != NULL);
                    TEST_ASSERT(fwrite(buf, 1, sz, fp) == sz);
                    fclose(fp);
                }

                TEST_SUCCESS(fluid_settings_setnum(st, "synth.sample-rate", 44100.0));
                TEST_SUCCESS(fluid_settings_setint(st, "synth.reverb.active", 0));
                TEST_SUCCESS(fluid_settings_setint(st, "synth.chorus.active", 0));
                TEST_SUCCESS(fluid_settings_setint(st, "synth.cpu-cores", 2));
                sy = new_fluid_synth(st);
                TEST_ASSERT(sy != NULL);

                sfid = fluid_synth_sfload(sy, path_buf, 1);
                TEST_ASSERT(sfid >= 0);
                TEST_SUCCESS(fluid_synth_program_change(sy, 0, prog));
                TEST_SUCCESS(fluid_synth_noteon(sy, 0, 60, 100));

                for(blk = 0; blk < 80; blk++)
                {
                    if(blk == 20)
                    {
                        TEST_SUCCESS(fluid_synth_pitch_bend(sy, 0, 13500));
                    }
                    else if(blk == 40)
                    {
                        TEST_SUCCESS(fluid_synth_cc(sy, 0, 1, 127));
                    }
                    TEST_SUCCESS(fluid_synth_write_float(sy, FLUID_BUFSIZE, lbuf, 0, 1, rbuf, 0, 1));
                    for(s = 0; s < FLUID_BUFSIZE; s++)
                    {
                        TEST_ASSERT(lbuf[s] == rbuf[s]);
                    }
                }

                /* Single-side voice stealing ABA safety: with polyphony=2, steal one slot of the
                 * active stereo pair with a single voice, then bend pitch on channel 0. */
                TEST_SUCCESS(fluid_synth_set_polyphony(sy, 2));
                {
                    fluid_sfont_t *sf = fluid_synth_get_sfont_by_id(sy, sfid);
                    fluid_defsfont_t *dsf = (fluid_defsfont_t *)fluid_sfont_get_data(sf);
                    fluid_sample_t *first_smp = (fluid_sample_t *)fluid_list_get(dsf->sample);
                    fluid_voice_t *stolen = fluid_synth_alloc_voice(sy, first_smp, 1, 72, 100);
                    TEST_ASSERT(stolen != NULL);
                    fluid_synth_start_voice(sy, stolen);
                }
                TEST_SUCCESS(fluid_synth_pitch_bend(sy, 0, 4096));
                TEST_SUCCESS(fluid_synth_pitch_bend(sy, 1, 12000));
                TEST_SUCCESS(fluid_synth_write_float(sy, FLUID_BUFSIZE, lbuf, 0, 1, rbuf, 0, 1));

                /* polyphony=1: 2nd zone fails allocation; 1st zone must recover deferred pitch cleanly */
                TEST_SUCCESS(fluid_synth_set_polyphony(sy, 1));
                TEST_SUCCESS(fluid_synth_write_float(sy, FLUID_BUFSIZE, lbuf, 0, 1, rbuf, 0, 1));
                TEST_ASSERT(fluid_synth_noteon(sy, 0, 64, 100) == FLUID_FAILED);
                TEST_SUCCESS(fluid_synth_pitch_bend(sy, 0, 8192));
                TEST_SUCCESS(fluid_synth_write_float(sy, FLUID_BUFSIZE, lbuf, 0, 1, rbuf, 0, 1));

                delete_fluid_synth(sy);
                delete_fluid_settings(st);
                remove(path_buf);
            }
        }
    }
    return EXIT_SUCCESS;
}

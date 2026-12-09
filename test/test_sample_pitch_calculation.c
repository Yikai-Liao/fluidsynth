
#include "test.h"
#include "fluidsynth.h"
#include "fluidsynth_priv.h"
#include "fluid_synth.h"
#include "fluid_voice.h"
#include "fluid_chan.h"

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

    /* Test 5: SF2.04 section 7.10 stereo sample pair right-channel pitch lock */
    {
        unsigned char buf[1600];
        size_t sz = 0, pdta_off;
        int i, prog;
        static const unsigned short pbag[] = { 0, 0, 1, 0, 2, 0 };
        static const unsigned short pgen[] = { GEN_INSTRUMENT, 0, GEN_INSTRUMENT, 1, 0, 0 };
        static const unsigned short ibag[] = { 0, 0, 4, 0, 11, 0, 18, 0, 22, 0 };
        static const short igen[] = {
            GEN_PAN, -500, GEN_FINETUNE, 43, GEN_SAMPLEMODE, 1, GEN_SAMPLEID, 0,
            GEN_PAN, 500, GEN_FINETUNE, -19, GEN_VIBLFOTOPITCH, 65, GEN_MODENVTOPITCH, 90, GEN_MODENVATTACK, -3000, GEN_SAMPLEMODE, 1, GEN_SAMPLEID, 1,
            GEN_PAN, 500, GEN_FINETUNE, -19, GEN_VIBLFOTOPITCH, 65, GEN_MODENVTOPITCH, 90, GEN_MODENVATTACK, -3000, GEN_SAMPLEMODE, 1, GEN_SAMPLEID, 1,
            GEN_PAN, -500, GEN_FINETUNE, 43, GEN_SAMPLEMODE, 1, GEN_SAMPLEID, 0,
            0, 0
        };
        static const unsigned char zero10[10] = { 0 };
        #define W_BYTES(p, n) do { FLUID_MEMCPY(buf + sz, (p), (n)); sz += (n); } while(0)
        #define W_U16(v) do { unsigned int _v = (unsigned int)(v); buf[sz++] = (unsigned char)_v; buf[sz++] = (unsigned char)(_v >> 8); } while(0)
        #define W_U32(v) do { unsigned int _d = (unsigned int)(v); W_U16(_d); W_U16(_d >> 16); } while(0)
        #define W_CHUNK(id, p, n) do { W_BYTES((id), 4); W_U32(n); W_BYTES((p), (n)); } while(0)

        FLUID_MEMSET(buf, 0, sizeof(buf));
        W_BYTES("RIFF\0\0\0\0sfbkLIST", 16); W_U32(30);
        W_BYTES("INFOifil\4\0\0\0\2\0\4\0INAM\6\0\0\0Test\0\0", 30);
        W_BYTES("LIST", 4); W_U32(4 + 8 + 2 * 174 * 2); W_BYTES("sdtasmpl", 8); W_U32(2 * 174 * 2);
        for(i = 0; i < 2; i++)
        {
            int n;
            for(n = 0; n < 174; n++)
            {
                W_U16(n < 128 ? ((n & 15) - 8) * 1800 : 0);
            }
        }
        W_BYTES("LIST", 4); pdta_off = sz; W_U32(0); W_BYTES("pdta", 4);
        W_BYTES("phdr", 4); W_U32(3 * 38);
        for(i = 0; i < 3; i++)
        {
            sz += 20; W_U16(i == 1 ? 1 : 0); W_U16(0); W_U16(i); sz += 12;
        }
        W_CHUNK("pbag", pbag, sizeof(pbag));
        W_CHUNK("pmod", zero10, sizeof(zero10));
        W_CHUNK("pgen", pgen, sizeof(pgen));
        W_BYTES("inst", 4); W_U32(3 * 22);
        for(i = 0; i < 3; i++)
        {
            buf[sz] = (unsigned char)('A' + i); sz += 20; W_U16(i * 2);
        }
        W_CHUNK("ibag", ibag, sizeof(ibag));
        W_CHUNK("imod", zero10, sizeof(zero10));
        W_BYTES("igen", 4); W_U32(sizeof(igen));
        for(i = 0; i < (int)FLUID_N_ELEMENTS(igen); i++)
        {
            W_U16((unsigned short)igen[i]);
        }
        W_BYTES("shdr", 4); W_U32(3 * 46);
        for(i = 0; i < 3; i++)
        {
            unsigned int base = (i == 1) ? 174U : 0U;
            buf[sz] = (unsigned char)('L' + i); sz += 20;
            W_U32(i < 2 ? base : 0); W_U32(i < 2 ? base + 128 : 0);
            W_U32(i < 2 ? base + 16 : 0); W_U32(i < 2 ? base + 112 : 0);
            W_U32(i < 2 ? 44100 : 0);
            buf[sz++] = (unsigned char)(i < 2 ? 60 : 0);
            buf[sz++] = (unsigned char)(i == 0 ? 25 : (i == 1 ? (unsigned char)-11 : 0));
            W_U16(i == 0 ? 1 : 0);
            W_U16(i == 0 ? FLUID_SAMPLETYPE_LEFT : (i == 1 ? FLUID_SAMPLETYPE_RIGHT : 0));
        }
        {
            unsigned int pdta_sz = (unsigned int)(sz - pdta_off - 4), riff_sz = (unsigned int)(sz - 8);
            for(i = 0; i < 4; i++)
            {
                buf[pdta_off + i] = (unsigned char)(pdta_sz >> (i * 8));
                buf[4 + i] = (unsigned char)(riff_sz >> (i * 8));
            }
        }

        for(prog = 0; prog < 2; prog++)
        {
            fluid_settings_t *st = new_fluid_settings();
            fluid_synth_t *sy;
            float lbuf[FLUID_BUFSIZE], rbuf[FLUID_BUFSIZE];
            int blk, s, sfid;
            FILE *fp = fopen("stereo_lock_test.sf2", "wb");
            TEST_ASSERT(fp != NULL && fwrite(buf, 1, sz, fp) == sz);
            fclose(fp);

            TEST_SUCCESS(fluid_settings_setint(st, "synth.reverb.active", 0));
            TEST_SUCCESS(fluid_settings_setint(st, "synth.chorus.active", 0));
            TEST_SUCCESS(fluid_settings_setint(st, "synth.cpu-cores", 2));
            sy = new_fluid_synth(st);
            sfid = fluid_synth_sfload(sy, "stereo_lock_test.sf2", 1);
            TEST_ASSERT(sfid >= 0);
            TEST_SUCCESS(fluid_synth_program_change(sy, 0, prog));
            TEST_SUCCESS(fluid_synth_noteon(sy, 0, 60, 100));
            for(blk = 0; blk < 60; blk++)
            {
                if(blk == 15)
                {
                    TEST_SUCCESS(fluid_synth_pitch_bend(sy, 0, 13500));
                }
                if(blk == 30)
                {
                    TEST_SUCCESS(fluid_synth_cc(sy, 0, 1, 127));
                }
                TEST_SUCCESS(fluid_synth_write_float(sy, FLUID_BUFSIZE, lbuf, 0, 1, rbuf, 0, 1));
                for(s = 0; s < FLUID_BUFSIZE; s++)
                {
                    TEST_ASSERT(lbuf[s] == rbuf[s]);
                }
            }
            TEST_SUCCESS(fluid_synth_set_polyphony(sy, 1));
            TEST_SUCCESS(fluid_synth_pitch_bend(sy, 0, 4096));
            TEST_SUCCESS(fluid_synth_write_float(sy, FLUID_BUFSIZE, lbuf, 0, 1, rbuf, 0, 1));
            delete_fluid_synth(sy);
            delete_fluid_settings(st);
            remove("stereo_lock_test.sf2");
        }
    }

    return EXIT_SUCCESS;
}

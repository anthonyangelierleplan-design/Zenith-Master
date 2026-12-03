// Zenith Rack - etape 0 : prototype sur plaque d'essai
// Une Daisy Seed fait tourner le moteur de Zenith (OTT 3 bandes + EQ + limiteur), le meme code que le plugin.
// 6 potards : INTENSITY, DEPTH, TIME, LOW, MID, HIGH. Le compresseur est coupe (il sera analogique dans le rack).
// Le port USB affiche la charge du processeur et la position des potards (moniteur serie, 115200 bauds).

#include "daisy_seed.h"
#include "../../Source/Master.h"

using namespace daisy;
using namespace daisy::seed;

static DaisySeed hw;
static tn::Master master;
static CpuLoadMeter cpu;

static float live[tn::kNumP];          // reglages utilises par l'audio
static float pending[tn::kNumP];       // reglages prepares par la boucle principale
static volatile bool havePending = false;

static void AudioCallback (AudioHandle::InputBuffer in, AudioHandle::OutputBuffer out, size_t size)
{
    cpu.OnBlockStart();
    if (havePending)
    {
        for (int i = 0; i < tn::kNumP; ++i) live[i] = pending[i];
        master.setParams (live);
        havePending = false;
    }
    for (size_t i = 0; i < size; ++i) { out[0][i] = in[0][i]; out[1][i] = in[1][i]; }
    master.process (out[0], out[1], (int) size);
    cpu.OnBlockEnd();
}

// quantite d'OTT par bande : 0 = rien, 0.5 = reglage d'usine, 1 = double
static void setBand (float* p, int down, int up, float amount)
{
    const auto* d = tn::paramDefs();
    p[down] = std::min (1.f, d[down].def * 2.f * amount);
    p[up]   = std::min (1.f, d[up].def * 2.f * amount);
}

int main()
{
    hw.Init();
    hw.SetAudioBlockSize (48);
    hw.SetAudioSampleRate (SaiHandle::Config::SampleRate::SAI_48KHZ);

    // 6 potards lineaires 10 k : extremites sur 3V3A (broche 21) et AGND (broche 20), curseurs sur A0..A5 (broches 22 a 27)
    AdcChannelConfig adc[6];
    const Pin pins[6] { A0, A1, A2, A3, A4, A5 };
    for (int i = 0; i < 6; ++i) adc[i].InitSingle (pins[i]);
    hw.adc.Init (adc, 6);
    hw.adc.Start();

    const auto* d = tn::paramDefs();
    for (int i = 0; i < tn::kNumP; ++i) live[i] = pending[i] = d[i].def;
    live[tn::p_cmpOn] = pending[tn::p_cmpOn] = 0.f;            // compresseur analogique plus tard
    live[tn::p_intensity] = pending[tn::p_intensity] = 0.f;    // demarrage neutre

    master.prepare (hw.AudioSampleRate());
    master.setParams (live);
    cpu.Init (hw.AudioSampleRate(), hw.AudioBlockSize());

    hw.StartLog (false);
    hw.StartAudio (AudioCallback);

    float smooth[6] {}, sent[6] { -1.f, -1.f, -1.f, -1.f, -1.f, -1.f };
    uint32_t lastLog = System::GetNow();
    bool led = false;
    for (;;)
    {
        bool changed = false;
        for (int i = 0; i < 6; ++i)
        {
            smooth[i] += 0.15f * (hw.adc.GetFloat (i) - smooth[i]);       // lisse le bruit des potards
            if (std::fabs (smooth[i] - sent[i]) > 0.004f) { sent[i] = smooth[i]; changed = true; }
        }
        if (changed && ! havePending)
        {
            float p[tn::kNumP];
            for (int i = 0; i < tn::kNumP; ++i) p[i] = live[i];
            p[tn::p_intensity] = sent[0];
            p[tn::p_ottDepth]  = sent[1];
            p[tn::p_ottAtk]    = sent[2];                                  // TIME : attaque et release ensemble
            p[tn::p_ottRel]    = sent[2];
            setBand (p, tn::p_dL, tn::p_uL, sent[3]);
            setBand (p, tn::p_dM, tn::p_uM, sent[4]);
            setBand (p, tn::p_dH, tn::p_uH, sent[5]);
            for (int i = 0; i < tn::kNumP; ++i) pending[i] = p[i];
            havePending = true;
        }
        if (System::GetNow() - lastLog > 500)
        {
            lastLog = System::GetNow();
            led = ! led;
            hw.SetLed (led);
            hw.PrintLine ("CPU moy " FLT_FMT (1) " %% max " FLT_FMT (1) " %% | INT " FLT_FMT (2) " DEPTH " FLT_FMT (2) " TIME " FLT_FMT (2)
                          " LOW " FLT_FMT (2) " MID " FLT_FMT (2) " HIGH " FLT_FMT (2) " | GR lim " FLT_FMT (1) " dB",
                          FLT_VAR (1, cpu.GetAvgCpuLoad() * 100.f), FLT_VAR (1, cpu.GetMaxCpuLoad() * 100.f),
                          FLT_VAR (2, sent[0]), FLT_VAR (2, sent[1]), FLT_VAR (2, sent[2]),
                          FLT_VAR (2, sent[3]), FLT_VAR (2, sent[4]), FLT_VAR (2, sent[5]), FLT_VAR (1, master.limGr.load()));
        }
        System::Delay (2);
    }
}

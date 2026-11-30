#pragma once
#include "Processing/EffectsEngine.h"

namespace mhat
{
    // Orden de disparo de un golpe (con sus parametros individuales).
    struct TriggerParams
    {
        int slot = 0;
        float velocity = 1.0f;      // 0..1
        float volumeDb = 0.0f;      // <= -60 = silencio
        float pan = 0.0f;           // -100..100
        float pitchSemis = 0.0f;    // semitonos
        float fineCents = 0.0f;     // cents

        // Fase 5: procesamiento por golpe
        float startPct = 0.0f;      // 0..1
        float lengthPct = 100.0f;   // 1..200%
        bool reverse = false;
        bool fxBypass = false;

        // Compressor
        float compThresholdDb = 0.0f;
        float compRatio = 4.0f;
        float compAttackMs = 1.0f;
        float compReleaseMs = 50.0f;
        float compKneeDb = 6.0f;
        float compMakeupGainDb = 0.0f;
        bool compEnabled = false;

        // EQ
        float eqLowFreq = 200.0f;
        float eqLowGainDb = 0.0f;
        float eqLowQ = 1.0f;
        bool eqLowEnabled = false;
        float eqMidFreq = 1000.0f;
        float eqMidGainDb = 0.0f;
        float eqMidQ = 1.0f;
        bool eqMidEnabled = false;
        float eqHighFreq = 5000.0f;
        float eqHighGainDb = 0.0f;
        float eqHighQ = 1.0f;
        bool eqHighEnabled = false;

        // Saturation
        int satType = 0;            // 0=SoftClip, 1=HardClip, 2=Tube, 3=Tape, 4=WaveShaper
        float satDrive = 1.0f;
        float satMix = 1.0f;
        float satOutputGainDb = 0.0f;
        bool satEnabled = false;

        void applyToEffects (EffectsEngine::Params& e) const noexcept
        {
            e.pitchSemis = pitchSemis;
            e.fineCents = fineCents;
            e.startPct = startPct;
            e.lengthPct = lengthPct;
            e.reverse = reverse;
            e.fxBypass = fxBypass;

            e.compressor.thresholdDb = compThresholdDb;
            e.compressor.ratio = compRatio;
            e.compressor.attackMs = compAttackMs;
            e.compressor.releaseMs = compReleaseMs;
            e.compressor.kneeDb = compKneeDb;
            e.compressor.makeupGainDb = compMakeupGainDb;
            e.compressor.enabled = compEnabled;

            e.eq.low.freq = eqLowFreq;
            e.eq.low.gainDb = eqLowGainDb;
            e.eq.low.q = eqLowQ;
            e.eq.low.enabled = eqLowEnabled;
            e.eq.mid.freq = eqMidFreq;
            e.eq.mid.gainDb = eqMidGainDb;
            e.eq.mid.q = eqMidQ;
            e.eq.mid.enabled = eqMidEnabled;
            e.eq.high.freq = eqHighFreq;
            e.eq.high.gainDb = eqHighGainDb;
            e.eq.high.q = eqHighQ;
            e.eq.high.enabled = eqHighEnabled;

            e.saturation.type = static_cast<Saturation::Type> (juce::jlimit (0, 4, satType));
            e.saturation.drive = satDrive;
            e.saturation.mix = satMix;
            e.saturation.outputGainDb = satOutputGainDb;
            e.saturation.enabled = satEnabled;
        }
    };

    // Golpe programado dentro del bloque de audio actual.
    struct ScheduledHit
    {
        int offset = 0;            // muestra dentro del bloque
        TriggerParams params;
    };

    // Informacion de transporte que da el host (FL Studio).
    struct TransportInfo
    {
        bool playing = false;
        bool hasPpq = false;
        double ppq = 0.0;          // posicion en negras
        bool hasBpm = false;
        double bpm = 120.0;
    };
}

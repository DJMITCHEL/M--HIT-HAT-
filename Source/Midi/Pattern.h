#pragma once
#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

// Modelo de patrones de M-HAT. Solo biblioteca estandar (se prueba sin JUCE).
namespace mhat
{
    constexpr int kPPQ = 960;                 // resolucion interna (ticks por negra)
    constexpr int kBarTicks = kPPQ * 4;       // compas 4/4
    constexpr int kMaxSlots = 92;             // notas MIDI 36..127
    constexpr int kMaxBars = 32;
    constexpr int kFirstNote = 36;

    struct Hit
    {
        int id = 0;
        int tick = 0;              // 0 .. longitud del patron - 1
        int length = 240;          // ticks
        int slot = 0;              // 0..91
        int note = 60;             // nota original del MIDI importado
        int velocity = 100;        // 1..127
        float volumeDb = 0.0f;     // -60 (silencio) .. +6
        float pan = 0.0f;          // -100 .. 100
        float pitch = 0.0f;        // -24 .. 24 semitonos
        float fine = 0.0f;         // -100 .. 100 cents

        // Fase 5: procesamiento por golpe
        float start = 0.0f;        // 0..1   (inicio del sample recortado)
        float lengthPct = 100.0f;  // %      (duracion: 1..200%)
        bool reverse = false;      // revertir sample
        bool mute = false;
        bool solo = false;
        bool fxBypass = false;     // bypass de todos los efectos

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
        int satType = 0;           // 0=SoftClip, 1=HardClip, 2=Tube, 3=Tape, 4=WaveShaper
        float satDrive = 1.0f;
        float satMix = 1.0f;
        float satOutputGainDb = 0.0f;
        bool satEnabled = false;
    };

    struct Pattern
    {
        std::string name = "Pattern";
        int bars = 4;
        double sourceBpm = 0.0;    // tempo del MIDI importado (informativo)
        int nextId = 1;
        std::vector<Hit> hits;

        int lengthTicks() const noexcept { return bars * kBarTicks; }

        int add (Hit h)
        {
            h.id = nextId++;
            hits.push_back (h);
            return h.id;
        }

        void sort()
        {
            std::stable_sort (hits.begin(), hits.end(), [] (const Hit& a, const Hit& b)
            {
                return a.tick != b.tick ? a.tick < b.tick : a.slot < b.slot;
            });
        }

        Hit* find (int id)
        {
            for (auto& h : hits)
                if (h.id == id) return &h;
            return nullptr;
        }

        const Hit* find (int id) const
        {
            for (const auto& h : hits)
                if (h.id == id) return &h;
            return nullptr;
        }
    };

    // Version inmutable que lee el hilo de audio.
    struct PlayPattern
    {
        std::vector<Hit> hits;     // ordenados por tick
        int lengthTicks = kBarTicks * 4;
        bool anySolo = false;
    };

    inline PlayPattern makePlayPattern (const Pattern& p)
    {
        PlayPattern pp;
        pp.hits = p.hits;
        std::stable_sort (pp.hits.begin(), pp.hits.end(), [] (const Hit& a, const Hit& b) { return a.tick < b.tick; });
        pp.lengthTicks = p.lengthTicks();
        for (const auto& h : pp.hits)
            if (h.solo) { pp.anySolo = true; break; }
        return pp;
    }
}

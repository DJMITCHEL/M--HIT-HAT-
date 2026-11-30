#pragma once

namespace mhat
{
    // Orden de disparo de un golpe (con sus parametros individuales).
    struct TriggerParams
    {
        int slot = 0;
        float velocity = 1.0f;     // 0..1
        float volumeDb = 0.0f;     // <= -60 = silencio
        float pan = 0.0f;          // -100..100
        float pitchSemis = 0.0f;   // semitonos
        float fineCents = 0.0f;    // cents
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

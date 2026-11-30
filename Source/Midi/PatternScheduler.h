#pragma once
#include <cmath>
#include "Pattern.h"

namespace mhat
{
    // Llama a f(t, hit) por cada golpe cuyo instante t (en negras, con bucle del patron)
    // cae en [startQ, endQ). Los golpes salen en orden temporal.
    template <typename F>
    void forEachHitInRange (const PlayPattern& p, double startQ, double endQ, F&& f)
    {
        if (p.hits.empty() || p.lengthTicks <= 0 || endQ <= startQ)
            return;

        if (startQ < 0.0)
            startQ = 0.0;

        const double Lq = (double) p.lengthTicks / (double) kPPQ;
        long long k = (long long) std::floor (startQ / Lq);

        for (; (double) k * Lq < endQ; ++k)
        {
            for (const auto& h : p.hits)
            {
                const double t = (double) k * Lq + (double) h.tick / (double) kPPQ;
                if (t >= endQ) break;
                if (t >= startQ) f (t, h);
            }
        }
    }

    // Evita golpes duplicados o perdidos entre bloques consecutivos.
    struct PlayCursor
    {
        bool valid = false;
        double lastEnd = 0.0;

        double begin (double hostStart, double tolerance) const noexcept
        {
            return (valid && std::fabs (hostStart - lastEnd) <= tolerance) ? lastEnd : hostStart;
        }
        void end (double e) noexcept { valid = true; lastEnd = e; }
        void reset() noexcept { valid = false; }
    };
}

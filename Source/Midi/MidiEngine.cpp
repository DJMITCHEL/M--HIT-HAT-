#include "MidiEngine.h"
#include <algorithm>
#include <cmath>

namespace mhat
{
    int MidiEngine::process (const TransportInfo& ti, int numSamples, double sr) noexcept
    {
        handoff.poll();

        bool run = false;
        double bpm = manualBpm.load();
        double hostStart = 0.0;

        if (internalPlay.load())
        {
            if (! wasInternal) { internalQ = 0.0; cursor.reset(); wasInternal = true; }
            if (followHost.load() && ti.hasBpm && ti.bpm > 0.0) bpm = ti.bpm;
            hostStart = internalQ;
            run = true;
        }
        else
        {
            if (wasInternal) { wasInternal = false; cursor.reset(); }

            if (ti.playing)
            {
                if (ti.hasBpm && ti.bpm > 0.0) bpm = ti.bpm;
                hostStart = ti.hasPpq ? std::max (0.0, ti.ppq) : (cursor.valid ? cursor.lastEnd : 0.0);
                run = true;
            }
            else
            {
                cursor.reset();
            }
        }

        currentBpm.store (bpm);

        if (! run || sr <= 0.0 || numSamples <= 0 || bpm <= 0.0)
            return 0;

        const double durQ = (double) numSamples * bpm / (60.0 * sr);
        const double startQ = cursor.begin (hostStart, 0.002);
        const double endQ = startQ + durQ;
        const double spd = std::min (4.0, std::max (0.25, speed.load()));

        int count = 0;
        const PlayPattern* pp = handoff.get();

        if (pp != nullptr && ! pp->hits.empty())
        {
            const double p0 = startQ * spd;
            const double p1 = endQ * spd;

            forEachHitInRange (*pp, p0, p1, [&] (double t, const Hit& h)
            {
                if (count >= kMaxScheduled || h.mute || (pp->anySolo && ! h.solo))
                    return;

                const double offQ = t / spd - startQ;
                int off = (int) (offQ * 60.0 / bpm * sr);
                off = std::max (0, std::min (numSamples - 1, off));

                ScheduledHit& s = buf[(std::size_t) count++];
                s.offset = off;
                s.params.slot = h.slot;
                s.params.velocity = (float) h.velocity / 127.0f;
                s.params.volumeDb = h.volumeDb;
                s.params.pan = h.pan;
                s.params.pitchSemis = h.pitch;
                s.params.fineCents = h.fine;
            });

            const double Lq = (double) pp->lengthTicks / (double) kPPQ;
            displayQ.store (std::fmod (p0, Lq));
        }

        cursor.end (endQ);
        internalQ = endQ;
        return count;
    }
}

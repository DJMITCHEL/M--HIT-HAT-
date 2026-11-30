#include "PatternOps.h"
#include <cmath>

namespace mhat::ops
{
    namespace
    {
        struct Rng
        {
            std::uint32_t s;
            explicit Rng (std::uint32_t seed) : s (seed != 0 ? seed : 0x9E3779B9u) {}
            std::uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
            double uni() { return (double) next() / 4294967296.0; }
            int range (int lo, int hi) { return lo + (int) (uni() * (double) (hi - lo + 1)); }
        };

        int clampi (int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

        bool has (const Ids& v, int id) { return std::find (v.begin(), v.end(), id) != v.end(); }

        bool extendBarsFor (Pattern& p, int tick)
        {
            if (tick < 0) return false;
            const int need = tick / kBarTicks + 1;
            if (need > kMaxBars) return false;
            if (need > p.bars) p.bars = need;
            return true;
        }

        bool freeSpot (const Pattern& p, int slot, int tick)
        {
            for (const auto& h : p.hits)
                if (h.slot == slot && h.tick == tick) return false;
            return true;
        }
    }

    Ids addHit (Pattern& p, int tick, int slot, int velocity, int length)
    {
        if (tick < 0 || tick >= p.lengthTicks() || slot < 0 || slot >= kMaxSlots)
            return {};

        Hit h;
        h.tick = tick;
        h.slot = slot;
        h.velocity = clampi (velocity, 1, 127);
        h.length = std::max (1, length);
        const int id = p.add (h);
        p.sort();
        return { id };
    }

    void deleteHits (Pattern& p, const Ids& ids)
    {
        p.hits.erase (std::remove_if (p.hits.begin(), p.hits.end(),
                                      [&] (const Hit& h) { return has (ids, h.id); }),
                      p.hits.end());
    }

    void moveHits (Pattern& p, const Ids& ids, int dTick, int dSlot)
    {
        int minT = 1 << 30, maxT = -1, minS = 1 << 30, maxS = -1;
        for (const auto& h : p.hits)
            if (has (ids, h.id))
            {
                minT = std::min (minT, h.tick); maxT = std::max (maxT, h.tick);
                minS = std::min (minS, h.slot); maxS = std::max (maxS, h.slot);
            }
        if (maxT < 0) return;

        dTick = clampi (dTick, -minT, p.lengthTicks() - 1 - maxT);
        dSlot = clampi (dSlot, -minS, kMaxSlots - 1 - maxS);

        for (auto& h : p.hits)
            if (has (ids, h.id)) { h.tick += dTick; h.slot += dSlot; }
        p.sort();
    }

    void quantize (Pattern& p, const Ids& ids, int grid, int strength)
    {
        if (grid <= 0) return;
        strength = clampi (strength, 0, 100);
        for (auto& h : p.hits)
            if (has (ids, h.id))
            {
                const int q = ((h.tick + grid / 2) / grid) * grid;
                h.tick += (int) std::lround ((double) (q - h.tick) * strength / 100.0);
                h.tick = clampi (h.tick, 0, p.lengthTicks() - 1);
            }
        p.sort();
    }

    void swing (Pattern& p, const Ids& ids, int pct, int grid)
    {
        if (grid <= 0) return;
        pct = clampi (pct, 0, 50);
        const int shift = grid * pct / 100;
        for (auto& h : p.hits)
            if (has (ids, h.id) && h.tick % grid == 0 && (h.tick / grid) % 2 == 1)
                h.tick = clampi (h.tick + shift, 0, p.lengthTicks() - 1);
        p.sort();
    }

    void humanize (Pattern& p, const Ids& ids, int maxTicks, int maxVel, std::uint32_t seed)
    {
        Rng rng (seed);
        for (auto& h : p.hits)
            if (has (ids, h.id))
            {
                h.tick = clampi (h.tick + rng.range (-maxTicks, maxTicks), 0, p.lengthTicks() - 1);
                h.velocity = clampi (h.velocity + rng.range (-maxVel, maxVel), 1, 127);
            }
        p.sort();
    }

    Ids roll (Pattern& p, int hitId, int span, int div, RollShape shape)
    {
        Ids created;
        const Hit* base = p.find (hitId);
        if (base == nullptr || div <= 0 || span < div * 2)
            return created;

        const Hit proto = *base;
        const int n = span / div;
        const int baseVel = proto.velocity;

        auto velFor = [&] (int i)
        {
            const double f = (double) i / (double) (n - 1);
            switch (shape)
            {
                case RollShape::Crescendo:   return clampi ((int) std::lround (baseVel * (0.45 + 0.55 * f)), 1, 127);
                case RollShape::Decrescendo: return clampi ((int) std::lround (baseVel * (1.0 - 0.55 * f)), 1, 127);
                default:                     return baseVel;
            }
        };

        if (Hit* b = p.find (hitId))
            b->velocity = velFor (0);

        for (int i = 1; i < n; ++i)
        {
            const int t = proto.tick + i * div;
            if (t >= p.lengthTicks() || ! freeSpot (p, proto.slot, t))
                continue;
            Hit h = proto;
            h.tick = t;
            h.velocity = velFor (i);
            created.push_back (p.add (h));
        }
        p.sort();
        return created;
    }

    Ids stutter (Pattern& p, const Ids& ids, int repeats, int div, int decayPct)
    {
        Ids created;
        if (repeats <= 0 || div <= 0) return created;
        decayPct = clampi (decayPct, 0, 90);

        std::vector<Hit> src;
        for (const auto& h : p.hits)
            if (has (ids, h.id)) src.push_back (h);

        for (const auto& s : src)
            for (int k = 1; k <= repeats; ++k)
            {
                const int t = s.tick + k * div;
                if (t >= p.lengthTicks() || ! freeSpot (p, s.slot, t)) continue;
                Hit h = s;
                h.tick = t;
                h.velocity = clampi ((int) std::lround (s.velocity * std::pow (1.0 - decayPct / 100.0, k)), 1, 127);
                created.push_back (p.add (h));
            }
        p.sort();
        return created;
    }

    Ids triplet (Pattern& p, const Ids& ids, int span)
    {
        Ids created;
        if (span < 3) return created;

        std::vector<Hit> src;
        for (const auto& h : p.hits)
            if (has (ids, h.id)) src.push_back (h);

        deleteHits (p, ids);

        for (const auto& s : src)
            for (int k = 0; k < 3; ++k)
            {
                const int t = s.tick + (int) std::lround ((double) span * k / 3.0);
                if (t >= p.lengthTicks()) continue;
                Hit h = s;
                h.tick = t;
                created.push_back (p.add (h));
            }
        p.sort();
        return created;
    }

    Ids repeat (Pattern& p, const Ids& ids, int times, int offset)
    {
        Ids created;
        if (times <= 0 || offset <= 0) return created;

        std::vector<Hit> src;
        for (const auto& h : p.hits)
            if (has (ids, h.id)) src.push_back (h);

        for (int k = 1; k <= times; ++k)
            for (const auto& s : src)
            {
                const int t = s.tick + k * offset;
                if (! extendBarsFor (p, t)) continue;
                Hit h = s;
                h.tick = t;
                created.push_back (p.add (h));
            }
        p.sort();
        return created;
    }

    Pattern variation (const Pattern& in, std::uint32_t seed, int intensity)
    {
        Rng rng (seed);
        intensity = clampi (intensity, 0, 100);
        const double k = intensity / 100.0;

        Pattern p = in;
        p.name = in.name + " var";

        const auto original = p.hits;
        Ids toDelete;

        for (auto& h : p.hits)
        {
            const int jitter = (int) std::lround (k * 30.0);
            h.velocity = clampi (h.velocity + rng.range (-jitter, jitter), 1, 127);
            if (h.velocity < 85 && rng.uni() < k * 0.15)
                toDelete.push_back (h.id);
        }
        deleteHits (p, toDelete);

        for (const auto& o : original)
            if (rng.uni() < k * 0.2)
            {
                const int t = o.tick + kPPQ / 8;     // 1/32 despues
                if (t >= p.lengthTicks() || ! freeSpot (p, o.slot, t)) continue;
                Hit g = o;
                g.tick = t;
                g.velocity = clampi (rng.range (35, 65), 1, std::max (1, o.velocity));
                p.add (g);
            }
        p.sort();
        return p;
    }

    void combine (Pattern& dst, const Pattern& src, bool append)
    {
        const int offset = append ? dst.bars * kBarTicks : 0;
        const int newBars = append ? std::min (kMaxBars, dst.bars + src.bars)
                                   : std::max (dst.bars, src.bars);
        dst.bars = newBars;

        for (const auto& s : src.hits)
        {
            const int t = s.tick + offset;
            if (t >= dst.lengthTicks()) continue;
            Hit h = s;
            h.tick = t;
            dst.add (h);
        }
        dst.sort();
    }

    std::vector<Hit> copyHits (const Pattern& p, const Ids& ids)
    {
        std::vector<Hit> clip;
        for (const auto& h : p.hits)
            if (has (ids, h.id)) clip.push_back (h);
        return clip;
    }

    Ids pasteHits (Pattern& p, const std::vector<Hit>& clip, int atTick)
    {
        Ids created;
        if (clip.empty()) return created;

        int base = clip.front().tick;
        for (const auto& h : clip) base = std::min (base, h.tick);

        for (const auto& c : clip)
        {
            const int t = atTick + (c.tick - base);
            if (! extendBarsFor (p, t)) continue;
            Hit h = c;
            h.tick = t;
            created.push_back (p.add (h));
        }
        p.sort();
        return created;
    }

    void scaleTime (Pattern& p, double factor)
    {
        if (factor <= 0.0) return;

        const int newBars = clampi ((int) std::ceil ((double) p.bars * factor - 1e-9), 1, kMaxBars);
        p.bars = newBars;

        Ids drop;
        for (auto& h : p.hits)
        {
            h.tick = (int) std::lround ((double) h.tick * factor);
            h.length = std::max (1, (int) std::lround ((double) h.length * factor));
            if (h.tick >= p.lengthTicks()) drop.push_back (h.id);
        }
        deleteHits (p, drop);
        p.sort();
    }
}

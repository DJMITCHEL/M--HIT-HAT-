#include "MidiFileIO.h"
#include <cmath>
#include <cstring>

namespace mhat
{
    namespace
    {
        struct Raw { long long tick; long long len; int note; int vel; };
        struct Pending { long long tick; int vel; };

        std::uint32_t be16 (const std::uint8_t* d) { return (std::uint32_t) ((d[0] << 8) | d[1]); }
        std::uint32_t be32 (const std::uint8_t* d) { return ((std::uint32_t) d[0] << 24) | ((std::uint32_t) d[1] << 16) | ((std::uint32_t) d[2] << 8) | d[3]; }

        bool readVlq (const std::uint8_t* d, std::size_t end, std::size_t& i, std::uint32_t& out)
        {
            out = 0;
            for (int k = 0; k < 4; ++k)
            {
                if (i >= end) return false;
                const std::uint8_t b = d[i++];
                out = (out << 7) | (b & 0x7F);
                if (! (b & 0x80)) return true;
            }
            return false;
        }

        int clampi (int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

        void put16 (std::vector<std::uint8_t>& o, std::uint32_t v) { o.push_back ((std::uint8_t) (v >> 8)); o.push_back ((std::uint8_t) v); }
        void put32 (std::vector<std::uint8_t>& o, std::uint32_t v) { for (int s = 24; s >= 0; s -= 8) o.push_back ((std::uint8_t) (v >> s)); }

        void putVlq (std::vector<std::uint8_t>& o, std::uint32_t v)
        {
            std::uint8_t tmp[5]; int n = 0;
            tmp[n++] = (std::uint8_t) (v & 0x7F);
            while ((v >>= 7) != 0) tmp[n++] = (std::uint8_t) ((v & 0x7F) | 0x80);
            while (n > 0) o.push_back (tmp[--n]);
        }
    }

    ImportResult importSmf (const std::uint8_t* d, std::size_t n, const ImportOptions& opt)
    {
        ImportResult r;

        if (d == nullptr || n < 14 || std::memcmp (d, "MThd", 4) != 0)
        {
            r.error = "No es un archivo MIDI valido.";
            return r;
        }

        const std::uint32_t headLen = be32 (d + 4);
        if (headLen < 6 || 8 + (std::size_t) headLen > n)
        {
            r.error = "Cabecera MIDI danada.";
            return r;
        }

        const int numTracks = (int) be16 (d + 10);
        const int division = (int) be16 (d + 12);
        if (division & 0x8000) { r.error = "MIDI con tiempo SMPTE no soportado."; return r; }
        if (division == 0)     { r.error = "Resolucion MIDI invalida."; return r; }
        r.sourcePPQ = division;

        std::vector<Raw> raws;
        double firstTempo = 0.0;
        std::size_t pos = 8 + (std::size_t) headLen;

        for (int t = 0; t < numTracks; ++t)
        {
            if (pos + 8 > n) break;
            const std::uint32_t len = be32 (d + pos + 4);
            const bool isTrack = std::memcmp (d + pos, "MTrk", 4) == 0;
            std::size_t i = pos + 8;
            std::size_t end = i + (std::size_t) len;
            if (end > n) end = n;
            pos = i + (std::size_t) len;
            if (! isTrack) continue;

            long long tick = 0;
            int running = 0;
            std::vector<std::vector<Pending>> pending (16 * 128);

            while (i < end)
            {
                std::uint32_t dt;
                if (! readVlq (d, end, i, dt)) break;
                tick += dt;
                if (i >= end) break;

                int status = d[i];

                if (status == 0xFF)
                {
                    if (i + 2 > end) break;
                    const int type = d[i + 1];
                    i += 2;
                    std::uint32_t l;
                    if (! readVlq (d, end, i, l) || i + l > end) break;
                    if (type == 0x51 && l == 3 && firstTempo == 0.0)
                    {
                        const std::uint32_t us = ((std::uint32_t) d[i] << 16) | ((std::uint32_t) d[i + 1] << 8) | d[i + 2];
                        if (us > 0) firstTempo = 60000000.0 / (double) us;
                    }
                    i += l;
                }
                else if (status == 0xF0 || status == 0xF7)
                {
                    ++i;
                    std::uint32_t l;
                    if (! readVlq (d, end, i, l) || i + l > end) break;
                    i += l;
                }
                else
                {
                    if (status & 0x80) { running = status; ++i; }
                    else status = running;
                    if (status < 0x80) break;

                    const int type = status & 0xF0;
                    const int ch = status & 0x0F;
                    const int need = (type == 0xC0 || type == 0xD0) ? 1 : 2;
                    if (i + (std::size_t) need > end) break;
                    const int a = d[i];
                    const int b = need == 2 ? d[i + 1] : 0;
                    i += (std::size_t) need;

                    if (type == 0x90 && b > 0)
                        pending[(std::size_t) (ch * 128 + a)].push_back ({ tick, b });
                    else if (type == 0x80 || (type == 0x90 && b == 0))
                    {
                        auto& q = pending[(std::size_t) (ch * 128 + a)];
                        if (! q.empty())
                        {
                            const Pending on = q.front();
                            q.erase (q.begin());
                            raws.push_back ({ on.tick, tick - on.tick, a, on.vel });
                        }
                    }
                }
            }

            for (int k = 0; k < 16 * 128; ++k)
                for (const auto& on : pending[(std::size_t) k])
                    raws.push_back ({ on.tick, 0, k % 128, on.vel });
        }

        if (raws.empty())
        {
            r.error = "El archivo no contiene notas.";
            return r;
        }

        std::stable_sort (raws.begin(), raws.end(), [] (const Raw& a, const Raw& b) { return a.tick < b.tick; });

        Pattern p;
        int lastTick = 0;

        for (const auto& w : raws)
        {
            Hit h;
            h.tick = (int) ((w.tick * kPPQ + division / 2) / division);
            long long l = (w.len * kPPQ + division / 2) / division;
            if (l <= 0) { l = kPPQ / 4; ++r.zeroLength; }
            h.length = (int) l;
            h.velocity = clampi (w.vel, 1, 127);
            h.note = w.note;

            if (opt.mode == NoteMode::Pitch)
            {
                h.slot = clampi (opt.targetSlot, 0, kMaxSlots - 1);
                const int semis = w.note - opt.rootNote;
                const int clamped = clampi (semis, -24, 24);
                if (clamped != semis) ++r.clampedPitch;
                h.pitch = (float) clamped;
            }
            else
            {
                const int slot = w.note - kFirstNote;
                if (slot < 0 || slot >= kMaxSlots) { ++r.skippedOutOfRange; continue; }
                h.slot = slot;
            }

            lastTick = std::max (lastTick, h.tick);
            p.add (h);
        }

        if (p.hits.empty())
        {
            r.error = "Ninguna nota cabe en los slots de M-HAT.";
            return r;
        }

        int bars = lastTick / kBarTicks + 1;
        int pow2 = 1;
        while (pow2 < bars && pow2 < kMaxBars) pow2 *= 2;
        p.bars = pow2;
        p.sourceBpm = firstTempo;
        p.sort();

        r.ok = true;
        r.numNotes = (int) p.hits.size();
        r.sourceBpm = firstTempo;
        r.pattern = std::move (p);
        return r;
    }

    std::vector<std::uint8_t> exportSmf (const Pattern& p, const ExportOptions& opt)
    {
        struct Ev { long long tick; int order; int note; int vel; };
        std::vector<Ev> evs;

        bool anySolo = false;
        for (const auto& h : p.hits) if (h.solo) anySolo = true;

        const int repeats = clampi (opt.repeats, 1, 64);
        const long long loopLen = p.lengthTicks();

        for (int rep = 0; rep < repeats; ++rep)
            for (const auto& h : p.hits)
            {
                if (h.mute || (anySolo && ! h.solo)) continue;

                int note = opt.notes == ExportNotes::SlotNotes
                               ? kFirstNote + h.slot
                               : 60 + (int) std::lround (h.pitch);
                note = clampi (note, 0, 127);

                const long long on = (long long) rep * loopLen + h.tick;
                const long long off = on + (h.length > 0 ? h.length : 1);
                evs.push_back ({ on, 1, note, clampi (h.velocity, 1, 127) });
                evs.push_back ({ off, 0, note, 0 });
            }

        std::stable_sort (evs.begin(), evs.end(), [] (const Ev& a, const Ev& b)
        {
            return a.tick != b.tick ? a.tick < b.tick : a.order < b.order;
        });

        std::vector<std::uint8_t> trk;

        const double bpm = opt.bpm > 1.0 ? opt.bpm : 140.0;
        const std::uint32_t us = (std::uint32_t) std::lround (60000000.0 / bpm);
        putVlq (trk, 0); trk.push_back (0xFF); trk.push_back (0x51); trk.push_back (3);
        trk.push_back ((std::uint8_t) (us >> 16)); trk.push_back ((std::uint8_t) (us >> 8)); trk.push_back ((std::uint8_t) us);
        putVlq (trk, 0); trk.push_back (0xFF); trk.push_back (0x58); trk.push_back (4);
        trk.push_back (4); trk.push_back (2); trk.push_back (24); trk.push_back (8);

        long long prev = 0;
        for (const auto& e : evs)
        {
            putVlq (trk, (std::uint32_t) (e.tick - prev));
            prev = e.tick;
            trk.push_back (e.order ? 0x90 : 0x80);
            trk.push_back ((std::uint8_t) e.note);
            trk.push_back ((std::uint8_t) e.vel);
        }

        const long long endTick = std::max (prev, loopLen * repeats);
        putVlq (trk, (std::uint32_t) (endTick - prev));
        trk.push_back (0xFF); trk.push_back (0x2F); trk.push_back (0);

        std::vector<std::uint8_t> out;
        out.insert (out.end(), { 'M', 'T', 'h', 'd' });
        put32 (out, 6);
        put16 (out, 0);
        put16 (out, 1);
        put16 (out, (std::uint32_t) kPPQ);
        out.insert (out.end(), { 'M', 'T', 'r', 'k' });
        put32 (out, (std::uint32_t) trk.size());
        out.insert (out.end(), trk.begin(), trk.end());
        return out;
    }
}

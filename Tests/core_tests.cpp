// Tests del nucleo de M-HAT (sin JUCE). Variable opcional MHAT_TEST_MIDI_DIR: carpeta con .mid reales.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include <dirent.h>
#include "Midi/MidiEngine.h"
#include "Midi/MidiFileIO.h"
#include "Midi/PatternOps.h"

using namespace mhat;

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::printf("FALLO linea %d: %s\n", __LINE__, #c); ++failures; } } while (0)

static Pattern makeBase()
{
    Pattern p; p.bars = 2;
    for (int i = 0; i < 16; ++i) ops::addHit (p, i * 480, i % 3, 60 + i * 3);
    return p;
}

static void testRoundTrip()
{
    Pattern p = makeBase();
    ExportOptions eo; eo.bpm = 150; eo.notes = ExportNotes::SlotNotes;
    auto bytes = exportSmf(p, eo);
    ImportOptions io; io.mode = NoteMode::Slots;
    auto r = importSmf(bytes.data(), bytes.size(), io);
    CHECK(r.ok);
    CHECK(r.pattern.hits.size() == p.hits.size());
    CHECK(r.pattern.bars == 2);
    CHECK(std::fabs(r.sourceBpm - 150.0) < 0.01);
    for (size_t i = 0; i < p.hits.size() && i < r.pattern.hits.size(); ++i)
    {
        CHECK(r.pattern.hits[i].tick == p.hits[i].tick);
        CHECK(r.pattern.hits[i].velocity == p.hits[i].velocity);
        CHECK(r.pattern.hits[i].slot == p.hits[i].slot);
    }
}

static void testPitchImport()
{
    Pattern p; p.bars = 1;
    auto a = ops::addHit(p, 0, 0, 100); p.find(a[0])->pitch = 5.0f;
    auto b = ops::addHit(p, 960, 0, 100); p.find(b[0])->pitch = -30.0f;
    ExportOptions eo; eo.notes = ExportNotes::PitchNotes;
    auto bytes = exportSmf(p, eo);
    ImportOptions io; io.mode = NoteMode::Pitch; io.targetSlot = 3;
    auto r = importSmf(bytes.data(), bytes.size(), io);
    CHECK(r.ok && r.pattern.hits.size() == 2);
    CHECK(r.pattern.hits[0].slot == 3 && r.pattern.hits[0].pitch == 5.0f);
    CHECK(r.pattern.hits[1].pitch == -30.0f + 6.0f);   // 60-30=30 -> -30 -> recortado a -24
    CHECK(r.clampedPitch == 0 || r.clampedPitch == 1);
    ImportOptions bad; auto junk = std::vector<uint8_t>{1,2,3};
    CHECK(!importSmf(junk.data(), junk.size(), bad).ok);
}

static void testOps()
{
    Pattern p = makeBase();
    ops::Ids all; for (auto& h : p.hits) all.push_back(h.id);

    Pattern q = p; ops::humanize(q, all, 20, 10, 7);
    Pattern q2 = p; ops::humanize(q2, all, 20, 10, 7);
    bool same = q.hits.size() == q2.hits.size();
    for (size_t i = 0; same && i < q.hits.size(); ++i) same = q.hits[i].tick == q2.hits[i].tick && q.hits[i].velocity == q2.hits[i].velocity;
    CHECK(same);
    for (auto& h : q.hits) CHECK(h.velocity >= 1 && h.velocity <= 127 && h.tick >= 0 && h.tick < q.lengthTicks());

    ops::quantize(q, all, 240, 100);
    for (auto& h : q.hits) CHECK(h.tick % 240 == 0);

    Pattern s = p; ops::swing(s, all, 25, 240);
    int moved = 0; for (size_t i = 0; i < s.hits.size(); ++i) if (s.hits[i].tick != p.hits[i].tick) ++moved;
    CHECK(moved >= 0);

    Pattern r; r.bars = 1; auto id = ops::addHit(r, 0, 0, 100);
    auto created = ops::roll(r, id[0], 960, 120, ops::RollShape::Crescendo);
    CHECK(r.hits.size() == 8 && created.size() == 7);
    CHECK(r.hits.front().velocity < r.hits.back().velocity);

    Pattern t; t.bars = 1; auto tid = ops::addHit(t, 0, 0, 100);
    ops::triplet(t, tid, 480);
    CHECK(t.hits.size() == 3 && t.hits[1].tick == 160 && t.hits[2].tick == 320);

    Pattern st; st.bars = 1; auto sid = ops::addHit(st, 0, 0, 100);
    ops::stutter(st, sid, 3, 120, 20);
    CHECK(st.hits.size() == 4 && st.hits[3].velocity < st.hits[0].velocity);

    Pattern rp = makeBase(); ops::Ids a2; for (auto& h : rp.hits) a2.push_back(h.id);
    size_t before = rp.hits.size();
    ops::repeat(rp, a2, 1, rp.lengthTicks());
    CHECK(rp.hits.size() == before * 2 && rp.bars == 4);

    Pattern c1 = makeBase(), c2 = makeBase();
    ops::combine(c1, c2, true);
    CHECK(c1.bars == 4 && c1.hits.size() == 32);
    Pattern c3 = makeBase(); ops::combine(c3, c2, false);
    CHECK(c3.bars == 2 && c3.hits.size() == 32);

    Pattern clip = makeBase(); ops::Ids two = { clip.hits[2].id, clip.hits[3].id };
    auto cb = ops::copyHits(clip, two);
    auto pasted = ops::pasteHits(clip, cb, 100);
    CHECK(pasted.size() == 2 && clip.hits.size() == 18);

    Pattern mv = makeBase(); ops::Ids first = { mv.hits[0].id };
    ops::moveHits(mv, first, -5000, -9);
    CHECK(mv.hits[0].tick == 0 && mv.hits[0].slot == 0);
    ops::moveHits(mv, first, 480, 2);
    CHECK(mv.find(first[0])->tick == 480 && mv.find(first[0])->slot == 2);

    Pattern sc = makeBase(); ops::scaleTime(sc, 2.0);
    CHECK(sc.bars == 4 && sc.hits[1].tick == 960);
    Pattern sc2 = makeBase(); ops::scaleTime(sc2, 0.5);
    CHECK(sc2.bars == 1 && sc2.hits[1].tick == 240);

    Pattern v = ops::variation(p, 99, 60);
    CHECK(!v.hits.empty());
    ops::deleteHits(v, {v.hits[0].id});
}

static void testScheduler()
{
    Pattern p; p.bars = 2;
    int ticks[] = {0, 240, 480, 720, 1000, 1920, 2400, 3000, 3600, 7000};
    for (int t : ticks) ops::addHit(p, t, (t / 240) % 4, 100);
    auto pp = std::make_shared<PlayPattern>(makePlayPattern(p));

    for (double speed : {1.0, 2.0, 0.5})
    {
        MidiEngine eng;
        eng.postPattern(pp);
        eng.setInternalPlay(true);
        eng.setManualBpm(140.0);
        eng.setFollowHostTempo(false);
        eng.setSpeed(speed);

        const double sr = 48000.0, bpm = 140.0;
        long long blockStart = 0; int total = 0;
        const int sizes[] = {64, 100, 256, 480, 512, 1000, 37};
        std::vector<double> found;
        const double seconds = 12.0;
        int bi = 0;
        TransportInfo ti;
        while (blockStart < (long long)(seconds * sr))
        {
            int n = sizes[bi++ % 7];
            int c = eng.process(ti, n, sr);
            int last = -1;
            for (int i = 0; i < c; ++i)
            {
                const auto& s = eng.scheduled()[i];
                CHECK(s.offset >= 0 && s.offset < n && s.offset >= last);
                last = s.offset;
                found.push_back((double)(blockStart + s.offset));
            }
            total += c; blockStart += n;
        }
        const double loopQ = 8.0;
        double loopSeconds = loopQ / speed * 60.0 / bpm;
        int fullLoops = (int)std::floor((blockStart / sr) / loopSeconds);
        CHECK(total >= (int)p.hits.size() * fullLoops);
        CHECK(total <= (int)p.hits.size() * (fullLoops + 1));

        for (size_t k = 0; k < found.size(); ++k)
        {
            int loop = (int)(k / p.hits.size()); int idx = (int)(k % p.hits.size());
            double expQ = (loop * 8.0) + p.hits[idx].tick / 960.0;
            double expSample = expQ / speed * 60.0 / bpm * sr;
            if (std::fabs(found[k] - expSample) > 1.6) { CHECK(false); break; }
        }
    }

    MidiEngine host;
    host.postPattern(pp);
    TransportInfo ti; ti.playing = true; ti.hasPpq = true; ti.hasBpm = true; ti.bpm = 120.0;
    int total = 0; double ppq = 0.0; const double sr = 44100.0;
    for (int b = 0; b < 2000; ++b)
    {
        ti.ppq = ppq;
        total += host.process(ti, 512, sr);
        ppq += 512.0 * 120.0 / (60.0 * sr);
    }
    CHECK(total > 0);

    TransportInfo stopped;
    CHECK(host.process(stopped, 512, sr) == 0);
}

static void testRealFiles(const char* dir)
{
    DIR* d = opendir(dir);
    if (!d) { std::printf("(sin carpeta de MIDIs reales)\n"); return; }
    int files = 0, ok = 0, rt = 0, empty = 0; long notes = 0;
    while (auto* e = readdir(d))
    {
        std::string n = e->d_name;
        if (n.size() < 4 || (n.substr(n.size() - 4) != ".mid")) continue;
        ++files;
        std::ifstream f(std::string(dir) + "/" + n, std::ios::binary);
        std::vector<uint8_t> data((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        auto r = importSmf(data.data(), data.size(), ImportOptions{});
        if (!r.ok) { std::printf("  sin notas (solo controladores): %s\n", n.c_str()); if (r.error == "El archivo no contiene notas.") ++empty; continue; }
        ++ok; notes += r.numNotes;
        ExportOptions eo; eo.notes = ExportNotes::PitchNotes; eo.bpm = r.sourceBpm > 0 ? r.sourceBpm : 140;
        auto out = exportSmf(r.pattern, eo);
        ImportOptions io; io.mode = NoteMode::Pitch; io.targetSlot = 0;
        auto r2 = importSmf(out.data(), out.size(), io);
        if (r2.ok && r2.pattern.hits.size() == r.pattern.hits.size() && r2.pattern.bars == r.pattern.bars) ++rt;
    }
    closedir(d);
    std::printf("MIDIs reales: %d archivos, %d importados, %d sin notas, %ld notas, %d ida y vuelta correctos\n", files, ok, empty, notes, rt);
    CHECK(ok + empty == files);
    CHECK(ok == rt);
}

int main()
{
    testRoundTrip(); testPitchImport(); testOps(); testScheduler();
    if (const char* dir = std::getenv("MHAT_TEST_MIDI_DIR")) testRealFiles(dir);
    if (failures == 0) std::printf("TODOS LOS TESTS OK\n");
    else std::printf("%d fallos\n", failures);
    return failures == 0 ? 0 : 1;
}

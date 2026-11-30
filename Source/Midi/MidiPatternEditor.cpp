#include "MidiPatternEditor.h"
#include <algorithm>

MidiPatternEditor::MidiPatternEditor (mhat::MidiEngine& e) : engine (e)
{
    for (int i = 0; i < kNumPatterns; ++i)
        patterns[(size_t) i].name = std::string ("Patron ") + (char) ('A' + i);

    const juce::ScopedLock sl (lock);
    publishLocked();
}

void MidiPatternEditor::publishLocked()
{
    auto pp = std::make_shared<const mhat::PlayPattern> (mhat::makePlayPattern (patterns[(size_t) current]));
    dirty = ! engine.postPattern (std::move (pp));
}

void MidiPatternEditor::pruneSelectionLocked()
{
    const auto& p = patterns[(size_t) current];
    selection.erase (std::remove_if (selection.begin(), selection.end(),
                                     [&] (int id) { return p.find (id) == nullptr; }),
                     selection.end());
}

void MidiPatternEditor::flushPending()
{
    const juce::ScopedLock sl (lock);
    if (dirty)
        publishLocked();
}

void MidiPatternEditor::edit (const EditFn& fn)
{
    {
        const juce::ScopedLock sl (lock);
        fn (patterns[(size_t) current], selection);
        pruneSelectionLocked();
        publishLocked();
    }
    sendChangeMessage();
}

mhat::Pattern MidiPatternEditor::getPattern() const
{
    const juce::ScopedLock sl (lock);
    return patterns[(size_t) current];
}

std::vector<int> MidiPatternEditor::getSelection() const
{
    const juce::ScopedLock sl (lock);
    return selection;
}

void MidiPatternEditor::setSelection (const std::vector<int>& ids)
{
    {
        const juce::ScopedLock sl (lock);
        selection = ids;
        pruneSelectionLocked();
    }
    sendChangeMessage();
}

int MidiPatternEditor::getCurrent() const
{
    const juce::ScopedLock sl (lock);
    return current;
}

void MidiPatternEditor::setCurrent (int index)
{
    {
        const juce::ScopedLock sl (lock);
        current = juce::jlimit (0, kNumPatterns - 1, index);
        selection.clear();
        publishLocked();
    }
    sendChangeMessage();
}

bool MidiPatternEditor::isPatternEmpty (int index) const
{
    const juce::ScopedLock sl (lock);
    return patterns[(size_t) juce::jlimit (0, kNumPatterns - 1, index)].hits.empty();
}

juce::String MidiPatternEditor::getPatternName (int index) const
{
    const juce::ScopedLock sl (lock);
    return juce::String::fromUTF8 (patterns[(size_t) juce::jlimit (0, kNumPatterns - 1, index)].name.c_str());
}

void MidiPatternEditor::duplicateCurrent()
{
    {
        const juce::ScopedLock sl (lock);
        int target = (current + 1) % kNumPatterns;
        for (int k = 1; k < kNumPatterns; ++k)
        {
            const int idx = (current + k) % kNumPatterns;
            if (patterns[(size_t) idx].hits.empty()) { target = idx; break; }
        }
        patterns[(size_t) target] = patterns[(size_t) current];
        patterns[(size_t) target].name += " copia";
        current = target;
        selection.clear();
        publishLocked();
    }
    sendChangeMessage();
}

void MidiPatternEditor::combineFrom (int src, bool append)
{
    {
        const juce::ScopedLock sl (lock);
        if (src < 0 || src >= kNumPatterns || src == current)
            return;
        const mhat::Pattern other = patterns[(size_t) src];
        mhat::ops::combine (patterns[(size_t) current], other, append);
        publishLocked();
    }
    sendChangeMessage();
}

void MidiPatternEditor::copySelection()
{
    const juce::ScopedLock sl (lock);
    clipboard = mhat::ops::copyHits (patterns[(size_t) current], selection);
}

void MidiPatternEditor::paste (int atTick)
{
    {
        const juce::ScopedLock sl (lock);
        selection = mhat::ops::pasteHits (patterns[(size_t) current], clipboard, atTick);
        publishLocked();
    }
    sendChangeMessage();
}

bool MidiPatternEditor::importFile (const juce::File& file, const mhat::ImportOptions& options, bool append, juce::String& report)
{
    juce::MemoryBlock data;
    if (! file.loadFileAsData (data))
    {
        report = "No se pudo leer el archivo.";
        return false;
    }

    auto r = mhat::importSmf (static_cast<const std::uint8_t*> (data.getData()), data.getSize(), options);
    if (! r.ok)
    {
        report = juce::String::fromUTF8 (r.error.c_str());
        return false;
    }

    r.pattern.name = file.getFileNameWithoutExtension().toStdString();

    {
        const juce::ScopedLock sl (lock);
        if (append)
        {
            mhat::ops::combine (patterns[(size_t) current], r.pattern, true);
        }
        else
        {
            patterns[(size_t) current] = r.pattern;
            selection.clear();
        }
        publishLocked();
    }

    report = juce::String (r.numNotes) + " notas";
    if (r.sourceBpm > 0.0)    report << " | tempo original " << juce::String (r.sourceBpm, 0) << " BPM (se adapta al del DAW)";
    if (r.clampedPitch > 0)   report << " | " << r.clampedPitch << " notas fuera de +-24 st recortadas";
    if (r.skippedOutOfRange)  report << " | " << r.skippedOutOfRange << " notas fuera de los slots omitidas";

    sendChangeMessage();
    return true;
}

bool MidiPatternEditor::exportFile (const juce::File& file, const mhat::ExportOptions& options)
{
    mhat::Pattern p;
    {
        const juce::ScopedLock sl (lock);
        p = patterns[(size_t) current];
    }
    const auto bytes = mhat::exportSmf (p, options);
    return file.replaceWithData (bytes.data(), bytes.size());
}

juce::File MidiPatternEditor::makeTempMidi (const mhat::ExportOptions& options)
{
    juce::String name;
    {
        const juce::ScopedLock sl (lock);
        name = juce::String::fromUTF8 (patterns[(size_t) current].name.c_str());
    }

    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("M-HAT");
    dir.createDirectory();
    auto file = dir.getChildFile (juce::File::createLegalFileName (name.isEmpty() ? juce::String ("pattern") : name) + ".mid");
    return exportFile (file, options) ? file : juce::File();
}

juce::String MidiPatternEditor::getLibraryDir() const
{
    const juce::ScopedLock sl (lock);
    return libraryDir;
}

void MidiPatternEditor::setLibraryDir (const juce::String& dir)
{
    const juce::ScopedLock sl (lock);
    libraryDir = dir;
}

juce::ValueTree MidiPatternEditor::toValueTree() const
{
    juce::ValueTree t ("PATTERNS");
    const juce::ScopedLock sl (lock);

    t.setProperty ("current", current, nullptr);
    t.setProperty ("manualBpm", engine.getManualBpm(), nullptr);
    t.setProperty ("speed", engine.getSpeed(), nullptr);
    t.setProperty ("followHost", engine.isFollowHostTempo(), nullptr);
    t.setProperty ("libraryDir", libraryDir, nullptr);

    for (int i = 0; i < kNumPatterns; ++i)
    {
        const auto& p = patterns[(size_t) i];
        juce::ValueTree pt ("PATTERN");
        pt.setProperty ("index", i, nullptr);
        pt.setProperty ("name", juce::String::fromUTF8 (p.name.c_str()), nullptr);
        pt.setProperty ("bars", p.bars, nullptr);
        pt.setProperty ("sourceBpm", p.sourceBpm, nullptr);
        pt.setProperty ("nextId", p.nextId, nullptr);

        for (const auto& h : p.hits)
        {
            juce::ValueTree ht ("HIT");
            ht.setProperty ("id", h.id, nullptr);
            ht.setProperty ("tick", h.tick, nullptr);
            ht.setProperty ("len", h.length, nullptr);
            ht.setProperty ("slot", h.slot, nullptr);
            ht.setProperty ("note", h.note, nullptr);
            ht.setProperty ("vel", h.velocity, nullptr);
            ht.setProperty ("vol", (double) h.volumeDb, nullptr);
            ht.setProperty ("pan", (double) h.pan, nullptr);
            ht.setProperty ("pitch", (double) h.pitch, nullptr);
            ht.setProperty ("fine", (double) h.fine, nullptr);
            ht.setProperty ("start", (double) h.start, nullptr);
            ht.setProperty ("lenPct", (double) h.lengthPct, nullptr);
            ht.setProperty ("rev", h.reverse, nullptr);
            ht.setProperty ("mute", h.mute, nullptr);
            ht.setProperty ("solo", h.solo, nullptr);
            ht.setProperty ("fxb", h.fxBypass, nullptr);

            // Fase 5: Compressor
            ht.setProperty ("compThresh", (double) h.compThresholdDb, nullptr);
            ht.setProperty ("compRatio", (double) h.compRatio, nullptr);
            ht.setProperty ("compAtt", (double) h.compAttackMs, nullptr);
            ht.setProperty ("compRel", (double) h.compReleaseMs, nullptr);
            ht.setProperty ("compKnee", (double) h.compKneeDb, nullptr);
            ht.setProperty ("compGain", (double) h.compMakeupGainDb, nullptr);
            ht.setProperty ("compEn", h.compEnabled, nullptr);

            // Fase 5: EQ
            ht.setProperty ("eqLFreq", (double) h.eqLowFreq, nullptr);
            ht.setProperty ("eqLGain", (double) h.eqLowGainDb, nullptr);
            ht.setProperty ("eqLQ", (double) h.eqLowQ, nullptr);
            ht.setProperty ("eqLEn", h.eqLowEnabled, nullptr);
            ht.setProperty ("eqMFreq", (double) h.eqMidFreq, nullptr);
            ht.setProperty ("eqMGain", (double) h.eqMidGainDb, nullptr);
            ht.setProperty ("eqMQ", (double) h.eqMidQ, nullptr);
            ht.setProperty ("eqMEn", h.eqMidEnabled, nullptr);
            ht.setProperty ("eqHFreq", (double) h.eqHighFreq, nullptr);
            ht.setProperty ("eqHGain", (double) h.eqHighGainDb, nullptr);
            ht.setProperty ("eqHQ", (double) h.eqHighQ, nullptr);
            ht.setProperty ("eqHEn", h.eqHighEnabled, nullptr);

            // Fase 5: Saturation
            ht.setProperty ("satType", h.satType, nullptr);
            ht.setProperty ("satDrive", (double) h.satDrive, nullptr);
            ht.setProperty ("satMix", (double) h.satMix, nullptr);
            ht.setProperty ("satGain", (double) h.satOutputGainDb, nullptr);
            ht.setProperty ("satEn", h.satEnabled, nullptr);

            pt.appendChild (ht, nullptr);
        }
        t.appendChild (pt, nullptr);
    }
    return t;
}

void MidiPatternEditor::restore (const juce::ValueTree& t)
{
    {
        const juce::ScopedLock sl (lock);

        for (int i = 0; i < kNumPatterns; ++i)
        {
            patterns[(size_t) i] = mhat::Pattern();
            patterns[(size_t) i].name = std::string ("Patron ") + (char) ('A' + i);
        }
        selection.clear();
        current = 0;

        if (t.isValid())
        {
            current = juce::jlimit (0, kNumPatterns - 1, (int) t.getProperty ("current", 0));
            engine.setManualBpm (juce::jlimit (30.0, 300.0, (double) t.getProperty ("manualBpm", 140.0)));
            engine.setSpeed ((double) t.getProperty ("speed", 1.0));
            engine.setFollowHostTempo ((bool) t.getProperty ("followHost", true));
            libraryDir = t.getProperty ("libraryDir").toString();

            for (int k = 0; k < t.getNumChildren(); ++k)
            {
                const auto pt = t.getChild (k);
                const int idx = (int) pt.getProperty ("index", -1);
                if (idx < 0 || idx >= kNumPatterns) continue;

                auto& p = patterns[(size_t) idx];
                p.name = pt.getProperty ("name").toString().toStdString();
                p.bars = juce::jlimit (1, mhat::kMaxBars, (int) pt.getProperty ("bars", 4));
                p.sourceBpm = (double) pt.getProperty ("sourceBpm", 0.0);

                for (int j = 0; j < pt.getNumChildren(); ++j)
                {
                    const auto ht = pt.getChild (j);
                    mhat::Hit h;
                    h.id = (int) ht.getProperty ("id", 0);
                    h.tick = juce::jlimit (0, p.lengthTicks() - 1, (int) ht.getProperty ("tick", 0));
                    h.length = juce::jmax (1, (int) ht.getProperty ("len", 240));
                    h.slot = juce::jlimit (0, mhat::kMaxSlots - 1, (int) ht.getProperty ("slot", 0));
                    h.note = (int) ht.getProperty ("note", 60);
                    h.velocity = juce::jlimit (1, 127, (int) ht.getProperty ("vel", 100));
                    h.volumeDb = (float) (double) ht.getProperty ("vol", 0.0);
                    h.pan = (float) (double) ht.getProperty ("pan", 0.0);
                    h.pitch = (float) (double) ht.getProperty ("pitch", 0.0);
                    h.fine = (float) (double) ht.getProperty ("fine", 0.0);
                    h.start = (float) (double) ht.getProperty ("start", 0.0);
                    h.lengthPct = (float) (double) ht.getProperty ("lenPct", 100.0);
                    h.reverse = (bool) ht.getProperty ("rev", false);
                    h.mute = (bool) ht.getProperty ("mute", false);
                    h.solo = (bool) ht.getProperty ("solo", false);
                    h.fxBypass = (bool) ht.getProperty ("fxb", false);

                    // Fase 5: Compressor
                    h.compThresholdDb = (float) (double) ht.getProperty ("compThresh", 0.0);
                    h.compRatio = (float) (double) ht.getProperty ("compRatio", 4.0);
                    h.compAttackMs = (float) (double) ht.getProperty ("compAtt", 1.0);
                    h.compReleaseMs = (float) (double) ht.getProperty ("compRel", 50.0);
                    h.compKneeDb = (float) (double) ht.getProperty ("compKnee", 6.0);
                    h.compMakeupGainDb = (float) (double) ht.getProperty ("compGain", 0.0);
                    h.compEnabled = (bool) ht.getProperty ("compEn", false);

                    // Fase 5: EQ
                    h.eqLowFreq = (float) (double) ht.getProperty ("eqLFreq", 200.0);
                    h.eqLowGainDb = (float) (double) ht.getProperty ("eqLGain", 0.0);
                    h.eqLowQ = (float) (double) ht.getProperty ("eqLQ", 1.0);
                    h.eqLowEnabled = (bool) ht.getProperty ("eqLEn", false);
                    h.eqMidFreq = (float) (double) ht.getProperty ("eqMFreq", 1000.0);
                    h.eqMidGainDb = (float) (double) ht.getProperty ("eqMGain", 0.0);
                    h.eqMidQ = (float) (double) ht.getProperty ("eqMQ", 1.0);
                    h.eqMidEnabled = (bool) ht.getProperty ("eqMEn", false);
                    h.eqHighFreq = (float) (double) ht.getProperty ("eqHFreq", 5000.0);
                    h.eqHighGainDb = (float) (double) ht.getProperty ("eqHGain", 0.0);
                    h.eqHighQ = (float) (double) ht.getProperty ("eqHQ", 1.0);
                    h.eqHighEnabled = (bool) ht.getProperty ("eqHEn", false);

                    // Fase 5: Saturation
                    h.satType = (int) ht.getProperty ("satType", 0);
                    h.satDrive = (float) (double) ht.getProperty ("satDrive", 1.0);
                    h.satMix = (float) (double) ht.getProperty ("satMix", 1.0);
                    h.satOutputGainDb = (float) (double) ht.getProperty ("satGain", 0.0);
                    h.satEnabled = (bool) ht.getProperty ("satEn", false);

                    if (h.id <= 0) h.id = p.nextId;
                    p.nextId = juce::jmax (p.nextId, h.id + 1);
                    p.hits.push_back (h);
                }
                p.nextId = juce::jmax (p.nextId, (int) pt.getProperty ("nextId", 1));
                p.sort();
            }
        }
        publishLocked();
    }
    sendChangeMessage();
}

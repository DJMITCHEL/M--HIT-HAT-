#include "SampleManager.h"
#include <algorithm>
#include <cmath>

namespace
{
    constexpr double kMaxSeconds = 30.0;
    constexpr int kNumPeaks = 512;

    std::shared_ptr<const std::vector<float>> computePeaks (const juce::AudioBuffer<float>& buf)
    {
        auto pk = std::make_shared<std::vector<float>> ((size_t) kNumPeaks, 0.0f);
        const int len = buf.getNumSamples();
        const int chans = buf.getNumChannels();

        for (int i = 0; i < kNumPeaks; ++i)
        {
            const int a = (int) ((long long) i * len / kNumPeaks);
            const int b = juce::jmax (a + 1, (int) ((long long) (i + 1) * len / kNumPeaks));
            float m = 0.0f;

            for (int c = 0; c < chans; ++c)
            {
                const float* d = buf.getReadPointer (c);
                for (int s = a; s < b && s < len; ++s)
                    m = std::max (m, std::abs (d[s]));
            }
            (*pk)[(size_t) i] = juce::jmin (1.0f, m);
        }
        return pk;
    }
}

SampleManager::SampleManager (AudioEngine& e) : engine (e)
{
    formatManager.registerBasicFormats();
    entries.resize ((size_t) kInitialSlots);
}

int SampleManager::getNumSlots() const
{
    const juce::ScopedLock sl (lock);
    return (int) entries.size();
}

SampleManager::Entry SampleManager::getEntry (int slot) const
{
    const juce::ScopedLock sl (lock);
    if (slot < 0 || slot >= (int) entries.size())
        return {};
    return entries[(size_t) slot];
}

bool SampleManager::addSlot()
{
    {
        const juce::ScopedLock sl (lock);
        if ((int) entries.size() >= AudioEngine::kMaxSlots)
            return false;
        entries.emplace_back();
    }
    sendChangeMessage();
    return true;
}

bool SampleManager::decode (const juce::File& file, Entry& out, juce::String& error)
{
    if (! file.existsAsFile())
    {
        error = "El archivo no existe.";
        return false;
    }

    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));
    if (reader == nullptr)
    {
        error = "Formato de audio no compatible.";
        return false;
    }

    if (reader->sampleRate <= 0.0 || reader->lengthInSamples <= 0)
    {
        error = "El archivo esta vacio.";
        return false;
    }

    if ((double) reader->lengthInSamples / reader->sampleRate > kMaxSeconds)
    {
        error = "Archivo demasiado largo (maximo 30 s para una muestra de hi-hat).";
        return false;
    }

    const int numCh = juce::jmin (2, (int) reader->numChannels);
    const int len = (int) reader->lengthInSamples;

    auto buf = std::make_shared<juce::AudioBuffer<float>> (numCh, len);
    if (! reader->read (buf.get(), 0, len, 0, true, numCh > 1))
    {
        error = "No se pudo leer el audio.";
        return false;
    }

    out = Entry {};
    out.name = file.getFileName();
    out.file = file;
    out.sampleRate = reader->sampleRate;
    out.numChannels = numCh;
    out.durationSec = (double) len / reader->sampleRate;
    out.peaks = computePeaks (*buf);
    out.buffer = buf;
    return true;
}

void SampleManager::setEntry (int slot, Entry e)
{
    if (slot < 0 || slot >= AudioEngine::kMaxSlots)
        return;

    auto buffer = e.buffer;
    const double sr = e.sampleRate;

    {
        const juce::ScopedLock sl (lock);
        if ((int) entries.size() <= slot)
            entries.resize ((size_t) slot + 1);
        entries[(size_t) slot] = std::move (e);
    }

    engine.postSetSlot (slot, buffer, sr);   // buffer nulo = vaciar el slot en el motor
}

bool SampleManager::loadFile (int slot, const juce::File& file, juce::String* error)
{
    if (slot < 0 || slot >= AudioEngine::kMaxSlots)
    {
        if (error != nullptr) *error = "Slot fuera de rango.";
        return false;
    }

    Entry e;
    juce::String err;
    if (! decode (file, e, err))
    {
        if (error != nullptr) *error = err;
        return false;
    }

    setEntry (slot, std::move (e));
    sendChangeMessage();
    return true;
}

int SampleManager::loadFiles (int startSlot, const juce::StringArray& paths, juce::String& report)
{
    int loaded = 0;
    int slot = startSlot;
    bool first = true;

    for (const auto& p : paths)
    {
        juce::File f (p);

        if (! first)
        {
            ++slot;
            while (slot < AudioEngine::kMaxSlots && getEntry (slot).isLoaded())
                ++slot;
        }
        first = false;

        if (slot >= AudioEngine::kMaxSlots)
        {
            report << "No hay mas espacio (maximo " << AudioEngine::kMaxSlots << " muestras).\n";
            break;
        }

        juce::String err;
        if (loadFile (slot, f, &err))
            ++loaded;
        else
            report << f.getFileName() << ": " << err << "\n";
    }
    return loaded;
}

void SampleManager::clearSlot (int slot)
{
    setEntry (slot, Entry {});
    sendChangeMessage();
}

void SampleManager::clearAll()
{
    int n;
    {
        const juce::ScopedLock sl (lock);
        n = (int) entries.size();
    }
    for (int i = 0; i < n; ++i)
        if (getEntry (i).isLoaded())
            engine.postSetSlot (i, nullptr, 0.0);

    {
        const juce::ScopedLock sl (lock);
        entries.assign ((size_t) kInitialSlots, Entry {});
    }
    sendChangeMessage();
}

void SampleManager::preview (int slot)
{
    engine.postTrigger (slot, 1.0f);
}

SampleManager::Entry SampleManager::makeTestEntry (int slot)
{
    // Ruido filtrado con caida exponencial. Solo sirve para comprobar el motor.
    constexpr double sr = 44100.0;
    juce::Random rng (12345 + slot);
    const double lengthSec = (slot % 3 == 2) ? 0.35 : 0.08 + 0.02 * (double) (slot % 3);
    const int n = (int) (lengthSec * sr);
    auto buf = std::make_shared<juce::AudioBuffer<float>> (1, n);
    auto* d = buf->getWritePointer (0);
    const float decay = (float) (lengthSec * 0.25);
    float prev = 0.0f;

    for (int i = 0; i < n; ++i)
    {
        const float t = (float) i / (float) sr;
        const float x = rng.nextFloat() * 2.0f - 1.0f;
        d[i] = (x - prev) * 0.5f * std::exp (-t / decay);
        prev = x;
    }

    Entry e;
    e.name = "TEST " + juce::String (slot + 1).paddedLeft ('0', 2) + " (sintetico, no es tuyo)";
    e.isTest = true;
    e.sampleRate = sr;
    e.numChannels = 1;
    e.durationSec = lengthSec;
    e.peaks = computePeaks (*buf);
    e.buffer = buf;
    return e;
}

void SampleManager::loadTestSounds()
{
    for (int i = 0; i < kInitialSlots; ++i)
        if (! getEntry (i).isLoaded())
            setEntry (i, makeTestEntry (i));

    sendChangeMessage();
}

// ------------------------------------------------------------------ bancos y estado

juce::ValueTree SampleManager::toValueTree (const juce::File& relativeTo) const
{
    juce::ValueTree t ("SAMPLES");
    t.setProperty ("version", 1, nullptr);

    const juce::ScopedLock sl (lock);
    t.setProperty ("numSlots", (int) entries.size(), nullptr);

    for (int i = 0; i < (int) entries.size(); ++i)
    {
        const auto& e = entries[(size_t) i];
        if (! e.isLoaded() && ! e.missing)
            continue;

        juce::ValueTree s ("SLOT");
        s.setProperty ("index", i, nullptr);

        if (e.isTest)
        {
            s.setProperty ("test", true, nullptr);
        }
        else
        {
            s.setProperty ("path", e.file.getFullPathName(), nullptr);
            s.setProperty ("name", e.name, nullptr);
            if (relativeTo != juce::File())
                s.setProperty ("rel", e.file.getRelativePathFrom (relativeTo), nullptr);
        }
        t.appendChild (s, nullptr);
    }
    return t;
}

void SampleManager::restoreFromValueTree (const juce::ValueTree& t, const juce::File& baseDir)
{
    clearAll();

    if (! t.isValid())
        return;

    const int numSlots = juce::jlimit (kInitialSlots, AudioEngine::kMaxSlots,
                                       (int) t.getProperty ("numSlots", kInitialSlots));
    {
        const juce::ScopedLock sl (lock);
        if ((int) entries.size() < numSlots)
            entries.resize ((size_t) numSlots);
    }

    for (int k = 0; k < t.getNumChildren(); ++k)
    {
        auto s = t.getChild (k);
        const int idx = (int) s.getProperty ("index", -1);
        if (idx < 0 || idx >= AudioEngine::kMaxSlots)
            continue;

        if ((bool) s.getProperty ("test", false))
        {
            setEntry (idx, makeTestEntry (idx));
            continue;
        }

        juce::File f (s.getProperty ("path").toString());
        const juce::String name = s.getProperty ("name").toString();

        if (! f.existsAsFile() && baseDir != juce::File())
        {
            const auto rel = s.getProperty ("rel").toString();
            if (rel.isNotEmpty())
            {
                auto g = baseDir.getChildFile (rel);
                if (g.existsAsFile())
                    f = g;
            }
        }

        juce::String err;
        if (! loadFile (idx, f, &err))
        {
            Entry m;
            m.name = name.isNotEmpty() ? name : f.getFileName();
            m.file = f;
            m.missing = true;
            setEntry (idx, std::move (m));
        }
    }
    sendChangeMessage();
}

bool SampleManager::saveBank (const juce::File& file)
{
    auto tree = toValueTree (file.getParentDirectory());
    tree.setProperty ("bankName", file.getFileNameWithoutExtension(), nullptr);
    std::unique_ptr<juce::XmlElement> xml (tree.createXml());
    return xml != nullptr && xml->writeTo (file);
}

bool SampleManager::loadBank (const juce::File& file, juce::String& report)
{
    std::unique_ptr<juce::XmlElement> xml (juce::parseXML (file));
    if (xml == nullptr || ! xml->hasTagName ("SAMPLES"))
    {
        report = "El archivo no es un banco valido.";
        return false;
    }

    restoreFromValueTree (juce::ValueTree::fromXml (*xml), file.getParentDirectory());

    juce::StringArray missing;
    {
        const juce::ScopedLock sl (lock);
        for (const auto& e : entries)
            if (e.missing)
                missing.add (e.name);
    }

    if (! missing.isEmpty())
        report = "No se encontraron estos archivos:\n" + missing.joinIntoString ("\n");

    return true;
}

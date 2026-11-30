#include "AudioEngine.h"
#include <algorithm>
#include <cmath>

void AudioEngine::prepare (double sr, int)
{
    sampleRate = sr;
    masterGain.reset (sr, 0.02);
    masterGain.setCurrentAndTargetValue (1.0f);
    reset();
}

void AudioEngine::reset()
{
    for (auto& v : voices)
        v = Voice {};

    activeVoices.store (0);
    peakL.store (0.0f);
    peakR.store (0.0f);
}

void AudioEngine::setSlotBuffer (int slot, std::shared_ptr<const juce::AudioBuffer<float>> buffer, double bufferSampleRate)
{
    if (slot < 0 || slot >= kNumSlots)
        return;

    reset(); // las voces guardan punteros a los buffers: se paran antes de cambiarlos
    slots[(size_t) slot].buffer = std::move (buffer);
    slots[(size_t) slot].sampleRate = bufferSampleRate;
}

void AudioEngine::loadTestSamples()
{
    juce::Random rng (12345);

    for (int s = 0; s < kNumSlots; ++s)
    {
        const double lengthSec = (s % 3 == 2) ? 0.35 : 0.08 + 0.02 * (double) (s % 3);
        const int n = (int) (lengthSec * sampleRate);
        auto buf = std::make_shared<juce::AudioBuffer<float>> (1, n);
        auto* d = buf->getWritePointer (0);
        const float decay = (float) (lengthSec * 0.25);
        float prev = 0.0f;

        for (int i = 0; i < n; ++i)
        {
            const float t = (float) i / (float) sampleRate;
            const float x = rng.nextFloat() * 2.0f - 1.0f;
            const float hp = x - prev; // filtro paso alto simple: sonido tipo "hat"
            prev = x;
            d[i] = hp * 0.5f * std::exp (-t / decay);
        }

        setSlotBuffer (s, buf, sampleRate);
    }
}

void AudioEngine::setMasterGainDb (float db) noexcept
{
    masterGain.setTargetValue (juce::Decibels::decibelsToGain (db, -59.9f));
}

void AudioEngine::startVoice (int note, float velocity) noexcept
{
    const int slotIndex = note - kFirstNote;
    if (slotIndex < 0 || slotIndex >= kNumSlots)
        return;

    auto& slot = slots[(size_t) slotIndex];
    if (slot.buffer == nullptr || slot.buffer->getNumSamples() < 2)
        return;

    Voice* target = nullptr;

    for (auto& v : voices)               // misma nota: se reinicia
        if (v.active && v.note == note) { target = &v; break; }

    if (target == nullptr)               // voz libre
        for (auto& v : voices)
            if (! v.active) { target = &v; break; }

    if (target == nullptr)               // robo de voz: la mas antigua
    {
        target = &voices[0];
        for (auto& v : voices)
            if (v.startOrder < target->startOrder)
                target = &v;
    }

    target->active = true;
    target->note = note;
    target->buffer = slot.buffer.get();
    target->position = 0.0;
    target->step = slot.sampleRate / sampleRate;
    target->gain = velocity;
    target->startOrder = ++orderCounter;
}

void AudioEngine::handleMidi (const juce::MidiMessage& m) noexcept
{
    if (m.isNoteOn())
    {
        startVoice (m.getNoteNumber(), m.getFloatVelocity());
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
    {
        for (auto& v : voices)
            v.active = false;
    }
    // Los hi-hats son "one-shot": los note-off se ignoran.
}

void AudioEngine::renderVoices (float* left, float* right, int start, int num) noexcept
{
    if (num <= 0)
        return;

    for (auto& v : voices)
    {
        if (! v.active || v.buffer == nullptr)
            continue;

        const int len = v.buffer->getNumSamples();
        const float* s0 = v.buffer->getReadPointer (0);
        const float* s1 = v.buffer->getNumChannels() > 1 ? v.buffer->getReadPointer (1) : s0;

        for (int i = 0; i < num; ++i)
        {
            const int idx = (int) v.position;
            if (idx >= len - 1)
            {
                v.active = false;
                break;
            }

            const float frac = (float) (v.position - (double) idx);
            const float a = s0[idx] + (s0[idx + 1] - s0[idx]) * frac;
            const float b = s1[idx] + (s1[idx + 1] - s1[idx]) * frac;

            left[start + i]  += a * v.gain;
            right[start + i] += b * v.gain;
            v.position += v.step;
        }
    }
}

void AudioEngine::processBlock (juce::AudioBuffer<float>& output, const juce::MidiBuffer& midi) noexcept
{
    output.clear();

    const int numSamples = output.getNumSamples();
    if (output.getNumChannels() < 2 || numSamples <= 0)
        return;

    float* l = output.getWritePointer (0);
    float* r = output.getWritePointer (1);

    int pos = 0;
    for (const auto metadata : midi)
    {
        const int eventPos = juce::jlimit (pos, numSamples, metadata.samplePosition);
        renderVoices (l, r, pos, eventPos - pos);
        pos = eventPos;
        handleMidi (metadata.getMessage());
    }
    renderVoices (l, r, pos, numSamples - pos);

    float pl = 0.0f, pr = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        const float g = masterGain.getNextValue();
        l[i] *= g;
        r[i] *= g;
        pl = std::max (pl, std::abs (l[i]));
        pr = std::max (pr, std::abs (r[i]));
    }

    peakL.store (std::max (peakL.load(), pl));
    peakR.store (std::max (peakR.load(), pr));

    int count = 0;
    for (const auto& v : voices)
        if (v.active) ++count;
    activeVoices.store (count);
}

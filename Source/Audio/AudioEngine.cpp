#include "AudioEngine.h"
#include <algorithm>
#include <climits>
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

// ------------------------------------------------------------------ hilo de mensajes

bool AudioEngine::postCommand (Command&& c)
{
    const juce::ScopedLock sl (producerLock);
    releaseRetiredBuffers();

    int s1, sz1, s2, sz2;
    incomingFifo.prepareToWrite (1, s1, sz1, s2, sz2);
    if (sz1 <= 0)
        return false;

    incoming[(size_t) s1] = std::move (c);
    incomingFifo.finishedWrite (1);
    return true;
}

bool AudioEngine::postSetSlot (int slot, std::shared_ptr<const juce::AudioBuffer<float>> buffer, double bufferSampleRate)
{
    if (slot < 0 || slot >= kMaxSlots)
        return false;

    Command c;
    c.type = Command::SetSlot;
    c.slot = slot;
    c.sampleRate = bufferSampleRate;
    c.buffer = std::move (buffer);
    return postCommand (std::move (c));
}

bool AudioEngine::postTrigger (int slot, float velocity)
{
    if (slot < 0 || slot >= kMaxSlots)
        return false;

    Command c;
    c.type = Command::Trigger;
    c.slot = slot;
    c.velocity = velocity;
    return postCommand (std::move (c));
}

void AudioEngine::releaseRetiredBuffers()
{
    const juce::ScopedLock sl (producerLock);

    for (;;)
    {
        int s1, sz1, s2, sz2;
        outgoingFifo.prepareToRead (1, s1, sz1, s2, sz2);
        if (sz1 <= 0)
            break;

        outgoing[(size_t) s1].reset();   // la memoria se libera AQUI (hilo de mensajes)
        outgoingFifo.finishedRead (1);
    }
}

// ------------------------------------------------------------------ hilo de audio

void AudioEngine::applyCommands() noexcept
{
    for (;;)
    {
        int s1, sz1, s2, sz2;
        incomingFifo.prepareToRead (1, s1, sz1, s2, sz2);
        if (sz1 <= 0)
            break;

        Command& c = incoming[(size_t) s1];
        const bool validSlot = c.slot >= 0 && c.slot < kMaxSlots;

        if (validSlot && c.type == Command::SetSlot)
        {
            auto& slot = slots[(size_t) c.slot];

            if (slot.buffer != nullptr)
            {
                int o1, osz1, o2, osz2;
                outgoingFifo.prepareToWrite (1, o1, osz1, o2, osz2);
                if (osz1 <= 0)
                    break; // sin hueco para devolver el buffer viejo: reintentar en el proximo bloque

                const auto* old = slot.buffer.get();
                for (auto& v : voices)
                    if (v.buffer == old)
                        v.active = false;

                outgoing[(size_t) o1] = std::move (slot.buffer);
                outgoingFifo.finishedWrite (1);
            }

            slot.buffer = std::move (c.buffer);
            slot.sampleRate = c.sampleRate;
        }
        else if (validSlot && c.type == Command::Trigger)
        {
            mhat::TriggerParams p;
            p.slot = c.slot;
            p.velocity = c.velocity;
            startVoice (p);
        }

        c.type = Command::None;
        incomingFifo.finishedRead (1);
    }
}

void AudioEngine::setMasterGainDb (float db) noexcept
{
    masterGain.setTargetValue (juce::Decibels::decibelsToGain (db, -59.9f));
}

void AudioEngine::startVoice (const mhat::TriggerParams& p) noexcept
{
    if (p.slot < 0 || p.slot >= kMaxSlots)
        return;

    auto& slot = slots[(size_t) p.slot];
    if (slot.buffer == nullptr || slot.buffer->getNumSamples() < 2)
        return;

    // Siempre polifonico (los rolls no se cortan entre si). Si no hay voz libre: roba la mas antigua.
    Voice* target = nullptr;
    for (auto& v : voices)
        if (! v.active) { target = &v; break; }

    if (target == nullptr)
    {
        target = &voices[0];
        for (auto& v : voices)
            if (v.startOrder < target->startOrder)
                target = &v;
    }

    const double semis = (double) p.pitchSemis + (double) p.fineCents / 100.0;
    const float gain = p.velocity * juce::Decibels::decibelsToGain (p.volumeDb, -60.0f);
    const float angle = (juce::jlimit (-100.0f, 100.0f, p.pan) + 100.0f) / 200.0f * juce::MathConstants<float>::halfPi;

    target->active = true;
    target->buffer = slot.buffer.get();
    target->position = 0.0;
    target->step = slot.sampleRate / sampleRate * std::pow (2.0, semis / 12.0);
    target->gainL = gain * std::cos (angle) * juce::MathConstants<float>::sqrt2;   // 0 dB en el centro
    target->gainR = gain * std::sin (angle) * juce::MathConstants<float>::sqrt2;
    target->startOrder = ++orderCounter;
}

void AudioEngine::handleMidi (const juce::MidiMessage& m) noexcept
{
    if (m.isNoteOn())
    {
        mhat::TriggerParams p;
        p.slot = m.getNoteNumber() - kFirstNote;
        p.velocity = m.getFloatVelocity();
        startVoice (p);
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

            left[start + i]  += a * v.gainL;
            right[start + i] += b * v.gainR;
            v.position += v.step;
        }
    }
}

void AudioEngine::processBlock (juce::AudioBuffer<float>& output, const juce::MidiBuffer& midi,
                                const mhat::ScheduledHit* hits, int numHits) noexcept
{
    applyCommands();
    output.clear();

    const int numSamples = output.getNumSamples();
    if (output.getNumChannels() < 2 || numSamples <= 0)
        return;

    float* l = output.getWritePointer (0);
    float* r = output.getWritePointer (1);

    int pos = 0;
    int hi = 0;
    auto it = midi.begin();
    const auto endIt = midi.end();

    for (;;)
    {
        const int nextMidi = (it != endIt) ? juce::jlimit (0, numSamples, (*it).samplePosition) : INT_MAX;
        const int nextHit  = (hits != nullptr && hi < numHits) ? juce::jlimit (0, numSamples, hits[hi].offset) : INT_MAX;

        if (nextMidi == INT_MAX && nextHit == INT_MAX)
            break;

        const bool takeHit = nextHit <= nextMidi;
        const int p = takeHit ? nextHit : nextMidi;

        renderVoices (l, r, pos, p - pos);
        pos = p;

        if (takeHit)
        {
            startVoice (hits[hi].params);
            ++hi;
        }
        else
        {
            handleMidi ((*it).getMessage());
            ++it;
        }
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

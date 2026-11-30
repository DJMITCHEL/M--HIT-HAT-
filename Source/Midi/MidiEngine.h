#pragma once
#include <array>
#include <atomic>
#include <memory>
#include "Pattern.h"
#include "PatternScheduler.h"
#include "../Audio/Trigger.h"
#include "../Audio/SpscRing.h"

namespace mhat
{
    // Secuenciador de patrones (hilo de audio). Sigue el transporte del host (BPM y posicion)
    // o un reloj interno. Sin asignaciones de memoria ni bloqueos en process().
    class MidiEngine
    {
    public:
        static constexpr int kMaxScheduled = 1024;

        // ---- hilo de mensajes ----
        bool postPattern (std::shared_ptr<const PlayPattern> p) { return handoff.post (std::move (p)); }
        void releaseRetired() { handoff.releaseRetired(); }

        void setInternalPlay (bool on) noexcept { internalPlay.store (on); }
        bool isInternalPlay() const noexcept { return internalPlay.load(); }
        void setFollowHostTempo (bool on) noexcept { followHost.store (on); }
        bool isFollowHostTempo() const noexcept { return followHost.load(); }
        void setManualBpm (double bpm) noexcept { manualBpm.store (bpm); }
        double getManualBpm() const noexcept { return manualBpm.load(); }
        void setSpeed (double s) noexcept { speed.store (s); }
        double getSpeed() const noexcept { return speed.load(); }
        double getPatternPosition() const noexcept { return displayQ.load(); }   // negras dentro del patron
        double getCurrentBpm() const noexcept { return currentBpm.load(); }

        // ---- hilo de audio ----
        int process (const TransportInfo& ti, int numSamples, double sampleRate) noexcept;
        const ScheduledHit* scheduled() const noexcept { return buf.data(); }

    private:
        Handoff<PlayPattern> handoff;
        std::array<ScheduledHit, kMaxScheduled> buf {};

        std::atomic<bool> internalPlay { false };
        std::atomic<bool> followHost { true };
        std::atomic<double> manualBpm { 140.0 };
        std::atomic<double> speed { 1.0 };
        std::atomic<double> displayQ { 0.0 };
        std::atomic<double> currentBpm { 140.0 };

        PlayCursor cursor;
        bool wasInternal = false;
        double internalQ = 0.0;
    };
}

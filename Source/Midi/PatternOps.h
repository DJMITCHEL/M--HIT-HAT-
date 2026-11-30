#pragma once
#include <cstdint>
#include <vector>
#include "Pattern.h"

// Operaciones de edicion sobre patrones. Solo biblioteca estandar.
namespace mhat::ops
{
    using Ids = std::vector<int>;

    enum class RollShape { Flat, Crescendo, Decrescendo };

    Ids  addHit (Pattern& p, int tick, int slot, int velocity, int length = 240);
    void deleteHits (Pattern& p, const Ids& ids);
    void moveHits (Pattern& p, const Ids& ids, int deltaTick, int deltaSlot);

    void quantize (Pattern& p, const Ids& ids, int gridTicks, int strengthPct);
    void swing (Pattern& p, const Ids& ids, int amountPct, int gridTicks = 240);
    void humanize (Pattern& p, const Ids& ids, int maxTicks, int maxVelocity, std::uint32_t seed);

    Ids  roll (Pattern& p, int hitId, int spanTicks, int divTicks, RollShape shape);
    Ids  stutter (Pattern& p, const Ids& ids, int repeats, int divTicks, int velDecayPct);
    Ids  triplet (Pattern& p, const Ids& ids, int spanTicks);
    Ids  repeat (Pattern& p, const Ids& ids, int times, int offsetTicks);

    Pattern variation (const Pattern& p, std::uint32_t seed, int intensityPct);
    void combine (Pattern& dst, const Pattern& src, bool append);

    std::vector<Hit> copyHits (const Pattern& p, const Ids& ids);
    Ids  pasteHits (Pattern& p, const std::vector<Hit>& clip, int atTick);

    void scaleTime (Pattern& p, double factor);
}

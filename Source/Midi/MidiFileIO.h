#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>
#include "Pattern.h"

// Lectura y escritura de archivos MIDI estandar (SMF). Solo biblioteca estandar.
namespace mhat
{
    enum class NoteMode
    {
        Pitch,   // todas las notas al slot elegido; nota 60 = 0 st, el resto = afinacion
        Slots    // nota 36 = slot 1, 37 = slot 2... (formato que exporta M-HAT)
    };

    struct ImportOptions
    {
        NoteMode mode = NoteMode::Pitch;
        int rootNote = 60;
        int targetSlot = 0;
    };

    struct ImportResult
    {
        bool ok = false;
        std::string error;
        Pattern pattern;
        int numNotes = 0;
        int sourcePPQ = 0;
        double sourceBpm = 0.0;
        int clampedPitch = 0;
        int skippedOutOfRange = 0;
        int zeroLength = 0;
    };

    ImportResult importSmf (const std::uint8_t* data, std::size_t size, const ImportOptions& opt);

    enum class ExportNotes
    {
        SlotNotes,    // nota = 36 + slot (para volver a tocarlo con M-HAT)
        PitchNotes    // nota = 60 + afinacion del golpe (para otros samplers)
    };

    struct ExportOptions
    {
        double bpm = 140.0;
        ExportNotes notes = ExportNotes::SlotNotes;
        int repeats = 1;
    };

    std::vector<std::uint8_t> exportSmf (const Pattern& p, const ExportOptions& opt);
}

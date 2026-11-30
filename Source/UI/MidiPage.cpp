#include "MidiPage.h"
#include <algorithm>
#include <cmath>

namespace
{
    const int kGridValues[] = { 240, 120, 60, 320, 160, 80 };

    void style (juce::TextButton& b, bool accent = false)
    {
        b.setColour (juce::TextButton::buttonColourId, accent ? mhat::yellow : mhat::edge);
        b.setColour (juce::TextButton::buttonOnColourId, mhat::yellow);
        b.setColour (juce::TextButton::textColourOffId, accent ? mhat::bg : juce::Colours::white);
        b.setColour (juce::TextButton::textColourOnId, mhat::bg);
    }

    void place (juce::Rectangle<int> area, std::initializer_list<std::pair<juce::Component*, int>> items)
    {
        for (const auto& it : items)
        {
            it.first->setBounds (area.removeFromLeft (it.second));
            area.removeFromLeft (4);
        }
    }

    template <typename T>
    bool containsId (const std::vector<T>& v, T id) { return std::find (v.begin(), v.end(), id) != v.end(); }
}

// ============================================================== piano roll
class PianoRoll : public juce::Component
{
public:
    PianoRoll (MidiPatternEditor& e, SampleManager& s) : editor (e), samples (s)
    {
        setWantsKeyboardFocus (true);
        refresh();
    }

    void setGrid (int ticks) { grid = juce::jmax (1, ticks); repaint(); }

    void refresh()
    {
        pat = editor.getPattern();
        sel = editor.getSelection();

        int maxSlot = 9;
        for (const auto& h : pat.hits) maxSlot = std::max (maxSlot, h.slot);
        maxSlot = std::max (maxSlot, samples.getNumSlots() - 1);
        lanes = std::min (mhat::kMaxSlots, maxSlot + 1);

        const int w = kHead + pat.bars * 4 * kPxQ + 10;
        const int h = kRuler + lanes * kLaneH + 8 + kVelH + 6;
        if (w != getWidth() || h != getHeight())
            setSize (w, h);
        repaint();
    }

    // repinta el cursor de reproduccion si se mueve
    void tick()
    {
        const double q = editor.getEngine().getPatternPosition();
        if (std::abs (q - lastQ) > 1e-9)
        {
            lastQ = q;
            lastMove = juce::Time::getMillisecondCounter();
            repaint();
        }
        else if (playheadVisible())
        {
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (mhat::bg);
        const float pxT = (float) kPxQ / (float) mhat::kPPQ;
        const int w = getWidth();

        for (int l = 0; l < lanes; ++l)
        {
            const int y = kRuler + l * kLaneH;
            g.setColour ((l % 2) ? mhat::panel : mhat::bg.brighter (0.05f));
            g.fillRect (0, y, w, kLaneH);

            const auto e = samples.getEntry (l);
            const juce::String name = (e.isLoaded() || e.missing) ? e.name : "Slot " + juce::String (l + 1);
            g.setColour (e.isLoaded() ? juce::Colours::white : juce::Colours::grey);
            g.setFont (11.0f);
            g.drawText (juce::String (l + 1).paddedLeft ('0', 2) + " " + name, 4, y, kHead - 8, kLaneH,
                        juce::Justification::centredLeft, true);
        }

        const int total = pat.lengthTicks();
        for (int t = 0; t <= total; t += grid)
        {
            const bool bar = t % mhat::kBarTicks == 0;
            const bool beat = t % mhat::kPPQ == 0;
            g.setColour (bar ? juce::Colours::white.withAlpha (0.45f) : (beat ? mhat::edge.brighter (0.5f) : mhat::edge));
            g.drawVerticalLine ((int) (kHead + t * pxT), (float) kRuler, (float) (kRuler + lanes * kLaneH));
        }

        g.setColour (juce::Colours::grey);
        g.setFont (11.0f);
        for (int b = 0; b < pat.bars; ++b)
            g.drawText (juce::String (b + 1), (int) (kHead + b * mhat::kBarTicks * pxT) + 3, 0, 40, kRuler,
                        juce::Justification::centredLeft);

        for (const auto& h : pat.hits)
        {
            const bool selected = containsId (sel, h.id);
            const float x = kHead + h.tick * pxT;
            const float wd = juce::jlimit (7.0f, 40.0f, h.length * pxT);
            const juce::Rectangle<float> r (x, (float) (kRuler + h.slot * kLaneH + 3), wd, (float) (kLaneH - 6));
            const float a = 0.35f + 0.65f * (float) h.velocity / 127.0f;

            g.setColour ((h.mute ? juce::Colours::grey : mhat::yellow).withAlpha (a));
            g.fillRoundedRectangle (r, 3.0f);
            if (h.solo) { g.setColour (juce::Colours::cyan); g.drawRoundedRectangle (r, 3.0f, 1.0f); }
            if (selected) { g.setColour (juce::Colours::white); g.drawRoundedRectangle (r.expanded (1.0f), 3.0f, 2.0f); }
        }

        const int vy = velTop();
        g.setColour (mhat::panel);
        g.fillRect (0, vy, w, kVelH);
        g.setColour (juce::Colours::grey);
        g.setFont (11.0f);
        g.drawText ("Velocity", 4, vy, kHead - 8, 16, juce::Justification::centredLeft);
        for (const auto& h : pat.hits)
        {
            const float x = kHead + h.tick * pxT;
            const float bh = (float) kVelH * (float) h.velocity / 127.0f;
            g.setColour (containsId (sel, h.id) ? juce::Colours::white : mhat::yellow);
            g.fillRect (x, (float) (vy + kVelH) - bh, 3.0f, bh);
        }

        if (playheadVisible())
        {
            const double Lq = (double) pat.bars * 4.0;
            const double q = std::fmod (lastQ, Lq);
            g.setColour (juce::Colours::white);
            g.drawVerticalLine ((int) (kHead + q * kPxQ), 0.0f, (float) getHeight());
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        grabKeyboardFocus();
        const auto p = e.getPosition();
        dragMode = Drag::None;

        if (p.y >= velTop() && p.y < velTop() + kVelH)
        {
            const int id = nearestVelocityHit (p.x);
            if (id < 0) return;
            if (! containsId (sel, id)) editor.setSelection ({ id });
            velTargets = editor.getSelection();
            dragMode = Drag::Velocity;
            setVelocityFromY (p.y);
            return;
        }

        if (p.y < kRuler || p.y >= kRuler + lanes * kLaneH || p.x < kHead)
            return;

        const int hid = hitAt (p);

        if (hid >= 0)
        {
            if (e.mods.isPopupMenu())
            {
                editor.edit ([hid] (mhat::Pattern& pt, std::vector<int>&) { mhat::ops::deleteHits (pt, { hid }); });
                refresh();
                return;
            }

            auto s = editor.getSelection();
            if (e.mods.isShiftDown() || e.mods.isCommandDown())
            {
                if (containsId (s, hid)) s.erase (std::remove (s.begin(), s.end(), hid), s.end());
                else s.push_back (hid);
                editor.setSelection (s);
            }
            else if (! containsId (s, hid))
            {
                editor.setSelection ({ hid });
            }
        }
        else
        {
            if (e.mods.isPopupMenu()) return;

            const int tick = snap (tickAt (p.x));
            const int slot = laneAt (p.y);
            int newId = -1;
            editor.edit ([&] (mhat::Pattern& pt, std::vector<int>& s)
            {
                const auto ids = mhat::ops::addHit (pt, tick, slot, 100);
                s = ids;
                if (! ids.empty()) newId = ids[0];
            });
            if (newId < 0) return;
        }

        anchorTick = snap (tickAt (p.x));
        anchorLane = laneAt (p.y);
        dragMode = Drag::Move;
        refresh();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        const auto p = e.getPosition();

        if (dragMode == Drag::Move)
        {
            const int t = snap (tickAt (p.x));
            const int l = laneAt (p.y);
            const int dT = t - anchorTick, dL = l - anchorLane;
            if (dT != 0 || dL != 0)
            {
                editor.edit ([dT, dL] (mhat::Pattern& pt, std::vector<int>& s) { mhat::ops::moveHits (pt, s, dT, dL); });
                anchorTick = t;
                anchorLane = l;
                refresh();
            }
        }
        else if (dragMode == Drag::Velocity)
        {
            setVelocityFromY (p.y);
        }
    }

    void mouseUp (const juce::MouseEvent&) override { dragMode = Drag::None; }

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey)
        {
            editor.edit ([] (mhat::Pattern& pt, std::vector<int>& s) { mhat::ops::deleteHits (pt, s); s.clear(); });
            refresh();
            return true;
        }
        if (k == juce::KeyPress ('a', juce::ModifierKeys::commandModifier, 0))
        {
            std::vector<int> all;
            for (const auto& h : pat.hits) all.push_back (h.id);
            editor.setSelection (all);
            refresh();
            return true;
        }
        return false;
    }

private:
    enum class Drag { None, Move, Velocity };
    static constexpr int kHead = 96, kRuler = 20, kLaneH = 24, kVelH = 70, kPxQ = 34;

    int velTop() const { return kRuler + lanes * kLaneH + 8; }
    int tickAt (int x) const { return (int) ((double) (x - kHead) * mhat::kPPQ / kPxQ); }
    int laneAt (int y) const { return juce::jlimit (0, lanes - 1, (y - kRuler) / kLaneH); }
    int snap (int t) const { return juce::jlimit (0, pat.lengthTicks() - 1, ((t + grid / 2) / grid) * grid); }
    bool playheadVisible() const { return juce::Time::getMillisecondCounter() - lastMove < 300; }

    int hitAt (juce::Point<int> p) const
    {
        const float pxT = (float) kPxQ / (float) mhat::kPPQ;
        for (auto it = pat.hits.rbegin(); it != pat.hits.rend(); ++it)
        {
            const float x = kHead + it->tick * pxT;
            const float wd = juce::jlimit (7.0f, 40.0f, it->length * pxT);
            const juce::Rectangle<float> r (x, (float) (kRuler + it->slot * kLaneH + 3), wd, (float) (kLaneH - 6));
            if (r.contains (p.toFloat())) return it->id;
        }
        return -1;
    }

    int nearestVelocityHit (int x) const
    {
        const float pxT = (float) kPxQ / (float) mhat::kPPQ;
        int best = -1; float bestD = 9.0f;
        for (const auto& h : pat.hits)
        {
            const float d = std::abs ((kHead + h.tick * pxT + 1.5f) - (float) x);
            if (d < bestD) { bestD = d; best = h.id; }
        }
        return best;
    }

    void setVelocityFromY (int y)
    {
        const int v = juce::jlimit (1, 127, (int) std::lround (127.0 * (double) (velTop() + kVelH - y) / (double) kVelH));
        const auto targets = velTargets;
        editor.edit ([targets, v] (mhat::Pattern& pt, std::vector<int>&)
        {
            for (int id : targets) if (auto* h = pt.find (id)) h->velocity = v;
        });
        refresh();
    }

    MidiPatternEditor& editor;
    SampleManager& samples;
    mhat::Pattern pat;
    std::vector<int> sel, velTargets;
    int lanes = 10;
    int grid = 240;
    int anchorTick = 0, anchorLane = 0;
    Drag dragMode = Drag::None;
    double lastQ = 0.0;
    juce::uint32 lastMove = 0;
};

// ============================================================== arrastrar al DAW
class DragHandle : public juce::Component
{
public:
    std::function<juce::File()> makeFile;

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.0f);
        g.setColour (mhat::yellow.withAlpha (0.18f));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (mhat::yellow);
        g.drawRoundedRectangle (r, 6.0f, 1.0f);
        g.setFont (12.0f);
        g.drawText ("ARRASTRA AL DAW", getLocalBounds(), juce::Justification::centred);
    }

    void mouseDown (const juce::MouseEvent&) override { started = false; }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (started || e.getDistanceFromDragStart() < 6 || ! makeFile)
            return;
        started = true;
        const auto f = makeFile();
        if (f.existsAsFile())
            juce::DragAndDropContainer::performExternalDragDropOfFiles (juce::StringArray (f.getFullPathName()), false, this);
    }

private:
    bool started = false;
};

// ============================================================== biblioteca de MIDIs
class LibraryModel : public juce::ListBoxModel
{
public:
    juce::Array<juce::File> files;
    std::function<void (const juce::File&)> onImport;

    int getNumRows() override { return files.size(); }

    void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected) override
    {
        if (row < 0 || row >= files.size()) return;
        if (selected) g.fillAll (mhat::edge);
        g.setColour (juce::Colours::white);
        g.setFont (12.0f);
        g.drawText (files[row].getFileNameWithoutExtension(), 6, 0, w - 8, h, juce::Justification::centredLeft, true);
    }

    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override
    {
        if (row >= 0 && row < files.size() && onImport) onImport (files[row]);
    }
};

// ============================================================== pagina
MidiPage::MidiPage (MidiPatternEditor& e, SampleManager& s) : editor (e), samples (s)
{
    roll = std::make_unique<PianoRoll> (editor, samples);
    viewport.setViewedComponent (roll.get(), false);
    viewport.setScrollBarsShown (true, true);
    addAndMakeVisible (viewport);

    dragHandle = std::make_unique<DragHandle>();
    dragHandle->makeFile = [this] { return editor.makeTempMidi (currentExportOptions()); };
    addAndMakeVisible (*dragHandle);

    libModel = std::make_unique<LibraryModel>();
    libModel->onImport = [this] (const juce::File& f) { importPath (f, false); };
    library = std::make_unique<juce::ListBox> ("library", libModel.get());
    library->setRowHeight (20);
    addAndMakeVisible (*library);

    for (int i = 0; i < MidiPatternEditor::kNumPatterns; ++i)
    {
        auto& b = patternButtons[(size_t) i];
        b.setButtonText (juce::String::charToString ((juce::juce_wchar) ('A' + i)));
        b.setClickingTogglesState (true);
        b.setRadioGroupId (2);
        style (b);
        b.onClick = [this, i] { editor.setCurrent (i); };
        addAndMakeVisible (b);
    }

    for (auto* b : { &dupButton, &combineButton, &importButton, &appendButton, &exportButton, &libFolderButton,
                     &rollButton, &stutterButton, &tripletButton, &repeatButton, &variationButton, &humanizeButton,
                     &quantizeButton, &swingButton, &halfButton, &doubleButton, &copyButton, &pasteButton,
                     &deleteButton, &allButton })
    {
        style (*b);
        addAndMakeVisible (*b);
    }

    playButton.setClickingTogglesState (true);
    syncButton.setClickingTogglesState (true);
    syncButton.setToggleState (editor.getEngine().isFollowHostTempo(), juce::dontSendNotification);
    for (auto* b : { &speedHalf, &speedOne, &speedDouble })
    {
        b->setClickingTogglesState (true);
        b->setRadioGroupId (3);
    }
    speedOne.setToggleState (true, juce::dontSendNotification);
    for (auto* b : { &playButton, &syncButton, &speedHalf, &speedOne, &speedDouble, &reverseButton, &muteButton, &soloButton, &fxButton })
    {
        style (*b, b == &playButton);
        addAndMakeVisible (*b);
    }
    for (auto* b : { &reverseButton, &muteButton, &soloButton, &fxButton })
        b->setClickingTogglesState (true);

    bpmSlider.setRange (60.0, 200.0, 1.0);
    bpmSlider.setValue (editor.getEngine().getManualBpm(), juce::dontSendNotification);
    bpmSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    bpmSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 44, 20);
    bpmSlider.setTooltip ("BPM manual (cuando el DAW no da tempo o 'Tempo del DAW' esta apagado)");
    addAndMakeVisible (bpmSlider);
    addAndMakeVisible (bpmLabel);
    addAndMakeVisible (gridLabel);

    swingSlider.setRange (0.0, 50.0, 1.0);
    swingSlider.setValue (12.0, juce::dontSendNotification);
    swingSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    swingSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 36, 20);
    addAndMakeVisible (swingSlider);

    const char* gridNames[] = { "1/16", "1/32", "1/64", "1/8T", "1/16T", "1/32T" };
    for (int i = 0; i < 6; ++i) gridBox.addItem (gridNames[i], i + 1);
    gridBox.setSelectedId (1, juce::dontSendNotification);
    shapeBox.addItem ("Roll plano", 1); shapeBox.addItem ("Roll crescendo", 2); shapeBox.addItem ("Roll decrescendo", 3);
    shapeBox.setSelectedId (2, juce::dontSendNotification);
    expNotesBox.addItem ("Exportar: notas = slots M-HAT", 1); expNotesBox.addItem ("Exportar: notas = pitch (60 base)", 2);
    expNotesBox.setSelectedId (1, juce::dontSendNotification);
    for (int i = 0; i < 4; ++i) expLoopsBox.addItem (juce::String (1 << i) + (i == 0 ? " vez" : " veces"), i + 1);
    expLoopsBox.setSelectedId (1, juce::dontSendNotification);
    importModeBox.addItem ("Importar notas como PITCH (60 = 0 st)", 1);
    importModeBox.addItem ("Importar notas como SLOTS (36 = slot 1)", 2);
    importModeBox.setSelectedId (1, juce::dontSendNotification);
    for (int i = 1; i <= 24; ++i) importSlotBox.addItem ("Slot destino " + juce::String (i), i);
    importSlotBox.setSelectedId (1, juce::dontSendNotification);
    for (auto* c : { &gridBox, &shapeBox, &expNotesBox, &expLoopsBox, &importModeBox, &importSlotBox })
        addAndMakeVisible (*c);

    gridBox.onChange = [this] { roll->setGrid (gridTicks()); };

    playButton.onClick = [this]
    {
        editor.getEngine().setInternalPlay (playButton.getToggleState());
        playButton.setButtonText (playButton.getToggleState() ? "STOP" : "PLAY");
    };
    syncButton.onClick = [this] { editor.getEngine().setFollowHostTempo (syncButton.getToggleState()); };
    bpmSlider.onValueChange = [this] { editor.getEngine().setManualBpm (bpmSlider.getValue()); };
    speedHalf.onClick   = [this] { editor.getEngine().setSpeed (0.5); };
    speedOne.onClick    = [this] { editor.getEngine().setSpeed (1.0); };
    speedDouble.onClick = [this] { editor.getEngine().setSpeed (2.0); };

    dupButton.onClick = [this] { editor.duplicateCurrent(); };
    combineButton.onClick = [this]
    {
        juce::PopupMenu m;
        const int cur = editor.getCurrent();
        for (int i = 0; i < MidiPatternEditor::kNumPatterns; ++i)
            if (i != cur && ! editor.isPatternEmpty (i))
            {
                m.addItem (100 + i, "Superponer " + editor.getPatternName (i));
                m.addItem (200 + i, "Anadir al final: " + editor.getPatternName (i));
            }
        if (m.getNumItems() == 0) { say ("No hay otros patrones con notas para combinar."); return; }
        m.showMenuAsync (juce::PopupMenu::Options(), [this] (int r)
        {
            if (r >= 200) editor.combineFrom (r - 200, true);
            else if (r >= 100) editor.combineFrom (r - 100, false);
        });
    };

    auto chooseMidi = [this] (bool append)
    {
        chooser = std::make_unique<juce::FileChooser> ("Elige un archivo MIDI", juce::File(), "*.mid;*.midi");
        juce::Component::SafePointer<MidiPage> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [safe, append] (const juce::FileChooser& fc)
                              {
                                  if (safe != nullptr && fc.getResult() != juce::File())
                                      safe->importPath (fc.getResult(), append);
                              });
    };
    importButton.onClick = [chooseMidi] { chooseMidi (false); };
    appendButton.onClick = [chooseMidi] { chooseMidi (true); };

    exportButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Exportar patron como MIDI", juce::File(), "*.mid");
        juce::Component::SafePointer<MidiPage> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                                  | juce::FileBrowserComponent::warnAboutOverwriting,
                              [safe] (const juce::FileChooser& fc)
                              {
                                  if (safe == nullptr || fc.getResult() == juce::File()) return;
                                  const auto f = fc.getResult().withFileExtension ("mid");
                                  const auto o = safe->currentExportOptions();
                                  safe->say (safe->editor.exportFile (f, o)
                                                 ? "Exportado a " + f.getFullPathName() + " (" + juce::String (o.bpm, 0) + " BPM)"
                                                 : "No se pudo exportar el archivo.");
                              });
    };

    libFolderButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Carpeta con tus MIDIs", juce::File(), "");
        juce::Component::SafePointer<MidiPage> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                              [safe] (const juce::FileChooser& fc)
                              {
                                  if (safe == nullptr || fc.getResult() == juce::File()) return;
                                  safe->editor.setLibraryDir (fc.getResult().getFullPathName());
                                  safe->rescanLibrary();
                              });
    };

    // ---- generadores y edicion ----
    rollButton.onClick = [this]
    {
        const int div = gridTicks() <= 240 ? gridTicks() : 120;
        const auto shape = shapeBox.getSelectedId() == 1 ? mhat::ops::RollShape::Flat
                         : shapeBox.getSelectedId() == 3 ? mhat::ops::RollShape::Decrescendo
                                                         : mhat::ops::RollShape::Crescendo;
        editor.edit ([div, shape] (mhat::Pattern& p, std::vector<int>& s)
        {
            const auto ids = s;
            std::vector<int> added;
            for (int id : ids)
            {
                const auto n = mhat::ops::roll (p, id, mhat::kPPQ, div, shape);
                added.insert (added.end(), n.begin(), n.end());
            }
            s.insert (s.end(), added.begin(), added.end());
        });
    };
    stutterButton.onClick = [this]
    {
        const int div = gridTicks() <= 240 ? gridTicks() : 120;
        editor.edit ([div] (mhat::Pattern& p, std::vector<int>& s)
        {
            const auto n = mhat::ops::stutter (p, s, 3, div, 15);
            s.insert (s.end(), n.begin(), n.end());
        });
    };
    tripletButton.onClick = [this]
    {
        editor.edit ([] (mhat::Pattern& p, std::vector<int>& s) { s = mhat::ops::triplet (p, s, mhat::kPPQ / 2); });
    };
    repeatButton.onClick = [this]
    {
        editor.edit ([] (mhat::Pattern& p, std::vector<int>& s)
        {
            std::vector<int> ids = s;
            int offset = p.lengthTicks();
            if (ids.empty())
                for (const auto& h : p.hits) ids.push_back (h.id);
            else
            {
                int mn = 1 << 30, mx = 0;
                for (int id : ids) if (const auto* h = p.find (id)) { mn = std::min (mn, h->tick); mx = std::max (mx, h->tick); }
                offset = ((mx - mn) / mhat::kPPQ + 1) * mhat::kPPQ;
            }
            mhat::ops::repeat (p, ids, 1, offset);
        });
    };
    variationButton.onClick = [this]
    {
        const auto seed = (std::uint32_t) juce::Random::getSystemRandom().nextInt();
        editor.edit ([seed] (mhat::Pattern& p, std::vector<int>& s)
        {
            const auto v = mhat::ops::variation (p, seed, 50);
            p.hits = v.hits;
            p.nextId = v.nextId;
            s.clear();
        });
    };
    humanizeButton.onClick = [this]
    {
        const auto seed = (std::uint32_t) juce::Random::getSystemRandom().nextInt();
        editor.edit ([seed] (mhat::Pattern& p, std::vector<int>& s)
        {
            std::vector<int> ids = s;
            if (ids.empty()) for (const auto& h : p.hits) ids.push_back (h.id);
            mhat::ops::humanize (p, ids, 24, 12, seed);
        });
    };
    quantizeButton.onClick = [this]
    {
        const int g = gridTicks();
        editor.edit ([g] (mhat::Pattern& p, std::vector<int>& s)
        {
            std::vector<int> ids = s;
            if (ids.empty()) for (const auto& h : p.hits) ids.push_back (h.id);
            mhat::ops::quantize (p, ids, g, 100);
        });
    };
    swingButton.onClick = [this]
    {
        const int pct = (int) swingSlider.getValue();
        editor.edit ([pct] (mhat::Pattern& p, std::vector<int>& s)
        {
            std::vector<int> ids = s;
            if (ids.empty()) for (const auto& h : p.hits) ids.push_back (h.id);
            mhat::ops::swing (p, ids, pct, 240);
        });
    };
    halfButton.onClick   = [this] { editor.edit ([] (mhat::Pattern& p, std::vector<int>&) { mhat::ops::scaleTime (p, 2.0); }); };
    doubleButton.onClick = [this] { editor.edit ([] (mhat::Pattern& p, std::vector<int>&) { mhat::ops::scaleTime (p, 0.5); }); };
    copyButton.onClick   = [this] { editor.copySelection(); say ("Copiado."); };
    pasteButton.onClick  = [this]
    {
        const auto sel = editor.getSelection();
        int at = 0;
        if (! sel.empty())
        {
            const auto p = editor.getPattern();
            int mx = 0;
            for (int id : sel) if (const auto* h = p.find (id)) mx = std::max (mx, h->tick);
            at = mx + mhat::kPPQ / 4;
        }
        editor.paste (at);
    };
    deleteButton.onClick = [this] { editor.edit ([] (mhat::Pattern& p, std::vector<int>& s) { mhat::ops::deleteHits (p, s); s.clear(); }); };
    allButton.onClick    = [this]
    {
        std::vector<int> all;
        for (const auto& h : editor.getPattern().hits) all.push_back (h.id);
        editor.setSelection (all);
    };

    // ---- inspector de golpes ----
    const char* names[] = { "Volume", "Pan", "Pitch", "Fine", "Velocity", "Start (fase 5)", "Length (fase 5)" };
    const double mins[] = { -60, -100, -24, -100, 1, 0, 1 };
    const double maxs[] = { 6, 100, 24, 100, 127, 100, 200 };
    const double steps[] = { 0.1, 1, 0.1, 1, 1, 1, 1 };
    for (size_t i = 0; i < params.size(); ++i)
    {
        auto& r = params[i];
        r.label.setText (names[i], juce::dontSendNotification);
        r.label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
        r.label.setFont (juce::Font (juce::FontOptions (12.0f)));
        r.slider.setRange (mins[i], maxs[i], steps[i]);
        r.slider.setSliderStyle (juce::Slider::LinearHorizontal);
        r.slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 60, 20);
        addAndMakeVisible (r.label);
        addAndMakeVisible (r.slider);
    }
    params[0].slider.textFromValueFunction = [] (double v) { return v <= -59.95 ? juce::String ("-inf") : juce::String (v, 1) + " dB"; };
    params[0].slider.setValue (0.0, juce::dontSendNotification);

    params[0].slider.onValueChange = [this] { const float v = (float) params[0].slider.getValue(); applyParam ([v] (mhat::Hit& h) { h.volumeDb = v; }); };
    params[1].slider.onValueChange = [this] { const float v = (float) params[1].slider.getValue(); applyParam ([v] (mhat::Hit& h) { h.pan = v; }); };
    params[2].slider.onValueChange = [this] { const float v = (float) params[2].slider.getValue(); applyParam ([v] (mhat::Hit& h) { h.pitch = v; }); };
    params[3].slider.onValueChange = [this] { const float v = (float) params[3].slider.getValue(); applyParam ([v] (mhat::Hit& h) { h.fine = v; }); };
    params[4].slider.onValueChange = [this] { const int v = (int) params[4].slider.getValue(); applyParam ([v] (mhat::Hit& h) { h.velocity = v; }); };
    params[5].slider.onValueChange = [this] { const float v = (float) params[5].slider.getValue() / 100.0f; applyParam ([v] (mhat::Hit& h) { h.start = v; }); };
    params[6].slider.onValueChange = [this] { const float v = (float) params[6].slider.getValue(); applyParam ([v] (mhat::Hit& h) { h.lengthPct = v; }); };

    reverseButton.onClick = [this] { const bool v = reverseButton.getToggleState(); applyParam ([v] (mhat::Hit& h) { h.reverse = v; }); };
    muteButton.onClick    = [this] { const bool v = muteButton.getToggleState();    applyParam ([v] (mhat::Hit& h) { h.mute = v; }); };
    soloButton.onClick    = [this] { const bool v = soloButton.getToggleState();    applyParam ([v] (mhat::Hit& h) { h.solo = v; }); };
    fxButton.onClick      = [this] { const bool v = fxButton.getToggleState();      applyParam ([v] (mhat::Hit& h) { h.fxBypass = v; }); };

    statusLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
    statusLabel.setFont (juce::Font (juce::FontOptions (12.0f)));
    addAndMakeVisible (statusLabel);
    say ("Click vacio = anadir golpe | click = seleccionar | arrastrar = mover | click derecho / Supr = borrar | Mayus = multiseleccion");

    editor.addChangeListener (this);
    rescanLibrary();
    syncUi();
    startTimerHz (30);
}

MidiPage::~MidiPage()
{
    stopTimer();
    editor.removeChangeListener (this);
    editor.getEngine().setInternalPlay (false);
}

void MidiPage::say (const juce::String& s) { statusLabel.setText (s, juce::dontSendNotification); }

int MidiPage::gridTicks() const
{
    return kGridValues[juce::jlimit (0, 5, gridBox.getSelectedId() - 1)];
}

mhat::ImportOptions MidiPage::currentImportOptions() const
{
    mhat::ImportOptions o;
    o.mode = importModeBox.getSelectedId() == 2 ? mhat::NoteMode::Slots : mhat::NoteMode::Pitch;
    o.targetSlot = juce::jmax (0, importSlotBox.getSelectedId() - 1);
    return o;
}

mhat::ExportOptions MidiPage::currentExportOptions() const
{
    mhat::ExportOptions o;
    const double bpm = editor.getEngine().getCurrentBpm();
    o.bpm = bpm > 1.0 ? bpm : editor.getEngine().getManualBpm();   // tempo del DAW si lo conocemos
    o.notes = expNotesBox.getSelectedId() == 2 ? mhat::ExportNotes::PitchNotes : mhat::ExportNotes::SlotNotes;
    o.repeats = 1 << juce::jlimit (0, 3, expLoopsBox.getSelectedId() - 1);
    return o;
}

void MidiPage::importPath (const juce::File& f, bool append)
{
    juce::String report;
    const bool ok = editor.importFile (f, currentImportOptions(), append, report);
    say (ok ? f.getFileName() + ": " + report : "No se pudo importar: " + report);
}

void MidiPage::rescanLibrary()
{
    libModel->files.clear();
    const juce::File dir (editor.getLibraryDir());
    if (dir.isDirectory())
    {
        auto found = dir.findChildFiles (juce::File::findFiles, false, "*.mid;*.midi");
        std::sort (found.begin(), found.end(), [] (const juce::File& a, const juce::File& b)
        {
            return a.getFileName().compareNatural (b.getFileName()) < 0;
        });
        libModel->files = found;
    }
    library->updateContent();
    library->repaint();
}

bool MidiPage::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& f : files)
    {
        const auto ext = juce::File (f).getFileExtension().toLowerCase();
        if (ext == ".mid" || ext == ".midi") return true;
    }
    return false;
}

void MidiPage::filesDropped (const juce::StringArray& files, int, int)
{
    for (const auto& f : files)
        if (isInterestedInFileDrag (juce::StringArray (f)))
        {
            importPath (juce::File (f), false);
            break;
        }
}

void MidiPage::applyParam (const std::function<void (mhat::Hit&)>& fn)
{
    if (updatingUi) return;
    editor.edit ([&fn] (mhat::Pattern& p, std::vector<int>& s)
    {
        for (int id : s)
            if (auto* h = p.find (id)) fn (*h);
    });
}

void MidiPage::syncUi()
{
    const auto pat = editor.getPattern();
    const auto sel = editor.getSelection();
    const int cur = editor.getCurrent();

    for (int i = 0; i < MidiPatternEditor::kNumPatterns; ++i)
    {
        auto& b = patternButtons[(size_t) i];
        b.setToggleState (i == cur, juce::dontSendNotification);
        b.setColour (juce::TextButton::buttonColourId, editor.isPatternEmpty (i) ? mhat::edge : mhat::edge.brighter (0.6f));
        b.setTooltip (editor.getPatternName (i));
    }

    updatingUi = true;
    const mhat::Hit* first = sel.empty() ? nullptr : pat.find (sel.front());
    for (auto& r : params) r.slider.setEnabled (first != nullptr);
    for (auto* b : { &reverseButton, &muteButton, &soloButton, &fxButton }) b->setEnabled (first != nullptr);

    if (first != nullptr)
    {
        params[0].slider.setValue (first->volumeDb, juce::dontSendNotification);
        params[1].slider.setValue (first->pan, juce::dontSendNotification);
        params[2].slider.setValue (first->pitch, juce::dontSendNotification);
        params[3].slider.setValue (first->fine, juce::dontSendNotification);
        params[4].slider.setValue (first->velocity, juce::dontSendNotification);
        params[5].slider.setValue (first->start * 100.0f, juce::dontSendNotification);
        params[6].slider.setValue (first->lengthPct, juce::dontSendNotification);
        reverseButton.setToggleState (first->reverse, juce::dontSendNotification);
        muteButton.setToggleState (first->mute, juce::dontSendNotification);
        soloButton.setToggleState (first->solo, juce::dontSendNotification);
        fxButton.setToggleState (first->fxBypass, juce::dontSendNotification);
    }
    updatingUi = false;

    repaint();
}

void MidiPage::changeListenerCallback (juce::ChangeBroadcaster*)
{
    roll->refresh();
    syncUi();
}

void MidiPage::timerCallback()
{
    editor.flushPending();
    editor.getEngine().releaseRetired();
    roll->tick();

    const bool playing = editor.getEngine().isInternalPlay();
    if (playButton.getToggleState() != playing)
    {
        playButton.setToggleState (playing, juce::dontSendNotification);
        playButton.setButtonText (playing ? "STOP" : "PLAY");
    }
}

void MidiPage::paint (juce::Graphics& g)
{
    g.fillAll (mhat::bg);

    auto r = getLocalBounds().reduced (6);
    r.removeFromBottom (18 + 4);              // etiqueta de estado
    auto insp = r.removeFromBottom (112);     // panel de parametros del golpe
    g.setColour (mhat::panel);
    g.fillRoundedRectangle (insp.toFloat(), 8.0f);
    g.setColour (mhat::yellow);
    g.setFont (12.0f);
    g.drawText ("GOLPES SELECCIONADOS (editan todos a la vez)", insp.getX() + 8, insp.getY() - 18, 360, 16,
                juce::Justification::centredLeft);
}

void MidiPage::resized()
{
    auto r = getLocalBounds().reduced (6);

    auto left = r.removeFromLeft (200);
    r.removeFromLeft (6);
    libFolderButton.setBounds (left.removeFromTop (26));
    left.removeFromTop (4);
    importSlotBox.setBounds (left.removeFromBottom (24));
    left.removeFromBottom (4);
    importModeBox.setBounds (left.removeFromBottom (24));
    left.removeFromBottom (4);
    library->setBounds (left);

    auto row1 = r.removeFromTop (28); r.removeFromTop (4);
    auto row2 = r.removeFromTop (28); r.removeFromTop (4);
    auto row3 = r.removeFromTop (28); r.removeFromTop (4);
    auto row4 = r.removeFromTop (28); r.removeFromTop (4);
    statusLabel.setBounds (r.removeFromBottom (18));
    r.removeFromBottom (4);
    auto insp = r.removeFromBottom (112);
    r.removeFromBottom (22);
    viewport.setBounds (r);

    {
        auto a = row1;
        for (auto& b : patternButtons) { b.setBounds (a.removeFromLeft (28)); a.removeFromLeft (3); }
        a.removeFromLeft (6);
        place (a, { { &dupButton, 70 }, { &combineButton, 90 }, { &importButton, 106 }, { &appendButton, 96 },
                    { &exportButton, 104 } });
        dragHandle->setBounds (row1.removeFromRight (130));
    }
    place (row2, { { &playButton, 56 }, { &syncButton, 100 }, { &bpmLabel, 30 }, { &bpmSlider, 170 },
                   { &speedHalf, 40 }, { &speedOne, 34 }, { &speedDouble, 34 }, { &gridLabel, 46 }, { &gridBox, 62 } });
    place (row3, { { &rollButton, 52 }, { &shapeBox, 120 }, { &stutterButton, 60 }, { &tripletButton, 58 },
                   { &repeatButton, 62 }, { &variationButton, 68 }, { &humanizeButton, 74 }, { &quantizeButton, 72 } });
    place (row4, { { &swingButton, 56 }, { &swingSlider, 130 }, { &halfButton, 76 }, { &doubleButton, 88 },
                   { &copyButton, 54 }, { &pasteButton, 52 }, { &deleteButton, 54 }, { &allButton, 44 },
                   { &expNotesBox, 190 }, { &expLoopsBox, 70 } });

    auto col1 = insp.reduced (8, 6);
    auto col2 = col1.removeFromRight (col1.getWidth() / 2);
    col1.removeFromRight (10);
    auto putRow = [] (juce::Rectangle<int>& area, ParamRow& pr)
    {
        auto line = area.removeFromTop (24);
        pr.label.setBounds (line.removeFromLeft (92));
        pr.slider.setBounds (line);
    };
    for (size_t i = 0; i < 4; ++i) putRow (col1, params[i]);
    for (size_t i = 4; i < 7; ++i) putRow (col2, params[i]);
    auto tg = col2.removeFromTop (26);
    place (tg, { { &muteButton, 48 }, { &soloButton, 48 }, { &reverseButton, 100 }, { &fxButton, 110 } });
}

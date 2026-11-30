#include "SamplesPage.h"

namespace
{
    constexpr int kRowH = 72;

    void styleButton (juce::TextButton& b, bool accent = false)
    {
        b.setColour (juce::TextButton::buttonColourId, accent ? mhat::yellow : mhat::edge);
        b.setColour (juce::TextButton::textColourOffId, accent ? mhat::bg : juce::Colours::white);
        b.setColour (juce::TextButton::textColourOnId, accent ? mhat::bg : juce::Colours::white);
    }

    void showError (const juce::String& msg)
    {
        if (msg.isEmpty())
            return;
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "M-HAT", msg);
    }
}

// ============================================================== fila de un slot
class SampleRow : public juce::Component,
                  public juce::FileDragAndDropTarget
{
public:
    SampleRow (SampleManager& m, int slotIndex) : manager (m), slot (slotIndex)
    {
        styleButton (playButton, true);
        styleButton (loadButton);
        styleButton (clearButton);
        addAndMakeVisible (playButton);
        addAndMakeVisible (loadButton);
        addAndMakeVisible (clearButton);

        playButton.onClick  = [this] { manager.preview (slot); };
        loadButton.onClick  = [this] { chooseFiles(); };
        clearButton.onClick = [this] { manager.clearSlot (slot); };
        update();
    }

    void update()
    {
        entry = manager.getEntry (slot);
        playButton.setEnabled (entry.isLoaded());
        clearButton.setEnabled (entry.isLoaded() || entry.missing);
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (2.0f);
        g.setColour (mhat::panel);
        g.fillRoundedRectangle (r, 10.0f);
        g.setColour (dragOver ? mhat::yellow : mhat::edge);
        g.drawRoundedRectangle (r, 10.0f, dragOver ? 2.0f : 1.0f);

        auto na = numArea;
        g.setColour (mhat::yellow);
        g.setFont (20.0f);
        g.drawText (juce::String (slot + 1).paddedLeft ('0', 2), na.removeFromTop (34), juce::Justification::centred);
        g.setColour (juce::Colours::grey);
        g.setFont (10.0f);
        g.drawText ("N" + juce::String (AudioEngine::kFirstNote + slot), na, juce::Justification::centredTop);

        juce::String title, info;
        if (entry.isLoaded())
        {
            title = entry.name;
            info = juce::String (entry.durationSec, 3) + " s  |  "
                 + juce::String (entry.sampleRate / 1000.0, 1) + " kHz  |  "
                 + (entry.numChannels == 1 ? "mono" : "estereo");
        }
        else if (entry.missing)
        {
            title = "FALTA: " + entry.name;
            info = entry.file.getFullPathName();
        }
        else
        {
            title = "Vacio";
            info = "Arrastra un WAV aqui o pulsa Cargar";
        }

        auto ta = textArea;
        g.setColour (entry.isLoaded() ? juce::Colours::white : juce::Colours::grey);
        g.setFont (15.0f);
        g.drawText (title, ta.removeFromTop (26), juce::Justification::centredLeft, true);
        g.setColour (juce::Colours::grey);
        g.setFont (12.0f);
        g.drawText (info, ta, juce::Justification::centredLeft, true);

        g.setColour (mhat::bg);
        g.fillRoundedRectangle (waveArea.toFloat(), 6.0f);

        if (entry.peaks != nullptr && ! entry.peaks->empty() && waveArea.getWidth() > 0)
        {
            const auto& pk = *entry.peaks;
            const int n = (int) pk.size();
            const float cy = (float) waveArea.getCentreY();
            const float half = (float) waveArea.getHeight() * 0.5f - 4.0f;

            g.setColour (mhat::yellow);
            for (int x = 0; x < waveArea.getWidth(); ++x)
            {
                const int idx = juce::jmin (n - 1, x * n / waveArea.getWidth());
                const float h = juce::jmax (1.0f, pk[(size_t) idx] * half);
                g.fillRect ((float) (waveArea.getX() + x), cy - h, 1.0f, h * 2.0f);
            }
        }
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced (8, 8);
        numArea = r.removeFromLeft (44);
        r.removeFromLeft (6);
        clearButton.setBounds (r.removeFromRight (34).reduced (0, 12));
        r.removeFromRight (4);
        loadButton.setBounds (r.removeFromRight (64).reduced (0, 12));
        r.removeFromRight (4);
        playButton.setBounds (r.removeFromRight (56).reduced (0, 12));
        r.removeFromRight (8);
        textArea = r.removeFromLeft (juce::jmin (220, r.getWidth() / 2));
        r.removeFromLeft (8);
        waveArea = r;
    }

    bool isInterestedInFileDrag (const juce::StringArray& files) override
    {
        for (const auto& f : files)
        {
            const auto ext = juce::File (f).getFileExtension().toLowerCase();
            if (ext == ".wav" || ext == ".aif" || ext == ".aiff" || ext == ".flac")
                return true;
        }
        return false;
    }

    void fileDragEnter (const juce::StringArray&, int, int) override { dragOver = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dragOver = false; repaint(); }

    void filesDropped (const juce::StringArray& files, int, int) override
    {
        dragOver = false;
        repaint();
        juce::String report;
        manager.loadFiles (slot, files, report);
        showError (report);
    }

private:
    void chooseFiles()
    {
        chooser = std::make_unique<juce::FileChooser> ("Elige uno o varios archivos de audio", juce::File(),
                                                        "*.wav;*.aif;*.aiff;*.flac");
        const auto flags = juce::FileBrowserComponent::openMode
                         | juce::FileBrowserComponent::canSelectFiles
                         | juce::FileBrowserComponent::canSelectMultipleItems;

        juce::Component::SafePointer<SampleRow> safe (this);
        chooser->launchAsync (flags, [safe] (const juce::FileChooser& fc)
        {
            if (safe == nullptr)
                return;

            juce::StringArray paths;
            for (const auto& f : fc.getResults())
                paths.add (f.getFullPathName());

            if (paths.isEmpty())
                return;

            juce::String report;
            safe->manager.loadFiles (safe->slot, paths, report);
            showError (report);
        });
    }

    SampleManager& manager;
    int slot;
    SampleManager::Entry entry;
    juce::TextButton playButton { "PLAY" }, loadButton { "Cargar" }, clearButton { "X" };
    juce::Rectangle<int> numArea, textArea, waveArea;
    bool dragOver = false;
    std::unique_ptr<juce::FileChooser> chooser;
};

// ============================================================== pagina
SamplesPage::SamplesPage (SampleManager& m) : manager (m)
{
    viewport.setViewedComponent (&content, false);
    viewport.setScrollBarsShown (true, false);
    addAndMakeVisible (viewport);

    for (auto* b : { &addButton, &saveBankButton, &loadBankButton, &testButton })
    {
        styleButton (*b, b == &addButton);
        addAndMakeVisible (*b);
    }

    addButton.onClick = [this]
    {
        if (! manager.addSlot())
            showError ("Maximo alcanzado: " + juce::String (AudioEngine::kMaxSlots)
                       + " muestras (notas MIDI 36 a 127).");
    };

    testButton.onClick = [this] { manager.loadTestSounds(); };

    saveBankButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Guardar banco", juce::File(), "*.mhatbank");
        const auto flags = juce::FileBrowserComponent::saveMode
                         | juce::FileBrowserComponent::canSelectFiles
                         | juce::FileBrowserComponent::warnAboutOverwriting;

        juce::Component::SafePointer<SamplesPage> safe (this);
        chooser->launchAsync (flags, [safe] (const juce::FileChooser& fc)
        {
            if (safe == nullptr)
                return;
            auto f = fc.getResult();
            if (f == juce::File())
                return;
            f = f.withFileExtension ("mhatbank");
            if (! safe->manager.saveBank (f))
                showError ("No se pudo guardar el banco.");
        });
    };

    loadBankButton.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Cargar banco", juce::File(), "*.mhatbank");
        const auto flags = juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;

        juce::Component::SafePointer<SamplesPage> safe (this);
        chooser->launchAsync (flags, [safe] (const juce::FileChooser& fc)
        {
            if (safe == nullptr)
                return;
            auto f = fc.getResult();
            if (f == juce::File())
                return;
            juce::String report;
            safe->manager.loadBank (f, report);
            showError (report);
        });
    };

    manager.addChangeListener (this);
    rebuildRows();
}

SamplesPage::~SamplesPage()
{
    manager.removeChangeListener (this);
}

void SamplesPage::changeListenerCallback (juce::ChangeBroadcaster*)
{
    if (manager.getNumSlots() != (int) rows.size())
        rebuildRows();
    else
        for (auto& r : rows)
            r->update();
}

void SamplesPage::rebuildRows()
{
    rows.clear();
    const int n = manager.getNumSlots();
    for (int i = 0; i < n; ++i)
    {
        auto r = std::make_unique<SampleRow> (manager, i);
        content.addAndMakeVisible (*r);
        rows.push_back (std::move (r));
    }
    layoutRows();
}

void SamplesPage::layoutRows()
{
    const int w = juce::jmax (100, viewport.getMaximumVisibleWidth());
    content.setSize (w, (int) rows.size() * kRowH);
    for (size_t i = 0; i < rows.size(); ++i)
        rows[i]->setBounds (0, (int) i * kRowH, w, kRowH);
}

void SamplesPage::paint (juce::Graphics& g)
{
    g.setColour (mhat::bg);
    g.fillRect (getLocalBounds());
}

void SamplesPage::resized()
{
    auto area = getLocalBounds().reduced (8);
    auto bar = area.removeFromBottom (40);
    area.removeFromBottom (6);
    viewport.setBounds (area);

    addButton.setBounds (bar.removeFromLeft (150));
    bar.removeFromLeft (6);
    saveBankButton.setBounds (bar.removeFromLeft (120));
    bar.removeFromLeft (6);
    loadBankButton.setBounds (bar.removeFromLeft (120));
    testButton.setBounds (bar.removeFromRight (200));

    layoutRows();
}

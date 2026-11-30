#include "PluginEditor.h"
#include "UI/SamplesPage.h"
#include "UI/MidiPage.h"

namespace
{
    // Pagina provisional: se sustituye por la pestana real en fases posteriores.
    class PlaceholderPage : public juce::Component
    {
    public:
        explicit PlaceholderPage (juce::String n) : name (std::move (n)) {}

        void paint (juce::Graphics& g) override
        {
            auto area = getLocalBounds().toFloat().reduced (8.0f);
            g.setColour (mhat::panel);
            g.fillRoundedRectangle (area, 12.0f);
            g.setColour (mhat::edge);
            g.drawRoundedRectangle (area, 12.0f, 1.0f);

            g.setColour (mhat::yellow);
            g.setFont (28.0f);
            g.drawText (name, getLocalBounds().removeFromTop (getHeight() / 2),
                        juce::Justification::centredBottom);
            g.setColour (juce::Colours::grey);
            g.setFont (14.0f);
            g.drawText ("Pendiente de implementar (fase posterior)",
                        getLocalBounds().removeFromBottom (getHeight() / 2),
                        juce::Justification::centredTop);
        }

    private:
        juce::String name;
    };

    void drawMeter (juce::Graphics& g, juce::Rectangle<int> r, float peak)
    {
        const float db = juce::Decibels::gainToDecibels (peak, -60.0f);
        const float norm = juce::jlimit (0.0f, 1.0f, juce::jmap (db, -60.0f, 0.0f, 0.0f, 1.0f));

        auto rf = r.toFloat();
        g.setColour (mhat::edge);
        g.fillRoundedRectangle (rf, 3.0f);

        g.setColour ((peak > 1.0f ? juce::Colours::red : mhat::yellow).withAlpha (0.25f));
        g.fillRoundedRectangle (rf.withWidth (rf.getWidth() * norm).expanded (0.0f, 2.0f), 4.0f);
        g.setColour (peak > 1.0f ? juce::Colours::red : mhat::yellow);
        g.fillRoundedRectangle (rf.withWidth (rf.getWidth() * norm), 3.0f);
    }
}

MHatAudioProcessorEditor::MHatAudioProcessorEditor (MHatAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&laf);
    setSize (1000, 640);

    tabs.addTab ("SAMPLES", mhat::bg, new SamplesPage (processor.getSampleManager()), true);

    tabs.addTab ("MIDI", mhat::bg,
                 new MidiPage (processor.getPatternEditor(), processor.getSampleManager()), true);

    const char* names[] = { "PITCH", "MIXER", "MASTER" };
    for (auto* n : names)
        tabs.addTab (n, mhat::bg, new PlaceholderPage (n), true);

    tabs.setTabBarDepth (36);
    tabs.setOutline (0);
    tabs.getTabbedButtonBar().setColour (juce::TabbedButtonBar::tabTextColourId, juce::Colours::grey);
    tabs.getTabbedButtonBar().setColour (juce::TabbedButtonBar::frontTextColourId, mhat::yellow);
    addAndMakeVisible (tabs);

    masterSlider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    masterSlider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
    masterSlider.setTextValueSuffix (" dB");
    addAndMakeVisible (masterSlider);
    masterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, "master", masterSlider);

    startTimerHz (30);
}

MHatAudioProcessorEditor::~MHatAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MHatAudioProcessorEditor::timerCallback()
{
    processor.getEngine().releaseRetiredBuffers();
    const float l = processor.getEngine().takePeakL();
    const float r = processor.getEngine().takePeakR();
    shownL = juce::jmax (l, shownL * 0.85f);
    shownR = juce::jmax (r, shownR * 0.85f);
    repaint (meterArea);
}

void MHatAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (mhat::bg);

    g.setColour (mhat::yellow);
    g.setFont (36.0f);
    g.drawText ("M-HAT", 20, 8, 200, 44, juce::Justification::centredLeft);

    g.setColour (juce::Colours::grey);
    g.setFont (13.0f);
    g.drawText ("DJ MICHEL  -  HI-HAT CREATION STUDIO", 20, 48, 360, 18, juce::Justification::centredLeft);

    // linea de neon decorativa (como la cabecera de la referencia)
    const float x1 = 400.0f, x2 = (float) meterArea.getX() - 16.0f, y = 36.0f;
    for (int i = 3; i >= 1; --i)
    {
        g.setColour (mhat::yellow.withAlpha (0.08f * (float) (4 - i)));
        g.drawLine (x1, y, x2, y, (float) i * 3.0f);
    }
    g.setColour (mhat::yellow);
    g.drawLine (x1, y, x2, y, 2.0f);

    auto m = meterArea;
    drawMeter (g, m.removeFromTop (10), shownL);
    m.removeFromTop (6);
    drawMeter (g, m.removeFromTop (10), shownR);
}

void MHatAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();
    auto header = area.removeFromTop (74);
    masterSlider.setBounds (header.removeFromRight (110).reduced (6));
    meterArea = header.removeFromRight (240).reduced (8, 22);
    tabs.setBounds (area);
}

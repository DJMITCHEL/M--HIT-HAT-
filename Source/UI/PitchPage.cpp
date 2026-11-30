#include "PitchPage.h"
#include <algorithm>

namespace
{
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

PitchPage::PitchPage (MidiPatternEditor& e) : editor (e)
{
    // Pitch/Fine/Start/Length/Reverse
    const char* pitchNames[] = { "Pitch (st)", "Fine (cents)", "Start (%)", "Length (%)", "Reverse" };
    const double pitchMins[] = { -24, -100, 0, 1, 0 };
    const double pitchMaxs[] = { 24, 100, 100, 200, 1 };
    const double pitchSteps[] = { 0.1, 1, 1, 1, 1 };

    for (size_t i = 0; i < pitchParams.size(); ++i)
    {
        auto& r = pitchParams[i];
        r.label.setText (pitchNames[i], juce::dontSendNotification);
        r.label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
        r.label.setFont (juce::Font (juce::FontOptions (12.0f)));
        r.slider.setRange (pitchMins[i], pitchMaxs[i], pitchSteps[i]);
        r.slider.setSliderStyle (juce::Slider::LinearHorizontal);
        r.slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 60, 20);
        addAndMakeVisible (r.label);
        addAndMakeVisible (r.slider);
    }

    pitchParams[0].slider.textFromValueFunction = [] (double v) { return juce::String (v, 1) + " st"; };
    pitchParams[1].slider.textFromValueFunction = [] (double v) { return juce::String ((int) v) + " c"; };
    pitchParams[2].slider.textFromValueFunction = [] (double v) { return juce::String ((int) v) + "%"; };
    pitchParams[3].slider.textFromValueFunction = [] (double v) { return juce::String ((int) v) + "%"; };

    pitchParams[0].slider.onValueChange = [this] { const float v = (float) pitchParams[0].slider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.pitch = v; }); };
    pitchParams[1].slider.onValueChange = [this] { const float v = (float) pitchParams[1].slider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.fine = v; }); };
    pitchParams[2].slider.onValueChange = [this] { const float v = (float) pitchParams[2].slider.getValue() / 100.0f; applyPitchParam ([v] (mhat::Hit& h) { h.start = v; }); };
    pitchParams[3].slider.onValueChange = [this] { const float v = (float) pitchParams[3].slider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.lengthPct = v; }); };
    pitchParams[4].slider.setVisible (false); // Reverse uses button instead

    reverseButton.setClickingTogglesState (true);
    style (reverseButton);
    reverseButton.onClick = [this] { const bool v = reverseButton.getToggleState(); applyPitchParam ([v] (mhat::Hit& h) { h.reverse = v; }); };
    addAndMakeVisible (reverseButton);

    // Compressor
    compLabel.setColour (juce::Label::textColourId, mhat::yellow);
    compLabel.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    addAndMakeVisible (compLabel);

    const char* compNames[] = { "Threshold (dB)", "Ratio", "Attack (ms)", "Release (ms)", "Knee (dB)", "Makeup (dB)" };
    const double compMins[] = { -60, 1, 0.1, 1, 0, -24 };
    const double compMaxs[] = { 0, 20, 100, 500, 24, 24 };
    const double compSteps[] = { 0.1, 0.1, 0.1, 1, 0.1, 0.1 };

    for (size_t i = 0; i < compParams.size(); ++i)
    {
        auto& r = compParams[i];
        r.label.setText (compNames[i], juce::dontSendNotification);
        r.label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
        r.label.setFont (juce::Font (juce::FontOptions (11.0f)));
        r.slider.setRange (compMins[i], compMaxs[i], compSteps[i]);
        r.slider.setSliderStyle (juce::Slider::LinearHorizontal);
        r.slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 50, 18);
        addAndMakeVisible (r.label);
        addAndMakeVisible (r.slider);
    }

    compParams[0].slider.textFromValueFunction = [] (double v) { return v <= -59.95 ? juce::String ("-inf") : juce::String (v, 1) + " dB"; };
    compParams[1].slider.textFromValueFunction = [] (double v) { return juce::String (v, 1) + ":1"; };
    compParams[2].slider.textFromValueFunction = [] (double v) { return juce::String (v, 1) + " ms"; };
    compParams[3].slider.textFromValueFunction = [] (double v) { return juce::String ((int) v) + " ms"; };

    compParams[0].slider.onValueChange = [this] { const float v = (float) compParams[0].slider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.compThresholdDb = v; }); };
    compParams[1].slider.onValueChange = [this] { const float v = (float) compParams[1].slider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.compRatio = v; }); };
    compParams[2].slider.onValueChange = [this] { const float v = (float) compParams[2].slider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.compAttackMs = v; }); };
    compParams[3].slider.onValueChange = [this] { const float v = (float) compParams[3].slider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.compReleaseMs = v; }); };
    compParams[4].slider.onValueChange = [this] { const float v = (float) compParams[4].slider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.compKneeDb = v; }); };
    compParams[5].slider.onValueChange = [this] { const float v = (float) compParams[5].slider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.compMakeupGainDb = v; }); };

    compEnableButton.setClickingTogglesState (true);
    style (compEnableButton);
    compEnableButton.onClick = [this] { const bool v = compEnableButton.getToggleState(); applyPitchParam ([v] (mhat::Hit& h) { h.compEnabled = v; }); };
    addAndMakeVisible (compEnableButton);

    // EQ
    eqLabel.setColour (juce::Label::textColourId, mhat::yellow);
    eqLabel.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    addAndMakeVisible (eqLabel);

    for (size_t i = 0; i < eqParams.size(); ++i)
    {
        auto& r = eqParams[i];
        r.label.setText (eqNames[i], juce::dontSendNotification);
        r.label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
        r.label.setFont (juce::Font (juce::FontOptions (11.0f)));
        r.label.setJustificationType (juce::Justification::centredRight);

        r.freqSlider.setRange (20.0, 20000.0, 1.0);
        r.freqSlider.setSliderStyle (juce::Slider::LinearHorizontal);
        r.freqSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 50, 18);
        r.freqSlider.setSkewFactorFromMidPoint (1000.0);

        r.gainSlider.setRange (-24.0, 24.0, 0.1);
        r.gainSlider.setSliderStyle (juce::Slider::LinearHorizontal);
        r.gainSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 50, 18);

        r.qSlider.setRange (0.1, 10.0, 0.01);
        r.qSlider.setSliderStyle (juce::Slider::LinearHorizontal);
        r.qSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 40, 18);

        r.enableButton.setButtonText ("ON");
        r.enableButton.setClickingTogglesState (true);
        style (r.enableButton);

        addAndMakeVisible (r.label);
        addAndMakeVisible (r.freqSlider);
        addAndMakeVisible (r.gainSlider);
        addAndMakeVisible (r.qSlider);
        addAndMakeVisible (r.enableButton);
    }

    // Default frequencies
    eqParams[0].freqSlider.setValue (200.0, juce::dontSendNotification);
    eqParams[1].freqSlider.setValue (1000.0, juce::dontSendNotification);
    eqParams[2].freqSlider.setValue (5000.0, juce::dontSendNotification);
    eqParams[0].qSlider.setValue (1.0, juce::dontSendNotification);
    eqParams[1].qSlider.setValue (1.0, juce::dontSendNotification);
    eqParams[2].qSlider.setValue (1.0, juce::dontSendNotification);

    eqParams[0].freqSlider.onValueChange = [this] { const float v = (float) eqParams[0].freqSlider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.eqLowFreq = v; }); };
    eqParams[0].gainSlider.onValueChange = [this] { const float v = (float) eqParams[0].gainSlider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.eqLowGainDb = v; }); };
    eqParams[0].qSlider.onValueChange = [this] { const float v = (float) eqParams[0].qSlider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.eqLowQ = v; }); };
    eqParams[0].enableButton.onClick = [this] { const bool v = eqParams[0].enableButton.getToggleState(); applyPitchParam ([v] (mhat::Hit& h) { h.eqLowEnabled = v; }); };

    eqParams[1].freqSlider.onValueChange = [this] { const float v = (float) eqParams[1].freqSlider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.eqMidFreq = v; }); };
    eqParams[1].gainSlider.onValueChange = [this] { const float v = (float) eqParams[1].gainSlider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.eqMidGainDb = v; }); };
    eqParams[1].qSlider.onValueChange = [this] { const float v = (float) eqParams[1].qSlider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.eqMidQ = v; }); };
    eqParams[1].enableButton.onClick = [this] { const bool v = eqParams[1].enableButton.getToggleState(); applyPitchParam ([v] (mhat::Hit& h) { h.eqMidEnabled = v; }); };

    eqParams[2].freqSlider.onValueChange = [this] { const float v = (float) eqParams[2].freqSlider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.eqHighFreq = v; }); };
    eqParams[2].gainSlider.onValueChange = [this] { const float v = (float) eqParams[2].gainSlider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.eqHighGainDb = v; }); };
    eqParams[2].qSlider.onValueChange = [this] { const float v = (float) eqParams[2].qSlider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.eqHighQ = v; }); };
    eqParams[2].enableButton.onClick = [this] { const bool v = eqParams[2].enableButton.getToggleState(); applyPitchParam ([v] (mhat::Hit& h) { h.eqHighEnabled = v; }); };

    // Saturation
    satLabel.setColour (juce::Label::textColourId, mhat::yellow);
    satLabel.setFont (juce::Font (juce::FontOptions (13.0f, juce::Font::bold)));
    addAndMakeVisible (satLabel);

    const char* satNames[] = { "Drive", "Mix", "Output (dB)" };
    const double satMins[] = { 1.0, 0.0, -24.0 };
    const double satMaxs[] = { 20.0, 1.0, 24.0 };
    const double satSteps[] = { 0.1, 0.01, 0.1 };

    for (size_t i = 0; i < 3; ++i)
    {
        auto& r = satParams[i];
        r.label.setText (satNames[i], juce::dontSendNotification);
        r.label.setColour (juce::Label::textColourId, juce::Colours::lightgrey);
        r.label.setFont (juce::Font (juce::FontOptions (11.0f)));
        r.slider.setRange (satMins[i], satMaxs[i], satSteps[i]);
        r.slider.setSliderStyle (juce::Slider::LinearHorizontal);
        r.slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 50, 18);
        addAndMakeVisible (r.label);
        addAndMakeVisible (r.slider);
    }

    satParams[0].slider.textFromValueFunction = [] (double v) { return juce::String (v, 1) + "x"; };
    satParams[1].slider.textFromValueFunction = [] (double v) { return juce::String (v, 2); };
    satParams[2].slider.textFromValueFunction = [] (double v) { return juce::String (v, 1) + " dB"; };

    satParams[0].slider.onValueChange = [this] { const float v = (float) satParams[0].slider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.satDrive = v; }); };
    satParams[1].slider.onValueChange = [this] { const float v = (float) satParams[1].slider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.satMix = v; }); };
    satParams[2].slider.onValueChange = [this] { const float v = (float) satParams[2].slider.getValue(); applyPitchParam ([v] (mhat::Hit& h) { h.satOutputGainDb = v; }); };

    satTypeBox.addItem ("Soft Clip", 1);
    satTypeBox.addItem ("Hard Clip", 2);
    satTypeBox.addItem ("Tube", 3);
    satTypeBox.addItem ("Tape", 4);
    satTypeBox.addItem ("Wave Shaper", 5);
    satTypeBox.setSelectedId (1, juce::dontSendNotification);
    satTypeBox.onChange = [this] { const int v = satTypeBox.getSelectedId() - 1; applyPitchParam ([v] (mhat::Hit& h) { h.satType = v; }); };
    addAndMakeVisible (satTypeBox);

    satEnableButton.setClickingTogglesState (true);
    style (satEnableButton);
    satEnableButton.onClick = [this] { const bool v = satEnableButton.getToggleState(); applyPitchParam ([v] (mhat::Hit& h) { h.satEnabled = v; }); };
    addAndMakeVisible (satEnableButton);

    statusLabel.setColour (juce::Label::textColourId, juce::Colours::grey);
    statusLabel.setFont (juce::Font (juce::FontOptions (12.0f)));
    addAndMakeVisible (statusLabel);

    editor.addChangeListener (this);
    syncUi();
    startTimerHz (30);
}

PitchPage::~PitchPage()
{
    stopTimer();
    editor.removeChangeListener (this);
}

void PitchPage::changeListenerCallback (juce::ChangeBroadcaster*)
{
    syncUi();
}

void PitchPage::timerCallback()
{
    editor.flushPending();
}

void PitchPage::applyPitchParam (const std::function<void (mhat::Hit&)>& fn)
{
    if (updatingUi) return;
    editor.edit ([&fn] (mhat::Pattern& p, std::vector<int>& s)
    {
        for (int id : s)
            if (auto* h = p.find (id)) fn (*h);
    });
}

void PitchPage::syncUi()
{
    const auto pat = editor.getPattern();
    const auto sel = editor.getSelection();

    updatingUi = true;

    const mhat::Hit* first = sel.empty() ? nullptr : pat.find (sel.front());
    const bool hasSel = first != nullptr;

    // Pitch params
    for (auto& r : pitchParams) r.slider.setEnabled (hasSel);
    reverseButton.setEnabled (hasSel);

    if (hasSel)
    {
        pitchParams[0].slider.setValue (first->pitch, juce::dontSendNotification);
        pitchParams[1].slider.setValue (first->fine, juce::dontSendNotification);
        pitchParams[2].slider.setValue (first->start * 100.0f, juce::dontSendNotification);
        pitchParams[3].slider.setValue (first->lengthPct, juce::dontSendNotification);
        reverseButton.setToggleState (first->reverse, juce::dontSendNotification);
    }

    // Compressor
    for (auto& r : compParams) r.slider.setEnabled (hasSel);
    compEnableButton.setEnabled (hasSel);

    if (hasSel)
    {
        compParams[0].slider.setValue (first->compThresholdDb, juce::dontSendNotification);
        compParams[1].slider.setValue (first->compRatio, juce::dontSendNotification);
        compParams[2].slider.setValue (first->compAttackMs, juce::dontSendNotification);
        compParams[3].slider.setValue (first->compReleaseMs, juce::dontSendNotification);
        compParams[4].slider.setValue (first->compKneeDb, juce::dontSendNotification);
        compParams[5].slider.setValue (first->compMakeupGainDb, juce::dontSendNotification);
        compEnableButton.setToggleState (first->compEnabled, juce::dontSendNotification);
    }

    // EQ
    for (auto& r : eqParams)
    {
        r.freqSlider.setEnabled (hasSel);
        r.gainSlider.setEnabled (hasSel);
        r.qSlider.setEnabled (hasSel);
        r.enableButton.setEnabled (hasSel);
    }

    if (hasSel)
    {
        eqParams[0].freqSlider.setValue (first->eqLowFreq, juce::dontSendNotification);
        eqParams[0].gainSlider.setValue (first->eqLowGainDb, juce::dontSendNotification);
        eqParams[0].qSlider.setValue (first->eqLowQ, juce::dontSendNotification);
        eqParams[0].enableButton.setToggleState (first->eqLowEnabled, juce::dontSendNotification);

        eqParams[1].freqSlider.setValue (first->eqMidFreq, juce::dontSendNotification);
        eqParams[1].gainSlider.setValue (first->eqMidGainDb, juce::dontSendNotification);
        eqParams[1].qSlider.setValue (first->eqMidQ, juce::dontSendNotification);
        eqParams[1].enableButton.setToggleState (first->eqMidEnabled, juce::dontSendNotification);

        eqParams[2].freqSlider.setValue (first->eqHighFreq, juce::dontSendNotification);
        eqParams[2].gainSlider.setValue (first->eqHighGainDb, juce::dontSendNotification);
        eqParams[2].qSlider.setValue (first->eqHighQ, juce::dontSendNotification);
        eqParams[2].enableButton.setToggleState (first->eqHighEnabled, juce::dontSendNotification);
    }

    // Saturation
    for (auto& r : satParams) r.slider.setEnabled (hasSel);
    satTypeBox.setEnabled (hasSel);
    satEnableButton.setEnabled (hasSel);

    if (hasSel)
    {
        satParams[0].slider.setValue (first->satDrive, juce::dontSendNotification);
        satParams[1].slider.setValue (first->satMix, juce::dontSendNotification);
        satParams[2].slider.setValue (first->satOutputGainDb, juce::dontSendNotification);
        satTypeBox.setSelectedId (first->satType + 1, juce::dontSendNotification);
        satEnableButton.setToggleState (first->satEnabled, juce::dontSendNotification);
    }

    updatingUi = false;
    repaint();
}

void PitchPage::paint (juce::Graphics& g)
{
    g.fillAll (mhat::bg);
}

void PitchPage::resized()
{
    auto r = getLocalBounds().reduced (12);
    r.removeFromBottom (18 + 4);           // status
    auto statusArea = r.removeFromBottom (18);
    statusLabel.setBounds (statusArea);

    auto pitchArea = r.removeFromTop (140);
    auto compArea = r.removeFromTop (120);
    auto eqArea = r.removeFromTop (150);
    auto satArea = r.removeFromTop (100);

    // Pitch section
    {
        g.setColour (mhat::yellow);
        g.setFont (13.0f);
        g.drawText ("PITCH / FINE / START / LENGTH / REVERSE", pitchArea.getX() + 8, pitchArea.getY() - 20, 400, 18, juce::Justification::centredLeft);

        auto a = pitchArea.reduced (8, 6);
        auto col1 = a.removeFromLeft (a.getWidth() / 2);
        auto col2 = a;

        auto putRow = [] (juce::Rectangle<int>& area, ParamRow& pr, int labelW)
        {
            auto line = area.removeFromTop (24);
            pr.label.setBounds (line.removeFromLeft (labelW));
            pr.slider.setBounds (line);
        };

        for (size_t i = 0; i < 4; ++i) putRow (col1, pitchParams[i], 90);
        auto revLine = col1.removeFromTop (26);
        reverseButton.setBounds (revLine.removeFromLeft (80));
    }

    // Compressor
    {
        auto a = compArea.reduced (8, 6);
        compLabel.setBounds (a.removeFromTop (22));

        auto row1 = a.removeFromTop (24);
        auto row2 = a.removeFromTop (24);

        place (row1,
            { { &compParams[0].label, 100 }, { &compParams[0].slider, 140 },
              { &compParams[1].label, 50 }, { &compParams[1].slider, 80 },
              { &compParams[2].label, 80 }, { &compParams[2].slider, 100 },
              { &compParams[3].label, 80 }, { &compParams[3].slider, 100 } });

        place (row2,
            { { &compParams[4].label, 70 }, { &compParams[4].slider, 80 },
              { &compParams[5].label, 80 }, { &compParams[5].slider, 80 },
              { &compEnableButton, 60 } });
    }

    // EQ
    {
        auto a = eqArea.reduced (8, 6);
        eqLabel.setBounds (a.removeFromTop (22));

        for (size_t i = 0; i < eqParams.size(); ++i)
        {
            auto row = a.removeFromTop (28);
            auto& r = eqParams[i];
            r.label.setBounds (row.removeFromLeft (40));
            r.freqSlider.setBounds (row.removeFromLeft (130));
            row.removeFromLeft (6);
            r.gainSlider.setBounds (row.removeFromLeft (110));
            row.removeFromLeft (6);
            r.qSlider.setBounds (row.removeFromLeft (90));
            row.removeFromLeft (6);
            r.enableButton.setBounds (row.removeFromLeft (50));
        }
    }

    // Saturation
    {
        auto a = satArea.reduced (8, 6);
        satLabel.setBounds (a.removeFromTop (22));

        auto row1 = a.removeFromTop (24);
        auto row2 = a.removeFromTop (24);

        place (row1,
            { { &satParams[0].label, 50 }, { &satParams[0].slider, 100 },
              { &satParams[1].label, 40 }, { &satParams[1].slider, 80 },
              { &satParams[2].label, 80 }, { &satParams[2].slider, 100 },
              { &satTypeBox, 130 },
              { &satEnableButton, 60 } });
    }
}
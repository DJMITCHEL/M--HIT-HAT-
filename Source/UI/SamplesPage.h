#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "../Sampler/SampleManager.h"
#include "MHatLookAndFeel.h"

class SampleRow;

// Pestana SAMPLES: lista de slots con forma de onda real, preescucha,
// cargar / arrastrar y soltar, bancos y anadir muestras.
class SamplesPage : public juce::Component,
                    private juce::ChangeListener
{
public:
    explicit SamplesPage (SampleManager& manager);
    ~SamplesPage() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void rebuildRows();
    void layoutRows();

    SampleManager& manager;
    juce::Viewport viewport;
    juce::Component content;
    std::vector<std::unique_ptr<SampleRow>> rows;

    juce::TextButton addButton { "+ Anadir muestra" };
    juce::TextButton saveBankButton { "Guardar banco" };
    juce::TextButton loadBankButton { "Cargar banco" };
    juce::TextButton testButton { "Sonidos de prueba (TEST)" };
    std::unique_ptr<juce::FileChooser> chooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SamplesPage)
};

#pragma once
#include "PluginProcessor.h"

// Toda la interfaz se dibuja con vectores, en las coordenadas de la imagen de
// referencia (1774x887), y se escala a la ventana.
class GebeqEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GebeqEditor (GebeqProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob final : public juce::Slider
    {
        Knob();
        void paint (juce::Graphics&) override;
    };

    struct Toggle final : public juce::Button
    {
        Toggle (const juce::String& label, bool crosshair);
        void paintButton (juce::Graphics&, bool, bool) override;
        const bool isCrosshair;
    };

    void timerCallback() override;

    GebeqProcessor& processor;
    std::array<Knob, 5> knobs;
    Toggle hpfButton { "70Hz HPF", false }, autoButton { "Auto Gain", true };
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 5> attachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> hpfAttachment, autoAttachment;
    bool gainLocked = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GebeqEditor)
};

#pragma once
#include "PluginProcessor.h"

class BuildupEditor : public juce::AudioProcessorEditor
{
public:
    explicit BuildupEditor (BuildupProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::String id, name;
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox };
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };

    BuildupProcessor& proc;
    juce::Slider build { juce::Slider::LinearBarVertical, juce::Slider::NoTextBox };
    juce::Label buildLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> buildAttach;
    juce::ComboBox division;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> divAttach;
    std::array<Knob, 8> knobs;
};

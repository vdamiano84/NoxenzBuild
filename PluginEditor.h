#pragma once
#include "PluginProcessor.h"

namespace nx
{
    const juce::Colour bg      { 0xff050508 };
    const juce::Colour panel   { 0xff0f0f14 };
    const juce::Colour edge    { 0xff2a2a35 };
    const juce::Colour track   { 0xff25252e };
    const juce::Colour accent  { 0xffd946a8 };
    const juce::Colour accent2 { 0xff3cc4f0 };
    const juce::Colour dim     { 0xff8a8a96 };
}

class NoxenzLookAndFeel : public juce::LookAndFeel_V4
{
public:
    NoxenzLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float sliderPos,
                           float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
};

class BuildupEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BuildupEditor (BuildupProcessor&);
    ~BuildupEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    struct Knob
    {
        juce::String id, name;
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };

    BuildupProcessor& proc;
    NoxenzLookAndFeel lnf;
    juce::Slider build { juce::Slider::LinearBarVertical, juce::Slider::NoTextBox };
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> buildAttach;
    juce::ComboBox division;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> divAttach;
    std::array<Knob, 8> knobs;

    juce::Rectangle<int> buildCell, vizArea;
    std::array<juce::Rectangle<int>, 8> cells;
    float smoothBuild = 0.f, phase = 0.f;
    juce::Image logo;
};

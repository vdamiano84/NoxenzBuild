#include "PluginEditor.h"

BuildupEditor::BuildupEditor (BuildupProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setSize (560, 340);

    build.setColour (juce::Slider::trackColourId, juce::Colour (0xffff5a1f));
    build.setColour (juce::Slider::backgroundColourId, juce::Colour (0xff222226));
    addAndMakeVisible (build);
    buildAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "build", build);
    buildLabel.setText ("BUILD", juce::dontSendNotification);
    buildLabel.setJustificationType (juce::Justification::centred);
    buildLabel.setFont (juce::FontOptions (18.f, juce::Font::bold));
    addAndMakeVisible (buildLabel);

    const char* ids[]   = { "filter", "echo", "space", "rate", "noise", "width", "resonance", "gate" };
    const char* names[] = { "Filter", "Echo", "Space", "Rate", "Noise", "Width", "Resonance", "Gate" };
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.id = ids[i]; k.name = names[i];
        k.slider.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffff5a1f));
        k.label.setText (k.name, juce::dontSendNotification);
        k.label.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (k.slider);
        addAndMakeVisible (k.label);
        k.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, k.id, k.slider);
    }

    division.addItemList ({ "1/4", "Dotted 1/8", "1/8", "1/16" }, 1);
    addAndMakeVisible (division);
    divAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "division", division);
}

void BuildupEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff141416));
    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.setFont (juce::FontOptions (12.f));
    g.drawText ("NOXENZ BUILD  -  automate BUILD, the rest follows", 150, 8, 400, 18, juce::Justification::left);
    g.drawText ("Echo time", 150, 292, 100, 18, juce::Justification::left);
}

void BuildupEditor::resized()
{
    build.setBounds (30, 40, 90, 250);
    buildLabel.setBounds (20, 296, 110, 28);

    const int x0 = 150, y0 = 36, w = 100, h = 110;
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        const int cx = x0 + (int) (i % 4) * (w + 2), cy = y0 + (int) (i / 4) * (h + 20);
        knobs[i].slider.setBounds (cx, cy, w, h - 20);
        knobs[i].label.setBounds (cx, cy + h - 22, w, 20);
    }
    division.setBounds (230, 292, 120, 24);
}

#include "PluginEditor.h"
#include "LogoData.h"

// ---------------------------------------------------------------- look & feel
NoxenzLookAndFeel::NoxenzLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, nx::dim);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff1f1f26));
    setColour (juce::ComboBox::outlineColourId, nx::edge);
    setColour (juce::ComboBox::textColourId, juce::Colours::white);
    setColour (juce::ComboBox::arrowColourId, nx::accent);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff1f1f26));
    setColour (juce::PopupMenu::textColourId, juce::Colours::white);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, nx::accent);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

void NoxenzLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                          float startAngle, float endAngle, juce::Slider&)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (4.f);
    const float radius = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float arcW = 5.f, r = radius - arcW;

    juce::Path bgArc;
    bgArc.addCentredArc (c.x, c.y, r, r, 0.f, startAngle, endAngle, true);
    g.setColour (nx::track);
    g.strokePath (bgArc, juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float ang = startAngle + pos * (endAngle - startAngle);
    if (pos > 0.005f)
    {
        juce::Path val;
        val.addCentredArc (c.x, c.y, r, r, 0.f, startAngle, ang, true);
        g.setGradientFill (juce::ColourGradient (nx::accent, c.x - r, c.y, nx::accent2, c.x + r, c.y, false));
        g.strokePath (val, juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    const float body = r * 0.68f;
    g.setColour (juce::Colour (0xff1e1e25));
    g.fillEllipse (c.x - body, c.y - body, body * 2.f, body * 2.f);
    g.setColour (nx::edge);
    g.drawEllipse (c.x - body, c.y - body, body * 2.f, body * 2.f, 1.f);

    juce::Point<float> p1 (c.x + body * 0.35f * std::sin (ang), c.y - body * 0.35f * std::cos (ang));
    juce::Point<float> p2 (c.x + body * 0.85f * std::sin (ang), c.y - body * 0.85f * std::cos (ang));
    g.setColour (juce::Colours::white);
    g.drawLine (p1.x, p1.y, p2.x, p2.y, 2.5f);
}

void NoxenzLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float sliderPos,
                                          float, float, juce::Slider::SliderStyle, juce::Slider& s)
{
    auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    juce::Path clip;
    clip.addRoundedRectangle (b, 14.f);

    g.setColour (juce::Colour (0xff1b1b21));
    g.fillPath (clip);

    {
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (clip);
        auto fill = b.withTop (sliderPos);
        g.setGradientFill (juce::ColourGradient (nx::accent2, 0.f, b.getY(), nx::accent.darker (0.2f), 0.f, b.getBottom(), false));
        g.fillRect (fill);
        g.setColour (juce::Colours::white.withAlpha (0.8f));       // bright edge on top of the fill
        g.fillRect (fill.withHeight (2.f));
        g.setColour (juce::Colours::black.withAlpha (0.25f));      // tick marks
        for (int i = 1; i < 4; ++i)
            g.fillRect (b.getX(), b.getY() + b.getHeight() * (float) i / 4.f, b.getWidth(), 1.f);
    }

    g.setColour (nx::edge);
    g.strokePath (clip, juce::PathStrokeType (1.f));

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (28.f, juce::Font::bold));
    g.drawText (juce::String (juce::roundToInt (s.getValue() * 100.0)) + "%",
                b.withHeight (40.f).withY (b.getBottom() - 46.f).toNearestInt(), juce::Justification::centred);
}

// ---------------------------------------------------------------- editor
BuildupEditor::BuildupEditor (BuildupProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setLookAndFeel (&lnf);
    logo = juce::ImageFileFormat::loadFrom (nxdata::logoJpg, sizeof (nxdata::logoJpg));
    setSize (640, 380);

    addAndMakeVisible (build);
    buildAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, "build", build);

    const char* ids[]   = { "filter", "echo", "space", "rate", "noise", "width", "resonance", "gate" };
    const char* names[] = { "FILTER", "ECHO", "SPACE", "RATE", "NOISE", "WIDTH", "RESO", "GATE" };
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.id = ids[i];
        k.name = names[i];
        addAndMakeVisible (k.slider);
        k.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, k.id, k.slider);
        k.slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                      juce::MathConstants<float>::pi * 2.75f, true);
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
        k.slider.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v * 100.0)) + "%"; };
        k.slider.updateText();
    }

    division.addItemList ({ "1/4", "Dotted 1/8", "1/8", "1/16" }, 1);
    addAndMakeVisible (division);
    divAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "division", division);

    startTimerHz (30);
}

BuildupEditor::~BuildupEditor() { setLookAndFeel (nullptr); }

void BuildupEditor::timerCallback()
{
    const float b = proc.apvts.getRawParameterValue ("build")->load();
    smoothBuild += 0.2f * (b - smoothBuild);
    phase += 0.35f;
    repaint (vizArea);
}

void BuildupEditor::paint (juce::Graphics& g)
{
    g.fillAll (nx::bg);
    if (logo.isValid())
    {
        g.setOpacity (0.4f);
        g.drawImage (logo, juce::Rectangle<float> (0.f, -88.f, 640.f, 640.f));
    }

    // title (gradient text)
    g.setGradientFill (juce::ColourGradient (nx::accent, 22.f, 0.f, nx::accent2, 250.f, 0.f, false));
    g.setFont (juce::FontOptions (26.f, juce::Font::bold));
    g.drawText ("NOXENZ BUILD", 22, 12, 260, 34, juce::Justification::centredLeft);

    g.setColour (nx::dim);
    g.setFont (juce::FontOptions (11.f, juce::Font::bold));
    g.drawText ("ECHO TIME", getWidth() - 250, 16, 70, 24, juce::Justification::centredRight);

    // panels
    auto drawPanel = [&] (juce::Rectangle<int> r, const juce::String& name)
    {
        g.setColour (nx::panel.withAlpha (0.85f));
        g.fillRoundedRectangle (r.toFloat(), 14.f);
        g.setColour (nx::edge);
        g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 14.f, 1.f);
        g.setColour (nx::dim);
        g.setFont (juce::FontOptions (12.f, juce::Font::bold));
        g.drawText (name, r.withHeight (26).withTrimmedTop (6), juce::Justification::centred);
    };
    drawPanel (buildCell, "BUILD");
    for (size_t i = 0; i < knobs.size(); ++i)
        drawPanel (cells[i], knobs[i].name);

    // riser strip
    g.setColour (nx::panel.withAlpha (0.85f));
    g.fillRoundedRectangle (vizArea.toFloat(), 12.f);
    g.setColour (nx::edge);
    g.drawRoundedRectangle (vizArea.toFloat().reduced (0.5f), 12.f, 1.f);

    const int bars = 56;
    auto v = vizArea.toFloat().reduced (12.f, 8.f);
    const float step = v.getWidth() / (float) bars;
    for (int i = 0; i < bars; ++i)
    {
        const float t = (float) i / (float) (bars - 1);
        const float shimmer = 0.65f + 0.35f * std::sin (phase + (float) i * 0.55f);
        const bool lit = t <= smoothBuild;
        const float hgt = lit ? v.getHeight() * (0.25f + 0.75f * t) * shimmer : 3.f;
        g.setColour (lit ? nx::accent.interpolatedWith (nx::accent2, t) : nx::track);
        g.fillRoundedRectangle (v.getX() + (float) i * step + 1.f, v.getCentreY() - hgt * 0.5f,
                                step - 2.f, hgt, 1.5f);
    }
}

void BuildupEditor::resized()
{
    division.setBounds (getWidth() - 170, 15, 150, 26);

    buildCell = { 20, 60, 130, 250 };
    build.setBounds (buildCell.withTrimmedTop (32).reduced (16, 12));

    const int x0 = 170, gap = 8, cw = (450 - gap * 3) / 4, ch = (250 - gap) / 2;
    for (size_t i = 0; i < knobs.size(); ++i)
    {
        cells[i] = { x0 + (int) (i % 4) * (cw + gap), 60 + (int) (i / 4) * (ch + gap), cw, ch };
        knobs[i].slider.setBounds (cells[i].withTrimmedTop (26).reduced (4));
    }

    vizArea = { 20, 322, 600, 40 };
}

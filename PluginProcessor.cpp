#include "PluginProcessor.h"
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout BuildupProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto amt = [] (const char* id, const char* name, float def)
    {
        return std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name,
            juce::NormalisableRange<float> (0.f, 1.f, 0.001f), def);
    };

    p.push_back (amt ("build",     "Build",     0.f));   // <-- the one to automate
    p.push_back (amt ("filter",    "Filter",    1.f));
    p.push_back (amt ("echo",      "Echo",      1.f));
    p.push_back (amt ("space",     "Space",     1.f));
    p.push_back (amt ("rate",      "Rate",      1.f));
    p.push_back (amt ("noise",     "Noise",     1.f));
    p.push_back (amt ("width",     "Width",     1.f));
    p.push_back (amt ("resonance", "Resonance", 0.f));
    p.push_back (amt ("gate",      "Gate",      0.f));
    p.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "division", 1 }, "Echo Time",
        juce::StringArray { "1/4", "Dotted 1/8", "1/8", "1/16" }, 1));

    return { p.begin(), p.end() };
}

BuildupProcessor::BuildupProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

bool BuildupProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        && l.getMainInputChannelSet()  == juce::AudioChannelSet::stereo();
}

void BuildupProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    juce::dsp::ProcessSpec spec { sr, (juce::uint32) samplesPerBlock, 2 };

    hp.prepare (spec);      hp.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    noiseHp.prepare (spec); noiseHp.setType (juce::dsp::StateVariableTPTFilterType::highpass);

    maxDelaySamples = (int) (sr * 3.0);
    delay.setMaximumDelayInSamples (maxDelaySamples);
    delay.prepare (spec);
    delay.reset();

    limiter.prepare (spec);
    limiter.setThreshold (-0.1f);
    limiter.setRelease (80.f);
    limiter.reset();

    reverb.reset();
    revBuf.setSize (2, samplesPerBlock);
    buildValues.assign ((size_t) samplesPerBlock, 0.f);

    buildSmooth.reset (sr, 0.02);
    buildSmooth.setCurrentAndTargetValue (param ("build"));
    delaySmooth.reset (sr, 0.25);
    delaySmooth.setCurrentAndTargetValue (juce::jmin ((float) (0.375 * sr), (float) maxDelaySamples - 2.f));

    fbLpL = fbLpR = 0.f;
    playFade = 0.f;
    gatePhase = 0.0;
}

void BuildupProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buf.getNumSamples();
    if (buf.getNumChannels() < 2 || n == 0) return;

    // ---- host info
    double bpm = 120.0;
    bool playing = true;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            playing = pos->getIsPlaying();
        }
    bpm = juce::jlimit (30.0, 300.0, bpm);

    // ---- parameters (per block)
    const float filterAmt = param ("filter"), echoAmt = param ("echo"), spaceAmt = param ("space"),
                rateAmt = param ("rate"), noiseAmt = param ("noise"), widthAmt = param ("width"),
                resAmt = param ("resonance"), gateAmt = param ("gate");
    const int div = (int) param ("division");
    static const double divBeats[] = { 1.0, 0.75, 0.5, 0.25 };

    buildSmooth.setTargetValue (param ("build"));
    const float delayTarget = (float) juce::jlimit (1.0, (double) maxDelaySamples - 2.0,
                                                    divBeats[juce::jlimit (0, 3, div)] * 60.0 / bpm * sr);
    delaySmooth.setTargetValue (delayTarget);

    if ((int) buildValues.size() < n) buildValues.resize ((size_t) n);
    if (revBuf.getNumSamples() < n) revBuf.setSize (2, n, false, false, true);

    float* L = buf.getWritePointer (0);
    float* R = buf.getWritePointer (1);
    const double phaseInc = bpm / 60.0 / sr;
    const float twoPi = juce::MathConstants<float>::twoPi;

    // ---- pass 1: filter -> gate -> echo
    for (int i = 0; i < n; ++i)
    {
        const float b = buildSmooth.getNextValue();
        buildValues[(size_t) i] = b;

        if ((i & 7) == 0)
        {
            // 20 Hz -> ~8 kHz, exponential
            const float cutoff = 20.f * std::pow (400.f, b * filterAmt);
            hp.setCutoffFrequency (cutoff);
            hp.setResonance (0.707f + resAmt * b * 5.f);
            noiseHp.setCutoffFrequency (300.f * std::pow (40.f, b * noiseAmt));
        }

        float l = hp.processSample (0, L[i]);
        float r = hp.processSample (1, R[i]);

        // gate / chop: from 1 chop per beat up to 8 per beat
        gatePhase += std::pow (8.0, (double) (b * rateAmt)) * phaseInc;
        gatePhase -= std::floor (gatePhase);
        const float s = 0.5f - 0.5f * std::tanh (6.f * std::sin (twoPi * (float) gatePhase));
        const float g = 1.f - gateAmt * b * s;
        l *= g; r *= g;

        // tempo-synced ping-pong echo
        delay.setDelay (delaySmooth.getNextValue());
        const float dl = delay.popSample (0, -1.f, true);
        const float dr = delay.popSample (1, -1.f, true);
        fbLpL += 0.45f * (dl - fbLpL);               // damp the feedback
        fbLpR += 0.45f * (dr - fbLpR);
        const float fb = juce::jmin (0.85f, 0.25f + 0.6f * b * echoAmt);
        delay.pushSample (0, l + fbLpR * fb);
        delay.pushSample (1, r + fbLpL * fb);

        const float echoMix = b * echoAmt * 0.6f;
        L[i] = l + dl * echoMix;
        R[i] = r + dr * echoMix;
    }

    // ---- reverb send (wet only)
    const float bEnd = buildValues[(size_t) n - 1];
    juce::Reverb::Parameters rp;
    rp.roomSize = 0.55f + 0.4f * bEnd * spaceAmt;
    rp.damping = 0.4f; rp.width = 1.f; rp.freezeMode = 0.f;
    rp.wetLevel = 0.33f; rp.dryLevel = 0.f;
    reverb.setParameters (rp);
    revBuf.copyFrom (0, 0, buf, 0, 0, n);
    revBuf.copyFrom (1, 0, buf, 1, 0, n);
    reverb.processStereo (revBuf.getWritePointer (0), revBuf.getWritePointer (1), n);
    const float* rvL = revBuf.getReadPointer (0);
    const float* rvR = revBuf.getReadPointer (1);

    // ---- pass 2: reverb + noise riser + width
    const float fadeCoef = 1.f - std::exp (-1.f / (float) (0.8 * sr));
    const float fadeTarget = playing ? 1.f : 0.f;
    for (int i = 0; i < n; ++i)
    {
        const float b = buildValues[(size_t) i];
        playFade += (fadeTarget - playFade) * fadeCoef;

        const float rvMix = b * spaceAmt * 0.9f;
        const float nGain = noiseAmt * b * b * 0.25f * playFade;
        const float nl = noiseHp.processSample (0, rndL.nextFloat() * 2.f - 1.f) * nGain;
        const float nr = noiseHp.processSample (1, rndR.nextFloat() * 2.f - 1.f) * nGain;

        const float l = L[i] + rvL[i] * rvMix + nl;
        const float r = R[i] + rvR[i] * rvMix + nr;

        const float m = 0.5f * (l + r);
        const float sd = 0.5f * (l - r) * (1.f + b * widthAmt * 0.8f);
        L[i] = m + sd;
        R[i] = m - sd;
    }

    // ---- safety limiter
    juce::dsp::AudioBlock<float> block (buf);
    limiter.process (juce::dsp::ProcessContextReplacing<float> (block));
    for (int c = 0; c < 2; ++c)
        juce::FloatVectorOperations::clip (buf.getWritePointer (c), buf.getReadPointer (c), -0.99f, 0.99f, n);
}

juce::AudioProcessorEditor* BuildupProcessor::createEditor() { return new BuildupEditor (*this); }

void BuildupProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void BuildupProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BuildupProcessor(); }

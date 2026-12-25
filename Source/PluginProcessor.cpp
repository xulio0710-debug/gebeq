#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace { const char* const ids[] { "low", "mid", "high", "brigth" }; }

juce::AudioProcessorValueTreeState::ParameterLayout GebeqProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (auto* id : { "low", "mid", "high", "brigth", "gain" })
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, juce::String (id).toUpperCase(),
            juce::NormalisableRange<float> (0.0f, 12.0f, 0.01f), 0.0f));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "hpf", 1 }, "70Hz HPF", false));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "autogain", 1 }, "Auto Gain", true));
    return layout;
}

GebeqProcessor::GebeqProcessor()
    : AudioProcessor (BusesProperties()
          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "GEBEQ", createLayout())
{
    for (size_t i = 0; i < 4; ++i)
        params[i] = state.getRawParameterValue (ids[i]);
    gainParam = state.getRawParameterValue ("gain");
    hpfParam  = state.getRawParameterValue ("hpf");
    autoParam = state.getRawParameterValue ("autogain");
}

bool GebeqProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == l.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void GebeqProcessor::prepareToPlay (double sampleRate, int)
{
    eq.prepare (sampleRate);
    hpf = gebeq::Biquad::highPass (70.0, sampleRate);
    hpfState = {};

    for (size_t i = 0; i < 4; ++i)
    {
        smoothed[i].reset (sampleRate, 0.03);
        applied[i] = params[i]->load();
        smoothed[i].setCurrentAndTargetValue (applied[i]);
    }
    eq.setTargets (gebeq::Equalizer::targets (applied[0], applied[1], applied[2], applied[3]));
    autoDb = eq.autoGainDb();

    outputDb.reset (sampleRate, 0.03);
    outputDb.setCurrentAndTargetValue (autoParam->load() > 0.5f ? autoDb : (double) gainParam->load());
    hpfMix.reset (sampleRate, 0.02);
    hpfMix.setCurrentAndTargetValue (hpfParam->load() > 0.5f ? 1.0 : 0.0);
}

template <typename Sample>
void GebeqProcessor::process (juce::AudioBuffer<Sample>& buffer)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin (buffer.getNumChannels(), gebeq::kMaxChannels);
    const int total = buffer.getNumSamples();

    for (size_t i = 0; i < 4; ++i)
        smoothed[i].setTargetValue (params[i]->load());
    hpfMix.setTargetValue (hpfParam->load() > 0.5f ? 1.0 : 0.0);
    const bool automatic = autoParam->load() > 0.5f;

    for (int start = 0; start < total; start += 32)
    {
        const int n = juce::jmin (32, total - start);
        std::array<double, 4> v {};
        for (size_t i = 0; i < 4; ++i)
            v[i] = smoothed[i].skip (n);

        if (v != applied)
        {
            applied = v;
            eq.setTargets (gebeq::Equalizer::targets (v[0], v[1], v[2], v[3]));
            autoDb = eq.autoGainDb();
        }
        outputDb.setTargetValue (automatic ? autoDb : (double) gainParam->load());

        const bool flat = eq.isFlat();
        if (flat) eq.reset();

        for (int s = 0; s < n; ++s)
        {
            const double mix = hpfMix.getNextValue();
            const double db = outputDb.getNextValue();
            const double gain = db == 0.0 ? 1.0 : std::pow (10.0, db / 20.0);

            for (int ch = 0; ch < channels; ++ch)
            {
                auto* data = buffer.getWritePointer (ch, start);
                double x = data[s];
                const double filtered = hpfState[(size_t) ch].process (hpf, x);
                x += mix * (filtered - x);
                if (! flat) x = eq.processSample (ch, x);
                data[s] = static_cast<Sample> (x * gain);
            }
        }
    }
}

void GebeqProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)  { process (b); }
void GebeqProcessor::processBlock (juce::AudioBuffer<double>& b, juce::MidiBuffer&) { process (b); }

juce::AudioProcessorEditor* GebeqProcessor::createEditor() { return new GebeqEditor (*this); }

void GebeqProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void GebeqProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GebeqProcessor(); }

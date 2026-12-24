// SPDX-License-Identifier: AGPL-3.0-or-later
#include "PluginProcessor.h"
#include "PluginEditor.h"

#if JucePlugin_Build_Standalone
 #include <juce_audio_utils/juce_audio_utils.h>
 #include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>
#endif

namespace
{
constexpr double kFrameSeconds = 0.02;
constexpr double kFifoSeconds = 1.0;
constexpr double kStrobeMinHz = 20.0; // lowest strobe reference: below the lowest piano note

juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "a4", 1 }, "A4",
                                                       NormalisableRange<float> (400.0f, 480.0f, 0.01f), 440.0f,
                                                       AudioParameterFloatAttributes().withLabel ("Hz")));
    // Measured error of the audio interface's clock; the tuner corrects every reading by it.
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "clock_ppm", 1 }, "Clock correction",
                                                       NormalisableRange<float> (-1000.0f, 1000.0f, 0.01f), 0.0f,
                                                       AudioParameterFloatAttributes().withLabel ("ppm")));
    return layout;
}
} // namespace

// ------------------------------------------------------------------------------- analysis

class DiapasonProcessor::AnalysisThread : public juce::Thread
{
public:
    explicit AnalysisThread (DiapasonProcessor& p) : juce::Thread ("diapason analysis"), owner (p) {}

    void run() override
    {
        std::vector<float> chunk (static_cast<size_t> (owner.fifo_.getTotalSize()));
        double a4 = owner.parameters.getRawParameterValue ("a4")->load();
        double ppm = owner.parameters.getRawParameterValue ("clock_ppm")->load();
        const auto rate = [&] { return owner.sampleRate_ * (1.0 + ppm / 1e6); };
        diapason::Config cfg;
        cfg.sample_rate = rate();
        cfg.a4_hz = a4;
        analyzer.prepare (cfg);
        strobe.prepare (cfg.sample_rate, kStrobeMinHz);
        const auto hop = std::max (1LL, static_cast<long long> (std::llround (kFrameSeconds * owner.sampleRate_)));
        long long nextFrame = analyzer.yinLength();

        while (!threadShouldExit())
        {
            const double wantA4 = owner.parameters.getRawParameterValue ("a4")->load();
            const double wantPpm = owner.parameters.getRawParameterValue ("clock_ppm")->load();
            if (wantA4 != a4 || wantPpm != ppm)
            {
                // dragged or automated while a note sounds: the reading goes on
                a4 = wantA4;
                ppm = wantPpm;
                analyzer.retune (rate(), a4);
                strobe.setSampleRate (rate());
            }

            // Take everything available (at most the FIFO's one second).
            int got = 0;
            {
                const auto scope = owner.fifo_.read (owner.fifo_.getNumReady());
                auto copy = [&] (int start, int size) {
                    std::copy_n (owner.fifoData_.data() + start, size, chunk.data() + got);
                    got += size;
                };
                if (scope.blockSize1 > 0) copy (scope.startIndex1, scope.blockSize1);
                if (scope.blockSize2 > 0) copy (scope.startIndex2, scope.blockSize2);
            }

            if (got > 0)
            {
                analyzer.push (chunk.data(), got);
                // The strobe sees every sample, in order: its phase must never skip.
                strobe.push (chunk.data(), got);
                // One frame for the newest audio; frames that would only describe the past are
                // skipped when the thread falls behind, so the display never lags.
                if (analyzer.samplesPushed() >= nextFrame)
                {
                    const auto& frame = analyzer.analyze();
                    // The strobe's reference is the equal-tempered note the reading names.
                    if (frame.has_note)
                        strobe.setReference (a4 * std::pow (2.0, (frame.note.midi - 69) / 12.0));
                    {
                        const std::lock_guard<std::mutex> lock (owner.frameMutex_);
                        owner.published_ = frame;
                        ++owner.sequence_;
                    }
                    while (nextFrame <= analyzer.samplesPushed())
                        nextFrame += hop;
                }
                const auto& phases = strobe.state();
                const std::lock_guard<std::mutex> lock (owner.frameMutex_);
                owner.strobePublished_ = phases;
                ++owner.strobeSequence_;
            }
            wait (5);
        }
    }

private:
    DiapasonProcessor& owner;
    diapason::Analyzer analyzer;
    diapason::Strobe strobe;
};

// ------------------------------------------------------------------------------- processor

// A tuner has nothing to play: as an application it only listens. With no output, JUCE's
// standalone sees no feedback loop to warn about, so it shows no "input is muted" notice and no
// mute switch. In a host the audio passes through untouched.
juce::AudioProcessor::BusesProperties DiapasonProcessor::buses()
{
    auto b = BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true);
    if (juce::PluginHostType::getPluginLoadedAs() != wrapperType_Standalone)
        b = b.withOutput ("Output", juce::AudioChannelSet::stereo(), true);
    return b;
}

DiapasonProcessor::DiapasonProcessor()
    : AudioProcessor (buses()),
      parameters (*this, nullptr, "diapason", createLayout())
{
   #if JucePlugin_Build_Standalone
    // JUCE's standalone mutes the input by default, feedback loop or not, and would keep this
    // tuner deaf with no switch to hear: unmute it once the application has set itself up.
    if (wrapperType == wrapperType_Standalone)
        juce::MessageManager::callAsync ([] {
            if (auto* holder = juce::StandalonePluginHolder::getInstance())
                holder->getMuteInputValue().setValue (false);
        });
   #endif
}

DiapasonProcessor::~DiapasonProcessor()
{
    releaseResources();
}

bool DiapasonProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    if (in != juce::AudioChannelSet::mono() && in != juce::AudioChannelSet::stereo())
        return false;
    const auto out = layouts.getMainOutputChannelSet();
    return out == in || (wrapperType == wrapperType_Standalone && out.isDisabled());
}

void DiapasonProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    releaseResources();
    sampleRate_ = sampleRate;
    const int capacity = static_cast<int> (std::ceil (kFifoSeconds * sampleRate));
    fifoData_.assign (static_cast<size_t> (capacity), 0.0f);
    fifo_.setTotalSize (capacity);
    fifo_.reset();
    mono_.assign (static_cast<size_t> (std::max (samplesPerBlock, 1)), 0.0f);
    // dropped_ is not reset: it only grows while the plugin is loaded, so an open editor, which
    // lights DROP when the count rises, never misses losses after the host prepares again
    thread_ = std::make_unique<AnalysisThread> (*this);
    thread_->startThread (juce::Thread::Priority::low);
}

void DiapasonProcessor::releaseResources()
{
    if (thread_ != nullptr)
    {
        thread_->stopThread (2000);
        thread_.reset();
    }
}

void DiapasonProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    const int channels = getTotalNumInputChannels();
    if (n <= 0 || channels <= 0)
        return;
    // An offline render runs faster than the analysis can follow, and nobody tunes to it: the tuner
    // does not listen, rather than lose most of the audio and light DROP.
    if (isNonRealtime())
        return;

    // Hosts may send a block larger than announced: process it in pieces of the prepared size.
    const int piece = static_cast<int> (mono_.size());
    for (int start = 0; start < n; start += piece)
    {
        const int len = std::min (piece, n - start);
        const float gain = 1.0f / static_cast<float> (channels);
        for (int k = 0; k < len; ++k)
        {
            float sum = 0.0f;
            for (int ch = 0; ch < channels; ++ch)
                sum += buffer.getSample (ch, start + k);
            mono_[static_cast<size_t> (k)] = sum * gain;
        }
        const int room = fifo_.getFreeSpace();
        const int write = std::min (room, len);
        if (write < len)
            dropped_.fetch_add (static_cast<std::uint64_t> (len - write));
        const auto scope = fifo_.write (write);
        if (scope.blockSize1 > 0)
            std::copy_n (mono_.data(), scope.blockSize1, fifoData_.data() + scope.startIndex1);
        if (scope.blockSize2 > 0)
            std::copy_n (mono_.data() + scope.blockSize1, scope.blockSize2, fifoData_.data() + scope.startIndex2);
    }
    // the audio itself is left untouched
}

bool DiapasonProcessor::latestFrame (diapason::Frame& out, std::uint64_t& seenSequence) const
{
    const std::lock_guard<std::mutex> lock (frameMutex_);
    if (sequence_ == seenSequence)
        return false;
    seenSequence = sequence_;
    out = published_;
    return true;
}

bool DiapasonProcessor::latestStrobe (diapason::StrobeState& out, std::uint64_t& seenSequence) const
{
    const std::lock_guard<std::mutex> lock (frameMutex_);
    if (strobeSequence_ == seenSequence)
        return false;
    seenSequence = strobeSequence_;
    out = strobePublished_;
    return true;
}

void DiapasonProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = parameters.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void DiapasonProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (parameters.state.getType()))
            parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* DiapasonProcessor::createEditor()
{
    return new DiapasonEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DiapasonProcessor();
}

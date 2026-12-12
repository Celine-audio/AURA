#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <cstring>

namespace
{
    // A sidechain quieter than this is not something anyone is trying to match to.
    // Deliberately well above the noise floor: an enabled-but-unrouted bus can carry
    // dither, denormals or whatever was last in that memory, and -60 dBFS is far
    // enough above all of it to not be fooled, while still catching a quiet take.
    constexpr float sidechainSilenceThreshold = 1.0e-3f;

    /** True when two buses hold the same samples. Some hosts answer "no sidechain" by
        echoing the main input into it, which is signal, but not a sidechain. */
    bool buffersMatch (const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b,
                       int numSamples) noexcept
    {
        const auto channels = juce::jmin (a.getNumChannels(), b.getNumChannels());

        if (channels <= 0)
            return false;

        // Bit patterns rather than values: the question is whether the host copied the
        // buffer, not whether the two are numerically close.
        for (int ch = 0; ch < channels; ++ch)
            if (std::memcmp (a.getReadPointer (ch), b.getReadPointer (ch),
                             (size_t) numSamples * sizeof (float)) != 0)
                return false;

        return true;
    }

    // Per-channel read pointer that falls back to channel 0 on a mono bus, so a mono
    // source still fills both capture channels (with identical data).
    const float* channelPointer (const juce::AudioBuffer<float>& buffer, int channel) noexcept
    {
        if (buffer.getNumChannels() <= 0)
            return nullptr;

        return buffer.getReadPointer (juce::jmin (channel, buffer.getNumChannels() - 1));
    }
}

//==============================================================================
PluginProcessor::PluginProcessor()
     : AudioProcessor (BusesProperties()
                       .withInput  ("Input",     juce::AudioChannelSet::stereo(), true)
                       .withOutput ("Output",    juce::AudioChannelSet::stereo(), true)
                       .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), false)),
       apvts (*this, nullptr, "PARAMETERS", Parameters::createLayout())
{
    // The live analyzers always run (while a UI is open) using a decaying average.
    for (auto* analyzer : { &liveOutput, &liveReference })
    {
        analyzer->setExponentialMode (true);
        analyzer->setCapturing (true);
    }

    engine.onLatencyChanged = [this] (int samples) { setLatencySamples (samples); };
    engine.setSettings (currentSettings());
    pushRunning();

    for (auto* id : ParamID::filterShaping)
        apvts.addParameterListener (id, this);

    for (auto* id : ParamID::runningControls)
        apvts.addParameterListener (id, this);

    startTimer (settingsPollMs);
}

PluginProcessor::~PluginProcessor()
{
    // First, so a file being read stops at its next block instead of holding up the
    // pool's destructor for the rest of the song. Join the pool explicitly before any
    // member is torn down.
    stopImporting.store (true);
    importPool.removeAllJobs (true, 5000);

    for (auto* id : ParamID::filterShaping)
        apvts.removeParameterListener (id, this);

    for (auto* id : ParamID::runningControls)
        apvts.removeParameterListener (id, this);

    // It can be mid-flight when a host closes the plugin, and it calls back into
    // members that are about to stop existing.
    stopTimer();
}

//==============================================================================
MatchEngine::Settings PluginProcessor::currentSettings() const
{
    const auto value = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };

    MatchEngine::Settings settings;
    settings.design.amount = value (ParamID::amount);
    settings.design.smoothingOctaves = value (ParamID::smoothing);
    settings.design.lowFreqHz = value (ParamID::lowFreq);
    settings.design.highFreqHz = value (ParamID::highFreq);
    settings.link = value (ParamID::link);

    // The choice parameter's raw value is its index: 0 is Linear.
    settings.linearPhase = value (ParamID::phase) < 0.5f;

    return settings;
}

void PluginProcessor::pushRunning()
{
    engine.setRunning (apvts.getRawParameterValue (ParamID::running)->load() > 0.5f,
                       (double) apvts.getRawParameterValue (ParamID::window)->load());
}

void PluginProcessor::parameterChanged (const juce::String& parameterID, float)
{
    // The same rule for Running and its window, by a path of their own: they change what
    // a take is, not the curve's shape, and pushing the settings for them would rebuild
    // a filter nothing has changed.
    if (parameterID == ParamID::running || parameterID == ParamID::window)
    {
        if (juce::MessageManager::existsAndIsCurrentThread())
            pushRunning();
        else
            runningDirty.store (true);

        return;
    }

    // Called on whichever thread moved the parameter, and which one that is decides
    // what may be done about it.
    //
    // A control moved in the editor, or a state reload, arrives on the message thread,
    // and the settings go straight across -- so the curve the display draws and the
    // response an export writes are the ones belonging to the setting just made, in the
    // same call. That immediacy is load-bearing: read a frame late, Export would write
    // the previous setting.
    //
    // Host automation arrives on the audio thread, where none of that may happen: the
    // engine's settings are the message thread's to write, and posting a message takes
    // a lock and can allocate. A flag is all this thread may set.
    if (juce::MessageManager::existsAndIsCurrentThread())
    {
        engine.setSettings (currentSettings());
        return;
    }

    settingsDirty.store (true);
}

void PluginProcessor::timerCallback()
{
    // Cleared before the work, not after: a move arriving while the settings are being
    // pushed has to leave the flag set for the next tick rather than be swallowed.
    if (settingsDirty.exchange (false))
        engine.setSettings (currentSettings());

    if (runningDirty.exchange (false))
        pushRunning();

    // Here rather than in the editor, so a running match keeps following with the
    // window closed -- which is most of the time it spends running. The engine throttles
    // it, and it returns at once unless Running is on with a match out of date.
    engine.updateRunningMatch();
}

void PluginProcessor::setCapturing (Side side, bool shouldCapture)
{
    // A Learn overtakes a file still being read for the same side: what the user asked
    // for last wins, and that was the Learn.
    if (shouldCapture)
    {
        ++importTickets[(size_t) side];
        importing[(size_t) side] = false;
    }

    engine.setCapturing (side, shouldCapture);
}

void PluginProcessor::importTakeFromFile (Side side, const juce::File& file,
                                          std::function<void (const juce::Result&)> onFinished)
{
    // Stopped now rather than when the file lands, so the take being replaced does not
    // go on learning in the meantime.
    engine.setCapturing (side, false);

    const auto ticket = ++importTickets[(size_t) side];
    importing[(size_t) side] = true;

    importPool.addJob ([this, weak = juce::WeakReference<PluginProcessor> (this), side, ticket, file,
                        callback = std::move (onFinished)]
    {
        // Only stopImporting is touched from here: everything else on the processor is
        // the message thread's, and the result goes back there to be used.
        auto analysis = AudioFileSpectrum::analyse (file, &stopImporting);

        juce::MessageManager::callAsync ([weak, side, ticket, callback, name = file.getFileName(),
                                          result = std::move (analysis)]
        {
            if (auto* self = weak.get())
                self->finishImport (side, ticket, name, result, callback);
        });
    });
}

void PluginProcessor::finishImport (Side side, std::uint32_t ticket, const juce::String& name,
                                    AudioFileSpectrum::Result result,
                                    const std::function<void (const juce::Result&)>& onFinished)
{
    if (ticket != importTickets[(size_t) side])
        return;

    importing[(size_t) side] = false;

    if (result.succeeded())
        engine.importTake (side, std::move (result.magnitudes), result.sampleRate, name);

    if (onFinished != nullptr)
        onFinished (result.succeeded() ? juce::Result::ok() : juce::Result::fail (result.error));
}

void PluginProcessor::setUiActive (bool active)
{
    const auto wasActive = uiActive.exchange (active);

    // Nothing has been feeding the live analyzers since the last editor closed, so
    // their decaying averages are frozen on whatever was playing back then. Start the
    // new editor from silence rather than from a stale trace.
    if (active && ! wasActive)
    {
        liveOutput.reset();
        liveReference.reset();
    }
}

//==============================================================================
void PluginProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock, juce::jmax (1, getMainBusNumOutputChannels()));

    // Purely for the moving display, so they always start clean.
    liveOutput.reset();
    liveReference.reset();

    // Re-decide where the reference comes from: a layout change is exactly how a
    // sidechain gets connected or removed.
    sidechainCarriesSignal.store (false);

    // Generous on purpose. A host is supposed to keep to the block size it declares
    // here, but the response to one that does not must never be to allocate on the
    // audio thread -- see processBlock, which trims instead.
    monoScratch.assign ((size_t) juce::jmax (1, samplesPerBlock) * 2, 0.0f);

    const juce::dsp::ProcessSpec spec { sampleRate,
                                        (juce::uint32) samplesPerBlock,
                                        (juce::uint32) juce::jmax (1, getMainBusNumOutputChannels()) };
    outputGain.prepare (spec);
    outputGain.setRampDurationSeconds (0.05);
    outputGain.setGainDecibels (apvts.getRawParameterValue (ParamID::outputGain)->load());
    outputGain.reset();

    // The dry path has to be able to match the longest latency the correction reports,
    // which is linear phase's half a filter. Started where the bypass already stands, so
    // a session opened bypassed does not fade out of a correction it never played.
    bypassFade.prepare (juce::jmax (1, getMainBusNumOutputChannels()), juce::jmax (1, samplesPerBlock),
                        MatchEngine::irLength / 2, sampleRate);
    bypassFade.reset (apvts.getRawParameterValue (ParamID::bypass)->load() > 0.5f);
}

void PluginProcessor::releaseResources()
{
    engine.release();
}

bool PluginProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mainIn  = layouts.getMainInputChannelSet();
    const auto mainOut = layouts.getMainOutputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    if (mainIn != mainOut)
        return false;

    // The sidechain is optional; when present it may be mono or stereo.
    const auto side = layouts.getChannelSet (true, 1);

    return side.isDisabled()
        || side == juce::AudioChannelSet::mono()
        || side == juce::AudioChannelSet::stereo();
}

//==============================================================================
const float* PluginProcessor::mixToMono (const juce::AudioBuffer<float>& bus, int numSamples) noexcept
{
    const auto numChannels = bus.getNumChannels();

    if (numChannels <= 0 || numSamples <= 0)
        return nullptr;

    auto* dest = monoScratch.data();

    juce::FloatVectorOperations::copy (dest, bus.getReadPointer (0), numSamples);

    for (int ch = 1; ch < numChannels; ++ch)
        juce::FloatVectorOperations::add (dest, bus.getReadPointer (ch), numSamples);

    if (numChannels > 1)
        juce::FloatVectorOperations::multiply (dest, 1.0f / (float) numChannels, numSamples);

    return dest;
}

juce::AudioBuffer<float> PluginProcessor::chooseReferenceBus (juce::AudioBuffer<float>& buffer,
                                                              const juce::AudioBuffer<float>& mainInput,
                                                              int numSamples) noexcept
{
    // By value, and that is not a copy of the audio: both candidates are buffers that
    // refer to channels they do not own, and AudioBuffer's copy constructor copies
    // samples only when it owns them. For a referring buffer it copies the channel
    // pointers, which for anything up to 32 channels live in an array inside the
    // object. So this allocates nothing, which is the only reason it can be here.

    // Hosts differ on what "no sidechain" looks like, and an enabled bus is not
    // evidence of a connection: Logic leaves the sidechain bus enabled whatever the
    // Side Chain menu says. So the bus has to prove itself — it must carry real
    // signal, and that signal must not simply be the main input handed back. Once it
    // has proved itself the answer latches, so a quiet passage in the reference track
    // cannot hand the reference back to the main input halfway through a Learn.
    const auto* bus = getBus (true, 1);

    if (bus == nullptr || ! bus->isEnabled())
    {
        referenceUsingSidechain.store (false);
        return mainInput;
    }

    auto sidechain = getBusBuffer (buffer, true, 1);

    // getBusBuffer indexes into the shared block by channel offset, so a host that
    // enabled the bus without widening the buffer would have us reading whatever
    // follows the main input in memory.
    const auto needed = bus->getNumberOfChannels();
    const bool addressable = sidechain.getNumChannels() >= needed
                          && buffer.getNumChannels() >= getMainBusNumInputChannels() + needed;

    if (addressable && ! sidechainCarriesSignal.load()
        && sidechain.getMagnitude (0, numSamples) > sidechainSilenceThreshold
        && ! buffersMatch (sidechain, mainInput, numSamples))
        sidechainCarriesSignal.store (true);

    const bool active = addressable && sidechainCarriesSignal.load();
    referenceUsingSidechain.store (active);

    return active ? sidechain : mainInput;
}

void PluginProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);

    juce::ScopedNoDenormals noDenormals;

    auto mainInput = getBusBuffer (buffer, true, 0);
    auto mainOutput = getBusBuffer (buffer, false, 0);
    const auto numSamples = buffer.getNumSamples();

    if (numSamples <= 0)
        return;

    // Clear any output channels that have no matching input.
    for (auto i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, numSamples);

    const auto referenceInput = chooseReferenceBus (buffer, mainInput, numSamples);

    // The live traces are the only thing that needs the mono scratch, and they are a
    // picture rather than audio. If a host overruns the block size it promised, show
    // it as much as fits rather than growing a buffer inside the callback: an
    // allocation here can block, and a slightly short display frame cannot.
    const bool live = uiActive.load();
    const auto liveSamples = juce::jmin (numSamples, (int) monoScratch.size());

    // --- Capture (pre-EQ), one analyzer per channel ---------------------------
    for (int ch = 0; ch < 2; ++ch)
    {
        engine.pushSource (ch, channelPointer (mainInput, ch), numSamples);
        engine.pushReference (ch, channelPointer (referenceInput, ch), numSamples);
    }

    // --- Live reference, sampled pre-EQ ---------------------------------------
    if (live)
        if (const auto* mono = mixToMono (referenceInput, liveSamples))
            liveReference.pushBlock (mono, liveSamples);

    // --- Apply the matched EQ -------------------------------------------------
    const bool bypassed = apvts.getRawParameterValue (ParamID::bypass)->load() > 0.5f;

    // Bypass takes the trim out with the EQ, so A/B-ing compares like with like -- by
    // fading out the signal the trim is part of, not by ramping the trim to unity. The
    // ramp took 50 ms while the correction left in a sample, and for those 50 ms you
    // heard the one without the other.
    outputGain.setGainDecibels (apvts.getRawParameterValue (ParamID::outputGain)->load());

    // The latency the host is compensating for, which the dry path has to match.
    const auto latency = getLatencySamples();

    // In pieces no larger than the bypass fade was prepared for, should a host send
    // more than it promised. A buffer referring to the block's own channels allocates
    // nothing, so this costs only the loop.
    const auto pieceSize = bypassFade.getMaxBlockSize();

    if (pieceSize <= 0)
        return;

    for (int start = 0; start < numSamples; start += pieceSize)
    {
        juce::AudioBuffer<float> piece (mainOutput.getArrayOfWritePointers(), mainOutput.getNumChannels(),
                                        start, juce::jmin (pieceSize, numSamples - start));

        bypassFade.pushDry (piece, latency);

        // Always, bypassed or not: a convolution that is not fed while bypassed has to
        // resume from old input, and the step between that and now is the pop.
        engine.process (piece);

        juce::dsp::AudioBlock<float> block (piece);
        outputGain.process (juce::dsp::ProcessContextReplacing<float> (block));

        bypassFade.mix (piece, bypassed);
    }

    // --- Live "current" output, sampled post-EQ -------------------------------
    if (live)
        if (const auto* mono = mixToMono (mainOutput, liveSamples))
            liveOutput.pushBlock (mono, liveSamples);
}

//==============================================================================
juce::Result PluginProcessor::exportImpulseResponse (const juce::File& file, const IrExport::Options& options)
{
    const auto& curves = engine.getCorrectionCurves();

    if (! curves.isValid())
        return juce::Result::fail ("Capture a source and a reference first: there is no curve to export.");

    // Rendered at the length the plugin's own filter runs at, whatever the panel
    // asked for, so the file is the filter rather than an approximation of it.
    auto sized = options;
    sized.length = MatchEngine::irLength;

    const auto buffer = IrExport::buildBuffer (curves.leftDb, curves.rightDb, sized);
    return IrExport::writeWav (file, buffer, engine.getSampleRate());
}

juce::AudioProcessorEditor* PluginProcessor::createEditor()
{
    return new PluginEditor (*this);
}

//==============================================================================
void PluginProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    const auto state = apvts.copyState();

    if (! state.isValid())
        return;

    const auto xml = state.createXml();

    if (xml == nullptr)
        return;

    engine.saveTo (*xml->createNewChildElement ("MatchState"));
    copyXmlToBinary (*xml, destData);
}

void PluginProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);

    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return;

    // Lifted out before replaceState, so the match doesn't end up as a stray child of
    // the parameter tree — and restored after, because the curve has to be derived
    // with the settings from this session, and replaceState fires no listeners.
    std::unique_ptr<juce::XmlElement> match;

    if (auto* stored = xml->getChildByName ("MatchState"))
    {
        xml->removeChildElement (stored, false);
        match.reset (stored);
    }

    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    engine.setSettings (currentSettings());
    pushRunning();

    if (match != nullptr)
        engine.restoreFrom (*match);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PluginProcessor();
}

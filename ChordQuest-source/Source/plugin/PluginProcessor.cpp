#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace cq;

ChordQuestProcessor::ChordQuestProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ChordQuest", createLayout())
{
    for (int k = 0; k < NumParams; ++k)
    {
        const auto& info = paramInfo (k);
        raw[(size_t) k] = apvts.getRawParameterValue (info.id);
        params[(size_t) k] = apvts.getParameter (info.id);
        jassert (raw[(size_t) k] != nullptr && params[(size_t) k] != nullptr);
    }
    custom = defaultCustomBank();
    startTimerHz (20);
}

ChordQuestProcessor::~ChordQuestProcessor()
{
    stopTimer();
}

juce::AudioProcessorValueTreeState::ParameterLayout ChordQuestProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int k = 0; k < NumParams; ++k)
    {
        const auto& info = paramInfo (k);
        const juce::ParameterID pid { info.id, 1 };
        switch (info.type)
        {
            case ParamType::Bool:
                layout.add (std::make_unique<juce::AudioParameterBool> (pid, info.name, info.defaultValue >= 0.5f));
                break;
            case ParamType::Choice:
            {
                juce::StringArray choices;
                for (int c = 0; c < info.numChoices; ++c) choices.add (info.choices[c]);
                layout.add (std::make_unique<juce::AudioParameterChoice> (pid, info.name, choices, (int) info.defaultValue));
                break;
            }
            case ParamType::Int:
                layout.add (std::make_unique<juce::AudioParameterInt> (pid, info.name, (int) info.minValue,
                                                                       (int) info.maxValue, (int) info.defaultValue));
                break;
            case ParamType::Float:
                layout.add (std::make_unique<juce::AudioParameterFloat> (
                    pid, info.name, juce::NormalisableRange<float> (info.minValue, info.maxValue, 1.0f),
                    info.defaultValue, juce::AudioParameterFloatAttributes().withLabel (info.unit)));
                break;
        }
    }
    return layout;
}

void ChordQuestProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    inEvents.reserve (512);
    outEvents.reserve (2048);
    engineCustomVersion = 0; // force a re-sync of the custom bank
}

bool ChordQuestProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono()
        || out == juce::AudioChannelSet::disabled();
}

void ChordQuestProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear(); // Chord Quest makes no sound: it only sends MIDI

    ParamValues pv;
    for (int k = 0; k < NumParams; ++k) pv[k] = raw[(size_t) k]->load();

    const int v = customVersion.load();
    if (v != engineCustomVersion)
    {
        const juce::SpinLock::ScopedTryLockType lock (customLock);
        if (lock.isLocked())
        {
            engine.setCustomBank (custom);
            engineCustomVersion = v;
        }
    }

    Transport tr;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            tr.playing = pos->getIsPlaying();
            if (auto b = pos->getBpm()) tr.bpm = *b;
            if (auto p = pos->getPpqPosition()) { tr.ppq = *p; tr.hasPpq = true; }
        }
    }
    bpm.store (tr.bpm);

    inEvents.clear();
    passThrough.clear();
    for (const auto meta : midi)
    {
        const auto* d = meta.data;
        if (meta.numBytes >= 1 && meta.numBytes <= 3 && d[0] < 0xF0)
        {
            MidiEvent e;
            e.time = meta.samplePosition;
            e.size = meta.numBytes;
            for (int k = 0; k < meta.numBytes; ++k) e.data[k] = d[k];
            inEvents.push_back (e);
        }
        else
        {
            passThrough.addEvent (d, meta.numBytes, meta.samplePosition);
        }
    }

    engine.process (inEvents, outEvents, buffer.getNumSamples(), tr, pv);

    midi.clear();
    for (const auto& e : outEvents)
    {
        const int len = e.size > 0 ? e.size : 3;
        midi.addEvent (e.data, len, e.time);
    }
    midi.addEvents (passThrough, 0, buffer.getNumSamples(), 0);
}

//==============================================================================
Chord ChordQuestProcessor::getSlotChord (int pc) const
{
    const ParamValues pv = [this]
    {
        ParamValues p;
        for (int k = 0; k < NumParams; ++k) p[k] = raw[(size_t) k]->load();
        return p;
    }();
    const juce::SpinLock::ScopedLockType lock (customLock);
    return slotChord (pv.i (Bank), pv.i (Key), pv.i (Scale), pc, custom);
}

void ChordQuestProcessor::setParamFromMessageThread (int index, float plain)
{
    auto* p = params[(size_t) index];
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 (plain));
    p->endChangeGesture();
}

void ChordQuestProcessor::setSlotChord (int pc, const Chord& c)
{
    if (pc < 0 || pc > 11) return;
    const int bank = (int) std::lround (raw[Bank]->load());
    if (bank != BankCustom)
    {
        // Editing a preset bank copies it into the Custom bank first.
        CustomBank copy;
        for (int k = 0; k < 12; ++k) copy[(size_t) k] = getSlotChord (k);
        {
            const juce::SpinLock::ScopedLockType lock (customLock);
            custom = copy;
        }
        setParamFromMessageThread (Bank, (float) BankCustom);
    }
    {
        const juce::SpinLock::ScopedLockType lock (customLock);
        custom[(size_t) pc] = c;
    }
    customVersion.fetch_add (1);
}

void ChordQuestProcessor::timerCallback()
{
    if (engine.learnedReady.exchange (false))
    {
        const int slot = engine.learnedForSlot.load();
        Chord c;
        const int n = std::min (engine.learnedCount.load(), kMaxChordNotes);
        for (int k = 0; k < n; ++k) c.add (engine.learnedNotes[(size_t) k].load());
        if (slot >= 0 && c.n > 0) setSlotChord (slot, c);
    }
}

//==============================================================================
void ChordQuestProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.removeChild (state.getChildWithName ("CUSTOM"), nullptr);
    juce::ValueTree cust ("CUSTOM");
    {
        const juce::SpinLock::ScopedLockType lock (customLock);
        for (int k = 0; k < 12; ++k)
        {
            juce::StringArray notes;
            for (int i = 0; i < custom[(size_t) k].n; ++i) notes.add (juce::String (custom[(size_t) k].notes[(size_t) i]));
            cust.setProperty ("s" + juce::String (k), notes.joinIntoString (","), nullptr);
        }
    }
    state.appendChild (cust, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void ChordQuestProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr) return;
    auto state = juce::ValueTree::fromXml (*xml);
    if (! state.hasType (apvts.state.getType())) return;

    auto cust = state.getChildWithName ("CUSTOM");
    if (cust.isValid())
    {
        CustomBank b = defaultCustomBank();
        for (int k = 0; k < 12; ++k)
        {
            const auto s = cust.getProperty ("s" + juce::String (k)).toString();
            if (s.isEmpty()) continue;
            Chord c;
            for (const auto& t : juce::StringArray::fromTokens (s, ",", ""))
                if (t.isNotEmpty()) c.add (t.getIntValue());
            if (c.n > 0) b[(size_t) k] = c;
        }
        const juce::SpinLock::ScopedLockType lock (customLock);
        custom = b;
    }
    customVersion.fetch_add (1);
    state.removeChild (cust, nullptr);
    apvts.replaceState (state);
}

juce::AudioProcessorEditor* ChordQuestProcessor::createEditor()
{
    return new ChordQuestEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ChordQuestProcessor();
}

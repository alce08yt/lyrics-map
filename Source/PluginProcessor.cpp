#include "PluginProcessor.h"

LyricsProcessor::LyricsProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)) {}

bool LyricsProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainInputChannelSet() == l.getMainOutputChannelSet()
        && (l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono());
}

// L'audio passa senza essere toccato: il plugin serve solo a leggere dove sei nel brano.
void LyricsProcessor::processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&)
{
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            hasPos = true;
            playing = pos->getIsPlaying();
            if (auto p = pos->getPpqPosition()) ppq = *p;
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto ts = pos->getTimeSignature()) { tsNum = juce::jmax (1, ts->numerator); tsDen = juce::jmax (1, ts->denominator); }
        }
}

void LyricsProcessor::getStateInformation (juce::MemoryBlock& d)
{
    juce::XmlElement x ("LyricsMap");
    x.setAttribute ("text", lyrics);
    x.setAttribute ("first", firstBar);
    juce::StringArray o; for (int v : overrides) o.add (juce::String (v));
    x.setAttribute ("over", o.joinIntoString (","));
    copyXmlToBinary (x, d);
}

void LyricsProcessor::setStateInformation (const void* data, int size)
{
    if (auto x = getXmlFromBinary (data, size))
        if (x->hasTagName ("LyricsMap"))
        {
            lyrics = x->getStringAttribute ("text");
            firstBar = juce::jlimit (1, 999, x->getIntAttribute ("first", 1));
            overrides.clear();
            for (auto& s : juce::StringArray::fromTokens (x->getStringAttribute ("over"), ",", "")) overrides.push_back (s.getIntValue());
        }
}

#include "PluginEditor.h"
juce::AudioProcessorEditor* LyricsProcessor::createEditor() { return new LyricsEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LyricsProcessor(); }

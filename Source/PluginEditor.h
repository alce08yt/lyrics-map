#pragma once
#include "PluginProcessor.h"

static juce::Colour typeColour (lyr::Type t)
{
    static const juce::uint32 c[] = { 0xff4fb3ff, 0xff52d273, 0xffffc13d, 0xffff6f59, 0xffb07cff, 0xff8a94a8, 0xff5de0d0, 0xffcccccc };
    return juce::Colour (c[(int) t]);
}

class LyricsEditor;

// Una scheda per sezione: nome, battute, consiglio e livello di energia.
class SectionCard : public juce::Component
{
public:
    SectionCard (LyricsEditor& e, int i);
    void paint (juce::Graphics&) override;
    void resized() override { bars.setBounds (getWidth() - 128, 8, 118, 24); }
    void mouseDown (const juce::MouseEvent&) override;
    juce::Slider bars;
    int index;
private:
    LyricsEditor& ed;
};

class LyricsEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    LyricsEditor (LyricsProcessor& p);
    ~LyricsEditor() override { stopTimer(); }
    void paint (juce::Graphics&) override;
    void resized() override;

    LyricsProcessor& proc;
    std::vector<lyr::Section> secs;
    int current = -1, selected = -1;
    double barPos = 1.0;

    void reparse();
    void relayoutOnly();
    void selectSection (int i) { selected = i; repaint(); }

private:
    void timerCallback() override;
    void rebuildCards();
    void copyMap();
    void saveMap();
    void loadExample();

    juce::TextEditor box;
    juce::TextButton btPaste { "Incolla testo" }, btCopy { "Copia mappa" }, btSave { "Salva mappa" }, btEx { "Esempio" };
    juce::Slider firstBarS;
    juce::Label firstBarL, boxTitle;
    juce::Viewport view;
    juce::Component list;
    std::vector<std::unique_ptr<SectionCard>> cards;
    std::unique_ptr<juce::FileChooser> chooser;
    bool updating = false;
};

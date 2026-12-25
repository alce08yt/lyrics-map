#include "PluginEditor.h"

static const char* kExample =
"[Intro]\n\n[Verse 1]\nWalking down the empty street tonight\nNeon lights are fading out of sight\nI keep your number in my hand\nBut I don't know if you understand\n\n"
"[Pre-Chorus]\nAnd I feel it coming\nFeel it coming now\n\n[Chorus]\nTake me higher, take me higher\nSet the night on fire\nTake me higher, take me higher\nNever coming down\n\n"
"[Verse 2]\nMorning comes and I'm still awake\nEvery little moment is a mistake\nBut I'd do it all again\nJust to feel you once again\n\n[Chorus]\nTake me higher, take me higher\nSet the night on fire\nTake me higher, take me higher\nNever coming down\n\n"
"[Bridge]\nWhen the music stops\nWho will we be\n\n[Chorus]\nTake me higher, take me higher\nSet the night on fire\nTake me higher, take me higher\nNever coming down\n\n[Outro]\nNever coming down\n";

// ---------------- scheda sezione ----------------
SectionCard::SectionCard (LyricsEditor& e, int i) : index (i), ed (e)
{
    bars.setSliderStyle (juce::Slider::LinearBar);
    bars.setRange (1, 64, 1);
    bars.setTextValueSuffix (" battute");
    bars.setColour (juce::Slider::trackColourId, juce::Colour (0x66ffffff));
    bars.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    bars.setTooltip ("Trascina (o doppio clic e scrivi) per cambiare la lunghezza in battute");
    bars.setValue (ed.secs[(size_t) i].bars, juce::dontSendNotification);
    bars.onValueChange = [this]
    {
        auto& o = ed.proc.overrides;
        if ((int) o.size() <= index) o.resize ((size_t) index + 1, 0);
        o[(size_t) index] = (int) bars.getValue();
        ed.relayoutOnly();
    };
    addAndMakeVisible (bars);
}

void SectionCard::mouseDown (const juce::MouseEvent&) { ed.selectSection (index); }

void SectionCard::paint (juce::Graphics& g)
{
    const auto& s = ed.secs[(size_t) index];
    auto r = getLocalBounds().toFloat().reduced (2.f);
    const auto col = typeColour (s.type);
    const bool now = index == ed.current;
    g.setColour (juce::Colour (now ? 0xff3a3560 : 0xff23203a));
    g.fillRoundedRectangle (r, 10.f);
    g.setColour (col);
    g.fillRoundedRectangle (r.withWidth (8.f), 4.f);
    g.setColour (now ? juce::Colours::white : (index == ed.selected ? col : juce::Colour (0x22ffffff)));
    g.drawRoundedRectangle (r, 10.f, now ? 2.5f : 1.2f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (17.f, juce::Font::bold));
    g.drawText ((now ? juce::String (juce::CharPointer_UTF8 ("\xe2\x96\xb6 ")) : juce::String()) + juce::String (s.name), 20, 8, getWidth() - 160, 24, juce::Justification::left);
    g.setFont (13.f);
    g.setColour (col.brighter (0.3f));
    g.drawText ("battute " + juce::String (s.startBar) + " - " + juce::String (s.startBar + s.bars - 1)
                + "   |   " + juce::String ((int) s.lines.size()) + " righe" + (s.isAuto ? "   |   lunghezza automatica" : ""),
                20, 32, getWidth() - 40, 18, juce::Justification::left);
    g.setColour (juce::Colours::white.withAlpha (0.85f));
    g.setFont (13.f);
    g.drawFittedText (juce::String (lyr::hint (s, ed.secs)), 20, 54, getWidth() - 150, getHeight() - 60, juce::Justification::topLeft, 4);

    // energia: 5 quadratini
    for (int k = 0; k < 5; ++k)
    {
        g.setColour (k < s.energy ? col : juce::Colour (0x33ffffff));
        g.fillRoundedRectangle ((float) (getWidth() - 128 + k * 24), (float) getHeight() - 38.f, 20.f, 10.f, 3.f);
    }
    g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.setFont (11.f);
    g.drawText ("energia", getWidth() - 128, getHeight() - 26, 118, 14, juce::Justification::left);
}

// ---------------- finestra ----------------
LyricsEditor::LyricsEditor (LyricsProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    setSize (980, 640);
    boxTitle.setText ("Testo con le parti tra [ ]: [Verse 1], [Chorus], [Bridge]", juce::dontSendNotification);
    boxTitle.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.8f));
    boxTitle.setFont (juce::FontOptions (13.f));
    addAndMakeVisible (boxTitle);

    box.setMultiLine (true, true);
    box.setReturnKeyStartsNewLine (true);
    box.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff17152a));
    box.setColour (juce::TextEditor::textColourId, juce::Colours::white);
    box.setColour (juce::TextEditor::outlineColourId, juce::Colour (0x33ffffff));
    box.setFont (juce::FontOptions (15.f));
    box.setText (proc.lyrics, false);
    box.onTextChange = [this] { if (! updating) { proc.lyrics = box.getText(); reparse(); } };
    addAndMakeVisible (box);

    for (auto* b : { &btPaste, &btCopy, &btSave, &btEx }) addAndMakeVisible (b);
    btPaste.onClick = [this] { box.setText (juce::SystemClipboard::getTextFromClipboard(), true); };
    btCopy.onClick = [this] { copyMap(); };
    btSave.onClick = [this] { saveMap(); };
    btEx.onClick = [this] { loadExample(); };
    btPaste.setTooltip ("Incolla il testo che hai copiato");
    btCopy.setTooltip ("Copia la mappa con battute e consigli: puoi incollarla nelle note di FL Studio");
    btSave.setTooltip ("Salva la mappa in un file di testo");

    firstBarL.setText ("Il brano parte dalla battuta", juce::dontSendNotification);
    firstBarL.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (firstBarL);
    firstBarS.setSliderStyle (juce::Slider::IncDecButtons);
    firstBarS.setTextBoxStyle (juce::Slider::TextBoxLeft, false, 50, 24);
    firstBarS.setRange (1, 999, 1);
    firstBarS.setValue (proc.firstBar, juce::dontSendNotification);
    firstBarS.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    firstBarS.onValueChange = [this] { proc.firstBar = (int) firstBarS.getValue(); relayoutOnly(); };
    firstBarS.setTooltip ("Di solito 1. Se nella playlist il brano comincia piu' avanti, scrivi quella battuta.");
    addAndMakeVisible (firstBarS);

    view.setViewedComponent (&list, false);
    view.setScrollBarsShown (true, false);
    addAndMakeVisible (view);

    reparse();
    startTimerHz (12);
}

void LyricsEditor::reparse()
{
    secs = lyr::parse (proc.lyrics.toStdString());
    if (proc.overrides.size() > secs.size()) proc.overrides.resize (secs.size());
    lyr::layout (secs, proc.overrides, proc.firstBar);
    rebuildCards();
}

void LyricsEditor::relayoutOnly()
{
    lyr::layout (secs, proc.overrides, proc.firstBar);
    for (auto& c : cards)
    {
        c->bars.setValue (secs[(size_t) c->index].bars, juce::dontSendNotification);
        c->repaint();
    }
    repaint();
}

void LyricsEditor::rebuildCards()
{
    cards.clear();
    list.removeAllChildren();
    for (int i = 0; i < (int) secs.size(); ++i)
    {
        cards.push_back (std::make_unique<SectionCard> (*this, i));
        list.addAndMakeVisible (*cards.back());
    }
    resized();
    repaint();
}

void LyricsEditor::resized()
{
    auto r = getLocalBounds().reduced (12);
    r.removeFromTop (34);                                  // titolo
    auto bottom = r.removeFromBottom (110);                // riga karaoke (disegnata in paint)
    juce::ignoreUnused (bottom);
    auto left = r.removeFromLeft (330);
    boxTitle.setBounds (left.removeFromTop (34));
    auto bt = left.removeFromBottom (34);
    btPaste.setBounds (bt.removeFromLeft (92).reduced (2)); btEx.setBounds (bt.removeFromLeft (72).reduced (2));
    btCopy.setBounds (bt.removeFromLeft (92).reduced (2)); btSave.setBounds (bt.reduced (2));
    box.setBounds (left.reduced (0, 4));
    r.removeFromLeft (10);
    auto top = r.removeFromTop (30);
    firstBarL.setBounds (top.removeFromLeft (200));
    firstBarS.setBounds (top.removeFromLeft (150));
    view.setBounds (r);
    const int w = r.getWidth() - view.getScrollBarThickness();
    list.setSize (w, juce::jmax (1, (int) cards.size() * 124));
    for (size_t i = 0; i < cards.size(); ++i) cards[i]->setBounds (0, (int) i * 124, w, 120);
}

void LyricsEditor::timerCallback()
{
    const double qpb = 4.0 * proc.tsNum.load() / (double) proc.tsDen.load();
    const double nb = proc.hasPos.load() ? proc.ppq.load() / qpb + 1.0 : 1.0;
    const int c = lyr::sectionAt (secs, nb);
    if (c != current)
    {
        current = c;
        for (auto& k : cards) k->repaint();
        if (c >= 0 && c < (int) cards.size() && proc.playing.load())
            view.setViewPosition (0, juce::jlimit (0, juce::jmax (0, list.getHeight() - view.getHeight()), c * 124 - 10));
    }
    if (std::abs (nb - barPos) > 0.01) { barPos = nb; repaint (0, getHeight() - 124, getWidth(), 124); }
}

void LyricsEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a1b4d), 0.f, 0.f, juce::Colour (0xff0f1730), 0.f, (float) getHeight(), false));
    g.fillAll();
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (24.f, juce::Font::bold));
    g.drawText ("LYRICS MAP", 16, 8, 250, 30, juce::Justification::left);
    g.setFont (13.f); g.setColour (juce::Colours::white.withAlpha (0.6f));
    g.drawText ("Testo e arrangiamento vicini. Premi play in FL Studio e segui dove sei.", 200, 12, 560, 22, juce::Justification::left);

    // pannello "dove sono" in basso
    auto p = juce::Rectangle<float> (12.f, (float) getHeight() - 118.f, (float) getWidth() - 24.f, 100.f);
    g.setColour (juce::Colour (0xff17152a)); g.fillRoundedRectangle (p, 12.f);
    g.setColour (juce::Colour (0x33ffffff)); g.drawRoundedRectangle (p, 12.f, 1.f);

    const int idx = current >= 0 ? current : selected;
    g.setFont (juce::FontOptions (13.f, juce::Font::bold));
    if (idx >= 0 && idx < (int) secs.size())
    {
        const auto& s = secs[(size_t) idx];
        g.setColour (typeColour (s.type));
        g.drawText (juce::String (s.name) + (current >= 0 ? "   |   battuta " + juce::String ((int) std::floor (barPos)) : "   |   (scheda scelta, il brano non e' qui)"),
                    (int) p.getX() + 14, (int) p.getY() + 6, (int) p.getWidth() - 28, 18, juce::Justification::left);
        const int li = current >= 0 ? lyr::lineAt (s, barPos) : 0;
        auto line = [&] (int k) { return (k >= 0 && k < (int) s.lines.size()) ? juce::String (s.lines[(size_t) k]) : juce::String(); };
        g.setColour (juce::Colours::white.withAlpha (0.4f)); g.setFont (14.f);
        g.drawText (line (li - 1), (int) p.getX() + 14, (int) p.getY() + 26, (int) p.getWidth() - 28, 18, juce::Justification::left);
        g.setColour (juce::Colours::white); g.setFont (juce::FontOptions (22.f, juce::Font::bold));
        g.drawText (s.lines.empty() ? juce::String ("(nessun testo: parte strumentale)") : line (li), (int) p.getX() + 14, (int) p.getY() + 42, (int) p.getWidth() - 28, 30, juce::Justification::left);
        g.setColour (juce::Colours::white.withAlpha (0.55f)); g.setFont (14.f);
        g.drawText (line (li + 1), (int) p.getX() + 14, (int) p.getY() + 74, (int) p.getWidth() - 28, 18, juce::Justification::left);
    }
    else
    {
        g.setColour (juce::Colours::white.withAlpha (0.7f));
        g.drawText (secs.empty() ? "Incolla un testo con le parti tra parentesi quadre, oppure premi Esempio."
                                 : "Battuta " + juce::String ((int) std::floor (barPos)) + ": fuori dalla mappa. Premi play o scegli una scheda.",
                    (int) p.getX() + 14, (int) p.getY() + 38, (int) p.getWidth() - 28, 24, juce::Justification::left);
    }
    g.setColour (juce::Colours::white.withAlpha (0.55f)); g.setFont (juce::FontOptions (12.f, juce::Font::italic));
    g.drawText ("Made by Alessio Cecchi", 0, getHeight() - 16, getWidth(), 14, juce::Justification::centred);
}

void LyricsEditor::copyMap()
{
    juce::SystemClipboard::copyTextToClipboard (juce::String (lyr::mapText (secs)));
}

void LyricsEditor::saveMap()
{
    chooser = std::make_unique<juce::FileChooser> ("Salva la mappa", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("mappa-brano.txt"), "*.txt");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this] (const juce::FileChooser& fc)
                          {
                              auto f = fc.getResult();
                              if (f != juce::File()) f.replaceWithText (juce::String (lyr::mapText (secs)));
                          });
}

void LyricsEditor::loadExample()
{
    proc.overrides.clear();
    box.setText (juce::String (kExample), true);
}

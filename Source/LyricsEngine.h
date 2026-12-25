// LyricsEngine: motore puro (senza JUCE) che legge un testo con le parti (Intro, Strofa, Ritornello...)
// e lo trasforma in una mappa di sezioni con battute, energia e consigli di arrangiamento.
#pragma once
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <cmath>

namespace lyr {

enum Type { Intro = 0, Verse, PreChorus, Chorus, Bridge, Outro, Break, Other };

struct Section {
    Type type = Other;
    std::string name;                 // come l'ha scritta Alessio, es. "Verse 1"
    std::vector<std::string> lines;   // righe di testo
    int occurrence = 1;               // 1 = prima volta di questo tipo, 2 = seconda...
    int sameAs = -1;                  // indice di una sezione precedente con testo uguale (-1 = nessuna)
    int bars = 8;                     // battute (automatiche o scelte da lui)
    bool isAuto = true;
    int energy = 2;                   // 1..5
    int startBar = 1;                 // battuta d'inizio (1 = prima battuta del progetto)
};

inline std::string lower (std::string s) { for (auto& c : s) c = (char) std::tolower ((unsigned char) c); return s; }
inline std::string trim (const std::string& s)
{
    size_t a = 0, b = s.size();
    while (a < b && std::isspace ((unsigned char) s[a])) ++a;
    while (b > a && std::isspace ((unsigned char) s[b - 1])) --b;
    return s.substr (a, b - a);
}
inline bool has (const std::string& s, const char* k) { return s.find (k) != std::string::npos; }

// Riconosce la parola chiave di una intestazione. Ritorna false se non e' una parte.
inline bool keyword (const std::string& raw, Type& t, bool strict)
{
    std::string s;
    for (char c : lower (raw)) s += (std::isalnum ((unsigned char) c) || c == ' ' || c == '-') ? c : ' ';
    s = trim (s);
    if (s.empty() || s.size() > 28) return false;
    const bool chorusWord = has (s, "chorus") || has (s, "ritornello") || has (s, "hook") || has (s, "refrain") || has (s, "drop") || s.rfind ("coro", 0) == 0;
    if (has (s, "pre") && chorusWord) { t = PreChorus; return true; }
    if (has (s, "pre chorus") || has (s, "prechorus") || has (s, "pre-chorus") || has (s, "pre ritornello") || s == "pre" || s.rfind ("pre ", 0) == 0) { t = PreChorus; return true; }
    if (s.rfind ("intro", 0) == 0) { t = Intro; return true; }
    if (chorusWord) { t = Chorus; return true; }
    if (s.rfind ("verse", 0) == 0 || s.rfind ("strofa", 0) == 0 || s.rfind ("verso", 0) == 0 || s.rfind ("couplet", 0) == 0) { t = Verse; return true; }
    if (s.rfind ("bridge", 0) == 0 || s.rfind ("ponte", 0) == 0 || has (s, "middle 8")) { t = Bridge; return true; }
    if (s.rfind ("outro", 0) == 0 || s.rfind ("coda", 0) == 0 || (! strict && s.rfind ("finale", 0) == 0)) { t = Outro; return true; }
    if (s.rfind ("break", 0) == 0 || s.rfind ("interlud", 0) == 0 || s.rfind ("instrumental", 0) == 0 || s.rfind ("strumentale", 0) == 0 || s.rfind ("solo", 0) == 0) { t = Break; return true; }
    return false;
}

// Una riga e' un'intestazione se e' tra [ ] o ( ), oppure finisce con ":" o comincia con "#", oppure e' solo la parola (max 3 parole).
inline bool isHeader (const std::string& line, Type& t, std::string& name)
{
    std::string s = trim (line);
    if (s.empty() || s.size() > 40) return false;
    bool marked = false;
    if ((s.front() == '[' && s.back() == ']') || (s.front() == '(' && s.back() == ')')) { s = s.substr (1, s.size() - 2); marked = true; }
    else if (s.front() == '#') { while (! s.empty() && (s.front() == '#' || s.front() == ' ')) s.erase (s.begin()); marked = true; }
    else if (s.back() == ':') { s.pop_back(); marked = true; }
    s = trim (s);
    if (s.empty()) return false;
    if (! marked) { int words = 1; for (char c : s) if (c == ' ') ++words; if (words > 3) return false; }
    // dentro le parentesi puo' esserci "Chorus: Artista" -> prendo la parte prima dei due punti
    std::string head = s; auto p = head.find (':'); if (p != std::string::npos) head = head.substr (0, p);
    if (! keyword (head, t, ! marked)) return false;
    name = trim (head);
    return true;
}

inline std::string sig (const Section& s)
{
    std::string r;
    for (auto& l : s.lines) for (char c : lower (l)) if (std::isalnum ((unsigned char) c)) r += c;
    return r;
}

inline int roundTo4 (int n) { return std::max (4, ((n + 2) / 4) * 4); }

inline int autoBars (const Section& s)
{
    const int n = (int) s.lines.size();
    switch (s.type) {
        case Intro:     return n > 0 ? roundTo4 (n) : 8;
        case Verse:     return std::max (8, roundTo4 (n));
        case PreChorus: return std::max (4, std::min (8, roundTo4 (n)));
        case Chorus:    return std::max (8, roundTo4 (n));
        case Bridge:    return std::max (8, roundTo4 (n));
        case Outro:     return n > 0 ? std::max (4, roundTo4 (n)) : 8;
        case Break:     return 8;
        default:        return std::max (4, roundTo4 (n));
    }
}

inline const char* typeName (Type t)
{
    static const char* n[] = { "Intro", "Strofa", "Pre-ritornello", "Ritornello", "Ponte", "Finale", "Stacco", "Parte" };
    return n[(int) t];
}

inline std::string hint (const Section& s, const std::vector<Section>& all)
{
    std::string h;
    switch (s.type) {
        case Intro: h = "Parti spoglio: un solo suono (loop, pad o melodia), niente batteria piena. Nell'ultima battuta metti una risalita o un colpo per annunciare la strofa."; break;
        case Verse:
            h = s.occurrence == 1
              ? "Lascia spazio alla voce: batteria e basso semplici, melodia piu' bassa di volume. Cambia qualcosa ogni 4 battute (un hi-hat in piu', un fill) per non annoiare."
              : "Stessa base della prima strofa ma con un elemento nuovo (una percussione, una melodia di risposta): cosi' il brano sembra crescere."; break;
        case PreChorus: h = "Costruisci la tensione: togli il kick o i bassi, fai salire una risalita, hi-hat sempre piu' fitti. L'ultima battuta puo' restare quasi vuota per far esplodere il ritornello."; break;
        case Chorus:
            h = s.occurrence == 1
              ? "Qui tutto al massimo: kick e basso pieni, melodia principale davanti, piu' strati. E' la parte piu' forte e facile da ricordare. Metti un colpo sul primo tempo."
              : "Come il primo ritornello ma piu' grosso: aggiungi una seconda voce, una percussione in piu' o una melodia sopra. Nell'ultimo allunga o cambia la fine."; break;
        case Bridge: h = "Cambia aria: togli la batteria o cambia suono. Serve un respiro prima dell'ultimo ritornello. Spesso si riparte da pad e voce."; break;
        case Outro: h = "Togli gli strati uno alla volta fino a restare con un suono solo, oppure chiudi con uno stop netto."; break;
        case Break: h = "Parte senza voce: fai suonare la melodia o un suono speciale. Buon posto per un fill o un effetto."; break;
        default: h = "Scegli tu: dai a questa parte un carattere preciso, piu' piena o piu' vuota della precedente."; break;
    }
    if (s.sameAs >= 0 && s.sameAs < (int) all.size())
        h += "  Testo uguale a \"" + all[(size_t) s.sameAs].name + "\": copia la parte nella playlist e cambiala un po'.";
    return h;
}

inline std::vector<Section> parse (const std::string& text)
{
    std::vector<Section> out;
    std::string line;
    auto flush = [&] (const std::string& l)
    {
        Type t; std::string name;
        if (isHeader (l, t, name)) { Section s; s.type = t; s.name = name; out.push_back (s); return; }
        const std::string tl = trim (l);
        if (tl.empty()) return;
        if (out.empty()) { Section s; s.type = Verse; s.name = "Strofa"; out.push_back (s); }
        out.back().lines.push_back (tl);
    };
    for (char c : text) { if (c == '\n') { flush (line); line.clear(); } else if (c != '\r') line += c; }
    flush (line);
    int count[8] = { 0 };
    for (size_t i = 0; i < out.size(); ++i)
    {
        auto& s = out[i];
        s.occurrence = ++count[(int) s.type];
        const std::string sg = sig (s);
        if (! sg.empty())
            for (size_t j = 0; j < i; ++j) if (out[j].type == s.type && sig (out[j]) == sg) { s.sameAs = (int) j; break; }
        switch (s.type) {
            case Intro: s.energy = 1; break;
            case Verse: s.energy = std::min (4, 1 + s.occurrence); break;
            case PreChorus: s.energy = 3; break;
            case Chorus: s.energy = 5; break;
            case Bridge: s.energy = 2; break;
            case Outro: s.energy = 1; break;
            case Break: s.energy = 3; break;
            default: s.energy = 2;
        }
    }
    return out;
}

// overrides[i] > 0 = battute scelte da lui; 0 = automatico. firstBar = battuta dove parte il brano.
inline void layout (std::vector<Section>& v, const std::vector<int>& overrides, int firstBar)
{
    int bar = std::max (1, firstBar);
    for (size_t i = 0; i < v.size(); ++i)
    {
        auto& s = v[i];
        const int o = i < overrides.size() ? overrides[i] : 0;
        s.isAuto = o <= 0;
        s.bars = o > 0 ? o : autoBars (s);
        s.startBar = bar;
        bar += s.bars;
    }
}

inline int sectionAt (const std::vector<Section>& v, double barPos1)   // barPos1: 1.0 = inizio battuta 1
{
    for (size_t i = 0; i < v.size(); ++i)
        if (barPos1 >= v[i].startBar && barPos1 < v[i].startBar + v[i].bars) return (int) i;
    return -1;
}

inline int lineAt (const Section& s, double barPos1)
{
    if (s.lines.empty()) return -1;
    const double p = (barPos1 - s.startBar) / (double) s.bars;
    return std::max (0, std::min ((int) s.lines.size() - 1, (int) std::floor (p * (double) s.lines.size())));
}

inline std::string mapText (const std::vector<Section>& v)
{
    std::string r = "MAPPA DEL BRANO\n\n";
    for (auto& s : v)
        r += s.name + "  |  battute " + std::to_string (s.startBar) + "-" + std::to_string (s.startBar + s.bars - 1)
           + "  (" + std::to_string (s.bars) + ")  |  energia " + std::to_string (s.energy) + "/5\n   " + hint (s, v) + "\n\n";
    return r;
}

} // namespace lyr

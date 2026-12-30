// SPDX-License-Identifier: AGPL-3.0-or-later
// GRANIT, the granular effect.
#include "machine.hpp"
#include "PluginProcessor.h"

namespace cart {
const std::vector<LabsProduct> products = {{"granit", "GRANIT", "Grain", "grains, gel", LABS_EFFECT}};
namespace {
struct Granit : Owned<gr::Processor> {
    void started() override { real.selectSource(0); } // the sound of the track, not the demo loops
    int sounds() override { return int(gr::factoryPresets().size()); }
    Sound sound(int index) override {
        const auto& preset = gr::factoryPresets()[size_t(index)];
        return {preset.name, preset.family};
    }
    void load(int index) override { real.loadPreset(gr::factoryPresets()[size_t(index)]); }
    void restore(const void* data, int size) override {
        Owned::restore(data, size);
        real.selectSource(0);
    }
    void write(Book& book) override {
        book.section("GRANIT");
        book.page("GRAINS", LABS_PICTURE_GRAIN,
                  {"rate|CADENCE", "size|TAILLE", "shape|FORME", "skew|PENCHÉ", "jitter|IRRÉGUL.", "level|NIVEAU",
                   "rateMode|MODE", "mix|MÉLANGE"});
        book.page("LECTURE", LABS_PICTURE_WAVE,
                  {"playMode|LECTURE", "stretch|ÉTIREMENT", "trig|RELANCE", "retrig|TOUS LES", "revProb|ENVERS",
                   "spray|DISPERSION", "blur|FLOU", "loopLen|BOUCLE"});
        book.page("PROMENADE", LABS_PICTURE_WAVE,
                  {"scrubPos|POSITION", "scrubDiv|PAS", "hold|TENIR", "active|ACTIF", "reverse|INVERSE",
                   "stretchSync|CALÉ", "sens|SENSIB.", "link|LIÉ"});
        book.page("HAUTEUR", LABS_PICTURE_LFO,
                  {"pitchMode|MODE", "pitch|HAUTEUR", "retune|CORRECTION", "detune|DÉSACCORD", "root|TONIQUE",
                   "scale|GAMME", "tune|LA =", "chordMode|ACCORD"});
        book.page("ARPÈGE", LABS_PICTURE_MACRO,
                  {"iv1|NOTE 1", "iv2|NOTE 2", "iv3|NOTE 3", "iv4|NOTE 4", "iv5|NOTE 5", "iv6|NOTE 6",
                   "arpRnd|HASARD", "chordSpread|ÉCART"});
        book.page("NOTES ACTIVES", LABS_PICTURE_MACRO, {"on1", "on2", "on3", "on4", "on5", "on6"});
        book.page("FILTRE PAR GRAIN", LABS_PICTURE_FILTER,
                  {"fOn|FILTRE", "fMode|TYPE", "fCut|FRÉQUENCE", "fRes|RÉSONANCE", "fDrive|DRIVE", "fMorph|MORPH",
                   "fDepth|MOUVEMENT", "fMix|MÉLANGE"});
        book.page("FILTRE, SUITE", LABS_PICTURE_FILTER,
                  {"fScale|EN GAMME", "fRnd|HASARD", "fDamp|AMORTI", "fBits|BITS", "fMRate|VIT. MOUV."});
        book.page("PLACE", LABS_PICTURE_SPACE,
                  {"iOn|STÉRÉO", "iMode|PLACEMENT", "iSpread|ÉTENDUE", "iPan|CENTRE", "iDim|DIMENSION",
                   "iDimSize|TAILLE DIM.", "iWidth|LARGEUR", "iSmooth|GLISSÉ"});
        book.page("ÉCHO PAR GRAIN", LABS_PICTURE_DELAY,
                  {"dOn|ÉCHO", "dTime|TEMPS", "dTaps|ÉCHOS", "dShift|DÉCALAGE", "dFb|RETOUR", "dSpace|ESPACE",
                   "dPat|DESSIN", "dMix|MÉLANGE"});
        book.page("ÉCHO, SUITE", LABS_PICTURE_DELAY, {"dMode|MODE", "dSync|SYNCHRO", "dLp|PASSE-BAS", "dHp|PASSE-HAUT"});
        for (int mod = 1; mod <= 6; ++mod) {
            const auto p = "m" + juce::String(mod) + "_";
            book.page("MOD " + juce::String(mod), LABS_PICTURE_LFO,
                      {p + "type|TYPE", p + "rate|VITESSE", p + "shape|FORME", p + "level|DOSE", p + "rand|HASARD",
                       p + "trig|" + fr("DÉPART"), p + "phase|" + fr("DÉCALAGE"), p + "fade|" + fr("MONTÉE")});
        }
        for (int slot = 1; slot <= 6; ++slot) {
            const auto p = "x" + juce::String(slot) + "_";
            book.page("EFFET " + juce::String(slot), LABS_PICTURE_DRIVE,
                      {p + "type|EFFET", p + "on|ACTIF", p + "k1|POTARD 1", p + "k2|POTARD 2", p + "k3|POTARD 3",
                       p + "k4|POTARD 4", p + "k5|POTARD 5", p + "mix|" + fr("MÉLANGE")});
        }
        book.page("PAVÉ ET SORTIE", LABS_PICTURE_MACRO,
                  {"mac1|MACRO 1", "mac2|MACRO 2", "aMode|TRAJET", "aDepth|AMPLEUR", "aRate|VITESSE", "aDrift|DÉRIVE",
                   "inGain|ENTRÉE", "outGain|SORTIE"});
        book.hide("tempo");
        book.rest();
    }
};
} // namespace
std::unique_ptr<Machine> makeMachine(int) {
    return std::make_unique<Granit>();
}
} // namespace cart

// SPDX-License-Identifier: AGPL-3.0-or-later
// MORPHOR, the synthesizer with two typed oscillators.
#include "machine.hpp"
#include "PluginProcessor.h"

namespace cart {
const std::vector<LabsProduct> products = {{"morphor", "MORPHOR", "Synthé", "leads, mélodies", LABS_INSTRUMENT}};
namespace {
struct Morphor : Owned<MonSyntheProcessor> {
    int sounds() override { return MonSyntheProcessor::getNumFactoryPresets(); }
    Sound sound(int index) override {
        return {MonSyntheProcessor::getFactoryPresetName(index), MonSyntheProcessor::getFactoryPresetCategory(index)};
    }
    void load(int index) override {
        real.loadFactoryPreset(index);
        quiet();
    }
    void started() override { quiet(); }
    void restore(const void* data, int size) override {
        Owned::restore(data, size);
        quiet();
    }
    // LABS ONE writes the notes: the sequencer of the machine stays off.
    void quiet() {
        if (auto* sequencer = real.apvts.getParameter("seqOn"))
            sequencer->setValueNotifyingHost(0.f);
    }
    int choice(const char* id) const { return int(real.apvts.getRawParameterValue(id)->load()); }
    int layout() override { return choice("oscAType") * 100 + choice("oscBType"); }

    void oscillator(Book& book, int slot) {
        const juce::String letter = slot ? "B" : "A";
        const int type = choice(slot ? "oscBType" : "oscAType");
        if (type == 0)
            book.page("OSC " + letter, LABS_PICTURE_WAVE,
                      slot ? list({"oscBType|TYPE", "tableB|TABLE", "oscBPos|POSITION", "warpModeB|WARP",
                                   "warpAmtB|QUANTITÉ", "oscBOct|OCTAVE", "oscBTune|ACCORD", "oscBLevel|NIVEAU"})
                           : list({"oscAType|TYPE", "tableA|TABLE", "position|POSITION", "warpModeA|WARP",
                                   "warpAmtA|QUANTITÉ", "oscAOct|OCTAVE", "oscATune|ACCORD", "oscALevel|NIVEAU"}));
        else {
            book.page("OSC " + letter, LABS_PICTURE_WAVE,
                      slot ? list({"oscBType|TYPE", "oscBOct|OCTAVE", "oscBTune|ACCORD", "oscBLevel|NIVEAU", "warpModeB|WARP",
                                   "warpAmtB|QUANTITÉ"})
                           : list({"oscAType|TYPE", "oscAOct|OCTAVE", "oscATune|ACCORD", "oscALevel|NIVEAU", "warpModeA|WARP",
                                   "warpAmtA|QUANTITÉ"}));
            juce::StringArray knobs;
            for (int knob = 0; knob < oscp::numKnobs; ++knob)
                knobs.add(oscp::id(slot, type, knob) + "|" + Book::shorten(oscp::u8(oscp::knob(type, knob).label)));
            book.pages("OSC " + letter + fr(" · ") + oscp::u8(anks::oscTypes[size_t(type)].name), LABS_PICTURE_WAVE, knobs);
        }
        for (int other = 1; other < oscp::numTypes; ++other)
            for (int knob = 0; knob < oscp::numKnobs; ++knob)
                book.hide(oscp::id(slot, other, knob));
    }
    void write(Book& book) override {
        book.section("JOUER");
        book.page("MACROS", LABS_PICTURE_MACRO,
                  {"macro1|MACRO 1", "macro2|MACRO 2", "macro3|MACRO 3", "macro4|MACRO 4", "cutoff|COUPURE", "tbAmt|TIMBRE",
                   "life|VIE", "master|SORTIE"});
        book.section("OSCILLATEURS");
        oscillator(book, 0);
        oscillator(book, 1);
        book.page("UNISSON ET SUB", LABS_PICTURE_WAVE,
                  {"unison|VOIX", "uniMode|MODE", "detune|DÉSACCORD", "spread|LARGEUR", "uniBlend|DOSAGE", "subLevel|SUB",
                   "noiseLevel|BRUIT", "noiseType|COULEUR"});
        book.page("FM ET ANNEAU", LABS_PICTURE_WAVE,
                  {"fmAmount|FM B > A", "fmMode|MODE", "fmRatio|RAPPORT", "fmEnv|ENV", "ringAmount|ANNEAU", "amAmount|AM",
                   "oscSync|SYNCHRO", "phaseMode|PHASE"});
        book.section("MATIÈRE");
        book.page("CORDE", LABS_PICTURE_SPACE,
                  {"strLevel|NIVEAU", "strDecay|DURÉE", "strDamp|AMORTI", "strPos|POSITION", "strBright|BRILLANCE",
                   "strTune|ACCORD"});
        book.pages("CORPS", LABS_PICTURE_SPACE,
                   {"rsLevel|NIVEAU", "rsMat|MATIÈRE", "rsDecay|DURÉE", "rsDamp|AMORTI", "rsPos|FRAPPE", "rsStretch|INHARMO.",
                    "rsBurst|CHOC", "rsBright|DURETÉ", "rsFeed|ENTRÉE OSC", "rsDry|SON DIRECT", "rsTune|ACCORD"});
        book.section("FILTRES");
        book.page("FILTRE 1", LABS_PICTURE_FILTER,
                  {"filterType|TYPE", "cutoff|FRÉQUENCE", "resonance|RÉSONANCE", "drive|DRIVE", "fltExtra|FORME",
                   "fltEnvAmount|ENV", "fltKey|CLAVIER", "chainOrd|ORDRE"});
        book.page("FILTRE 2", LABS_PICTURE_FILTER,
                  {"f2Type|TYPE", "f2Mode|BRANCHEMENT", "f2Cutoff|FRÉQUENCE", "f2Res|RÉSONANCE", "f2Vowel|VOYELLE",
                   "f2EnvAmt|ENV", "f2Key|CLAVIER", "f2Mix|MÉLANGE"});
        for (const juce::String m : {"3", "4"}) {
            const auto p = "m" + m;
            book.page("MODULE " + m, LABS_PICTURE_FILTER,
                      {p + "Type|TYPE", p + "Freq|" + fr("FRÉQUENCE"), p + "Res|" + fr("RÉSONANCE"), p + "A|A", p + "B|B",
                       p + "C|C", p + "Env|ENV", p + "Mix|" + fr("MÉLANGE")});
        }
        book.section("ENVELOPPES");
        book.page("ENVELOPPES", LABS_PICTURE_ENVELOPE,
                  {"attack|ATTAQUE", "decay|DÉCLIN", "sustain|TENUE", "release|RELÂCHE", "fltAttack|F. ATTAQUE",
                   "fltDecay|F. DÉCLIN", "fltSustain|F. TENUE", "fltRelease|F. RELÂCHE"});
        book.page("ENV MOD ET HAUTEUR", LABS_PICTURE_ENVELOPE,
                  {"modAttack|ATTAQUE", "modDecay|DÉCLIN", "modSustain|TENUE", "modRelease|RELÂCHE", "modAmount|DOSE",
                   "pitchEnvAmt|CHUTE HAUT.", "pitchEnvDecay|TEMPS", "glide|GLISSE"});
        book.page("TIMBRE ET JEU", LABS_PICTURE_MACRO,
                  {"tbAmt|TIMBRE", "tbDecay|DURÉE", "tbEnd|FIN", "tbVel|VÉLOCITÉ", "velAmp|VÉL. VOLUME", "velFilter|VÉL. FILTRE",
                   "mono|MONO", "bendRange|MOLETTE"});
        book.section("MODULATION");
        for (int index = 0; index < 8; ++index) {
            const bool drawn = index >= 4;
            const auto n = juce::String(index % 4 + 1);
            juce::StringArray first;
            first.add(juce::String(drawn ? mdids::steps[index - 4] : mdids::shape[index]) + (drawn ? "|PAS" : "|FORME"));
            first.add(juce::String(mdids::rate[index]) + "|VITESSE");
            first.add(juce::String(mdids::sync[index]) + "|SYNCHRO");
            first.add(juce::String(mdids::inten[index]) + fr("|INTENSITÉ"));
            first.add(juce::String(drawn ? mdids::smooth[index - 4] : mdids::fade[index]) + fr(drawn ? "|LISSAGE" : "|MONTÉE"));
            first.add(juce::String(mdids::dose[index]) + fr("|DOSÉ PAR"));
            first.add(juce::String(mdids::doseAmt[index]) + "|DOSAGE");
            book.page((drawn ? "DESSIN " : "LFO ") + n, LABS_PICTURE_LFO, first);
            juce::StringArray targets;
            for (int route = 0; route < 3; ++route) {
                targets.add(juce::String(mdids::tg[index][route]) + "|CIBLE " + juce::String(route + 1));
                targets.add(juce::String(mdids::am[index][route]) + "|DOSE " + juce::String(route + 1));
            }
            book.page((drawn ? "DESSIN " : "LFO ") + n + " CIBLES", LABS_PICTURE_LFO, targets);
        }
        book.section("EFFETS");
        for (int slot = 1; slot <= 4; ++slot) {
            const auto p = "fx" + juce::String(slot);
            book.page("EFFET " + juce::String(slot), LABS_PICTURE_DRIVE,
                      {p + "Type|EFFET", p + "On|ACTIF", p + "Mix|" + fr("MÉLANGE"), "", p + "A|A", p + "B|B", p + "C|C", p + "D|D"});
        }
        book.page("DISTO ET LARGEUR", LABS_PICTURE_DRIVE,
                  {"distType|DISTO", "distAmt|DRIVE", "distMix|MÉLANGE", "clipAmt|ÉCRÊTAGE", "width|LARGEUR", "voiceGain|GAIN VOIX",
                   "lifeExt|VIE ÉTENDUE", "quality|QUALITÉ"});
        book.page("CHORUS ET PHASER", LABS_PICTURE_LFO,
                  {"chorusMix|CHORUS", "chorusRate|VITESSE", "chorusDepth|PROFOND.", "chorusFeedback|RETOUR", "phaserMix|PHASER",
                   "phaserRate|VITESSE", "phaserDepth|PROFOND.", "phaserFeedback|RETOUR"});
        book.page("DÉLAI", LABS_PICTURE_DELAY,
                  {"delayMix|DÉLAI", "delayTime|TEMPS", "delaySync|SYNCHRO", "delayFeedback|RETOUR", "delayMode|MODE",
                   "delayLP|PASSE-BAS", "delayHP|PASSE-HAUT"});
        book.page("RÉVERBE", LABS_PICTURE_SPACE,
                  {"reverbMix|RÉVERBE", "reverbSize|TAILLE", "reverbDamp|AMORTI", "reverbPre|PRÉ-DÉLAI", "reverbLP|PASSE-BAS",
                   "reverbHP|PASSE-HAUT", "reverbWidth|LARGEUR"});
        book.page("COMPRESSEUR", LABS_PICTURE_DRIVE,
                  {"compThresh|SEUIL", "compRatio|RAPPORT", "compAttack|ATTAQUE", "compRelease|RELÂCHE", "compMakeup|GAIN",
                   "compMix|DOSAGE", "limCeil|PLAFOND", "limRel|LIM. RETOUR"});
        for (int band = 1; band <= 8; band += 2) {
            juce::StringArray knobs;
            for (int b = band; b < band + 2; ++b) {
                const auto p = "eq" + juce::String(b);
                for (const char* field : {"On", "Type", "Freq", "Gain"})
                    knobs.add(p + field + "|" + juce::String(field).toUpperCase() + " " + juce::String(b));
            }
            book.page("EQ " + juce::String(band) + "-" + juce::String(band + 1), LABS_PICTURE_EQ, knobs);
        }
        for (const char* draw : mdids::drawId) // drawn on the page of the curves instead
            for (int step = 1; step <= 32; ++step)
                book.hide(juce::String(draw) + juce::String(step));
        book.hideStarting("seq");
        book.section("RÉGLAGES");
        book.rest("RÉGLAGES");
    }
};
} // namespace
std::unique_ptr<Machine> makeMachine(int) {
    return std::make_unique<Morphor>();
}
} // namespace cart

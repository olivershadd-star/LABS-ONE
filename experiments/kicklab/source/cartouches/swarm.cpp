// SPDX-License-Identifier: AGPL-3.0-or-later
// SWARM, the swarm synthesizer.
#include "machine.hpp"
#include "PluginProcessor.h"
#include "PresetLibrary.h"

namespace cart {
const std::vector<LabsProduct> products = {{"swarm", "SWARM", "Synthé", "leads, nappes", LABS_INSTRUMENT}};
namespace {
struct Swarm : Owned<SwarmProcessor> {
    int sounds() override { return int(presets::catalogue().size()); }
    Sound sound(int index) override {
        const auto& entry = presets::catalogue()[size_t(index)];
        return {juce::String::fromUTF8(entry.name), juce::String::fromUTF8(entry.family)};
    }
    void load(int index) override { real.loadFactoryPreset(index); }
    void write(Book& book) override {
        book.section("ESSAIMS");
        book.page("ESSAIM A", LABS_PICTURE_WAVE,
                  {"tuneA|ACCORD", "densityA|DENSITÉ", "detuneA|DÉSACCORD", "widthA|LARGEUR", "shapeA|FORME",
                   "pulseA|IMPULSION", "motionA|MOUVEMENT", "centerA|CENTRE"});
        book.page("ESSAIM B", LABS_PICTURE_WAVE,
                  {"tuneB|ACCORD", "densityB|DENSITÉ", "detuneB|DÉSACCORD", "widthB|LARGEUR", "shapeB|FORME",
                   "pulseB|IMPULSION", "motionB|MOUVEMENT", "centerB|CENTRE"});
        book.page("MÉLANGE", LABS_PICTURE_MACRO,
                  {"mix|A / B", "lifeA|VIE A", "lifeB|VIE B", "bassSplit|FRONTIÈRE", "bassLevel|GRAVE",
                   "soundGain|NIVEAU", "velocityLevel|VÉLOCITÉ", "output|SORTIE"});
        book.section("FILTRE");
        book.page("FILTRE", LABS_PICTURE_FILTER,
                  {"cutoff|COUPURE", "resonance|RÉSONANCE", "filterCharacter|CARACTÈRE", "filterPush|POUSSER",
                   "voiceFilter|PAR NOTE", "filterMode|MODE", "keyTrack|CLAVIER", "wheelCutoff|MOLETTE"});
        book.section("ENVELOPPES");
        book.page("ENVELOPPES", LABS_PICTURE_ENVELOPE,
                  {"attack|ATTAQUE", "decay|DÉCLIN", "sustain|TENUE", "release|RELÂCHE", "filterEnv|VERS FILTRE",
                   "filterDecay|DÉCLIN F.", "velocityShape|VÉL. FORME", "glide|GLISSE"});
        book.section("MATIÈRE");
        book.page("SALETÉ", LABS_PICTURE_DRIVE,
                  {"drive|DRIVE", "driveShape|FORME", "driveBite|MORDANT", "driveTone|LISSAGE", "driveMix|SALE / NET",
                   "voiceMode|JEU", "unison|UNISSON", "unisonDetune|ÉCART"});
        book.page("MÉTAL ET TÔLE", LABS_PICTURE_GRAIN,
                  {"metalMix|MÉTAL", "metalMode|ANNEAU / FM", "metalRatio|RAPPORT", "metalDecay|DÉCLIN",
                   "plateMix|TÔLE", "plateSize|TAILLE", "plateDecay|RÉSONANCE", "unisonWidth|LARG. UNI."});
        book.section("MOUVEMENT");
        book.page("LFO", LABS_PICTURE_LFO,
                  {"lfoRate|VITESSE", "lfoWave|ONDE", "lfoDepth|VERS FILTRE", "lfoMix|VERS MÉL.", "lfoShape|VERS FORME",
                   "lfoDetune|VERS DÉSAC.", "lfoPoly|PAR NOTE", "bendRange|MOLETTE"});
        book.page("LIAISONS", LABS_PICTURE_MACRO,
                  {"voiceSource1|SOURCE 1", "voiceTarget1|CIBLE 1", "routeDepth1|DOSE 1", "",
                   "voiceSource2|SOURCE 2", "voiceTarget2|CIBLE 2", "routeDepth2|DOSE 2"});
        book.page("PAD 4 SONS", LABS_PICTURE_MACRO,
                  {"morphOn|ACTIF", "morphX|GAUCHE / DR.", "morphY|HAUT / BAS", "", "spreadA|COURBE A", "spreadB|COURBE B",
                   "voiceBudget|VOIX", "oscQuality|QUALITÉ"});
        book.page("MOUVEMENT FIN", LABS_PICTURE_LFO,
                  {"panMotionA|PLACE A", "ampMotionA|NIVEAU A", "panMotionB|PLACE B", "ampMotionB|NIVEAU B"});
        book.section("EFFETS");
        book.page("CHORUS ET DÉLAI", LABS_PICTURE_DELAY,
                  {"chorusMix|CHORUS", "chorusRate|VITESSE", "chorusDepth|PROFOND.", "", "delayMix|DÉLAI",
                   "delayTime|TEMPS", "delayFeedback|RETOUR"});
        book.page("RÉVERBE", LABS_PICTURE_SPACE,
                  {"reverbMix|RÉVERBE", "reverbDecay|DURÉE", "reverbDamping|AMORTI"});
        book.page("MASTER", LABS_PICTURE_DRIVE,
                  {"master_comp|COMPRESSER", "master_threshold|SEUIL", "master_ratio|RAPPORT", "master_attack|ATTAQUE",
                   "master_release|RETOUR", "master_mix|DOSAGE", "master_push|POUSSER", "master_ceiling|PLAFOND"});
        // The strips of the loop tracks: LABS ONE has its own tracks.
        book.hideStarting("mix");
        book.hideStarting("master_");
        book.section("RÉGLAGES");
        book.rest("RÉGLAGES");
    }
};
} // namespace
std::unique_ptr<Machine> makeMachine(int) {
    return std::make_unique<Swarm>();
}
} // namespace cart

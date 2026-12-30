// SPDX-License-Identifier: AGPL-3.0-or-later
// ANKS FX: 23 effects.
#include "machine.hpp"
#include <string>

juce::AudioProcessor* labsMake_Ring();
juce::AudioProcessor* labsMake_Shaper();
juce::AudioProcessor* labsMake_Shift();
juce::AudioProcessor* labsMake_Gate();
juce::AudioProcessor* labsMake_Formant();
juce::AudioProcessor* labsMake_PhaseMod();
juce::AudioProcessor* labsMake_Resonator();
juce::AudioProcessor* labsMake_Grain();
juce::AudioProcessor* labsMake_Stutter();
juce::AudioProcessor* labsMake_Tape();
juce::AudioProcessor* labsMake_Crush();
juce::AudioProcessor* labsMake_TripleDrive();
juce::AudioProcessor* labsMake_Tracker();
juce::AudioProcessor* labsMake_Filter();
juce::AudioProcessor* labsMake_DoubleFilter();
juce::AudioProcessor* labsMake_TripleFold();
juce::AudioProcessor* labsMake_MultibandDrive();
juce::AudioProcessor* labsMake_Sandwich();
juce::AudioProcessor* labsMake_CrushDrive();
juce::AudioProcessor* labsMake_SatChain();
juce::AudioProcessor* labsMake_OctaveFuzz();
juce::AudioProcessor* labsMake_FeedbackDrive();
juce::AudioProcessor* labsMake_Exciter();

namespace cart {
const std::vector<LabsProduct> products = {
    {"anksfx.ring", "Ring", "Glitch", "voix, cloches", LABS_EFFECT},
    {"anksfx.shaper", "Shaper", "Disto", "basses, leads", LABS_EFFECT},
    {"anksfx.shift", "Shift", "Glitch", "batteries, nappes", LABS_EFFECT},
    {"anksfx.gate", "Gate", "Rythme", "nappes tenues", LABS_EFFECT},
    {"anksfx.formant", "Formant", "Filtre", "voyelles", LABS_EFFECT},
    {"anksfx.phasemod", "PhaseMod", "Rythme", "arpèges", LABS_EFFECT},
    {"anksfx.resonator", "Resonator", "Résonance", "percussions", LABS_EFFECT},
    {"anksfx.grain", "Grain", "Grain", "textures", LABS_EFFECT},
    {"anksfx.stutter", "Stutter", "Rythme", "breakbeats", LABS_EFFECT},
    {"anksfx.tape", "Tape", "Lo-Fi", "boucles usées", LABS_EFFECT},
    {"anksfx.crush", "Crush", "Lo-Fi", "tout", LABS_EFFECT},
    {"anksfx.tripledrive", "Triple Drive", "Disto", "tout", LABS_EFFECT},
    {"anksfx.tracker", "Tracker", "Outil", "sub sous le kick", LABS_EFFECT},
    {"anksfx.filter", "Filter", "Filtre", "tout", LABS_EFFECT},
    {"anksfx.doublefilter", "Double Filter", "Filtre", "tout", LABS_EFFECT},
    {"anksfx.triplefold", "Triple Fold", "Disto", "synthés, basses", LABS_EFFECT},
    {"anksfx.multibanddrive", "Multiband Drive", "Disto", "batteries, basses", LABS_EFFECT},
    {"anksfx.sandwich", "Sandwich", "Disto", "lignes 303", LABS_EFFECT},
    {"anksfx.crushdrive", "Crush Drive", "Lo-Fi", "batteries", LABS_EFFECT},
    {"anksfx.satchain", "Saturation Chain", "Saturation", "finition", LABS_EFFECT},
    {"anksfx.octavefuzz", "Octave Fuzz", "Disto", "basses, guitares", LABS_EFFECT},
    {"anksfx.feedbackdrive", "Feedback Drive", "Disto", "larsen", LABS_EFFECT},
    {"anksfx.exciter", "Exciter", "Saturation", "voix, charleys", LABS_EFFECT},
};
namespace {
struct Entry {
    juce::AudioProcessor* (*make)();
    int picture;
};
const Entry entries[] = {
    {labsMake_Ring, LABS_PICTURE_LFO},
    {labsMake_Shaper, LABS_PICTURE_DRIVE},
    {labsMake_Shift, LABS_PICTURE_LFO},
    {labsMake_Gate, LABS_PICTURE_LFO},
    {labsMake_Formant, LABS_PICTURE_FILTER},
    {labsMake_PhaseMod, LABS_PICTURE_LFO},
    {labsMake_Resonator, LABS_PICTURE_SPACE},
    {labsMake_Grain, LABS_PICTURE_GRAIN},
    {labsMake_Stutter, LABS_PICTURE_DELAY},
    {labsMake_Tape, LABS_PICTURE_DRIVE},
    {labsMake_Crush, LABS_PICTURE_DRIVE},
    {labsMake_TripleDrive, LABS_PICTURE_DRIVE},
    {labsMake_Tracker, LABS_PICTURE_WAVE},
    {labsMake_Filter, LABS_PICTURE_FILTER},
    {labsMake_DoubleFilter, LABS_PICTURE_FILTER},
    {labsMake_TripleFold, LABS_PICTURE_DRIVE},
    {labsMake_MultibandDrive, LABS_PICTURE_DRIVE},
    {labsMake_Sandwich, LABS_PICTURE_FILTER},
    {labsMake_CrushDrive, LABS_PICTURE_DRIVE},
    {labsMake_SatChain, LABS_PICTURE_DRIVE},
    {labsMake_OctaveFuzz, LABS_PICTURE_DRIVE},
    {labsMake_FeedbackDrive, LABS_PICTURE_WAVE},
    {labsMake_Exciter, LABS_PICTURE_EQ},
};
juce::String label(const juce::String& id, const juce::String& name) {
    static const std::unordered_map<std::string, const char*> words = {
        {"acut", "FRÉQ. A"},
        {"age", "USURE"},
        {"air", "AIR"},
        {"amount", "QUANTITÉ"},
        {"areso", "RÉSON. A"},
        {"attack", "ATTAQUE"},
        {"atype", "TYPE A"},
        {"autogain", "GAIN AUTO"},
        {"balance", "BALANCE A/B"},
        {"bank", "TABLE"},
        {"bcut", "FRÉQ. B"},
        {"bias", "BIAIS"},
        {"bits", "BITS"},
        {"breso", "RÉSON. B"},
        {"btype", "TYPE B"},
        {"center", "CENTRE"},
        {"chance", "CHANCE"},
        {"chord", "ACCORD"},
        {"cutoff", "FRÉQUENCE"},
        {"d1drive", "DRIVE 1"},
        {"d1type", "TYPE 1"},
        {"d2drive", "DRIVE 2"},
        {"d2type", "TYPE 2"},
        {"damp", "AMORTI"},
        {"decay", "DÉCLIN"},
        {"density", "DENSITÉ"},
        {"depth", "PROFONDEUR"},
        {"drift", "DÉRIVE"},
        {"drive", "DRIVE"},
        {"dropouts", "DÉCROCHAGES"},
        {"drylevel", "SON DIRECT"},
        {"duck", "CALMER"},
        {"enva", "ENV > A"},
        {"envamt", "ENV"},
        {"envatt", "ENV ATTAQUE"},
        {"envb", "ENV > B"},
        {"envrel", "ENV RELÂCHE"},
        {"fade", "FONDU"},
        {"feedback", "RETOUR"},
        {"fine", "FINESSE"},
        {"flutrate", "SCINT. VIT."},
        {"flutter", "SCINTILL."},
        {"freeze", "GELER"},
        {"freq", "FRÉQUENCE"},
        {"ftype", "FILTRE"},
        {"fuzz", "FUZZ"},
        {"gate", "PORTE"},
        {"grid", "GRILLE"},
        {"harm", "HARMONIQUES"},
        {"hits", "COUPS"},
        {"hold", "TENUE"},
        {"invert", "INVERSER"},
        {"jitter", "INSTABLE"},
        {"keyfollow", "CLAVIER"},
        {"length", "LONGUEUR"},
        {"lfoa", "LFO > A"},
        {"lfob", "LFO > B"},
        {"lfobits", "LFO > BITS"},
        {"lfocut", "LFO > FRÉQ."},
        {"lfofold", "LFO > REPLI"},
        {"lfofreq", "LFO > FRÉQ."},
        {"lfopitch", "LFO > HAUT."},
        {"lfopos", "LFO > POS."},
        {"lforange", "LFO PLAGE"},
        {"lforate", "LFO VITESSE"},
        {"lforate2", "LFO > VIT."},
        {"lfoshape", "LFO FORME"},
        {"lfoshift", "LFO > DÉCAL."},
        {"lfosym", "LFO > SYM."},
        {"lfosync", "LFO SYNCHRO"},
        {"lfotime", "LFO > TEMPS"},
        {"lfovowel", "LFO > VOY."},
        {"looptone", "COUL. BOUCLE"},
        {"lowboost", "CHALEUR"},
        {"lowcut", "COUPE-BAS"},
        {"mirror", "MIROIR"},
        {"mix", "MÉLANGE"},
        {"mode", "MODE"},
        {"noise", "SOUFFLE"},
        {"note", "NOTE"},
        {"octave", "OCTAVE"},
        {"osclevel", "OSCILLATEUR"},
        {"output", "SORTIE"},
        {"pitch", "HAUTEUR"},
        {"pitchdecay", "CHUTE"},
        {"pitchenv", "ENV HAUTEUR"},
        {"pitchrnd", "HASARD HAUT."},
        {"pitchstep", "PAS HAUTEUR"},
        {"position", "POSITION"},
        {"random", "HASARD"},
        {"rate", "VITESSE"},
        {"rect", "REDRESSEUR"},
        {"release", "RELÂCHE"},
        {"reso", "RÉSONANCE"},
        {"reverse", "ENVERS"},
        {"rotate", "TOURNER"},
        {"routing", "TRAJET"},
        {"sat", "SATURATION"},
        {"shift", "DÉCALAGE"},
        {"size", "TAILLE"},
        {"slice", "TRANCHE"},
        {"smooth", "LISSAGE"},
        {"spray", "DISPERSION"},
        {"spread", "LARGEUR"},
        {"steps", "PAS"},
        {"stereo", "STÉRÉO"},
        {"sub", "SUB"},
        {"swing", "SWING"},
        {"tape", "BANDE"},
        {"tapeon", "BANDE ON"},
        {"tapetone", "COUL. BANDE"},
        {"threshold", "SEUIL"},
        {"tilt", "BASCULE"},
        {"time", "TEMPS"},
        {"tone", "COULEUR"},
        {"trans", "TRANSISTOR"},
        {"transon", "TRANS. ON"},
        {"tube", "LAMPE"},
        {"tubebias", "BIAIS LAMPE"},
        {"tubeon", "LAMPE ON"},
        {"type", "TYPE"},
        {"vowel", "VOYELLE"},
        {"wave", "ONDE"},
        {"wow", "PLEURAGE"},
        {"wowrate", "PLEUR. VIT."},
        {"xhigh", "MÉD. / AIGU"},
        {"xlow", "GRAVE / MÉD."},
    };
    if (const auto found = words.find(id.toStdString()); found != words.end())
        return fr(found->second);
    // "drive2" of the effects in three stages.
    const auto stem = id.trimCharactersAtEnd("0123456789");
    if (const auto found = words.find(stem.toStdString()); found != words.end() && stem != id)
        return fr(found->second) + " " + id.getLastCharacters(id.length() - stem.length());
    static const std::pair<const char*, const char*> parts[] = {
        {"STAGE 1", "1"}, {"STAGE 2", "2"}, {"STAGE 3", "3"}, {"SYMMETRY", "SYMÉTRIE"}, {"TONE", "COULEUR"},
        {"LEVEL", "NIVEAU"}, {"FOLD", "REPLI"}, {"LOW", "GRAVE"}, {"MID", "MÉDIUM"}, {"HIGH", "AIGU"}, {"CLEAN", "NET"},
        {"MIX", "DOSAGE"}, {" DB", ""}, {" HZ", ""}, {" %", ""}};
    auto text = capitals(name);
    for (const auto& [from, to] : parts)
        text = text.replace(from, fr(to));
    return text;
}
// The names of the choices, in French.
juce::String french(const juce::String& text) {
    static const std::pair<const char*, const char*> values[] = {
        {"Off", "Non"}, {"On", "Oui"}, {"Sine", "Sinus"}, {"Sines", "Sinus"}, {"Triangle", "Triangle"}, {"Saw", "Dent de scie"},
        {"Square", "Carré"}, {"Noise", "Bruit"}, {"Free", "Libre"}, {"Random", "Hasard"}, {"Low Pass", "Passe-bas"},
        {"High Pass", "Passe-haut"}, {"Band Pass", "Passe-bande"}, {"Notch", "Coupe-bande"}, {"Peak", "Bosse"},
        {"Soft", "Doux"}, {"Hard", "Dur"}, {"Tube", "Lampe"}, {"Tape", "Bande"}, {"Fold", "Repli"}, {"Serial", "En série"},
        {"Parallel", "En parallèle"}, {"Major", "Majeur"}, {"Minor", "Mineur"}, {"Full Wave", "Double"},
        {"Half Wave", "Simple"}, {"Both", "Les deux"}, {"Odd", "Impaires"}, {"Even", "Paires"}, {"Trigger", "Déclenché"},
        {"Follow", "Suivi"}, {"Unison", "Unisson"}, {"Fifth", "Quinte"}, {"Fifths", "Quintes"}, {"Octave", "Octave"}};
    for (const auto& [from, to] : values)
        if (text == from)
            return fr(to);
    return {};
}
struct Effect : Machine {
    explicit Effect(int product) : index(product), real(entries[product].make()) {}
    juce::AudioProcessor& processor() override { return *real; }
    juce::String words(const juce::String& id, float value) override {
        for (auto* parameter : real->getParameters()) {
            auto* known = dynamic_cast<juce::HostedAudioProcessorParameter*>(parameter);
            if (!known || known->getParameterID() != id)
                continue;
            return french(parameter->getText(value, 24));
        }
        return {};
    }
    void write(Book& book) override {
        const auto title = fr(products[size_t(index)].name);
        book.section(title);
        juce::StringArray knobs, last;
        for (auto* parameter : real->getParameters()) {
            const auto id = dynamic_cast<juce::HostedAudioProcessorParameter*>(parameter)->getParameterID();
            if (id == "bypass")
                continue;
            const auto entry = id + "|" + label(id, parameter->getName(40));
            if (id == "mix" || id == "output")
                last.add(entry);
            else
                knobs.add(entry);
        }
        for (const auto& entry : last)
            knobs.insert(std::min(knobs.size(), last.indexOf(entry) + 6), entry);
        book.pages(title, entries[index].picture, knobs);
        book.hide("bypass");
        book.rest();
    }
    const int index;
    std::unique_ptr<juce::AudioProcessor> real;
};
} // namespace
std::unique_ptr<Machine> makeMachine(int product) {
    return std::make_unique<Effect>(product);
}
} // namespace cart

// SPDX-License-Identifier: GPL-3.0-or-later
// MODULE-SXT: the whole engine of Surge, with its own sounds and 250 of Surge XT.
#include "machine.hpp"
#include "MS2Processor.h"
#include <map>

namespace cart {
const std::vector<LabsProduct> products = {{"sxt", "MODULE-SXT", "Synthé", "tout, moteur Surge", LABS_INSTRUMENT}};
namespace {
juce::String frenchLabel(const juce::String& name) {
    static const std::map<juce::String, const char*> words = {
        {"Type", "TYPE"}, {"Pitch", "HAUTEUR"}, {"Octave", "OCTAVE"}, {"Position", "POSITION"}, {"Morph", "MORPH"},
        {"Warp", "WARP"}, {"Unison Detune", "DÉSACCORD"}, {"Unison Voices", "UNISSON"}, {"Cutoff", "FRÉQUENCE"},
        {"Resonance", "RÉSONANCE"}, {"Attack", "ATTAQUE"}, {"Decay", "DÉCLIN"}, {"Sustain", "MAINTIEN"},
        {"Release", "RELÂCHE"}, {"Rate", "VITESSE"}, {"Amplitude", "QUANTITÉ"}, {"Deform", "DÉFORMER"},
        {"Phase", "PHASE"}, {"Delay", "RETARD"}, {"Hold", "TENUE"}, {"Drive", "DRIVE"}, {"Mix", "MÉLANGE"},
        {"Feedback", "RETOUR"}, {"Width", "LARGEUR"}, {"Volume", "VOLUME"}, {"Pan", "PANORAMA"}, {"Shape", "FORME"},
        {"Sync", "SYNCHRO"}, {"Pulse Width", "IMPULSION"}, {"Width 1", "IMPULSION 1"}, {"Width 2", "IMPULSION 2"},
        {"Sub Mix", "SUB"}, {"Sub Width", "LARGEUR SUB"}, {"Formant", "FORMANT"}, {"Skew Vertical", "INCLINER V"},
        {"Skew Horizontal", "INCLINER H"}, {"Saturate", "SATURER"}, {"Low Cut", "COUPE-BAS"},
        {"High Cut", "COUPE-HAUT"}, {"Frequency", "FRÉQUENCE"}, {"Gain", "GAIN"}, {"Bandwidth", "LARGEUR B."},
        {"Time", "TEMPS"}, {"Size", "TAILLE"}, {"Damping", "AMORTI"}, {"HF Damping", "AMORTI AIGU"},
        {"LF Damping", "AMORTI GRAVE"}, {"Pre-Delay", "PRÉ-DÉLAI"}, {"Depth", "PROFONDEUR"}, {"Decay Time", "DURÉE"},
        {"Room Size", "PIÈCE"}, {"Tone", "COULEUR"}, {"Output Gain", "SORTIE"}, {"Input Gain", "ENTRÉE"},
        {"Threshold", "SEUIL"}, {"Ratio", "RAPPORT"}, {"Spread", "ÉCART"}, {"Stereo", "STÉRÉO"},
        {"Left", "GAUCHE"}, {"Right", "DROITE"}, {"Crossfeed", "CROISER"}, {"Noise", "BRUIT"}, {"Center", "CENTRE"},
        {"Feedback/EQ", "RETOUR"}, {"Mod Rate", "MOD VITESSE"}, {"Mod Depth", "MOD PROF."}, {"Modulation", "MODULATION"},
        {"Exciter Level", "EXCITER"}, {"Detune", "DÉSACCORD"}, {"Keytrack", "CLAVIER"}, {"Retrigger", "REDÉPART"},
        {"Saw", "DENT SCIE"}, {"Pulse", "CARRÉ"}, {"Triangle", "TRIANGLE"}, {"Sub", "SUB"}, {"Low Cut Frequency", "COUPE-BAS"},
        {"High Cut Frequency", "COUPE-HAUT"}, {"M1 Amount", "MOD 1 DOSE"}, {"M1 Ratio", "MOD 1 RAPP."},
        {"M2 Amount", "MOD 2 DOSE"}, {"M2 Ratio", "MOD 2 RAPP."}, {"M1/2 Phase", "MOD PHASE"},
        {"Correlation", "CORRÉL."}, {"Lowcut", "COUPE-BAS"}, {"Highcut", "COUPE-HAUT"}, {"Exciter", "EXCITER"},
        {"String 1 Decay", "CORDE 1 DUR."}, {"String 2 Decay", "CORDE 2 DUR."}, {"Balance", "BALANCE"},
        {"Stiffness", "RAIDEUR"}, {"Color", "COULEUR"}, {"Interpolation", "LISSAGE"}, {"Bit Depth", "BITS"},
        {"Sample Rate", "ÉCHANT."}, {"Bits", "BITS"}, {"Return", "RETOUR FX"}, {"Pre-Delay ", "PRÉ-DÉLAI"}};
    const auto found = words.find(name.trim());
    if (found != words.end())
        return fr(found->second);
    return Book::shorten(name);
}
struct Sxt : Owned<MS2Processor> {
    int sounds() override { return real.getNumAllPresets(); }
    Sound sound(int index) override {
        const int own = MS2Processor::getNumFactoryPresets();
        if (index < own)
            return {MS2Processor::getFactoryPresetName(index), MS2Processor::getFactoryPresetCategory(index)};
        const auto& entry = MS2Processor::library()[size_t(index - own)];
        return {entry.name, "SURGE " + entry.family};
    }
    void load(int index) override { real.loadAnyPreset(index); }
    void started() override {
        for (auto* parameter : real.getParameters())
            if (auto* known = dynamic_cast<juce::HostedAudioProcessorParameter*>(parameter))
                byId[known->getParameterID()] = known;
    }
    juce::String words(const juce::String& id, float value) override {
        const auto found = byId.find(id);
        if (found == byId.end())
            return {};
        auto text = found->second->getText(value, 40);
        if (text == "On")
            return "Oui";
        if (text == "Off" || text == "None")
            return "Non";
        static const std::pair<const char*, const char*> words[] = {
            {" semitones", " dt"}, {" (Center)", ""}, {" (Mono)", ""}, {" (Stereo)", ""}, {" cents", " ct"}, {" voices", " voix"},
            {" voice", " voix"}, {"Forever", "Infini"}, {"Both", "Les deux"}, {"Linear", "Droite"}, {"Quadratic", "Courbe"},
            {"Cubic", "Creuse"}, {"Convex", "Bombée"}, {"Concave", "Creuse"}, {"Digital", "Numérique"}, {"Analog", "Analogique"},
            {"Keytrigger", "À la note"}, {"Freerun", "Libre"}, {"Random", "Hasard"}, {"Sine", "Sinus"}, {"Sawtooth", "Dent de scie"},
            {"Square", "Carré"}, {"Noise", "Bruit"}, {"Envelope", "Enveloppe"}, {"Step Sequencer", "Séquence"}, {"Classic", "Classique"},
            {"Modern", "Moderne"}, {"Wavetable", "Table d'onde"}, {"Window", "Fenêtre"}, {"String", "Corde"}, {"Audio Input", "Entrée"},
            {"Single", "Une seule"}, {"Key Split", "Clavier coupé"}, {"Channel Split", "Par canal"}, {"Dual", "Les deux"},
            {"All FX", "Tous"}, {"No FX", "Aucun"}, {"Warm", "Chaud"}, {"Neutral", "Neutre"}, {"Bright", "Brillant"},
            {"Serial", "Série"}, {"Wide", "Large"}, {"LP ", "Passe-bas "}, {"HP ", "Passe-haut "}, {"BP ", "Bande "}, {"Notch", "Coupe-bande"}};
        for (const auto& [from, to] : words)
            text = text.replace(from, fr(to));
        return text;
    }
    int layout() override {
        unsigned hash = 17;
        const auto add = [&](int value) { hash = hash * 31u + unsigned(value + 5); };
        for (int s = 0; s < 2; ++s)
            for (auto& osc : real.scene(s).osc)
                add(osc.type.val.i);
        for (auto& fx : real.patch().fx)
            add(fx.type.val.i);
        add(real.patch().scenemode.val.i);
        for (int m = 0; m < 8; ++m)
            add(real.macroName(m).hashCode());
        return int(hash);
    }
    static juce::String knob(Parameter& p, const char* label = nullptr) {
        // "-" is a setting that this kind of oscillator or effect does not have.
        const juce::String name(p.get_name());
        if (!label && (name.trim().isEmpty() || name.trim() == "-"))
            return "";
        return juce::String(p.get_storage_name()) + "|" + (label ? fr(label) : frenchLabel(name));
    }
    void scenePages(Book& book, int number, bool both) {
        auto& scene = real.scene(number);
        const juce::String side = both ? (number ? " B" : " A") : "";
        book.section("OSCILLATEURS" + side);
        for (int o = 0; o < 3; ++o) {
            auto& osc = scene.osc[o];
            const auto name = "OSC " + juce::String(o + 1) + side;
            juce::StringArray knobs{knob(osc.type, "TYPE")};
            for (auto& p : osc.p)
                knobs.add(knob(p));
            book.page(name, LABS_PICTURE_WAVE, knobs);
            for (auto& p : osc.p)
                book.hide(p.get_storage_name());
            Parameter* levels[] = {&scene.level_o1, &scene.level_o2, &scene.level_o3};
            Parameter* mutes[] = {&scene.mute_o1, &scene.mute_o2, &scene.mute_o3};
            Parameter* solos[] = {&scene.solo_o1, &scene.solo_o2, &scene.solo_o3};
            Parameter* routes[] = {&scene.route_o1, &scene.route_o2, &scene.route_o3};
            book.page(name + " : JEU", LABS_PICTURE_WAVE,
                      {knob(osc.pitch, "HAUTEUR"), knob(osc.octave, "OCTAVE"), knob(osc.keytrack, "CLAVIER"),
                       knob(osc.retrigger, "REDÉPART"), knob(*levels[o], "NIVEAU"), knob(*mutes[o], "COUPER"),
                       knob(*solos[o], "SEUL"), knob(*routes[o], "VERS FILTRE")});
        }
        book.page("BRUIT, ANNEAUX" + side, LABS_PICTURE_MACRO,
                  {knob(scene.level_noise, "BRUIT"), knob(scene.noise_colour, "COULEUR"), knob(scene.level_ring_12, "ANNEAU 1x2"),
                   knob(scene.level_ring_23, "ANNEAU 2x3"), knob(scene.mute_noise, "BRUIT COUPÉ"),
                   knob(scene.mute_ring_12, "1x2 COUPÉ"), knob(scene.mute_ring_23, "2x3 COUPÉ"),
                   knob(scene.level_pfg, "VERS FILTRE")});
        book.section("FILTRES" + side);
        for (int f = 0; f < 2; ++f) {
            auto& unit = scene.filterunit[f];
            book.page("FILTRE " + juce::String(f + 1) + side, LABS_PICTURE_FILTER,
                      {knob(unit.type, "TYPE"), knob(unit.subtype, "VARIANTE"), knob(unit.cutoff, "FRÉQUENCE"),
                       knob(unit.resonance, "RÉSONANCE"), knob(unit.envmod, "ENVELOPPE"), knob(unit.keytrack, "CLAVIER"),
                       f ? knob(scene.f2_cutoff_is_offset, "SUIT FILTRE 1") : knob(scene.lowcut, "COUPE-BAS"),
                       f ? knob(scene.f2_link_resonance, "LIER RÉSON.") : knob(scene.filter_balance, "BALANCE")});
        }
        book.page("SATURER" + side, LABS_PICTURE_DRIVE,
                  {knob(scene.wsunit.type, "FORME"), knob(scene.wsunit.drive, "DRIVE"), knob(scene.feedback, "RETOUR"),
                   knob(scene.filterblock_configuration, "TRAJET"), knob(scene.fm_switch, "FM TRAJET"),
                   knob(scene.fm_depth, "FM"), knob(scene.drift, "DÉRIVE"), knob(scene.osc_solo, "")});
        book.section("ENVELOPPES" + side);
        const char* envelopes[] = {"ENV VOLUME", "ENV FILTRE"};
        for (int e = 0; e < 2; ++e) {
            auto& env = scene.adsr[e];
            book.page(fr(envelopes[e]) + side, LABS_PICTURE_ENVELOPE,
                      {knob(env.a, "ATTAQUE"), knob(env.d, "DÉCLIN"), knob(env.s, "MAINTIEN"), knob(env.r, "RELÂCHE"),
                       knob(env.a_s, "FORME ATT."), knob(env.d_s, "FORME DÉCL."), knob(env.r_s, "FORME REL."),
                       knob(env.mode, "MODE")});
        }
        book.page("JEU" + side, LABS_PICTURE_MACRO,
                  {knob(scene.polymode, "MODE"), knob(scene.portamento, "GLISSE"), knob(scene.octave, "OCTAVE"),
                   knob(scene.pitch, "HAUTEUR"), knob(scene.volume, "VOLUME"), knob(scene.pan, "PANORAMA"),
                   knob(scene.width, "LARGEUR"), knob(scene.vca_velsense, "VÉLOCITÉ")});
        book.page(fr("RÉGLAGES") + side, LABS_PICTURE_MACRO,
                  {knob(scene.vca_level, "GAIN"), knob(scene.pbrange_up, "MOLETTE HAUT"), knob(scene.pbrange_dn, "MOLETTE BAS"),
                   knob(scene.keytrack_root, "NOTE PIVOT"), knob(scene.send_level[0], "ENVOI 1"),
                   knob(scene.send_level[1], "ENVOI 2"), knob(scene.send_level[2], "ENVOI 3"), knob(scene.send_level[3], "ENVOI 4")});
        book.section("LFO" + side);
        for (int l = 0; l < n_lfos; ++l) {
            auto& lfo = scene.lfo[l];
            const auto title = (l < n_lfos_voice ? "LFO " + juce::String(l + 1)
                                                 : fr("LFO SCÈNE ") + juce::String(l - n_lfos_voice + 1)) + side;
            book.page(title, LABS_PICTURE_LFO,
                      {knob(lfo.shape, "FORME"), knob(lfo.rate, "VITESSE"), knob(lfo.magnitude, "QUANTITÉ"),
                       knob(lfo.deform, "DÉFORMER"), knob(lfo.start_phase, "PHASE"), knob(lfo.trigmode, "DÉPART"),
                       knob(lfo.unipolar, "POSITIF"), knob(lfo.delay, "RETARD")});
            book.page(title + " : ENV", LABS_PICTURE_ENVELOPE,
                      {knob(lfo.attack, "ATTAQUE"), knob(lfo.hold, "TENUE"), knob(lfo.decay, "DÉCLIN"),
                       knob(lfo.sustain, "MAINTIEN"), knob(lfo.release, "RELÂCHE")});
        }
    }
    void write(Book& book) override {
        auto& patch = real.patch();
        const bool both = patch.scenemode.val.i != 0;
        book.section("JOUER");
        juce::StringArray macros;
        for (int m = 0; m < 8; ++m)
            macros.add("macro_" + juce::String(m) + "|" + real.macroName(m));
        book.page("MACROS", LABS_PICTURE_MACRO, macros);
        scenePages(book, 0, both);
        if (both)
            scenePages(book, 1, both);
        book.section("EFFETS");
        juce::StringArray types;
        for (int f = 0; f < n_fx_slots; ++f)
            types.add(knob(patch.fx[f].type, (juce::String(fxslot_shortnames[f]).toUpperCase()).toRawUTF8()));
        for (int f = 0; f < n_fx_slots; ++f) {
            auto& fx = patch.fx[f];
            if (fx.type.val.i == 0)
                continue;
            juce::StringArray knobs;
            for (auto& p : fx.p)
                if (const auto one = knob(p); one.isNotEmpty())
                    knobs.add(one);
            if (f >= 4 && f < 6)
                knobs.add(knob(fx.return_level, "RETOUR FX"));
            juce::String kind(fx.type.get_display());
            book.pages(kind.toUpperCase() + " (" + juce::String(fxslot_shortnames[f]) + ")", LABS_PICTURE_SPACE, knobs);
        }
        book.pages("CHOISIR LES EFFETS", LABS_PICTURE_SPACE, types);
        book.section("GLOBAL");
        book.page("GLOBAL", LABS_PICTURE_MACRO,
                  {knob(patch.volume, "VOLUME"), knob(patch.scenemode, "SCÈNES"), knob(patch.scene_active, "SCÈNE"),
                   knob(patch.splitpoint, "COUPURE"), knob(patch.fx_bypass, "EFFETS"), knob(patch.polylimit, "VOIX"),
                   knob(patch.character, "CARACTÈRE")});
        // Scene B when it is off, empty effects, and the switches of the scenes:
        // shown as soon as the sound uses them.
        for (auto* p : patch.param_ptr)
            if (p)
                book.hide(p->get_storage_name());
        book.rest();
    }
    std::map<juce::String, juce::HostedAudioProcessorParameter*> byId;
};
} // namespace
std::unique_ptr<Machine> makeMachine(int) {
    return std::make_unique<Sxt>();
}
} // namespace cart

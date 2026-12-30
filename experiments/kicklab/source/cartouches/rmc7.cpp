// SPDX-License-Identifier: AGPL-3.0-or-later
// RMC7: its synthesizer, its drums, its 29 effects and its Scatter.
#include "machine.hpp"
#include "Core/Presets.h"
#include "Core/Project.h"
#include "Engine/DrumEngine.h"
#include "Engine/Mfx.h"
#include "Engine/Scatter.h"
#include "Engine/ToneEngine.h"
#include <map>

namespace cart {
using namespace mcr7;
const std::vector<LabsProduct> products = {
    {"rmc7.synthe", "RMC7", "Synthé", "groovebox", LABS_INSTRUMENT},
    {"rmc7.kit", "RMC7 Batterie", "Batterie", "16 pads, synthèse", LABS_INSTRUMENT},
    {"rmc7.scatter", "Scatter", "Rythme", "RMC7, cassures", LABS_EFFECT},
    {"rmc7.fx.1", "Super Filter", "Filtre", "RMC7", LABS_EFFECT},
    {"rmc7.fx.2", "Multi Mode Filter", "Filtre", "RMC7", LABS_EFFECT},
    {"rmc7.fx.3", "Step Filter", "Filtre", "RMC7, au tempo", LABS_EFFECT},
    {"rmc7.fx.4", "Isolator", "Filtre", "RMC7, 3 bandes", LABS_EFFECT},
    {"rmc7.fx.5", "Overdrive", "Disto", "RMC7", LABS_EFFECT},
    {"rmc7.fx.6", "Distortion", "Disto", "RMC7", LABS_EFFECT},
    {"rmc7.fx.7", "Fuzz", "Disto", "RMC7", LABS_EFFECT},
    {"rmc7.fx.8", "HMS Distortion", "Disto", "RMC7", LABS_EFFECT},
    {"rmc7.fx.9", "Saturator", "Saturation", "RMC7", LABS_EFFECT},
    {"rmc7.fx.10", "Warm Saturator", "Saturation", "RMC7", LABS_EFFECT},
    {"rmc7.fx.11", "Bit Crusher", "Lo-Fi", "RMC7", LABS_EFFECT},
    {"rmc7.fx.12", "LoFi Compress", "Lo-Fi", "RMC7", LABS_EFFECT},
    {"rmc7.fx.13", "Délai", "Délai", "RMC7", LABS_EFFECT},
    {"rmc7.fx.14", "Tape Echo", "Délai", "RMC7, bande", LABS_EFFECT},
    {"rmc7.fx.15", "Reverse Delay", "Délai", "RMC7, à l'envers", LABS_EFFECT},
    {"rmc7.fx.16", "DJFX Looper", "Rythme", "RMC7", LABS_EFFECT},
    {"rmc7.fx.17", "BPM Looper", "Rythme", "RMC7, au tempo", LABS_EFFECT},
    {"rmc7.fx.18", "Slicer", "Rythme", "RMC7, hachoir", LABS_EFFECT},
    {"rmc7.fx.19", "Ring Modulator", "Glitch", "RMC7", LABS_EFFECT},
    {"rmc7.fx.20", "Chorus", "Modulation", "RMC7", LABS_EFFECT},
    {"rmc7.fx.21", "Flanger", "Modulation", "RMC7", LABS_EFFECT},
    {"rmc7.fx.22", "Phaser", "Modulation", "RMC7", LABS_EFFECT},
    {"rmc7.fx.23", "Auto Wah", "Filtre", "RMC7", LABS_EFFECT},
    {"rmc7.fx.24", "Tremolo", "Modulation", "RMC7, au tempo", LABS_EFFECT},
    {"rmc7.fx.25", "Auto Pan", "Modulation", "RMC7, au tempo", LABS_EFFECT},
    {"rmc7.fx.26", "Compressor", "Dynamique", "RMC7", LABS_EFFECT},
    {"rmc7.fx.27", "Limiter", "Dynamique", "RMC7", LABS_EFFECT},
    {"rmc7.fx.28", "3 Band EQ", "Filtre", "RMC7", LABS_EFFECT},
    {"rmc7.fx.29", "Pitch Shifter", "Glitch", "RMC7", LABS_EFFECT}};

namespace {
juce::String french(const juce::String& name) {
    static const std::map<juce::String, const char*> words = {
        {"Tone Level", "NIVEAU"}, {"Tone Pan", "PANORAMA"}, {"Mono/Poly", "MONO / POLY"}, {"Octave Shift", "OCTAVE"},
        {"Coarse Tune", "HAUTEUR"}, {"Fine Tune", "FINESSE"}, {"Portamento", "GLISSE"}, {"Porta Time", "TEMPS GLISSE"},
        {"Bend Range", "MOLETTE"}, {"Analog Feel", "ANALOGIQUE"}, {"Structure 1-2", "LIEN 1-2"}, {"Structure 3-4", "LIEN 3-4"},
        {"Ring Lvl 1-2", "ANNEAU 1-2"}, {"Ring Lvl 3-4", "ANNEAU 3-4"}, {"XMod Dpt 1-2", "XMOD 1-2"}, {"XMod Dpt 3-4", "XMOD 3-4"},
        {"Unison", "UNISSON"}, {"Unison Size", "VOIX"}, {"Detune", "DÉSACCORD"}, {"Stereo Spread", "LARGEUR"},
        {"Cutoff", "FRÉQUENCE"}, {"Resonance", "RÉSONANCE"}, {"Attack", "ATTAQUE"}, {"Decay", "DÉCLIN"}, {"Release", "RELÂCHE"},
        {"Sustain", "MAINTIEN"}, {"FEnv Depth", "ENV FILTRE"}, {"LFO Rate", "LFO VITESSE"}, {"LFO Pitch", "LFO HAUTEUR"},
        {"LFO Filter", "LFO FILTRE"}, {"LFO Amp", "LFO VOLUME"}, {"Tone", "COULEUR"}, {"Drive", "DRIVE"},
        {"Partial Switch", "ACTIF"}, {"OSC Type", "SOURCE"}, {"Noise Color", "BRUIT"}, {"FM Ratio", "FM RAPPORT"},
        {"FM Fine", "FM FINESSE"}, {"FM Index", "FM INTENSITÉ"}, {"FM Feedback", "FM RETOUR"}, {"FM Env Depth", "FM ENV"},
        {"FM Env Decay", "FM DÉCLIN"}, {"Wavetable", "TABLE"}, {"Position", "POSITION"}, {"Pos LFO1", "LFO > POS."},
        {"Pos FEnv", "ENV > POS."}, {"String Excite", "ATTAQUE"}, {"String Bright", "BRILLANCE"}, {"String Decay", "DURÉE"},
        {"String Stiff", "RAIDEUR"}, {"Metal Model", "MODÈLE"}, {"Metal Decay", "DURÉE"}, {"Metal Bright", "BRILLANCE"},
        {"Metal Inharm", "INHARMONIE"}, {"Drive Type", "SATURATION"}, {"VA Waveform", "ONDE"}, {"Pulse Width", "IMPULSION"},
        {"PWM (LFO1)", "PWM"}, {"SSAW Detune", "DÉSACCORD"}, {"OSC Gain", "GAIN"}, {"PEnv Depth", "PROFONDEUR"},
        {"PEnv Velo Sens", "VÉLOCITÉ"}, {"PEnv T1", "TEMPS 1"}, {"PEnv T2", "TEMPS 2"}, {"PEnv T3", "TEMPS 3"},
        {"PEnv T4", "TEMPS 4"}, {"PEnv L0", "NIVEAU 0"}, {"PEnv L1", "NIVEAU 1"}, {"PEnv L2", "NIVEAU 2"},
        {"PEnv L3", "NIVEAU 3"}, {"PEnv L4", "NIVEAU 4"}, {"Key Range Lo", "NOTE BASSE"}, {"Key Range Hi", "NOTE HAUTE"},
        {"Velo Range Lo", "VÉLO MINI"}, {"Velo Range Hi", "VÉLO MAXI"}, {"Filter Model", "MODÈLE"}, {"TVF Type", "TYPE"},
        {"VCF Type", "TYPE VCF"}, {"Filter Slope", "PENTE"}, {"Keyfollow", "CLAVIER"}, {"HPF Cutoff", "COUPE-BAS"},
        {"FEnv Velo Sens", "VÉLOCITÉ"}, {"FEnv T1", "TEMPS 1"}, {"FEnv T2", "TEMPS 2"}, {"FEnv T3", "TEMPS 3"},
        {"FEnv T4", "TEMPS 4"}, {"FEnv L0", "NIVEAU 0"}, {"FEnv L1", "NIVEAU 1"}, {"FEnv L2", "NIVEAU 2"},
        {"FEnv L3 (Sus)", "MAINTIEN"}, {"FEnv L4", "NIVEAU 4"}, {"Partial Level", "NIVEAU"}, {"Velocity Sens", "VÉLOCITÉ"},
        {"Partial Pan", "PANORAMA"}, {"AEnv T1 (Attack)", "ATTAQUE"}, {"AEnv T2", "TEMPS 2"}, {"AEnv T3", "TEMPS 3"},
        {"AEnv T4 (Rel)", "RELÂCHE"}, {"AEnv L1", "NIVEAU 1"}, {"AEnv L2", "NIVEAU 2"}, {"AEnv L3 (Sus)", "MAINTIEN"},
        {"Waveform", "FORME"}, {"Tempo Sync", "AU TEMPO"}, {"Rate", "VITESSE"}, {"Rate Note", "DURÉE"}, {"Delay Time", "RETARD"},
        {"Pitch Depth", "> HAUTEUR"}, {"Filter Depth", "> FILTRE"}, {"Amp Depth", "> VOLUME"}, {"Pan Depth", "> PANORAMA"},
        {"Step Length", "PAS"}, {"Curve", "COURBE"}, {"EQ Low Gain", "GRAVE"}, {"EQ Mid Gain", "MÉDIUM"}, {"EQ High Gain", "AIGU"},
        {"Gain", "GAIN"}, {"Pan", "PANORAMA"}, {"Pitch", "HAUTEUR"}, {"Velo Sens", "VÉLOCITÉ"}, {"Choke Grp", "GROUPE"},
        {"Voice", "VOIX"}, {"Env Mode", "MODE"}, {"Pitch Drop", "CHUTE"}, {"Drop Attack", "CHUTE ATT."}, {"Drop Time", "CHUTE TEMPS"},
        {"Filter Type", "TYPE"}, {"Env Amount", "ENVELOPPE"}, {"Flt Attack", "ENV ATTAQUE"}, {"Flt Decay", "ENV DÉCLIN"},
        {"Variation", "VARIATION"}, {"Wave Switch", "ACTIF"}, {"Wave Level", "NIVEAU"}, {"Wave Pan", "PANORAMA"},
        {"Wave Coarse", "HAUTEUR"}, {"Wave Fine", "FINESSE"}, {"Velo Lo", "VÉLO MINI"}, {"Velo Hi", "VÉLO MAXI"},
        {"Velo Fade", "FONDU VÉLO"}, {"Start", "DÉBUT"}, {"End", "FIN"}, {"Reverse", "ENVERS"}, {"Slope", "PENTE"},
        {"Modulation", "MODULER"}, {"Mod Wave", "FORME"}, {"Rate (Note)", "DURÉE"}, {"Mod Depth", "PROFONDEUR"},
        {"Pattern", "MOTIF"}, {"Depth", "PROFONDEUR"}, {"Low", "GRAVE"}, {"Mid", "MÉDIUM"}, {"High", "AIGU"}, {"Level", "NIVEAU"},
        {"Octave", "OCTAVE"}, {"Low Gain", "GAIN GRAVE"}, {"High Gain", "GAIN AIGU"}, {"Mix", "MÉLANGE"}, {"Type", "TYPE"},
        {"Warmth", "CHALEUR"}, {"Sample Rate", "ÉCHANT."}, {"Bit Down", "BITS EN MOINS"}, {"Filter", "FILTRE"},
        {"Pre Filter", "FILTRE AVANT"}, {"LoFi Type", "TYPE"}, {"Post Filter", "FILTRE APRÈS"}, {"Comp", "COMPRESSER"},
        {"Sync", "AU TEMPO"}, {"Time (ms)", "TEMPS MS"}, {"Time (Note)", "TEMPS"}, {"Feedback", "RETOUR"}, {"HF Damp", "AMORTI"},
        {"Wow/Flutter", "PLEURAGE"}, {"Saturation", "SATURATION"}, {"Length", "LONGUEUR"}, {"Speed", "VITESSE"}, {"Loop", "BOUCLE"},
        {"Frequency", "FRÉQUENCE"}, {"Balance", "BALANCE"}, {"Pre Delay", "PRÉ-DÉLAI"}, {"Manual", "RÉGLAGE"}, {"Sens", "SENSIBILITÉ"},
        {"Wave", "FORME"}, {"Threshold", "SEUIL"}, {"Ratio", "RAPPORT"}, {"Low Freq", "FRÉQ. GRAVE"}, {"Mid Freq", "FRÉQ. MÉDIUM"},
        {"Mid Q", "Q MÉDIUM"}, {"Mid Gain", "GAIN MÉDIUM"}, {"High Freq", "FRÉQ. AIGU"}, {"Fine", "FINESSE"},
        {"Pcm Root", "NOTE"}};
    if (const auto found = words.find(name); found != words.end())
        return fr(found->second);
    if (name.startsWith("Step "))
        return "PAS " + name.substring(5);
    if (name.startsWith("Ctrl"))
        return name.substring(4, 5) + (name.endsWith("Source") ? " SOURCE" : name.endsWith("Dest") ? " CIBLE" : " DOSE");
    return capitals(name);
}
juce::String frenchValue(const juce::String& text) {
    static const std::map<juce::String, const char*> words = {
        {"OFF", "Non"}, {"ON", "Oui"}, {"LPF", "Passe-bas"}, {"HPF", "Passe-haut"}, {"BPF", "Passe-bande"}, {"PKG", "Bosse"},
        {"COMB", "Peigne"}, {"FORMANT", "Voyelle"}, {"NOISE", "Bruit"}, {"STRING", "Corde"}, {"METAL", "Métal"},
        {"WAVETABLE", "Table"}, {"SAW", "Dent de scie"}, {"SQR", "Carré"}, {"TRI", "Triangle"}, {"SIN", "Sinus"},
        {"RND", "Hasard"}, {"SAW-UP", "Montée"}, {"SAW-DW", "Descente"}, {"BELL", "Cloche"}, {"PLATE", "Plaque"},
        {"PIPE", "Tube"}, {"BAR", "Barre"}, {"CRACKED", "Fêlé"}, {"TIN", "Tôle"}, {"ANVIL", "Enclume"}, {"SOFT", "Doux"},
        {"HARD", "Dur"}, {"FOLD", "Repli"}, {"WHITE", "Blanc"}, {"PINK", "Rose"}, {"BROWN", "Brun"}, {"CRACKLE", "Craquements"},
        {"VELOCITY", "Vélocité"}, {"MODWHEEL", "Molette"}, {"KEY", "Note"}, {"PITCH", "Hauteur"}, {"CUTOFF", "Filtre"},
        {"RESO", "Résonance"}, {"LEVEL", "Volume"}, {"PAN", "Panorama"}, {"STEP", "Marches"}, {"SMOOTH", "Lisse"},
        {"NO-SUS", "Percussion"}, {"SUSTAIN", "Tenue"}, {"MULTI", "Plusieurs"}, {"SINGLE", "Une seule"}, {"CLICK", "Clic"},
        {"SCRAPE", "Frotté"}, {"REPEAT", "Répéter"}, {"REVERSE", "Envers"}, {"GATE", "Hachoir"}, {"TAPE STOP", "Arrêt bande"},
        {"HALF SPEED", "Demi-vitesse"}, {"ROLL", "Roulement"}, {"BREAK", "Cassure"}};
    const auto found = words.find(text);
    return found != words.end() ? fr(found->second) : text;
}

// One whole number of the RMC7, seen as a parameter.
struct Cell : juce::HostedAudioProcessorParameter {
    using Get = std::function<int()>;
    using Put = std::function<void(int)>;
    using Definition = std::function<const ParamDef*()>;
    Cell(juce::String identifier, Definition what, Get read, Put write)
        : id(std::move(identifier)), definition(std::move(what)), get(std::move(read)), put(std::move(write)) {}
    juce::String getParameterID() const override { return id; }
    float getValue() const override {
        const auto* d = definition();
        return d && d->max > d->min ? float(get() - d->min) / float(d->max - d->min) : 0.f;
    }
    int number(float value) const {
        const auto* d = definition();
        return d ? d->min + int(std::lround(juce::jlimit(0.f, 1.f, value) * float(d->max - d->min))) : 0;
    }
    void setValue(float value) override {
        if (definition())
            put(number(value));
    }
    float getDefaultValue() const override {
        const auto* d = definition();
        return d && d->max > d->min ? float(d->def - d->min) / float(d->max - d->min) : 0.f;
    }
    juce::String getName(int length) const override {
        const auto* d = definition();
        return (d ? french(d->name) : juce::String("-")).substring(0, length);
    }
    juce::String getLabel() const override { return {}; }
    juce::String getText(float value, int) const override {
        const auto* d = definition();
        return d ? frenchValue(formatParam(*d, number(value))) : juce::String();
    }
    float getValueForText(const juce::String&) const override { return 0.f; }
    bool isDiscrete() const override {
        const auto* d = definition();
        return d && (d->choices || d->max - d->min <= 24);
    }
    int getNumSteps() const override {
        const auto* d = definition();
        return d ? d->max - d->min + 1 : 2;
    }
    const juce::String id;
    const Definition definition;
    const Get get;
    const Put put;
};

struct Clock {
    double tempo = 120., quarters = 0.;
};

class Unit : public juce::AudioProcessor {
public:
    explicit Unit(bool effect)
        : AudioProcessor(effect ? BusesProperties()
                                      .withInput("In", juce::AudioChannelSet::stereo())
                                      .withOutput("Out", juce::AudioChannelSet::stereo())
                                : BusesProperties().withOutput("Out", juce::AudioChannelSet::stereo())) {}
    const juce::String getName() const override { return "RMC7"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.; }
    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override { return true; }
    void add(const juce::String& id, const ParamDef* definition, std::function<int()> get, std::function<void(int)> put) {
        addParameter(new Cell(id, [definition] { return definition; }, std::move(get), std::move(put)));
    }
    template <int N> void block(const juce::String& prefix, const ParamDef* definitions, ParamBlock<N>& values) {
        for (int i = 0; i < N; ++i)
            add(prefix + definitions[i].id, &definitions[i], [&values, i] { return values.get(i); },
                [&values, definitions, i](int value) { values.set(definitions, i, value); });
    }
    void effectParameters(MfxSlot& slot, bool choose) {
        static const ParamDef kind{"type", "Type", "MFX", 0, Mfx::NumTypes - 1, 0, Fmt::Choice, Mfx::typeNames()};
        if (choose)
            add("mfx.type", &kind, [&slot] { return slot.type.load(); }, [&slot](int value) {
                if (value != slot.type.load())
                    Mfx::setType(slot, value);
            });
        for (int i = 0; i < kMfxParams; ++i)
            addParameter(new Cell("mfx." + juce::String(i),
                                  [&slot, i]() -> const ParamDef* {
                                      const auto& info = Mfx::info(slot.type.load());
                                      return i < info.numParams ? &info.params[i] : nullptr;
                                  },
                                  [&slot, i] { return slot.get(i); },
                                  [&slot, i](int value) { Mfx::setParam(slot, i, value); }));
    }
    Clock clock() {
        Clock now;
        if (auto* head = getPlayHead())
            if (const auto position = head->getPosition()) {
                now.tempo = position->getBpm().orFallback(120.);
                now.quarters = position->getPpqPosition().orFallback(0.);
            }
        return now;
    }
    void runEffect(juce::AudioBuffer<float>& buffer, MfxUnit& unit, const MfxSlot& slot) {
        const auto now = clock();
        unit.process(buffer.getWritePointer(0), buffer.getWritePointer(1), buffer.getNumSamples(), slot, now.tempo,
                     now.quarters, getSampleRate() * 60. / now.tempo);
    }
    static void write(const juce::ValueTree& tree, juce::MemoryBlock& data) {
        juce::MemoryOutputStream stream(data, false);
        tree.writeToStream(stream);
    }
    static void mfxTree(juce::ValueTree& tree, const MfxSlot& slot) {
        juce::ValueTree mfx("MFX");
        mfx.setProperty("type", slot.type.load(), nullptr);
        for (int i = 0; i < kMfxParams; ++i)
            mfx.setProperty("p" + juce::String(i), slot.get(i), nullptr);
        tree.appendChild(mfx, nullptr);
    }
    static void mfxLoad(const juce::ValueTree& tree, MfxSlot& slot) {
        const auto mfx = tree.getChildWithName("MFX");
        if (!mfx.isValid())
            return;
        slot.type.store(juce::jlimit(0, int(Mfx::NumTypes) - 1, int(mfx["type"])));
        for (int i = 0; i < kMfxParams; ++i)
            Mfx::setParam(slot, i, mfx["p" + juce::String(i)]);
    }
};

class ToneUnit : public Unit {
public:
    ToneUnit() : Unit(false), project(std::make_unique<Project>()), track(project->tracks[1]) {
        block("t.", toneDefs, track.tone.common);
        for (int partial = 0; partial < kNumPartials; ++partial)
            block("p" + juce::String(partial + 1) + ".", partialDefs, track.tone.partials[size_t(partial)]);
        effectParameters(track.tone.mfx, true);
        applyTonePreset(track.tone, 0);
    }
    void prepareToPlay(double rate, int) override {
        engine.prepare(rate);
        unit.prepare(rate);
    }
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override {
        buffer.clear();
        engine.update(track, clock().tempo);
        const int frames = buffer.getNumSamples();
        int done = 0;
        const auto upTo = [&](int frame) {
            if (frame > done)
                engine.render(buffer.getWritePointer(0), buffer.getWritePointer(1), done, frame - done);
            done = std::max(done, frame);
        };
        for (const auto event : midi) {
            upTo(event.samplePosition);
            const auto message = event.getMessage();
            if (message.isNoteOn())
                engine.noteOn(message.getNoteNumber(), message.getVelocity());
            else if (message.isNoteOff())
                engine.noteOff(message.getNoteNumber());
            else if (message.isPitchWheel())
                engine.pitchBend(float(message.getPitchWheelValue() - 8192) / 8192.f);
            else if (message.isControllerOfType(1))
                engine.modWheel(float(message.getControllerValue()) / 127.f);
            else if (message.isAllNotesOff())
                engine.allNotesOff();
        }
        upTo(frames);
        runEffect(buffer, unit, track.tone.mfx);
    }
    void getStateInformation(juce::MemoryBlock& data) override {
        juce::ValueTree tree("RMC7");
        tree.appendChild(project->toneTree(track.tone), nullptr);
        mfxTree(tree, track.tone.mfx);
        write(tree, data);
    }
    void setStateInformation(const void* data, int size) override {
        const auto tree = juce::ValueTree::readFromData(data, size_t(size));
        if (!tree.hasType("RMC7"))
            return;
        project->toneLoad(track.tone, tree.getChild(0));
        mfxLoad(tree, track.tone.mfx);
    }
    std::unique_ptr<Project> project;
    Track& track;
    ToneEngine engine;
    MfxUnit unit;
};

class DrumUnit : public Unit {
public:
    DrumUnit() : Unit(false), project(std::make_unique<Project>()), track(project->tracks[0]) {
        static juce::StringArray storage;
        static std::vector<const char*> names;
        if (names.empty()) {
            for (int i = 0; i < kNumSynthDrums; ++i)
                storage.add(fr(synthDrumName(i)));
            for (const auto& name : storage)
                names.push_back(name.toRawUTF8());
        }
        static const ParamDef which{"son", "Son", "INST", 0, kNumSynthDrums - 1, 0, Fmt::Choice, names.data()};
        for (int pad = 0; pad < kDrumInsts; ++pad) {
            const auto prefix = "i" + juce::String(pad + 1) + ".";
            chosen[size_t(pad)] = 0;
            add(prefix + "son", &which, [this, pad] { return chosen[size_t(pad)].load(); },
                [this, pad](int value) {
                    if (chosen[size_t(pad)].exchange(value) != value)
                        juce::MessageManager::callAsync([safe = std::weak_ptr<Project>(project), pad, value] {
                            if (const auto held = safe.lock())
                                held->setSynthDrum(0, pad, value);
                        });
                });
            block(prefix, drumDefs, track.insts[size_t(pad)].p);
            for (int layer = 0; layer < kNumLayers; ++layer)
                block(prefix + "c" + juce::String(layer + 1) + ".", layerDefs, track.insts[size_t(pad)].layers[size_t(layer)].p);
        }
        effectParameters(track.kitMfx, true);
        load(0);
    }
    void load(int kit) {
        applyKitPreset(*project, 0, kit);
        readNames();
    }
    void readNames() {
        for (int pad = 0; pad < kDrumInsts; ++pad)
            if (const auto* sample = track.insts[size_t(pad)].firstSample())
                for (int i = 0; i < kNumSynthDrums; ++i)
                    if (sample->name == juce::String(synthDrumName(i)))
                        chosen[size_t(pad)] = i;
    }
    void prepareToPlay(double rate, int) override {
        engine.prepare(rate);
        unit.prepare(rate);
    }
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override {
        buffer.clear();
        engine.update(track);
        const int frames = buffer.getNumSamples();
        int done = 0;
        const auto upTo = [&](int frame) {
            if (frame > done)
                engine.render(buffer.getWritePointer(0), buffer.getWritePointer(1), done, frame - done);
            done = std::max(done, frame);
        };
        for (const auto event : midi) {
            upTo(event.samplePosition);
            const auto message = event.getMessage();
            // Pad 1 is C1, as on every kit.
            const int pad = ((message.getNoteNumber() - 36) % kDrumInsts + kDrumInsts) % kDrumInsts;
            if (message.isNoteOn())
                engine.trigger(pad, message.getVelocity());
            else if (message.isNoteOff())
                engine.release(pad);
            else if (message.isAllNotesOff())
                engine.kill();
        }
        upTo(frames);
        runEffect(buffer, unit, track.kitMfx);
    }
    void getStateInformation(juce::MemoryBlock& data) override {
        juce::ValueTree tree("RMC7KIT");
        tree.appendChild(project->kitToValueTree(0), nullptr);
        mfxTree(tree, track.kitMfx);
        write(tree, data);
    }
    void setStateInformation(const void* data, int size) override {
        const auto tree = juce::ValueTree::readFromData(data, size_t(size));
        if (!tree.hasType("RMC7KIT"))
            return;
        project->kitFromValueTree(0, tree.getChild(0));
        mfxLoad(tree, track.kitMfx);
        readNames();
    }
    std::shared_ptr<Project> project;
    Track& track;
    DrumEngine engine;
    MfxUnit unit;
    std::array<std::atomic<int>, kDrumInsts> chosen{};
};

class EffectUnit : public Unit {
public:
    explicit EffectUnit(int kind) : Unit(true) {
        Mfx::setType(slot, kind);
        effectParameters(slot, false);
    }
    void prepareToPlay(double rate, int) override { unit.prepare(rate); }
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override { runEffect(buffer, unit, slot); }
    void getStateInformation(juce::MemoryBlock& data) override {
        juce::ValueTree tree("RMC7FX");
        mfxTree(tree, slot);
        write(tree, data);
    }
    void setStateInformation(const void* data, int size) override {
        const auto tree = juce::ValueTree::readFromData(data, size_t(size));
        const auto mfx = tree.getChildWithName("MFX");
        if (tree.hasType("RMC7FX") && int(mfx["type"]) == slot.type.load())
            mfxLoad(tree, slot);
    }
    MfxSlot slot;
    MfxUnit unit;
};

class ScatterUnit : public Unit {
public:
    ScatterUnit() : Unit(true) {
        static const char* const names[] = {"STUTTER", "REPEAT", "REVERSE", "GATE", "TAPE STOP",
                                            "HALF SPEED", "ROLL", "BREAK", "GLITCH", "CHAOS"};
        static const char* const offOn[] = {"OFF", "ON"};
        static const ParamDef definitions[] = {{"on", "Partial Switch", "", 0, 1, 1, Fmt::Choice, offOn},
                                               {"type", "Type", "", 0, kNumScatterTypes - 1, 0, Fmt::Choice, names},
                                               {"depth", "Depth", "", 1, 10, 5, Fmt::Number}};
        for (int i = 0; i < 3; ++i) {
            values[size_t(i)] = definitions[i].def;
            add(definitions[i].id, &definitions[i], [this, i] { return values[size_t(i)].load(); },
                [this, i](int value) { values[size_t(i)] = value; });
        }
    }
    void prepareToPlay(double rate, int) override { scatter.prepare(rate); }
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) override {
        const auto now = clock();
        scatter.process(buffer.getWritePointer(0), buffer.getWritePointer(1), buffer.getNumSamples(), now.quarters,
                        getSampleRate() * 60. / now.tempo, values[1], values[2], values[0] != 0);
    }
    void getStateInformation(juce::MemoryBlock& data) override {
        juce::ValueTree tree("RMC7SCATTER");
        for (int i = 0; i < 3; ++i)
            tree.setProperty("v" + juce::String(i), values[size_t(i)].load(), nullptr);
        write(tree, data);
    }
    void setStateInformation(const void* data, int size) override {
        const auto tree = juce::ValueTree::readFromData(data, size_t(size));
        if (!tree.hasType("RMC7SCATTER"))
            return;
        values[0] = juce::jlimit(0, 1, int(tree["v0"]));
        values[1] = juce::jlimit(0, kNumScatterTypes - 1, int(tree["v1"]));
        values[2] = juce::jlimit(1, 10, int(tree["v2"]));
    }
    std::array<std::atomic<int>, 3> values;
    Scatter scatter;
};

void effectPages(Book& book, const MfxSlot& slot, bool choose, const juce::String& title) {
    const auto& info = Mfx::info(slot.type.load());
    juce::StringArray knobs;
    if (choose)
        knobs.add("mfx.type|EFFET");
    for (int i = 0; i < info.numParams; ++i)
        knobs.add("mfx." + juce::String(i) + "|" + french(info.params[i].name));
    // Filters 1-3, isolator, distortions, delays and loopers, modulations, wah, dynamics, equalizer, pitch.
    const int type = slot.type.load();
    const auto picture = type <= 3 || type == 23    ? LABS_PICTURE_FILTER
                         : type == 4 || type == 28  ? LABS_PICTURE_EQ
                         : type <= 12               ? LABS_PICTURE_DRIVE
                         : type <= 17               ? LABS_PICTURE_DELAY
                         : type <= 25               ? LABS_PICTURE_LFO
                         : type <= 27               ? LABS_PICTURE_ENVELOPE
                                                    : LABS_PICTURE_WAVE;
    book.pages(title, picture, knobs);
    for (int i = 0; i < kMfxParams; ++i)
        book.hide("mfx." + juce::String(i));
}

struct Synth : Owned<ToneUnit> {
    int sounds() override { return numTonePresets(); }
    Sound sound(int index) override { return {fr(tonePresetName(index)), fr(tonePresetCategory(index))}; }
    void load(int index) override { applyTonePreset(real.track.tone, index); }
    int layout() override {
        unsigned hash = 7;
        const auto& tone = real.track.tone;
        for (int p = 0; p < kNumPartials; ++p) {
            hash = hash * 31u + unsigned(tone.getP(p, PartialP::OscType));
            hash = hash * 31u + unsigned(tone.getP(p, PartialP::FltModel));
        }
        return int(hash * 64u + unsigned(tone.mfx.type.load()));
    }
    void write(Book& book) override {
        const auto& tone = real.track.tone;
        const auto t = [](int index) { return "t." + juce::String(toneDefs[index].id) + "|" + french(toneDefs[index].name); };
        book.section("SON");
        {
            using namespace ToneP;
            book.page("JOUER", LABS_PICTURE_MACRO,
                      {t(CutoffOfs), t(ResoOfs), t(AttackOfs), t(DecayOfs), t(SustainOfs), t(ReleaseOfs), t(DriveOfs), t(ToneOfs)});
            book.page("LFO ET ENVELOPPE", LABS_PICTURE_LFO,
                      {t(LfoRateOfs), t(LfoPitchOfs), t(LfoFilterOfs), t(LfoAmpOfs), t(FenvDepthOfs), t(AnalogFeel), t(Level), t(Pan)});
            book.page("UNISSON ET GLISSE", LABS_PICTURE_WAVE,
                      {t(UnisonSw), t(UnisonSize), t(UnisonDetune), t(UnisonSpread), t(MonoPoly), t(PortaSw), t(PortaTime), t(BendRange)});
            book.page("ACCORD ET LIENS", LABS_PICTURE_WAVE,
                      {t(Octave), t(Coarse), t(Fine), juce::String(), t(Struct12), t(Struct34), t(Xmod12), t(Xmod34)});
            book.page("ANNEAUX", LABS_PICTURE_WAVE, {t(Ring12), t(Ring34)});
        }
        for (int number = 0; number < kNumPartials; ++number) {
            using namespace PartialP;
            const auto prefix = "p" + juce::String(number + 1) + ".";
            const auto p = [&](int index) {
                return prefix + partialDefs[index].id + "|" + french(partialDefs[index].name);
            };
            const auto title = "PARTIEL " + juce::String(number + 1);
            book.section(title);
            const int source = tone.getP(number, OscType);
            juce::StringArray knobs{p(Switch), p(OscType)};
            switch (source) {
            case Choices::OscSuperSaw: knobs.addArray({p(SsawDetune)}); break;
            case Choices::OscNoise: knobs.addArray({p(NoiseColor)}); break;
            case Choices::OscFM: knobs.addArray({p(FmRatio), p(FmIndex), p(FmFeedback), p(FmEnvDepth), p(FmDecay), p(FmFine)}); break;
            case Choices::OscWT: knobs.addArray({p(WtTable), p(WtPos), p(WtLfo), p(WtEnv)}); break;
            case Choices::OscPluck: knobs.addArray({p(PlkExcite), p(PlkBright), p(PlkDecay), p(PlkStiff)}); break;
            case Choices::OscMetal: knobs.addArray({p(MetModel), p(MetDecay), p(MetBright), p(MetInharm)}); break;
            case Choices::OscPCM: knobs.addArray({p(PcmRoot), p(PcmLoop), p(PcmStart)}); break;
            default: knobs.addArray({p(VaWave), p(PulseWidth), p(PwmDepth)}); break;
            }
            book.page(title + " : SOURCE", LABS_PICTURE_WAVE, knobs);
            book.page("ACCORD ET NIVEAU " + juce::String(number + 1), LABS_PICTURE_WAVE,
                      {p(Coarse), p(Fine), p(OscGain), p(DriveType), p(Drive), p(AmpLevel), p(AmpPan), p(AmpVelSens)});
            book.page("FILTRE " + juce::String(number + 1), LABS_PICTURE_FILTER,
                      {p(FltModel), tone.getP(number, FltModel) ? p(VcfType) : p(TvfType), p(FltSlope), p(Cutoff), p(Reso),
                       p(FenvDepth), p(Keyfollow), p(HpfCutoff)});
            book.page("ENV VOLUME " + juce::String(number + 1), LABS_PICTURE_ENVELOPE,
                      {p(AenvT1), p(AenvT2), p(AenvL3), p(AenvT4), p(AenvL1), p(AenvL2), p(AenvT3)});
            book.pages("ENV FILTRE " + juce::String(number + 1), LABS_PICTURE_ENVELOPE,
                       {p(FenvT1), p(FenvT2), p(FenvL3), p(FenvT4), p(FenvL0), p(FenvL1), p(FenvL2), p(FenvL4), p(FenvT3), p(FenvVelSens)});
            book.pages("ENV HAUTEUR " + juce::String(number + 1), LABS_PICTURE_ENVELOPE,
                       {p(PenvDepth), p(PenvT1), p(PenvT2), p(PenvT4), p(PenvL0), p(PenvL1), p(PenvL2), p(PenvL3), p(PenvL4), p(PenvT3), p(PenvVelSens)});
            for (int l = 0; l < 2; ++l) {
                const int base = L1Wave + l * kLfoStride;
                juce::StringArray lfo;
                for (int i = 0; i < 9; ++i)
                    lfo.add(p(base + i));
                book.pages("LFO " + juce::String(l + 1) + " DU PARTIEL " + juce::String(number + 1), LABS_PICTURE_LFO, lfo);
            }
            for (int s = 0; s < 2; ++s) {
                const int base = S1Len + s * kStepStride;
                juce::StringArray steps;
                for (int i = 0; i < 7; ++i)
                    steps.add(p(base + i));
                steps.add("");
                for (int i = 7; i < 23; ++i)
                    steps.add(p(base + i));
                book.pages(fr("LFO À PAS ") + juce::String(s + 1), LABS_PICTURE_LFO, steps);
            }
            book.page("EQ ET ZONE " + juce::String(number + 1), LABS_PICTURE_EQ,
                      {p(EqLow), p(EqMid), p(EqHigh), juce::String(), p(KeyLo), p(KeyHi), p(VelLo), p(VelHi)});
            book.hideStarting(prefix);
        }
        book.section("COMMANDES");
        juce::StringArray matrix;
        for (int i = ToneP::Mx1Src; i <= ToneP::Mx4Sens; ++i) {
            matrix.add(t(i));
            if ((i - ToneP::Mx1Src) % 6 == 2 || (i - ToneP::Mx1Src) % 6 == 5)
                matrix.add("");
        }
        book.pages("LIAISONS", LABS_PICTURE_MACRO, matrix);
        book.section("EFFET");
        effectPages(book, tone.mfx, true, "EFFET DU SON");
        book.rest();
    }
};

struct Kit : Owned<DrumUnit> {
    int sounds() override { return numKitPresets(); }
    Sound sound(int index) override { return {fr(kitPresetName(index)), "KITS"}; }
    void load(int index) override { real.load(index); }
    int layout() override { return real.track.kitMfx.type.load(); }
    void write(Book& book) override {
        using namespace DrumP;
        for (int pad = 0; pad < kDrumInsts; ++pad) {
            const auto prefix = "i" + juce::String(pad + 1) + ".";
            const auto title = "PAD " + juce::String(pad + 1);
            const auto d = [&](int index) { return prefix + drumDefs[index].id + "|" + french(drumDefs[index].name); };
            book.section(title);
            book.page(title, LABS_PICTURE_WAVE,
                      {prefix + "son|SON", d(Coarse), d(AenvD), d(Drive), d(Tone), d(Variation), d(Level), d(Pan)});
            book.page(title + " : FILTRE", LABS_PICTURE_FILTER,
                      {d(FltType), d(Cutoff), d(Reso), d(FltSlope), d(FenvDepth), d(FenvA), d(FenvD), d(Fine)});
            book.page(title + " : ENVELOPPES", LABS_PICTURE_ENVELOPE,
                      {d(AenvA), d(AenvS), d(AenvR), d(EnvMode), d(PenvDepth), d(PenvA), d(PenvD), d(VelSens)});
            for (int layer = 0; layer < kNumLayers; ++layer) {
                juce::StringArray knobs;
                for (int i : {int(LayerP::Switch), int(LayerP::Level), int(LayerP::Coarse), int(LayerP::Start), int(LayerP::End),
                              int(LayerP::Reverse), int(LayerP::Pan), int(LayerP::Gain), int(LayerP::Fine), int(LayerP::VelLo),
                              int(LayerP::VelHi), int(LayerP::VelFade)})
                    knobs.add(prefix + "c" + juce::String(layer + 1) + "." + layerDefs[i].id + "|" + french(layerDefs[i].name));
                if (!layer) { // the other two layers are empty in the kits
                    knobs.add(d(MuteGrp));
                    knobs.add(d(VoiceMode));
                }
                book.pages(title + " : COUCHE " + juce::String(layer + 1), LABS_PICTURE_WAVE, knobs);
            }
        }
        book.section("EFFET");
        effectPages(book, real.track.kitMfx, true, "EFFET DU KIT");
        book.rest();
    }
};

struct Effect : Machine {
    explicit Effect(int product) : title(fr(products[size_t(product)].name)), real(product - 2) {}
    juce::AudioProcessor& processor() override { return real; }
    void write(Book& book) override {
        book.section(title);
        effectPages(book, real.slot, false, title);
        book.rest();
    }
    const juce::String title;
    EffectUnit real;
};
struct Scattering : Owned<ScatterUnit> {
    void write(Book& book) override {
        book.section("SCATTER");
        book.page("SCATTER", LABS_PICTURE_DELAY, {"type|TYPE", "depth|PROFONDEUR", "on|ACTIF"});
        book.rest();
    }
};
} // namespace
std::unique_ptr<Machine> makeMachine(int product) {
    if (product == 0)
        return std::make_unique<Synth>();
    if (product == 1)
        return std::make_unique<Kit>();
    if (product == 2)
        return std::make_unique<Scattering>();
    return std::make_unique<Effect>(product);
}
} // namespace cart

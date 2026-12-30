// SPDX-License-Identifier: AGPL-3.0-or-later
// MODULAR, whole: its two typed oscillators, ZCR, and its rack of ten bricks.
// BBD Lab is a sibling of MODULAR and uses the same file.
#include "brick_names.hpp"
#include "PluginProcessor.h"
#include "ModuleFieldCatalog.h"
#include "FactoryBank.h"

namespace cart {
#ifdef LABS_BBD
const std::vector<LabsProduct> products = {{"bbd", "BBD LAB", "Synthé", "ligne à étages", LABS_INSTRUMENT}};
#else
const std::vector<LabsProduct> products = {{"modular", "MODULAR", "Synthé", "basses, textures", LABS_INSTRUMENT}};
#endif
namespace {
struct Modular : Owned<ModularProcessor> {
    static constexpr int Slots = int(anks::rackSlotCount);
    int soundNumber = 0;

    void put(const juce::String& id, float value) {
        if (auto* parameter = real.state.getParameter(id))
            parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
    }
    float read(const juce::String& id) const {
        const auto* value = real.state.getRawParameterValue(id);
        return value ? value->load() : 0.f;
    }
    // The notes come from LABS ONE.
    void quiet() {
        put("line_play", 0.f);
        put("seq_on", 0.f);
        put("synth_mute", 0.f);
        put("rack_on", 1.f);
    }
    void emptyRack() {
        for (int slot = 0; slot < Slots; ++slot)
            if (real.moduleType(slot))
                real.setModuleType(slot, 0);
    }
    void started() override {
#ifdef LABS_BBD
        real.loadFactoryPreset(0);
        emptyRack();
        std::array<int, anks::rackSlotCount> chain{};
        for (int slot = 0; slot < Slots; ++slot)
            chain[size_t(slot)] = slot;
        real.setRackChain(chain);
        real.setModuleType(0, 32);
        real.setModuleType(1, 33);
        real.setModuleType(2, 34);
        for (const char* slot : {"m1_", "m2_", "m3_"}) {
            put(juce::String(slot) + "mix", 1.f);
            put(juce::String(slot) + "level", 0.f);
            put(juce::String(slot) + "on", 1.f);
        }
#else
        real.loadFactoryPreset(0);
#endif
        quiet();
    }
#ifdef LABS_BBD
    // The recipes of the laboratory, played by the engine right after the exciter.
    static constexpr const char* recipes[] = {"Pincée", "Basse", "Métal", "Onde", "Drone", "Brume", "FM"};
    int sounds() override { return 0; }
#else
    static int atelier() { return int(anks::factory::bank().size()); }
    int sounds() override { return atelier() + int(mcr7::zcrPresetCount); }
    Sound sound(int index) override {
        if (index < atelier()) {
            const auto& patch = anks::factory::bank()[size_t(index)];
            return {juce::String::fromUTF8(patch.name.c_str()), "Atelier " + juce::String::fromUTF8(patch.family.c_str())};
        }
        return {juce::String::fromUTF8(mcr7::zcrName(index - atelier())),
                "ZCR " + juce::String::fromUTF8(mcr7::zcrCategory(index - atelier()))};
    }
    void load(int index) override {
        if (index < atelier())
            real.loadFactoryPreset(index);
        else {
            real.loadFactoryPreset(0);
            emptyRack();
            real.chooseZcrSource();
            put("zcr_preset", float(index - atelier()));
        }
        quiet();
        ++soundNumber;
    }
#endif
    void restore(const void* data, int size) override {
        Owned::restore(data, size);
        quiet();
        ++soundNumber;
    }

    // The bricks in the order of the sound, without the empty places.
    std::vector<int> placed() const {
        std::vector<int> result;
        for (const int slot : real.rackChain())
            if (real.moduleType(slot) > 0)
                result.push_back(slot);
        return result;
    }
    int layout() override {
        unsigned value = unsigned(soundNumber) * 7u + unsigned(read("oa_type")) * 31u + unsigned(read("ob_type")) * 997u +
                         unsigned(read("zcr_source")) * 5003u + unsigned(read("source_mode") + 1.f) * 10007u;
        for (const int slot : placed()) {
            const auto p = "m" + juce::String(slot + 1) + "_";
            value = value * 131u + unsigned(slot * 64 + real.moduleType(slot)) + unsigned(read(p + "filter_mode") > 3.5f) * 7919u;
        }
        return int(value & 0x7fffffffu);
    }
    int bricks() override { return int(std::size(brickNames)); }
    Sound brick(int index) override { return {fr(brickNames[index].name), fr(brickNames[index].family)}; }
    bool place(int section, int brick) override {
        auto order = placed();
        if (section < 1 || brick >= bricks())
            return false;
        if (section <= int(order.size())) {
            const int slot = order[size_t(section) - 1];
            real.setModuleType(slot, brick < 0 ? 0 : brickNames[brick].type);
            ++soundNumber;
            return true;
        }
        if (brick < 0)
            return false;
        for (int slot = 0; slot < Slots; ++slot)
            if (real.moduleType(slot) == 0) {
                real.setModuleType(slot, brickNames[brick].type);
                put("m" + juce::String(slot + 1) + "_on", 1.f);
                order.push_back(slot);
                writeOrder(order);
                return true;
            }
        return false;
    }
    void writeOrder(const std::vector<int>& order) {
        std::array<int, anks::rackSlotCount> chain{};
        size_t at = 0;
        for (const int slot : order)
            chain[at++] = slot;
        for (int slot = 0; slot < Slots; ++slot)
            if (std::find(order.begin(), order.end(), slot) == order.end())
                chain[at++] = slot;
        real.setRackChain(chain);
        ++soundNumber;
    }
    bool move(int section, int way) override {
        auto order = placed();
        const int from = section - 1, to = from + way;
        if (from < 0 || to < 0 || from >= int(order.size()) || to >= int(order.size()))
            return false;
        std::swap(order[size_t(from)], order[size_t(to)]);
        writeOrder(order);
        return true;
    }

    juce::String words(const juce::String& id, float value) override {
        auto* parameter = real.state.getParameter(id);
        if (!parameter)
            return {};
        const int choice = juce::roundToInt(parameter->convertFrom0to1(value));
        if (id == "oa_type" || id == "ob_type")
            return fr(anks::oscTypes[size_t(juce::jlimit(0, int(anks::oscTypeCount) - 1, choice))].name);
        if (id == "zcr_preset")
            return juce::String::fromUTF8(mcr7::zcrName(juce::jlimit(0, int(mcr7::zcrPresetCount) - 1, choice)));
        if (id == "source_mode")
            return choice < 0 ? "Ancien" : choice == 0 ? "Wave" : "Oscill.";
        const auto pick = [&](std::initializer_list<const char*> names) {
            return list(names)[juce::jlimit(0, int(names.size()) - 1, choice)];
        };
        if (id.endsWith("_start") && id.startsWithChar('o'))
            return pick({"Fixe", "Libre", "Hasard"});
        if (id == "sub_shape")
            return pick({"Sinus", "Carré", "Impulsion"});
        if (id == "sub_octave")
            return pick({"-1", "-2"});
        if (id == "pm_source")
            return pick({"Enveloppe", "Osc B"});
        if (id == "pm_dest")
            return pick({"Hauteur A", "Forme A", "Largeur A"});
        if (id.startsWithChar('m') && id.containsChar('_'))
            if (const auto known = brickWords(id.fromFirstOccurrenceOf("_", false, false), choice); known.isNotEmpty())
                return known;
        if (id == "zcr_source" || id == "life_on" || id == "osc_sync" || id == "b_lfo" || id.endsWith("_track"))
            return choice ? "Oui" : "Non";
        return {};
    }
    void oscillator(Book& book, int slot) {
        const juce::String p = slot ? "ob_" : "oa_", letter = slot ? "B" : "A";
        const auto type = anks::OscType(juce::jlimit(0, int(anks::oscTypeCount) - 1, int(read(p + "type"))));
        book.page("OSC " + letter, LABS_PICTURE_WAVE,
                  {p + "type|TYPE", p + "octave|OCTAVE", slot ? juce::String("ob_tune|ACCORD") : juce::String("osc_tune|ACCORD"),
                   p + "fine|FINESSE", p + "level|NIVEAU", p + "width|LARGEUR", p + "start|" + fr("DÉPART"), p + "track|CLAVIER"});
        juce::StringArray knobs;
        if (int(type) > 0)
            if (const auto* table = anks::oscKnobs(type))
                for (int knob = 0; knob < int(table->size()); ++knob)
                    knobs.add(ModularProcessor::oscKnobId(slot, type, knob) + "|" + Book::shorten(fr((*table)[size_t(knob)].label)));
        book.pages("OSC " + letter + fr(" · ") + fr(anks::oscTypes[size_t(type)].name), LABS_PICTURE_WAVE, knobs);
    }
    juce::String macroLabel(int index) const {
        const auto info = real.macroInfo(index);
        if (info.settings.module >= 0 || info.settings.module == anks::performance::engineTarget)
            for (const auto& target : real.macroTargets(info.settings.module))
                if (target.first == info.settings.field)
                    return brickLabel({}, target.second).substring(0, 20);
        return "MACRO " + juce::String(index + 1);
    }
#ifdef LABS_BBD
    // BBD Lab left MODULAR before this list existed.
    std::vector<std::pair<juce::String, juce::String>> details(int slot) const {
        const int type = real.moduleType(slot);
        std::vector<std::pair<juce::String, juce::String>> fields;
        for (const auto& field : anks::rackFields)
            if (modular_control::detailField(field, type, false) ||
                (type == anks::Module::Filter && modular_control::detailField(field, type, true)))
                fields.emplace_back(field.id, field.label);
        for (const auto& field : anks::lightFields)
            if (field.group == type)
                fields.emplace_back(field.id, field.label);
        for (const auto& field : anks::lifeFields)
            if (field.group == type)
                fields.emplace_back(field.id, field.label);
        return fields;
    }
#else
    auto details(int slot) const { return real.moduleDetailFields(slot); }
#endif
    void write(Book& book) override {
#ifdef LABS_BBD
        book.section("BBD LAB");
#else
        book.section("MODULAR");
#endif
        juce::StringArray macros;
        for (int index = 0; index < 8; ++index)
            macros.add("macro" + juce::String(index + 1) + "|" + macroLabel(index));
        book.page("MACROS", LABS_PICTURE_MACRO, macros);
        book.page("SOURCE", LABS_PICTURE_WAVE,
                  {"source_mode|SOURCE", "zcr_source|ZCR", "zcr_preset|SON ZCR", "noise_level|BRUIT", "noise_color|COULEUR",
                   "sub_level|SUB", "sub_octave|SUB OCTAVE", "sub_shape|SUB FORME"});
        const bool zcr = read("zcr_source") > .5f;
        if (!zcr) {
            oscillator(book, 0);
            oscillator(book, 1);
            book.page("MÉLANGE A / B", LABS_PICTURE_WAVE,
                      {"osc_sync|SYNCHRO", "sync_amount|DOSAGE", "fm_amount|FM B > A", "ring_level|ANNEAU", "osc_thick|ÉPAISSEUR",
                       "b_lfo|B LENT", "b_lfo_rate|B VITESSE", "osc_morph|BALAYAGE"});
            book.page("POLY MOD", LABS_PICTURE_LFO,
                      {"pm_source|SOURCE", "pm_dest|CIBLE", "pm_amount|QUANTITÉ", "", "menv_attack|ATTAQUE", "menv_decay|DÉCLIN"});
        }
        book.page("ENVELOPPE", LABS_PICTURE_ENVELOPE,
                  {"attack|ATTAQUE", "env_decay|DÉCLIN", "env_sustain|MAINTIEN", "release|RELÂCHE", "glide|GLISSE",
                   "transpose|DEMI-TONS", "polyphony|VOIX", "output|SORTIE"});
        book.page("VIE", LABS_PICTURE_LFO,
                  {"life_on|VIE", "ls_drift|DÉRIVE", "ls_speed|VITESSE", "ls_phase|DÉPART", "ls_level|NIVEAU", "ls_env|ENVELOPPE",
                   "lr_amount|VIE RACK", "lr_speed|VIT. RACK"});
        book.page("VIE DU RACK", LABS_PICTURE_LFO,
                  {"lr_character|CARACTÈRE", "lr_pitch|HAUTEUR", "lr_modules|MODULES", "lr_start|DÉPART", "lr_spread|ÉCART VOIX",
                   "mod_wheel|MOLETTE", "bend_range|PLAGE BEND", "input|ENTRÉE"});
        for (const int slot : placed()) {
            const int type = real.moduleType(slot);
            const auto* name = brickName(type);
            const auto title = name ? fr(name->name) : "Brique " + juce::String(type);
            book.section(title);
            const auto p = "m" + juce::String(slot + 1) + "_";
            juce::StringArray knobs;
            for (const auto& field : details(slot))
                if (field.first != "mix" && field.first != "level" && field.first != "dsp_v2" && field.first != "filter_mode")
                    knobs.add(p + field.first + "|" + brickLabel(field.first, field.second));
            knobs.insert(std::min(6, knobs.size()), p + fr("mix|MÉLANGE"));
            knobs.insert(std::min(7, knobs.size()), p + "level|SORTIE");
            if (type == anks::Module::Filter)
                knobs.insert(0, p + "filter_mode|MODE");
            book.pages(title, name ? name->picture : LABS_PICTURE_WAVE, knobs);
        }
        // Loops, console, second rack and sequencers stay asleep: LABS ONE has its own.
    }
};
} // namespace
std::unique_ptr<Machine> makeMachine(int) {
    return std::make_unique<Modular>();
}
} // namespace cart

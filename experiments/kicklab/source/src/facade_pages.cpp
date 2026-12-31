// SPDX-License-Identifier: AGPL-3.0-or-later
// What the two screens and the lamps of the facade show.
#include "facade.hpp"
#include <algorithm>
#include <cmath>
#include <set>

namespace lab {
using Clock = std::chrono::steady_clock;
namespace {
constexpr uint32_t Back = 0x0d0d0e, Panel1 = 0x17171a, Panel2 = 0x222226, Line = 0x3a3a3f, White = 0xf2f1ef, Muted = 0xa9a8a6,
                   Faint = 0x6f6f74, Yellow = 0xfad62c, Ice = 0xa9dcff, Grey = 0x3a3a3d, Dark = 0x2a2a2d, Red = 0xe8536b,
                   Ink = 0x111113;
uint32_t mix(uint32_t a, uint32_t b, double amount) {
    const auto part = [&](int shift) {
        const double x = a >> shift & 255, y = b >> shift & 255;
        return uint32_t(std::lround(x + (y - x) * amount)) << shift;
    };
    return part(16) | part(8) | part(0);
}
std::string percent(double value) {
    return std::to_string(int(std::lround(value * 100.))) + " %";
}
std::string decimal(double value, int digits, const char* unit = "") {
    char text[48];
    std::snprintf(text, sizeof text, "%.*f%s", digits, value, unit);
    return text;
}
std::string levelText(double level) {
    if (level <= 0.)
        return "Muet";
    const double db = 40. * std::log10(level);
    return (db > .05 ? "+" : "") + decimal(db, 1, " dB");
}
std::string panText(double pan) {
    const int place = int(std::lround(pan * 100.));
    return !place ? "Centre" : (place < 0 ? "G " : "D ") + std::to_string(std::abs(place));
}
std::string letterOf(int track) {
    return std::string(1, char('A' + track));
}
std::string cut(const std::string& text, size_t letters) {
    size_t at = 0, count = 0;
    while (at < text.size() && count < letters) {
        ++at;
        while (at < text.size() && (text[at] & 0xc0) == 0x80)
            ++at;
        ++count;
    }
    return text.substr(0, at);
}
size_t length(const std::string& text) {
    size_t count = 0;
    for (const char letter : text)
        count += (letter & 0xc0) != 0x80;
    return count;
}
// The pads are counted from the bottom, tiles are drawn from the top.
constexpr int tileOf(int pad) {
    return (3 - pad / 4) * 4 + pad % 4;
}
const char* const Prints[Pads] = {"Annuler",     "Refaire",      "Annuler",    "Refaire",    "Quantifier", "Quant. 50 %",
                                  "Décaler ‹",   "Décaler ›",    "Effacer",    "Eff. mouv.", "Copier",     "Coller",
                                  "Demi-ton −",  "Demi-ton +",   "Octave −",   "Octave +"};
const char* const ScaleNames[] = {"Chromatique", "Mineure",       "Majeure", "Mineure harm.", "Dorienne",  "Phrygienne",
                                  "Locrienne",   "Penta mineure", "Blues",   "Par tons",      "Diminuée", "Quintes"};
const char* const NoteNames[] = {"Do", "Do#", "Ré", "Mib", "Mi", "Fa", "Fa#", "Sol", "Lab", "La", "Sib", "Si"};
} // namespace

Facade::Panel Facade::list(std::vector<Row> rows, int selected) {
    Panel panel;
    panel.type = Panel::List;
    panel.rows = std::move(rows);
    panel.selected = selected;
    constexpr int Shown = 7;
    panel.first = std::clamp(selected - Shown / 2, 0, std::max(0, int(panel.rows.size()) - Shown));
    return panel;
}
Facade::Panel Facade::chainPanel() {
    Panel panel;
    panel.type = Panel::Chain;
    const auto all = stops();
    stopHere();
    for (const auto& item : all) {
        std::string below = item.kind == Stop::Section && item.device && item.name != item.device->info().name
                                ? item.device->info().name
                            : item.kind == Stop::PadPage ? "Pad " + std::to_string(chosenPad + 1)
                                                         : "";
        panel.rows.push_back({item.kind == Stop::Empty ? "+" : item.name, below});
        panel.values.push_back(item.kind == Stop::Empty ? -1. : item.picture);
        panel.colours.push_back(item.on ? 1 : 0);
    }
    panel.selected = stop;
    panel.first = std::clamp(stop - 1, 0, std::max(0, int(all.size()) - 4));
    return panel;
}
Facade::Panel Facade::picturePanel(const Stop& item, const Knobs& knobs) {
    Panel panel;
    if (item.kind == Stop::Empty) {
        panel.type = Panel::Words;
        panel.text = !used(current) ? "Piste " + letterOf(current) + " vide.\nAppuie sur l'encodeur : choisis une machine."
                                    : "Place libre.\nAppuie sur l'encodeur : choisis un effet.";
        return panel;
    }
    if ((item.kind == Stop::PadPage && (page == 0 || page >= 4)) || (item.kind == Stop::Sample && (page == 0 || page >= 4))) {
        panel.type = Panel::Wave;
        const int pad = item.kind == Stop::Sample ? 0 : chosenPad;
        const auto& wave = shown->waveforms[size_t(pad)];
        for (const float x : wave)
            panel.values.push_back(x);
        const auto& edit = shown->edits[size_t(pad)];
        panel.from = edit.start;
        panel.to = edit.end;
        if (wave.empty()) {
            panel.type = Panel::Words;
            panel.text = item.kind == Stop::Sample ? "Pas encore de son.\nBROWSER en charge un." : "Pad vide.\nBROWSER charge un sample.";
        }
        return panel;
    }
    if (item.kind == Stop::Kit) {
        panel.type = Panel::Tiles;
        panel.rows.resize(Pads);
        panel.colours.resize(Pads);
        for (int pad = 0; pad < Pads; ++pad) {
            panel.rows[size_t(tileOf(pad))] = {padName(pad), ""};
            panel.colours[size_t(tileOf(pad))] = shown->paths[size_t(pad)].empty() ? Dark : colour();
        }
        panel.selected = tileOf(chosenPad);
        return panel;
    }
    panel.type = Panel::Picture;
    static constexpr std::array<Picture, 6> kick = {Picture::Wave, Picture::Envelope, Picture::Filter,
                                                    Picture::Lfo,  Picture::Macro,    Picture::Macro};
    if (item.kind == Stop::PadPage || item.kind == Stop::Sample)
        panel.picture = int(kick[size_t(std::clamp(page, 0, 5))]);
    else if (item.kind == Stop::Section)
        panel.picture = int(item.device->pages()[size_t(item.pages[size_t(std::min(page, item.pageCount - 1))])].picture);
    else
        panel.picture = item.picture;
    for (const auto& knob : knobs) {
        panel.values.push_back(knob ? knob.ratio : 0.);
        panel.rows.push_back({knob.label, knob.value});
    }
    return panel;
}
// Eight lines around the written one.
Facade::Panel Facade::noteGrid() {
    Panel panel;
    panel.type = Panel::Grid;
    panel.columns = sequence().meter().stepsPerBar();
    const int first = shown->viewBar * Steps;
    const int length = sequence().playedSteps();
    panel.to = length;
    if (shown->playing && shown->playBar == shown->viewBar)
        panel.playing = shown->step;
    if (!melodic() || (isKit(current) && !isKick(current))) {
        const int top = chosenPad < 8 ? 0 : 8;
        for (int pad = top; pad < top + 8; ++pad) {
            panel.rows.push_back({padName(pad), ""});
            auto& row = panel.cells.emplace_back();
            for (int step = 0; step < panel.columns; ++step) {
                int cell = 0;
                if (!melodic()) {
                    if (sequence().drum[size_t(pad)][first + step]) {
                        const auto event = sequence().drumEvents[size_t(pad)][first + step];
                        cell = event.condition || event.probability < 100 ? 2 : 1;
                    }
                } else if (const auto* event = sequence().editMelody().melodyEvent(first + step, 36 + pad))
                    cell = event->condition || event->probability < 100 ? 2 : 1;
                row.push_back(first + step >= length ? -1 : cell);
            }
        }
        panel.selected = chosenPad - top;
        return panel;
    }
    // The notes that are written, then those of the pattern, then the scale around them.
    std::set<int> notes(here().notes.begin(), here().notes.end());
    for (int step = 0; step < sequence().bars * Steps; ++step)
        sequence().editMelody().forMelodyNotes(step, [&](int note, const StepEvent&) {
            if (notes.size() < 8)
                notes.insert(note);
        });
    for (int away = 1; notes.size() < 8 && away < 60; ++away)
        for (const int note : {here().notes.empty() ? 48 + away : here().notes.front() + away,
                               here().notes.empty() ? 48 - away : here().notes.front() - away})
            if (notes.size() < 8 && note >= 0 && note <= 127)
                notes.insert(note);
    int line = 0;
    for (auto it = notes.rbegin(); it != notes.rend(); ++it, ++line) {
        const int note = *it;
        panel.rows.push_back({noteName(note), ""});
        const bool written = std::find(here().notes.begin(), here().notes.end(), note) != here().notes.end();
        if (written && (panel.selected < 0 || note == here().notes.front()))
            panel.selected = line;
        auto& row = panel.cells.emplace_back();
        for (int step = 0; step < panel.columns; ++step) {
            const auto* event = sequence().editMelody().melodyEvent(first + step, note);
            row.push_back(first + step >= length ? -1 : !event ? 0 : event->condition || event->probability < 100 ? 2 : 1);
        }
    }
    return panel;
}

// Pages -----------------------------------------------------------------------------------------------------
Facade::Screens Facade::compose() {
    Screens screens;
    switch (mode) {
    case View::Machine: screens = machine(); break;
    case View::Channel: screens = channel(); break;
    case View::Mixer: screens = mixer(); break;
    case View::Step: screens = steps(); break;
    case View::Pads: screens = padsPage(); break;
    case View::Bounce: screens = bouncePage(); break;
    case View::Sampling: screens = sampling(); break;
    case View::Grid: screens = gridPage(); break;
    case View::Repeat: screens = repeatPage(); break;
    case View::Mute: screens = mutePage(); break;
    case View::Select: screens = selectPage(); break;
    case View::Duplicate: screens = duplicatePage(); break;
    case View::Length: screens = lengthPage(); break;
    case View::Keys: screens = keyboard(); break;
    case View::Chords: screens = chords(); break;
    case View::Browser: screens = browser(); break;
    case View::Arranger: screens = arranger(); break;
    case View::Scene: screens = scene(); break;
    case View::Pattern: screens = pattern(); break;
    case View::Events: screens = events(); break;
    case View::Variation: screens = variations(); break;
    case View::Macro: screens = macros(); break;
    case View::File: screens = filePage(); break;
    case View::Settings: screens = settingsPage(); break;
    default: screens = plug(); break;
    }
    if (!screens.colour || screens.colour == 0xffffff)
        screens.colour = colour();
    if (screens.left.empty()) {
        if (depth == MasterLevel)
            screens.left = "MASTER";
        else {
            screens.left = letterOf(current) + "  " + (used(current) ? tracks[size_t(current)].name : "vide");
            if (isKick(current) && used(current) && depth == PadLevel)
                screens.left += " · " + std::to_string(chosenPad + 1) + " " + padName(chosenPad);
        }
    }
    if (screens.leftInfo.empty()) {
        const int pattern = used(current) ? patternHere() : NoPattern;
        screens.leftInfo = decimal(shown->playbackTempo(), 1) + "  ·  " +
                           (timeline.songMode ? "Section " + std::to_string(timeline.section + 1) : "Scène " + std::to_string(timeline.scene + 1)) +
                           (pattern < 0 ? "" : "  ·  P" + std::to_string(pattern + 1));
    }
    screens.exit = exitHint();
    if (holder != Button::Count) { // Button 1 of every held page
        screens.soft[0] = pinned ? "FERMER" : "GARDER OUVERT";
        screens.off &= ~1u;
        screens.lit = (screens.lit & ~1u) | (pinned ? 1u : 0u);
    }
    if (screens.help.empty())
        screens.help = " ";
    return screens;
}
const Facade::Screens& Facade::look() {
    const auto now = Clock::now();
    if (!kept || now - keptAt > std::chrono::milliseconds(15)) {
        kept = std::make_unique<Screens>(compose());
        keptAt = now;
    }
    return *kept;
}
Facade::Screens Facade::plug() {
    Screens s;
    const bool pad = isKick(current) && used(current);
    if (frozen() && depth == TrackLevel) {
        const int audio = audioTrack();
        s.soft = {"MASTER", "PISTE", "", "", "", "", "", ""};
        s.lit = 2u;
        s.panels[0].type = Panel::Words;
        s.panels[0].text = "La construction dort.\n" + (tracks[size_t(current)].source.name.empty() ? tracks[size_t(current)].name : tracks[size_t(current)].source.name) +
                           " et ses effets ne calculent plus." + (audio >= 0 ? " Son audio joue sur la lettre " + letterOf(audio) + "." : "");
        s.panels[1].type = Panel::Words;
        s.panels[1].text = "Pour la rouvrir\nPAD MODE, puis SHIFT + bouton 6, puis REPRENDRE.";
        s.right = "FIGÉE";
        s.help = "La piste est figée : elle ne prend plus de processeur.";
        return s;
    }
    const auto item = stopHere();
    s.knobs = plugKnobs(item);
    if (shift && depth != MasterLevel) {
        const bool module = (item.kind == Stop::Section && (item.slot >= 0 || (item.section > 0 && item.device->bricks()))) || item.kind == Stop::Insert;
        s.soft = {"", "", "INSÉRER", "", module ? "‹ DÉPLACER" : "", module ? "DÉPLACER ›" : "",
                  module ? (item.on ? "COUPER" : "REMETTRE") : "", module ? "RETIRER" : ""};
    } else {
        const auto all = stops();
        const auto label = [](const Stop& one) { return cut(one.kind == Stop::Empty ? "VIDE" : one.name, 12); };
        s.soft = {"MASTER",
                  "PISTE",
                  pad ? "PAD" : "",
                  "",
                  stop > 0 ? "‹ " + label(all[size_t(stop) - 1]) : "",
                  stop + 1 < int(all.size()) ? label(all[size_t(stop) + 1]) + " ›" : "",
                  "",
                  ""};
        s.lit = 1u << depth;
    }
    s.panels[0] = chainPanel();
    s.panels[1] = picturePanel(item, s.knobs);
    s.right = stopName(item);
    if (item.kind == Stop::Audio) {
        const auto& loop = tracks[size_t(current)].loop;
        s.panels[1].type = Panel::Words;
        s.panels[1].text = std::to_string(loop.bars) + (loop.bars > 1 ? " mesures d'audio.\n" : " mesure d'audio.\n") +
                           (loop.source < 0 ? "Une boucle enregistrée, qui suit le tempo."
                            : loop.live     ? "La construction de " + letterOf(loop.source) + " joue à sa place en ce moment."
                                            : "Le bounce de la piste " + letterOf(loop.source) + ". PAD MODE, puis SHIFT + bouton 6 : REPRENDRE.");
    }
    if (item.kind == Stop::Section) {
        const auto& one = item.device->pages()[size_t(item.pages[size_t(std::min(page, item.pageCount - 1))])];
        if (one.name != item.name)
            s.right = one.name;
    } else if (item.kind == Stop::PadPage || item.kind == Stop::Sample) {
        static const char* const names[] = {"SON", "ENVELOPPE", "FILTRE", "LFO", "COUCHES", "LECTURE"};
        s.right = names[std::clamp(page, 0, 5)];
    } else if (item.kind == Stop::Kit)
        s.right = page < 2 ? "NIVEAUX DES PADS" : "HAUTEURS DES PADS";
    if (s.rightInfo.empty() && item.pageCount > 1)
        s.rightInfo = std::to_string(page + 1) + " / " + std::to_string(item.pageCount);
    if (!item.on)
        s.rightInfo = "coupé  " + s.rightInfo;
    if (heldStep >= 0)
        s.rightInfo = "pas " + std::to_string(heldStep % Steps + 1);
    s.help = item.kind == Stop::Empty
                 ? "Place libre. Appuie sur l'encodeur, ou SHIFT + BROWSER, pour y mettre " + std::string(used(current) ? "un effet." : "une machine.")
                 : "Encodeur gauche et droite : le module suivant. PAGE : la page suivante de ce module. Appuie sur l'encodeur : ses sons, ou un autre effet.";
    return s;
}
Facade::Screens Facade::machine() {
    Screens s;
    const auto item = stopHere();
    const bool instrument = depth == TrackLevel && item.slot < 0;
    const auto rows = machineRows();
    listAt = std::clamp(listAt, 0, std::max(0, int(rows.size()) - 1));
    s.panels[1] = list(rows, listAt);
    if (instrument) {
        s.soft = {"", "", "", "", "‹", "›", "ANNULER", "CHARGER"};
        typeButtons(s);
        s.panels[0].type = Panel::Words;
        const auto all = machineList();
        if (listAt < int(all.size()))
            s.panels[0].text = all[size_t(listAt)]->name + "\n" + all[size_t(listAt)]->text;
        s.right = "INSTRUMENTS";
        s.knobs[7] = choice("INSTRUMENT", std::to_string(listAt + 1), listAt / double(std::max<size_t>(1, rows.size())),
                            [this](int way) { tryMachine(way); });
        s.rightInfo = std::to_string(rows.size());
        s.help = "Tourne l'encodeur, puis CHARGER : la machine va au début de la piste " + letterOf(current) + ".";
    } else {
        std::vector<Row> shelves;
        for (const auto& family : effectFamilies())
            shelves.push_back({family, ""});
        const int count = std::max(1, int(shelves.size()));
        shelfAt = (shelfAt % count + count) % count;
        s.soft = {"", "", "", "", "‹", "›", "ANNULER", "CHARGER"};
        typeButtons(s);
        s.knobs[0] = choice("GENRE", shelves.empty() ? "" : cut(shelves[size_t(shelfAt)].left, 14), shelfAt / double(count),
                            [this](int way) { turnPage(way); });
        s.knobs[7] = choice("EFFET", std::to_string(listAt + 1), listAt / double(std::max<size_t>(1, rows.size())),
                            [this](int way) { tryMachine(way); });
        s.right = shelves.empty() ? "EFFETS" : shelves[size_t(shelfAt)].left;
        s.rightInfo = std::to_string(listAt + 1) + " / " + std::to_string(rows.size());
        s.panels[0] = list(shelves, shelfAt);
        s.help = "À gauche le genre, à droite l'effet. Tu tournes, tu entends, tu charges. Quitter sans CHARGER remet ce qu'il y avait.";
    }
    return s;
}
// CHANNEL: the properties of the master, of a letter or of a pad, one set at a time.
std::vector<Facade::PropertySet> Facade::propertySets() {
    if (depth == MasterLevel)
        return {{"OUTPUT", {"AUDIO"}}, {"GROOVE", {"SWING"}}};
    if (!used(current))
        return {{"OUTPUT", {"AUDIO"}}};
    if (depth != PadLevel || !isKick(current))
        return {{"OUTPUT", {"AUDIO"}}, {"GROOVE", {"SWING"}}, {"MACRO", {"MACROS"}}};
    PropertySet output{"OUTPUT", {"AUDIO", "DÉPARTS"}};
    for (int bus = 0; bus < SendBuses; ++bus)
        output.pages.push_back("RETOUR " + std::to_string(bus + 1));
    return {output};
}
Facade::PropertySet Facade::propertyHere() {
    const auto all = propertySets();
    property = std::clamp(property, 0, int(all.size()) - 1);
    const auto& here = all[size_t(property)];
    propertyPage = std::clamp(propertyPage, 0, int(here.pages.size()) - 1);
    return here;
}
void Facade::moveProperty(int way) {
    property = std::clamp(property + way, 0, int(propertySets().size()) - 1);
    propertyPage = 0;
}
Facade::Knob Facade::swingKnob(bool all) {
    const int swing = sequence().swing;
    return choice("SWING", std::to_string(swing) + " %", (swing - 50) / 25., [this, swing, all](int way) {
        for (int track = 0; track < Tracks; ++track)
            if (used(track) && (all || track == current))
                rack.engine(track).setSequenceSwing(std::clamp(swing + way, 50, 75));
        stale = true;
        host.changed();
    });
}
Facade::Knobs Facade::outputKnobs() {
    Knobs knobs;
    if (depth == MasterLevel) {
        knobs[0] = masterKnobs(0)[0];
        return knobs;
    }
    if (depth == PadLevel) {
        const auto first = padKnobs(0);
        knobs[0] = first[0];
        knobs[1] = first[1];
        const bool mute = shown->edits[size_t(chosenPad)].mute;
        knobs[2] = choice("MUET", mute ? "Oui" : "Non", mute, [this](int) {
            editPad([](PadEdit& edit) { edit.mute = !edit.mute; });
        });
        return knobs;
    }
    if (!used(current))
        return knobs;
    const auto me = tracks[size_t(current)];
    const int track = current;
    knobs[0] = number("NIVEAU", levelText(me.level), me.level / 1.25, [this, me, track](double turns) {
        rack.setLevel(track, std::clamp(me.level + turns * 1.25, 0., 1.25));
        host.changed();
    });
    knobs[0].target = {StripTarget, 0};
    knobs[1] = number("PLACE", panText(me.pan), (me.pan + 1.) * .5, [this, me, track](double turns) {
        rack.setPan(track, std::clamp(me.pan + turns * 2., -1., 1.));
        host.changed();
    });
    knobs[1].target = {StripTarget, 1};
    knobs[2] = choice("MUET", me.mute ? "Oui" : "Non", me.mute, [this, me, track](int) {
        rack.setMute(track, !me.mute);
        host.changed();
    });
    knobs[3] = choice("SEUL", me.solo ? "Oui" : "Non", me.solo, [this, me, track](int) {
        rack.setSolo(track, !me.solo);
    });
    knobs[4] = number("CALAGE", decimal(me.trim, 1, " dB"), (me.trim + 24.) / 48., [this, me, track](double turns) {
        rack.setTrim(track, std::clamp(me.trim + turns * 48., -24., 24.));
        host.changed();
    });
    return knobs;
}
// The four sends of a pad of KICK, then the effect behind each of them.
Facade::Knobs Facade::sendKnobs(int which) {
    Knobs knobs;
    if (!which) {
        const auto& sends = sequence().tracks[size_t(chosenPad)].sends;
        for (int bus = 0; bus < SendBuses; ++bus) {
            const double value = sends[size_t(bus)];
            const auto effect = shown->returns[size_t(bus)].inserts[0].effect;
            const auto name = effect == InsertEffect::None ? "DÉPART " + std::to_string(bus + 1)
                                                           : cut(insertEffectName(effect), 13);
            knobs[size_t(bus)] = number(name, percent(value), value, [this, bus, value](double turns) {
                // A send belongs to the pad: the same in every pattern.
                for (int pattern = 0; pattern < Sequences; ++pattern)
                    engine().setTrackSend(chosenPad, bus, std::clamp(value + turns, 0., 1.), pattern);
                stale = true;
                host.changed();
            });
        }
        return knobs;
    }
    const int bus = which - 1;
    const auto& back = shown->returns[size_t(bus)];
    const auto& insert = back.inserts[0];
    const auto& catalog = insertEffectCatalog();
    int at = -1;
    for (size_t index = 0; index < catalog.size(); ++index)
        if (insert.effect != InsertEffect::None && catalog[index].effect == insert.effect)
            at = int(index);
    const int last = int(catalog.size()) - 1;
    const auto name = at < 0 ? std::string("Aucun") : cut(insertEffectName(insert.effect), 14);
    knobs[0] = choice("EFFET", name, (at + 1) / double(last + 1), [this, bus, at, last](int way) {
        const int next = std::clamp(at + way, -1, last);
        const auto effect = next < 0 ? InsertEffect::None : insertEffectCatalog()[size_t(next)].effect;
        engine().setReturnEffect(bus, effect);
        stale = true;
        host.changed();
    });
    knobs[1] = number("RETOUR", percent(back.level), back.level, [this, bus, level = back.level](double turns) {
        engine().setReturnLevel(bus, std::clamp(level + turns, 0., 1.));
        stale = true;
        host.changed();
    });
    for (int index = 0; at >= 0 && index < std::min(6, insertParameterCount(insert.effect)); ++index) {
        const double value = insert.parameters[size_t(index)];
        std::string label = insertParameterName(insert.effect, index);
        for (auto& letter : label)
            letter = char(std::toupper(static_cast<unsigned char>(letter)));
        knobs[size_t(index) + 2] = number(label, percent(value), value, [this, bus, index, value](double turns) {
            engine().setReturnParameter(bus, index, std::clamp(value + turns, 0., 1.));
            stale = true;
            host.changed();
        });
    }
    return knobs;
}
Facade::Knobs Facade::propertyKnobs(const std::string& name, int which) {
    if (name == "MACRO")
        return macros().knobs;
    if (name == "GROOVE") {
        Knobs knobs;
        knobs[0] = swingKnob(depth == MasterLevel);
        return knobs;
    }
    return which ? sendKnobs(which - 1) : outputKnobs();
}
Facade::Screens Facade::channel() {
    Screens s;
    const auto all = propertySets();
    const auto here = propertyHere();
    s.soft = {"MASTER", "PISTE", isKick(current) ? "PAD" : "", "", "", "", "", ""};
    if (property > 0)
        s.soft[4] = "‹ " + all[size_t(property) - 1].name;
    if (property + 1 < int(all.size()))
        s.soft[5] = all[size_t(property) + 1].name + " ›";
    s.lit = 1u << depth;
    s.knobs = propertyKnobs(here.name, propertyPage);
    std::vector<Row> sets, pages;
    for (const auto& one : all)
        sets.push_back({one.name, ""});
    for (const auto& one : here.pages)
        pages.push_back({one, ""});
    for (int bus = 0; here.pages.size() > 2 && bus < SendBuses; ++bus) {
        const auto effect = shown->returns[size_t(bus)].inserts[0].effect;
        pages[size_t(bus) + 2].right = effect == InsertEffect::None ? "Aucun" : cut(insertEffectName(effect), 18);
    }
    s.panels[0] = list(sets, property);
    s.panels[1] = here.name == "MACRO" ? macros().panels[0] : list(pages, propertyPage);
    s.right = here.name + " · " + here.pages[size_t(propertyPage)];
    if (here.pages.size() > 1)
        s.rightInfo = std::to_string(propertyPage + 1) + " / " + std::to_string(here.pages.size());
    s.help = "Encodeur gauche et droite : les propriétés. PAGE : leurs pages.";
    return s;
}
Facade::Screens Facade::mixer() {
    Screens s;
    for (int column = 0; column < 8; ++column) {
        auto& panel = s.panels[size_t(column / 4)];
        panel.type = Panel::Strips;
        if (mixerPads) {
            const int pad = mixerPage * 8 + column;
            const auto edit = shown->edits[size_t(pad)];
            const auto name = std::to_string(pad + 1) + " " + padName(pad);
            s.soft[size_t(column)] = cut(name, 13);
            panel.rows.push_back({name, edit.mute ? "muet" : mixerPan ? panText(edit.pan) : ""});
            panel.values.push_back(edit.gain / 2.);
            panel.meters.push_back(shown->trackMeters[size_t(pad)]);
            panel.colours.push_back(edit.mute ? Grey : colour());
            if (pad == chosenPad) {
                s.lit |= 1u << column;
                panel.selected = column % 4;
            }
            const auto put = [this, pad](const std::function<void(PadEdit&)>& job) {
                auto next = engine().padEdit(pad);
                job(next);
                engine().setEdit(pad, next);
                stale = true;
                host.changed();
            };
            s.knobs[size_t(column)] =
                mixerPan ? number("PLACE", panText(edit.pan), (edit.pan + 1.) * .5,
                                  [put, edit](double turns) { put([&](PadEdit& e) { e.pan = std::clamp(edit.pan + turns * 2., -1., 1.); }); })
                         : number("NIVEAU", padLockText(PadLockParameter::Level, edit.gain), edit.gain / 2., [put, edit](double turns) {
                               put([&](PadEdit& e) { e.gain = std::clamp(edit.gain + turns * 2., 0., 2.); });
                           });
        } else {
            const auto me = tracks[size_t(column)];
            const auto name = letterOf(column) + " " + (me.used ? me.name : "vide");
            s.soft[size_t(column)] = me.used ? cut(name, 13) : "";
            const char* state = me.frozen ? "figée" : me.mute ? "muette" : me.solo ? "seule" : "";
            panel.rows.push_back({name, state[0] ? state : me.used ? (mixerPan ? panText(me.pan) : "") : ""});
            panel.values.push_back(me.used ? me.level / 1.25 : 0.);
            panel.meters.push_back(status[size_t(column)].peak);
            panel.colours.push_back(!me.used || me.mute ? Grey : me.frozen ? Ice : trackColour(column));
            if (column == current) {
                s.lit |= 1u << column;
                panel.selected = column % 4;
            }
            if (!me.used)
                continue;
            s.knobs[size_t(column)] =
                mixerPan ? number("PLACE", panText(me.pan), (me.pan + 1.) * .5,
                                  [this, me, column](double turns) {
                                      rack.setPan(column, std::clamp(me.pan + turns * 2., -1., 1.));
                                      host.changed();
                                  })
                         : number("NIVEAU", levelText(me.level), me.level / 1.25, [this, me, column](double turns) {
                               rack.setLevel(column, std::clamp(me.level + turns * 1.25, 0., 1.25));
                               host.changed();
                           });
        }
    }
    int load = 0;
    for (const auto& one : status)
        load += one.permille;
    s.left = mixerPads ? "MIXEUR · " + tracks[size_t(current)].name : "MIXEUR";
    s.right = mixerPads ? "PADS " + std::to_string(mixerPage * 8 + 1) + " à " + std::to_string(mixerPage * 8 + 8) : "PISTES A à H";
    s.rightInfo = mixerPads ? std::to_string(mixerPage + 1) + " / 2" : "Processeur " + std::to_string(load / 40) + " %";
    s.colour = mixerPads ? colour() : White;
    s.help = "Les 8 voies d'un coup. Encodeur haut : les pistes, bas : les pads du kit, PAGE : 1 à 8 ou 9 à 16. Appuie dessus : la place.";
    return s;
}
Facade::Screens Facade::steps() {
    Screens s;
    const int bars = sequence().bars;
    const bool notes = isKick(current) && padNotes;
    s.lit = notes ? 4u : 0u;
    s.soft = {"", "", isKick(current) ? "KEYBOARD" : "", "", shown->viewBar > 0 ? "‹ MESURE" : "", shown->viewBar + 1 < bars ? "MESURE ›" : "", "", ""};
    if (tracks[size_t(current)].loop.on || frozen()) {
        s.right = "PAS";
        s.panels[0].type = Panel::Words;
        s.panels[0].text = frozen() ? "La construction dort.\nREPRENDRE la rouvre : PAD MODE, puis SHIFT + bouton 6." : "Cette lettre joue de l'audio.\nIl n'y a pas de pas à écrire.";
        return s;
    }
    const bool rests = patternHere() < 0;
    s.panels[0] = noteGrid();
    s.leftInfo = rests ? "Pas de pattern" : "Mesure " + std::to_string(shown->viewBar + 1) + " / " + std::to_string(bars);
    if (rests)
        for (auto& line : s.panels[0].cells)
            std::fill(line.begin(), line.end(), 0);
    std::string written;
    if (!melodic())
        written = padName(chosenPad);
    else if (isKit(current) && !isKick(current))
        written = "Pad " + std::to_string(chosenPad + 1);
    else
        for (const int note : here().notes)
            written += (written.empty() ? "" : "  ") + noteName(note);
    StepEvent event = draft;
    const bool there = heldStep >= 0 && eventAtStep(heldStep, event);
    const int step = there ? heldStep : -1;
    s.right = (there ? "PAS " + std::to_string(heldStep % Steps + 1) : "PAS") + " · " + written;
    const bool drums = !melodic() || (isKit(current) && !isKick(current));
    s.knobs[0] = choice("POSITION", std::to_string(event.timingOffset) + " %", (event.timingOffset + 50) / 100.,
                        [this, step](int way) { editStep(step, [&](StepEvent& e) { e.timingOffset = std::clamp(e.timingOffset + way * 2, -50, 50); }); });
    s.knobs[1] = choice(drums ? "SON" : "HAUTEUR", cut(written, 14), .5, [this, step, drums](int way) {
        if (drums) {
            selectPad(chosenPad + way);
            return;
        }
        if (step >= 0) {
            heldStepUsed = true;
            std::vector<int> next;
            for (const int note : here().notes) {
                const auto* found = sequence().editMelody().melodyEvent(step, note);
                const int moved = std::clamp(note + way, 0, 127);
                if (found && moved != note) {
                    const auto event = *found;
                    engine().deleteStepEvent(chosenPad, step, true, note);
                    engine().insertStepEvent(moved, step, true);
                    engine().setStepEvent(chosenPad, step, event, true, moved);
                }
                next.push_back(moved);
            }
            here().notes = next;
            host.changed();
        } else
            for (auto& note : here().notes)
                note = std::clamp(note + way, 0, 127);
        stale = true;
    });
    s.knobs[2] = choice("FORCE", std::to_string(event.velocity), event.velocity / 127.,
                        [this, step](int way) { editStep(step, [&](StepEvent& e) { e.velocity = std::clamp(e.velocity + way * 2, 1, 127); }); });
    s.knobs[3] = choice("DURÉE", std::to_string(event.length) + " pas", (event.length - 1) / 15.,
                        [this, step](int way) { editStep(step, [&](StepEvent& e) { e.length = std::clamp(e.length + way, 1, 16); }); });
    const auto motion = rack.motion(current);
    s.panels[1] = tiles([&](int pad, Row& row, uint32_t& back) {
        const int at = shown->viewBar * Steps + pad;
        StepEvent one;
        const bool full = !rests && eventAtStep(at, one);
        int count = 0;
        for (const auto& lock : motion.locks[size_t(shown->sequence)])
            count += lock.step == at;
        for (const auto& lock : sequence().padLocks)
            count += lock.step == at && lock.pad == chosenPad;
        row = {std::to_string(pad + 1), count && !rests ? std::to_string(count) + " régl." : ""};
        bool other = false; // the same step holds other notes: dim, like the pad
        if (melodic() && !full && !rests && at < sequence().playedSteps())
            sequence().editMelody().forMelodyNotes(at, [&](int, const StepEvent&) { other = true; });
        back = at >= sequence().playedSteps() ? 0x151517 : full ? colour() : other ? mix(colour(), Dark, .65) : Dark;
    });
    if (!rests && shown->playing && shown->playBar == shown->viewBar)
        s.panels[1].playing = tileOf(std::clamp(shown->step, 0, Pads - 1));
    if (heldStep >= 0)
        s.panels[1].selected = tileOf(heldStep % Steps);
    s.help = melodic() ? "Tu écris la dernière note jouée. Encodeur haut et bas : une autre note. Tiens un pas et tourne un potard : ce pas seulement."
                       : "Les 16 pads sont les 16 pas de ce son. Éteint, c'est vide. Tiens un pas et tourne un potard : ce pas seulement.";
    return s;
}
Facade::Screens Facade::keyboard() {
    Screens s;
    auto& me = here();
    s.soft = {"", "", "", "", "OCTAVE −", "OCTAVE +", "DEMI-TON −", "DEMI-TON +"};
    s.right = isKick(current) ? "NOTES DU PAD " + std::to_string(chosenPad + 1) : "CLAVIER";
    for (const int note : me.notes)
        s.rightInfo += (s.rightInfo.empty() ? "" : "  ") + noteName(note);
    s.panels[0] = noteGrid();
    auto& tiles = s.panels[1];
    tiles.type = Panel::Tiles;
    tiles.rows.resize(Pads);
    tiles.colours.resize(Pads);
    for (int pad = 0; pad < Pads; ++pad) {
        const int note = noteOf(pad);
        tiles.rows[size_t(tileOf(pad))] = {noteName(note), ""};
        tiles.colours[size_t(tileOf(pad))] = (note - me.root) % 12 == 0 ? colour() : mix(colour(), Dark, .65);
    }
    s.knobs[0] = choice("GAMME", ScaleNames[size_t(me.scale)], me.scale / 11., [&me](int way) { me.scale = std::clamp(me.scale + way, 0, 11); });
    s.knobs[1] = choice("TONIQUE", NoteNames[size_t(me.root)], me.root / 11., [&me](int way) { me.root = std::clamp(me.root + way, 0, 11); });
    s.knobs[2] = choice("OCTAVE", std::to_string(me.octave - 1), (me.octave + 1) / 8., [&me](int way) { me.octave = std::clamp(me.octave + way, -1, 7); });
    s.knobs[3] = choice("FORCE", fixed ? std::to_string(fixed) : "Tes doigts", fixed / 127.,
                        [this](int way) { fixed = std::clamp(fixed + way * 5, 0, 127); });
    s.help = "Les pads jouent les notes, dans ta gamme. La note jouée est celle que STEP écrit. NOTE REPEAT tenu : l'arpège.";
    return s;
}
Facade::Screens Facade::chords() {
    Screens s;
    auto& me = here();
    s.soft = {"DEGRÉS", "PROGRESSIONS", "LIBRES", "", "OCTAVE −", "OCTAVE +", "DEMI-TON −", "DEMI-TON +"};
    s.lit = 1u << me.chordMode;
    s.right = "ACCORDS · " + std::string(NoteNames[size_t(me.root)]) + " " + ScaleNames[size_t(me.scale)];
    s.panels[0] = noteGrid();
    auto& tiles = s.panels[1];
    tiles.type = Panel::Tiles;
    tiles.rows.resize(Pads);
    tiles.colours.resize(Pads);
    for (int pad = 0; pad < Pads; ++pad) {
        const auto chord = chordOf(pad);
        std::string below;
        for (const int note : chord)
            if (note >= 0)
                below += (below.empty() ? "" : " ") + std::string(NoteNames[note % 12]);
        tiles.rows[size_t(tileOf(pad))] = {chord[0] >= 0 ? NoteNames[chord[0] % 12] : "", below};
        tiles.colours[size_t(tileOf(pad))] = mix(colour(), Dark, .5);
    }
    static const char* const kinds[] = {"Mineur", "Majeur", "Mineur 7", "Majeur 7", "Sus 2", "Sus 4", "Quinte", "Diminué"};
    s.knobs[0] = me.chordMode == 2 ? choice("ACCORD", kinds[std::clamp(me.chord, 0, 7)], me.chord / 7., [&me](int way) { me.chord = std::clamp(me.chord + way, 0, 7); })
                                   : choice("VOIX", me.chord == 1 ? "4 notes" : "3 notes", me.chord == 1, [&me](int) { me.chord = me.chord == 1 ? 0 : 1; });
    s.knobs[1] = choice("GAMME", ScaleNames[size_t(me.scale)], me.scale / 11., [&me](int way) { me.scale = std::clamp(me.scale + way, 0, 11); });
    s.knobs[2] = choice("TONIQUE", NoteNames[size_t(me.root)], me.root / 11., [&me](int way) { me.root = std::clamp(me.root + way, 0, 11); });
    s.knobs[3] = choice("OCTAVE", std::to_string(me.octave - 1), (me.octave + 1) / 8., [&me](int way) { me.octave = std::clamp(me.octave + way, -1, 7); });
    s.knobs[4] = choice("RENVERSEMENT", std::to_string(me.inversion), me.inversion / 3., [&me](int way) { me.inversion = std::clamp(me.inversion + way, 0, 3); });
    s.help = "Un accord par pad. STEP l'écrit d'un coup, avec toutes ses notes.";
    return s;
}
Facade::Screens Facade::browser() {
    Screens s;
    const auto item = stopHere();
    if (fileType == FileType::Projects) {
        std::vector<Row> rows;
        for (const auto& project : projectsShown)
            rows.push_back({project.name, ""});
        s.panels[0].type = Panel::Words;
        s.panels[0].text = "Projets\nCHARGER ouvre le projet. FILE les enregistre.";
        if (rows.empty()) {
            s.panels[1].type = Panel::Words;
            s.panels[1].text = "Aucun projet encore.";
        } else
            s.panels[1] = list(rows, projectAt);
        s.soft = {"", "", "", "", rows.empty() ? "" : "‹", rows.empty() ? "" : "›", "", rows.empty() ? "" : "CHARGER"};
        typeButtons(s);
        s.right = "PROJETS";
        return s;
    }
    if (!soundList.sounds.empty() && item.device) {
        std::vector<Row> families{{"Tous", std::to_string(soundList.sounds.size())}};
        for (const auto& family : soundList.families) {
            int count = 0;
            for (const auto& sound : soundList.sounds)
                count += sound.family == family;
            families.push_back({family, std::to_string(count)});
        }
        std::vector<Row> rows;
        for (const int index : soundList.visible)
            rows.push_back({soundList.sounds[size_t(index)].name, index == item.device->currentSound ? "•" : familyAt ? "" : soundList.sounds[size_t(index)].family});
        s.soft = {"", "", "ANNULER", "", "‹", "›", "", "CHARGER"};
        typeButtons(s);
        if (shift) {
            s.soft = {"", "", "", "", "", "", "", "ÉCOUTE"};
            s.lit = listenAlways ? 128u : 0u;
        }
        s.panels[0] = list(families, familyAt);
        s.panels[1] = list(rows, listAt);
        s.left = letterOf(current) + "  Sons de " + item.device->info().name;
        s.right = familyAt > 0 ? soundList.families[size_t(familyAt - 1)] : "TOUS LES SONS";
        s.rightInfo = std::to_string(rows.empty() ? 0 : listAt + 1) + " / " + std::to_string(rows.size());
        s.knobs[0] = choice("FAMILLE", cut(families[size_t(familyAt)].left, 14), familyAt / double(std::max<size_t>(1, families.size() - 1)), [this](int way) {
            familyAt = std::clamp(familyAt + way, 0, int(soundList.families.size()));
            listAt = 0;
            readSounds();
        });
        s.knobs[7] = choice("SON", std::to_string(listAt + 1), listAt / double(std::max<size_t>(1, rows.size())), [this](int way) { tryEntry(way); });
        s.help = "À gauche la famille, à droite le son. Tourne : tu entends tout de suite. ANNULER rend le son d'avant.";
        return s;
    }
    std::vector<Row> rows;
    for (const auto& file : files)
        rows.push_back({file.name, file.folder ? "›" : ""});
    std::vector<Row> places;
    for (const auto& place : placesShown)
        places.push_back({place.name, ""});
    s.soft = {"", "", "DOSSIER PARENT", "", "‹", "›", "", "CHARGER"};
    typeButtons(s);
    if (shift) {
        s.soft = {"", "", "", "", "", "", "", "ÉCOUTE"};
        s.lit = listenAlways ? 128u : 0u;
    }
    s.panels[0] = list(places, std::clamp(placeAt, 0, std::max(0, int(places.size()) - 1)));
    if (rows.empty()) {
        s.panels[1].type = Panel::Words;
        s.panels[1].text = "Rien ici.\nMets tes sons sur une clé USB ou une carte SD, dans un dossier « LABS ONE ».";
    } else
        s.panels[1] = list(rows, listAt);
    s.left = letterOf(current) + (isKick(current) ? "  Pad " + std::to_string(chosenPad + 1) + " · " + padName(chosenPad) : "  " + tracks[size_t(current)].name);
    const auto slash = folder.find_last_of("/\\");
    s.right = std::string(typeName(fileType)) + " · " + (slash == std::string::npos ? folder : folder.substr(slash + 1));
    s.rightInfo = std::to_string(rows.empty() ? 0 : listAt + 1) + " / " + std::to_string(rows.size());
    s.knobs[7] = choice("FICHIER", std::to_string(listAt + 1), listAt / double(std::max<size_t>(1, rows.size())), [this](int way) { tryEntry(way); });
    s.help = "Frappe un pad pour le choisir, tourne pour écouter, CHARGER pour poser le son dessus.";
    return s;
}
Facade::Screens Facade::events() {
    Screens s;
    const auto places = patternHere() < 0 ? std::vector<EventPlace>{} : eventPlaces();
    const int count = int(places.size());
    eventAt = std::clamp(eventAt, -1, count - 1);
    s.soft = {"", "TOUTES", "", "", "‹", "›", "", "EFFACER"};
    s.lit = eventAt < 0 ? 2u : 0u;
    s.right = eventAt < 0 ? "TOUTES LES NOTES" : "UNE NOTE";
    s.rightInfo = eventAt < 0 ? std::to_string(count) : std::to_string(eventAt + 1) + " / " + std::to_string(count);
    s.panels[0] = noteGrid();
    s.panels[1].type = Panel::Bars;
    s.panels[1].columns = 1; // drawn upright
    double velocity = 0., length = 0.;
    int chosen = 0;
    for (int index = 0; index < count; ++index) {
        StepEvent event;
        if (melodic()) {
            if (const auto* found = sequence().editMelody().melodyEvent(places[size_t(index)].step, places[size_t(index)].note))
                event = *found;
        } else
            event = sequence().drumEvents[size_t(chosenPad)][places[size_t(index)].step];
        if (index < 64)
            s.panels[1].values.push_back(event.velocity / 127.);
        if (eventAt < 0 || eventAt == index) {
            velocity += event.velocity;
            length += event.length;
            ++chosen;
        }
    }
    s.panels[1].selected = eventAt;
    if (chosen) {
        velocity /= chosen;
        length /= chosen;
        const auto edit = [this](const std::function<void(StepEvent&)>& job) {
            if (!writable())
                return;
            remember(false);
            editEvents([&](int, int&, StepEvent& event) { job(event); });
        };
        s.knobs[0] = choice("POSITION", "Tourne", .5, [edit](int way) { edit([&](StepEvent& e) { e.timingOffset = std::clamp(e.timingOffset + way * 2, -50, 50); }); });
        if (melodic() && !(isKit(current) && !isKick(current)))
            s.knobs[1] = choice("HAUTEUR", eventAt < 0 ? "Tourne" : noteName(places[size_t(eventAt)].note), .5, [this](int way) {
                if (!writable())
                    return;
                remember(false);
                editEvents([&](int, int& note, StepEvent&) { note = std::clamp(note + way, 0, 127); }, true);
            });
        s.knobs[2] = choice("FORCE", decimal(velocity, 0), velocity / 127., [edit](int way) { edit([&](StepEvent& e) { e.velocity = std::clamp(e.velocity + way * 2, 1, 127); }); });
        s.knobs[3] = choice("DURÉE", decimal(length, 0, " pas"), length / 16., [edit](int way) { edit([&](StepEvent& e) { e.length = std::clamp(e.length + way, 1, 16); }); });
    }
    s.help = "Les potards changent ensemble toutes les notes de ce son. L'encodeur en choisit une seule.";
    return s;
}
Facade::Screens Facade::variations() {
    Screens s;
    s.soft = {"", "HUMAIN", "HASARD", "", "", "", "ANNULER", "APPLIQUER"};
    s.lit = 2u << variationKind;
    s.right = "VARIATION";
    s.panels[0] = noteGrid();
    static const char* const names[] = {"FORCE MINI", "FORCE MAXI", "DÉCALAGE", "", "DENSITÉ", "", "", ""};
    for (int index = 0; index < 7; ++index) {
        const bool wanted = names[index][0] && (variationKind == 0 ? index < 3 : index != 2);
        if (wanted)
            s.knobs[size_t(index)] = number(names[index], percent(variation[size_t(index)]), variation[size_t(index)],
                                            [this, index](double turns) { variation[size_t(index)] = std::clamp(variation[size_t(index)] + turns, 0., 1.); });
    }
    static const char* const texts[] = {"HUMAIN\nLes mêmes notes, avec des forces et des retards qui respirent.",
                                        "HASARD\nD'autres notes, dans ta gamme, avec la densité que tu règles."};
    s.panels[1].type = Panel::Words;
    s.panels[1].text = texts[std::clamp(variationKind, 0, 1)];
    s.help = "APPLIQUER change le pattern, ANNULER le rend comme avant.";
    return s;
}
Facade::Screens Facade::macros() {
    Screens s;
    const auto motion = rack.motion(current);
    std::vector<Row> rows;
    for (int index = 0; index < TrackMacros; ++index) {
        const auto& macro = motion.macros[size_t(index)];
        const bool there = !macro.ways.empty();
        s.soft[size_t(index)] = there ? cut(macro.name, 13) : "MACRO " + std::to_string(index + 1);
        if (there)
            s.knobs[size_t(index)] = number(macro.name, percent(macro.value), macro.value, [this, index, value = macro.value](double turns) {
                rack.setMacro(current, index, std::clamp(value + turns, 0., 1.));
                host.changed();
            });
        rows.push_back({std::to_string(index + 1) + "  " + (there ? macro.name : "libre"), there ? std::to_string(macro.ways.size()) + " réglage" + (macro.ways.size() > 1 ? "s" : "") : ""});
    }
    s.lit = 1u << macroAt;
    s.panels[0] = list(rows, macroAt);
    const auto& chosen = motion.macros[size_t(macroAt)];
    s.right = "MACRO " + std::to_string(macroAt + 1);
    if (chosen.ways.empty()) {
        s.panels[1].type = Panel::Words;
        s.panels[1].text = "Macro libre.\nTiens MACRO, et tourne un potard de PLUG-IN : elle fera ce geste.";
    } else {
        std::vector<Row> ways;
        for (const auto& way : chosen.ways)
            ways.push_back({targetLabel(way.target), rack.targetValue(current, way.target, way.low) + "  >  " + rack.targetValue(current, way.target, way.high)});
        s.panels[1] = list(ways, -1);
    }
    s.help = "8 macros par piste. Chacune fait bouger plusieurs réglages, du synthé et des effets. SHIFT + le bouton du dessus la vide.";
    return s;
}
Facade::Screens Facade::filePage() {
    Screens s;
    s.colour = White;
    s.soft = {"PROJETS", "EXPORTER", "", "", "NOUVEAU", fileSide ? "FAIRE" : "OUVRIR", "COPIE", "ENREGISTRER"};
    s.lit = 1u << fileSide;
    std::vector<Row> rows;
    for (const auto& project : projectsShown)
        rows.push_back({project.name, ""});
    const std::vector<Row> ways = {{"Enregistrer le kit", "KICK"}, {"Exporter la chanson", "WAV"}, {"Exporter la scène", "WAV"}, {"Exporter chaque piste", "WAV"}, {host.leaveName(), ""}, {"Éteindre la machine", ""}};
    projectAt = std::clamp(projectAt, 0, std::max(0, int(fileSide ? ways.size() : rows.size()) - 1));
    if (rows.empty()) {
        s.panels[0].type = Panel::Words;
        s.panels[0].text = "Aucun projet encore.\nENREGISTRER garde celui-ci.";
    } else
        s.panels[0] = list(rows, fileSide ? -1 : projectAt);
    s.panels[1] = list(ways, fileSide ? projectAt : -1);
    s.left = "PROJETS";
    s.right = "EXPORTER, QUITTER";
    s.help = "SHIFT + FILE enregistre tout de suite.";
    return s;
}
Facade::Screens Facade::settingsPage() {
    Screens s;
    s.colour = White;
    s.soft = {"AUDIO", "MIDI", "MACHINE", "", "", "", "", ""};
    s.lit = 1u << settingsTab;
    const auto lines = host.settings(settingsTab);
    std::vector<Row> rows;
    for (const auto& line : lines)
        rows.push_back({line.name, line.value});
    settingAt = std::clamp(settingAt, 0, std::max(0, int(rows.size()) - 1));
    s.panels[0] = list(rows, settingAt);
    for (size_t index = 0; index < std::min<size_t>(8, lines.size()); ++index)
        if (lines[index].turn)
            s.knobs[index] = choice(cut(lines[index].name, 15), cut(lines[index].value, 15), 0., lines[index].turn);
    auto& panel = s.panels[1];
    panel.type = Panel::Bars;
    int load = 0;
    for (int track = 0; track < Tracks; ++track)
        if (used(track)) {
            panel.rows.push_back({letterOf(track) + "  " + tracks[size_t(track)].name, std::to_string(status[size_t(track)].permille / 10) + " %"});
            panel.values.push_back(status[size_t(track)].permille / 1000.);
            load += status[size_t(track)].permille;
        }
    s.left = "RÉGLAGES";
    s.right = "PROCESSEUR";
    s.rightInfo = std::to_string(load / 40) + " % des 4 cœurs";
    s.help = "La charge de chaque piste, en part d'un cœur. FIGER rend la place : PAD MODE, puis SHIFT + bouton 6.";
    return s;
}

// Lamps -----------------------------------------------------------------------------------------------------------
std::string Facade::softLabel(int index) {
    return look().soft[size_t(std::clamp(index, 0, 7))];
}
std::string Facade::help() {
    return look().help;
}
Facade::Lamp Facade::lamp(Button target) {
    const auto white = [](bool on) { return Lamp{White, on ? Lamp::Bright : Lamp::Dim}; };
    const bool held1 = down[size_t(target)] || holder == target;
    if (target >= Button::GroupA && target <= Button::GroupH) {
        const int index = int(target) - int(Button::GroupA);
        if (!used(index))
            return {White, index == current ? Lamp::Dim : Lamp::Off};
        const auto& me = tracks[size_t(index)];
        return {me.frozen || me.loop.on ? Ice : trackColour(index), me.mute && index != current ? Lamp::Off : index == current ? Lamp::Bright : Lamp::Dim};
    }
    switch (target) {
    case Button::Channel: return white(base() == View::Channel);
    case Button::Plugin: return white(base() == View::Plug);
    case Button::Ideas: return white(base() == View::Arranger);
    case Button::Mixer: return white(base() == View::Mixer);
    case Button::Browser: return white(base() == View::Browser || base() == View::Machine);
    case Button::FileSave: return white(base() == View::File);
    case Button::Settings: return white(base() == View::Settings);
    case Button::Auto: return held1 || autoLatch ? Lamp{Red, Lamp::Bright} : white(false);
    case Button::Macro: return white(base() == View::Macro || held1);
    case Button::Volume:
    case Button::Swing:
    case Button::Tempo: return white(encoderRole == target);
    case Button::NoteRepeat: return white(repeats());
    case Button::Pitch:
    case Button::Mod:
    case Button::Notes: return white(stripRole == target);
    case Button::Lock: return snapshot.on ? Lamp{White, Lamp::Flash} : white(false);
    case Button::Sampling: return rack.recording().state != RecordState::Idle ? Lamp{Red, Lamp::Flash} : white(base() == View::Sampling);
    case Button::PlayPause: return white(shown->playing);
    case Button::Record: return {White, recordArmed ? (shown->playing ? Lamp::Bright : Lamp::Flash) : Lamp::Dim};
    case Button::Follow: return white(follow || base() == View::Grid);
    case Button::Shift: return white(shift);
    case Button::FixedVelocity: return white(fixed > 0 || sixteenVelocities);
    case Button::PadMode: return white(pads == PadMode::Pads);
    case Button::Keyboard: return white(pads == PadMode::Keys);
    case Button::Chords: return white(pads == PadMode::Chords);
    case Button::Step: return white(pads == PadMode::Step);
    case Button::Tap: return {White, shown->metronome.mode != MetronomeMode::Off && shown->playing && shown->step % 4 == 0 ? Lamp::Bright : Lamp::Dim};
    case Button::ScreenA:
    case Button::ScreenB:
        if (mode == View::Channel) {
            const int count = int(propertyHere().pages.size());
            const bool more = target == Button::ScreenA ? propertyPage > 0 : propertyPage + 1 < count;
            return {White, more ? Lamp::Bright : Lamp::Off};
        }
        if (mode == View::Plug && depth != MasterLevel) {
            const auto item = stopHere();
            return {White, target == Button::ScreenA ? (page > 0 ? Lamp::Bright : Lamp::Off) : page + 1 < item.pageCount ? Lamp::Bright : Lamp::Off};
        }
        return white(false);
    case Button::Up:
    case Button::Down:
    case Button::Left:
    case Button::Right: return {colour(), Lamp::Dim};
    default: return white(held1);
    }
}
std::string Facade::padText(int pad) {
    if (shift)
        return Prints[pad];
    switch (mode) {
    case View::Pattern: return "Pattern " + std::to_string(pad + 1);
    case View::Scene:
        return timeline.songMode ? (sceneBank * Pads + pad < int(timeline.sections.size()) ? "Section " + std::to_string(sceneBank * Pads + pad + 1) : "+")
                                 : "Scène " + std::to_string(sceneBank * Pads + pad + 1);
    case View::Sampling:
        if (sampleTab == 2)
            return pad <= int(slices.cuts.size()) ? "Tranche " + std::to_string(pad + 1) : "";
        break;
    default: break;
    }
    switch (pads) {
    case PadMode::Step: return std::to_string(pad + 1);
    case PadMode::Keys: return noteName(noteOf(pad));
    case PadMode::Chords: {
        const auto chord = chordOf(pad);
        return chord[0] >= 0 ? NoteNames[chord[0] % 12] : "";
    }
    default: return padName(pad);
    }
}
Facade::Lamp Facade::padLamp(int pad) {
    if (pad < 0 || pad >= Pads)
        return {};
    const uint32_t own = colour();
    const bool flash = Clock::now() < flashes[size_t(pad)];
    if (shift)
        return {White, Lamp::Dim};
    switch (mode) {
    case View::Pattern: {
        const bool soon = place.queuedPatterns[size_t(current)] == pad;
        return {own, soon ? Lamp::Flash : !used(current) ? Lamp::Off : patternHere() == pad ? Lamp::Bright : padsOfPattern(pad) ? Lamp::Dim : Lamp::Off};
    }
    case View::Scene: {
        const int at = sceneBank * Pads + pad;
        if (timeline.songMode) {
            if (at >= int(timeline.sections.size()))
                return {};
            return {trackColour(timeline.scenes[size_t(timeline.sections[size_t(at)].scene)].colour % Tracks),
                    place.queuedSection == at ? Lamp::Flash : timeline.section == at ? Lamp::Bright : Lamp::Dim};
        }
        const auto& scene = timeline.scenes[size_t(at)];
        return {trackColour(scene.colour % Tracks), place.queuedScene == at ? Lamp::Flash : !scene.used ? Lamp::Off : timeline.scene == at ? Lamp::Bright : Lamp::Dim};
    }
    case View::Grid: return {White, pad == Pads - 1 ? (gridAt() == GridChoices - 1 ? Lamp::Bright : Lamp::Dim) : pad >= GridChoices - 1 ? Lamp::Off : gridAt() == pad ? Lamp::Bright : Lamp::Dim};
    case View::Sampling:
        if (sampleTab == 2)
            return {own, !slices.sound || pad > int(slices.cuts.size()) ? Lamp::Off : pad == slices.at ? Lamp::Bright : Lamp::Dim};
        break;
    case View::Mute:
        if (used(current) && isKick(current) && holder == Button::Solo)
            return {own, shown->paths[size_t(pad)].empty() ? Lamp::Off : sequence().tracks[size_t(pad)].solo ? Lamp::Bright : Lamp::Dim};
        break;
    default: break;
    }
    if (!used(current))
        return {};
    if (pads == PadMode::Step) {
        if (patternHere() < 0 || frozen())
            return {};
        // An empty step is dark: only what is written shines.
        const int step = shown->viewBar * Steps + pad;
        if (shown->playing && shown->playBar == shown->viewBar && shown->step == pad)
            return {White, Lamp::Bright};
        StepEvent event;
        if (step < sequence().playedSteps() && eventAtStep(step, event))
            return {own, Lamp::Bright};
        bool other = false;
        if (melodic() && step < sequence().playedSteps())
            sequence().editMelody().forMelodyNotes(step, [&](int, const StepEvent&) { other = true; });
        return {own, other ? Lamp::Dim : Lamp::Off};
    }
    if (pads == PadMode::Pads && isKick(current)) {
        if (shown->paths[size_t(pad)].empty())
            return {};
        const auto& edit = shown->edits[size_t(pad)];
        return {own, edit.mute ? Lamp::Off : flash || shown->active[size_t(pad)] || (pad == chosenPad && depth == PadLevel) ? Lamp::Bright : Lamp::Dim};
    }
    if (pads == PadMode::Pads)
        return {own, flash || pad == chosenPad ? Lamp::Bright : Lamp::Dim};
    if (flash)
        return {White, Lamp::Bright};
    if (pads == PadMode::Keys)
        return {(noteOf(pad) - here().root) % 12 == 0 ? White : own, Lamp::Dim};
    return {own, Lamp::Dim};
}
Facade::Lamp Facade::stripLamp(double position) {
    if (stripRole == Button::Pitch)
        return {White, std::abs(position - .5) < .03 ? Lamp::Bright : Lamp::Off};
    if (stripRole != Button::Count)
        return {colour(), Lamp::Dim};
    return {};
}

// Drawing -----------------------------------------------------------------------------------------------------------
namespace {
struct Pen {
    Canvas& canvas;
    void frame(double x, double y, double w, double h, uint32_t colour, double width = 1.) {
        canvas.fill(x, y, w, width, colour);
        canvas.fill(x, y + h - width, w, width, colour);
        canvas.fill(x, y, width, h, colour);
        canvas.fill(x + w - width, y, width, h, colour);
    }
    void words(double x, double y, double w, double h, const std::string& text, double size, uint32_t colour, bool bold = false,
               Canvas::Align align = Canvas::Left) {
        // About .56 of the size for one letter.
        const auto room = size_t(std::max(1., w / (size * (bold ? .6 : .56))));
        canvas.text(x, y, w, h, length(text) > room ? cut(text, room > 1 ? room - 1 : 1) + "…" : text, size, colour, bold, align);
    }
    void picture(double x, double y, double w, double h, int kind, uint32_t colour, const std::vector<double>& values,
                 const std::vector<std::string>& labels, double width) {
        std::vector<std::pair<double, double>> line;
        const auto value = [&](std::initializer_list<const char*> names, double other) {
            for (const char* name : names)
                for (size_t index = 0; index < labels.size() && index < values.size(); ++index)
                    if (labels[index].find(name) != std::string::npos)
                        return values[index];
            return other;
        };
        const auto at = [&](size_t index, double other) { return index < values.size() ? values[index] : other; };
        const auto put = [&](double px, double py) { line.push_back({x + px * w, y + h - std::clamp(py, 0., 1.) * h}); };
        constexpr int Points = 72;
        switch (Picture(kind)) {
        case Picture::Envelope: {
            const double a = value({"ATTAQUE", "MONTÉE"}, .05), hold = value({"TENUE", "MAINTENIR"}, 0.) * .15,
                         d = value({"DÉCLIN", "CHUTE", "DÉCROISS"}, .3), s = value({"MAINTIEN", "TENUE"}, .5), r = value({"RELÂCHE", "RETOUR"}, .3);
            put(0, 0);
            put(.02 + a * .25, .95);
            put(.02 + a * .25 + hold, .95);
            put(.06 + a * .25 + hold + d * .25, s * .95);
            put(.72, s * .95);
            put(.74 + r * .25, 0);
            break;
        }
        case Picture::Filter: {
            const double f = value({"FRÉQUENCE", "COUPURE", "FRÉQ"}, .6), q = value({"RÉSO", "Q"}, .2);
            for (int i = 0; i <= Points; ++i) {
                const double t = double(i) / Points, away = (t - f) * 9.;
                put(t, std::min(1., .55 / (1. + std::exp(away * 1.6)) + q * .55 * std::exp(-away * away * 2.)));
            }
            break;
        }
        case Picture::Lfo:
            for (int i = 0; i <= Points; ++i) {
                const double t = double(i) / Points;
                put(t, .5 + (.12 + .33 * value({"PROFOND", "QUANTITÉ", "INTENSITÉ", "DOSE"}, .8)) * std::sin(t * 6.2832 * (1.5 + 5. * value({"VITESSE"}, .3))));
            }
            break;
        case Picture::Delay: {
            const double gap = .06 + .18 * value({"TEMPS"}, .5), keep = .35 + .6 * value({"RETOUR"}, .4);
            double height = .95;
            for (double t = .03; t < 1. && height > .02; t += gap, height *= keep)
                canvas.fill(x + t * w, y + h - height * h, std::max(1.5, width), height * h, colour);
            return;
        }
        case Picture::Space:
            for (int i = 0; i <= Points; ++i) {
                const double t = double(i) / Points, size = 1.2 + 6. * (1. - value({"TAILLE", "DURÉE", "RÉSON"}, .5));
                put(t, .5 + .48 * std::sin(i * 2.4) * std::exp(-t * size));
            }
            break;
        case Picture::Grain:
            for (int i = 0; i <= Points; ++i) {
                const double t = double(i) / Points, grains = 2. + 8. * value({"DENSITÉ", "CADENCE"}, .4);
                const double shape = std::pow(std::abs(std::sin(t * 3.1416 * grains)), .6 + 3. * (1. - value({"GRAIN", "TAILLE"}, .5)));
                put(t, .5 + .46 * shape * std::sin(t * 150.));
            }
            break;
        case Picture::Drive:
            for (int i = 0; i <= Points; ++i) {
                const double t = double(i) / Points * 2. - 1., push = 1. + 9. * value({"DRIVE", "QUANTITÉ", "SEUIL", "DENSITÉ", "ENTRÉE"}, .4);
                put((t + 1.) * .5, .5 + .46 * std::tanh(t * push) / std::tanh(push));
            }
            break;
        case Picture::Eq: {
            for (int i = 0; i <= Points; ++i) {
                const double t = double(i) / Points;
                double level = .5;
                for (int band = 0; band < 4; ++band) {
                    const double centre = .14 + band * .24, away = (t - centre) * 7.;
                    level += (value(band == 0 ? std::initializer_list<const char*>{"GRAVE", "GAIN 1"} : band == 3 ? std::initializer_list<const char*>{"AIGU", "GAIN 4"} : band == 1 ? std::initializer_list<const char*>{"MÉDIUM", "GAIN 2"} : std::initializer_list<const char*>{"GAIN 3"}, .5) - .5) * .8 * std::exp(-away * away);
                }
                put(t, level);
            }
            break;
        }
        case Picture::Macro:
            for (size_t i = 0; i < 8; ++i) {
                static constexpr double plain[] = {.5, .8, .35, .65, .9, .45, .7, .25};
                const double height = std::max(.03, at(i, values.empty() ? plain[i] : 0.));
                canvas.fill(x + w * (double(i) + .2) / 8., y + h - height * h, w * .6 / 8., height * h, colour);
            }
            return;
        default: { // a wave whose shape follows the knobs
            for (int i = 0; i <= Points; ++i) {
                const double t = double(i) / Points * 2.;
                const double phase = t - std::floor(t), fold = 1. + 3. * at(2, .3) + 2. * at(5, 0.);
                double shape = std::sin(6.2832 * phase) * (1. - at(0, .3)) + (phase * 2. - 1.) * at(0, .3);
                shape = std::sin(shape * fold) + .3 * at(3, .2) * std::sin(6.2832 * phase * (2. + std::round(6. * at(4, .3))));
                put(t * .5, .5 + .36 * shape);
            }
        }
        }
        canvas.lines(line, colour, width);
    }
};
} // namespace

void Facade::paint(Canvas& canvas, int screen) {
    screen = std::clamp(screen, 0, 1);
    const auto& s = look();
    Pen pen{canvas};
    const uint32_t own = s.colour;
    canvas.fill(0, 0, 480, 272, Back);
    // The names of the buttons.
    for (int index = 0; index < 4; ++index) {
        const int soft = screen * 4 + index;
        const auto& name = s.soft[size_t(soft)];
        if (name.empty())
            continue;
        const bool lit = s.lit >> soft & 1, off = s.off >> soft & 1;
        const double x = index * 120. + 2.;
        canvas.fill(x, 1, 116, 20, lit ? White : Panel2);
        pen.words(x + 3, 1, 110, 20, name, 11.5, lit ? Ink : off ? Faint : White, lit, Canvas::Centre);
    }
    // The title.
    canvas.fill(0, 24, 480, 21, mix(own, Back, .78));
    canvas.fill(0, 24, 4, 21, own);
    const auto& title = screen ? s.right : s.left;
    const auto& info = screen ? s.rightInfo : s.leftInfo;
    // On the right screen the way out is always written at the end of the title.
    const double way = screen && !s.exit.empty() ? 12. + double(length(s.exit)) * 7.2 : 0.;
    pen.words(11, 24, info.empty() ? 460 - way : 289 - way * .6, 21, title, 13.5, White, true);
    pen.words(300 - way * .6, 24, 172 - way * .4, 21, info, 12, Muted, false, Canvas::Right);
    if (way > 0.)
        pen.words(478 - way, 24, way - 6, 21, s.exit, 12, Yellow, true, Canvas::Right);
    // The middle.
    const auto& panel = s.panels[size_t(screen)];
    constexpr double X = 6, Y = 49, W = 468, H = 158;
    switch (panel.type) {
    case Panel::Words: {
        double y = Y + 22;
        std::string text = panel.text;
        for (bool first = true; !text.empty(); first = false) {
            const auto end = text.find('\n');
            std::string line = text.substr(0, end);
            text = end == std::string::npos ? "" : text.substr(end + 1);
            // Lines of fifty-two letters.
            while (!line.empty()) {
                std::string part = line;
                const size_t most = first ? 42 : 56;
                if (length(part) > most) {
                    part = cut(part, most);
                    if (const auto space = part.find_last_of(' '); space != std::string::npos && space > 8)
                        part = part.substr(0, space);
                }
                line = line.substr(std::min(line.size(), part.size()));
                while (!line.empty() && line[0] == ' ')
                    line.erase(0, 1);
                canvas.text(X + 10, y, W - 20, 22, part, first ? 17 : 13.5, first ? White : Muted, first, Canvas::Left);
                y += first ? 25 : 20;
            }
        }
        break;
    }
    case Panel::Chain: {
        for (int index = 0; index < 4 && panel.first + index < int(panel.rows.size()); ++index) {
            const int item = panel.first + index;
            const bool chosen = item == panel.selected, on = panel.colours[size_t(item)];
            const double x = X + index * 118.;
            canvas.fill(x, Y, 113, H, chosen ? mix(own, Back, .7) : Panel1);
            pen.frame(x, Y, 113, H, chosen ? own : Line, chosen ? 2 : 1);
            if (panel.values[size_t(item)] < 0.) {
                canvas.text(x, Y + 50, 113, 44, "+", 34, chosen ? White : Faint, false, Canvas::Centre);
                continue;
            }
            pen.words(x + 7, Y + 6, 101, 18, panel.rows[size_t(item)].left, 12.5, on ? White : Faint, true);
            pen.words(x + 7, Y + 23, 101, 16, panel.rows[size_t(item)].right, 11, Muted);
            pen.picture(x + 9, Y + 52, 95, 74, int(panel.values[size_t(item)]), on ? own : Faint, {}, {}, 2.);
            if (!on)
                pen.words(x + 7, Y + 136, 101, 16, "coupé", 11, Muted);
        }
        if (panel.first > 0)
            canvas.fill(0, Y + 60, 3, 36, own);
        if (panel.first + 4 < int(panel.rows.size()))
            canvas.fill(477, Y + 60, 3, 36, own);
        break;
    }
    case Panel::Picture: {
        canvas.fill(X, Y, W, H, Panel1);
        std::vector<std::string> labels;
        for (const auto& row : panel.rows)
            labels.push_back(row.left);
        pen.picture(X + 16, Y + 14, W - 32, H - 28, panel.picture, own, panel.values, labels, 2.5);
        break;
    }
    case Panel::Wave: {
        canvas.fill(X, Y, W, H, Panel1);
        const auto count = panel.values.size();
        for (int column = 0; column < int(W) / 2; ++column) {
            const auto from = size_t(column) * count / size_t(W / 2), to = std::max(from + 1, size_t(column + 1) * count / size_t(W / 2));
            double top = 0.;
            for (size_t index = from; index < std::min(to, count); ++index)
                top = std::max(top, std::abs(panel.values[index]));
            const double place = column * 2. / W, height = std::max(1., std::min(1., top) * (H - 16.));
            canvas.fill(X + column * 2, Y + H / 2 - height / 2, 1.5, height, place >= panel.from && place <= panel.to ? own : Grey);
        }
        for (const double mark : panel.marks)
            canvas.fill(X + std::clamp(mark, 0., 1.) * (W - 2), Y, 1, H, Yellow);
        for (const double edge : {panel.from, panel.to})
            if (edge >= 0. && edge <= 1.)
                canvas.fill(X + edge * (W - 2), Y, 2, H, White);
        break;
    }
    case Panel::List: {
        for (int line = 0; line < 7 && panel.first + line < int(panel.rows.size()); ++line) {
            const int index = panel.first + line;
            const bool chosen = index == panel.selected;
            const double y = Y + line * 22.5;
            if (chosen)
                canvas.fill(X, y, W - 8, 21.5, own);
            else if (line % 2)
                canvas.fill(X, y, W - 8, 21.5, Panel1);
            const auto& row = panel.rows[size_t(index)];
            const double right = row.right.empty() ? 0. : std::min(230., 14. + double(length(row.right)) * 7.);
            pen.words(X + 9, y, W - 26 - right, 21.5, row.left, 13.5, chosen ? Ink : White, chosen);
            if (right > 0.)
                pen.words(X + W - 16 - right, y, right, 21.5, row.right, 12, chosen ? Ink : Muted, false, Canvas::Right);
        }
        if (panel.rows.size() > 7) {
            const double all = double(panel.rows.size());
            canvas.fill(X + W - 5, Y, 3, H, Panel1);
            canvas.fill(X + W - 5, Y + H * panel.first / all, 3, std::max(8., H * 7. / all), Muted);
        }
        break;
    }
    case Panel::Tiles:
        for (int index = 0; index < Pads; ++index) {
            const double x = X + index % 4 * 117.5, y = Y + index / 4 * 40.;
            uint32_t back = panel.colours[size_t(index)];
            const bool chosen = index == panel.selected || (panel.selected == -2 && index / 4 == panel.first);
            canvas.fill(x, y, 114, 37, index == panel.playing ? White : back);
            if (chosen)
                pen.frame(x, y, 114, 37, White, 2);
            const double light = (back >> 16 & 255) * .3 + (back >> 8 & 255) * .59 + (back & 255) * .11;
            const uint32_t text = index == panel.playing || light > 120. ? Ink : White;
            const auto& row = panel.rows[size_t(index)];
            pen.words(x + 6, y + (row.right.empty() ? 9 : 2), 103, 19, row.left, 12.5, text, true);
            if (!row.right.empty())
                pen.words(x + 6, y + 19, 103, 16, row.right, 11, light > 120. ? 0x333336 : Muted);
        }
        break;
    case Panel::Grid: {
        const double name = 92., cell = (W - name) / std::max(1, panel.columns);
        for (size_t line = 0; line < panel.rows.size(); ++line) {
            const double y = Y + double(line) * 19.7;
            const bool chosen = int(line) == panel.selected;
            canvas.fill(X, y, name - 4, 18, chosen ? own : Panel1);
            pen.words(X + 5, y, name - 12, 18, panel.rows[line].left, 11.5, chosen ? Ink : White, chosen);
            for (size_t step = 0; step < panel.cells[line].size(); ++step) {
                const int state = panel.cells[line][step];
                const uint32_t back = state < 0 ? Back : state ? (chosen ? own : mix(own, Back, .45)) : step % 4 ? Panel1 : Panel2;
                canvas.fill(X + name + double(step) * cell, y, cell - 2, 18, back);
                if (state == 2)
                    canvas.fill(X + name + double(step) * cell, y, cell - 2, 4, White);
            }
        }
        if (panel.playing >= 0)
            pen.frame(X + name + panel.playing * cell - 1, Y - 1, cell, H, White, 1.5);
        break;
    }
    case Panel::Strips:
        for (size_t index = 0; index < panel.rows.size(); ++index) {
            const double x = X + double(index) * 118.;
            const bool chosen = int(index) == panel.selected;
            canvas.fill(x, Y, 113, H, chosen ? Panel2 : Panel1);
            pen.frame(x, Y, 113, H, chosen ? White : Line, chosen ? 2 : 1);
            pen.words(x + 7, Y + 5, 101, 18, panel.rows[index].left, 12.5, White, true);
            pen.words(x + 7, Y + 21, 101, 16, panel.rows[index].right, 11, Muted);
            const double room = H - 50.;
            canvas.fill(x + 20, Y + 42, 40, room, Back);
            canvas.fill(x + 20, Y + 42 + room * (1. - panel.values[index]), 40, room * panel.values[index], panel.colours[index]);
            const double meter = std::clamp(panel.meters[index], 0., 1.);
            const double loud = meter > 0. ? std::clamp(1. + std::log10(meter) / 2.5, 0., 1.) : 0.;
            canvas.fill(x + 72, Y + 42, 14, room, Back);
            canvas.fill(x + 72, Y + 42 + room * (1. - loud), 14, room * loud, meter > .97 ? Red : White);
        }
        break;
    case Panel::Bars:
        if (panel.columns == 1) {
            const double width = panel.values.empty() ? 1. : std::min(28., W / double(panel.values.size()));
            canvas.fill(X, Y, W, H, Panel1);
            for (size_t index = 0; index < panel.values.size(); ++index)
                canvas.fill(X + double(index) * width + 1, Y + H - (H - 8) * panel.values[index], width - 2, (H - 8) * panel.values[index],
                            panel.selected < 0 || panel.selected == int(index) ? own : mix(own, Back, .6));
            if (panel.values.empty())
                pen.words(X, Y + 60, W, 30, "Aucune note pour ce son.", 13.5, Muted, false, Canvas::Centre);
        } else
            for (size_t index = 0; index < std::min<size_t>(8, panel.rows.size()); ++index) {
                const double y = Y + double(index) * 19.7;
                pen.words(X + 5, y, 140, 18, panel.rows[index].left, 12.5, White);
                canvas.fill(X + 150, y + 3, 230, 12, Panel2);
                const double value = std::clamp(panel.values[index], 0., 1.);
                canvas.fill(X + 150, y + 3, 230 * value, 12, value > .8 ? Red : own);
                pen.words(X + 386, y, 78, 18, panel.rows[index].right, 12, Muted, false, Canvas::Right);
            }
        break;
    default: break;
    }
    // The four knobs.
    canvas.fill(0, 211, 480, 61, Panel1);
    for (int index = 0; index < 4; ++index) {
        const int number = screen * 4 + index;
        const auto& knob = s.knobs[size_t(number)];
        const double x = index * 120.;
        if (index)
            canvas.fill(x, 215, 1, 53, Line);
        if (!knob)
            continue;
        if (number == touched)
            canvas.fill(x + 1, 211, 119, 61, Panel2);
        pen.words(x + 8, 213, 106, 16, knob.label, 11, knob.locked ? Yellow : Muted);
        pen.words(x + 8, 229, 106, 21, knob.value, 14.5, knob.locked ? Yellow : White, true);
        canvas.fill(x + 8, 257, 104, 5, Line);
        canvas.fill(x + 8, 257, 104 * std::clamp(knob.ratio, 0., 1.), 5, knob.locked ? Yellow : own);
        if (knob.moving)
            canvas.fill(x + 106, 217, 6, 6, own);
    }
    // A message lies over the knobs of the left screen.
    if (!words.empty() && screen == 0) {
        canvas.fill(0, 211, 480, 61, 0x333338);
        canvas.fill(0, 211, 480, 2, Yellow);
        std::string line = words, second;
        if (length(line) > 62) {
            const auto part = cut(line, 62);
            const auto space = part.find_last_of(' ');
            const size_t at = space == std::string::npos ? part.size() : space;
            second = line.substr(at + (space == std::string::npos ? 0 : 1));
            line = line.substr(0, at);
        }
        canvas.text(12, second.empty() ? 228 : 217, 456, 24, line, 14, White, true, Canvas::Left);
        if (!second.empty())
            canvas.text(12, 241, 456, 24, cut(second, 66), 13, White, false, Canvas::Left);
    }
}

} // namespace lab

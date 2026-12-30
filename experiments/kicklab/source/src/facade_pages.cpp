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
struct SpeedName {
    double value;
    const char* name;
};
constexpr std::array<SpeedName, 9> Speeds = {{{.25, "x1/4"},
                                              {.5, "x1/2"},
                                              {2. / 3., "x2/3"},
                                              {.75, "x3/4"},
                                              {1., "x1"},
                                              {4. / 3., "x4/3"},
                                              {1.5, "x3/2"},
                                              {2., "x2"},
                                              {4., "x4"}}};
constexpr std::array<double, 11> CurveBars = {.25, .5, 1., 2., 3., 4., 6., 8., 12., 16., 32.};
std::string barsText(double bars) {
    return bars < 1. ? "1/" + std::to_string(int(std::lround(1. / bars))) + " mes." : decimal(bars, 0, " mes.");
}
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
    case View::Curves: screens = curves(); break;
    case View::Keys: screens = keyboard(); break;
    case View::Chords: screens = chords(); break;
    case View::Browser: screens = browser(); break;
    case View::Arranger: screens = arranger(); break;
    case View::Scene: screens = scene(); break;
    case View::Pattern: screens = pattern(); break;
    case View::Events: screens = events(); break;
    case View::Variation: screens = variations(); break;
    case View::Pages: screens = pagesOnPads(); break;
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
    if (screens.leftInfo.empty())
        screens.leftInfo = decimal(shown->playbackTempo(), 1) + "  ·  Pattern " + std::to_string(shown->sequence + 1);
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
        const bool old = status[size_t(current)].freezeStale;
        s.soft = {"MASTER", "PISTE", "", "", "", "", old ? "REGELER" : "", "DÉGELER"};
        s.lit = 2u | (old ? 64u : 0u);
        s.panels[0].type = Panel::Words;
        s.panels[0].text = "Piste gelée.\n" + (tracks[size_t(current)].source.name.empty() ? std::string("KICK") : tracks[size_t(current)].source.name) +
                           " et ses effets ne calculent plus : c'est un fichier son qui joue.";
        s.panels[1].type = Panel::Words;
        s.panels[1].text = old ? "Le tempo a changé depuis.\nREGELER refait le son au nouveau tempo."
                               : "Volume, place, mute et solo marchent toujours.\nLOCK + " + letterOf(current) + " : tout revient.";
        s.right = "GEL";
        s.rightInfo = old ? "à regeler" : "";
        s.help = "Le synthé et ses effets ne calculent plus. Volume, place, mute et solo marchent toujours. LOCK + la lettre : tu retrouves ta chaîne.";
        return s;
    }
    const auto item = stopHere();
    s.knobs = plugKnobs(item);
    if (status[size_t(current)].freeze == FreezeState::Working)
        s.rightInfo = "gel " + std::to_string(status[size_t(current)].freezePercent) + " %";
    if (shift && depth != MasterLevel) {
        const bool module = (item.kind == Stop::Section && (item.slot >= 0 || (item.section > 0 && item.device->bricks()))) || item.kind == Stop::Insert;
        s.soft = {"", "", "INSÉRER", "", module ? "‹ DÉPLACER" : "", module ? "DÉPLACER ›" : "",
                  module ? (item.on ? "COUPER" : "REMETTRE") : "", module ? "RETIRER" : ""};
    } else {
        const auto all = stops();
        const bool sounds = item.device && item.device->sounds();
        s.soft = {"MASTER",
                  "PISTE",
                  pad ? "PAD" : "",
                  "",
                  stop > 0 ? "‹" : "",
                  stop + 1 < int(all.size()) ? cut(all[size_t(stop) + 1].kind == Stop::Empty ? "+" : all[size_t(stop) + 1].name, 12) + " ›" : "",
                  depth == MasterLevel ? "" : item.kind == Stop::Empty ? (used(current) ? "EFFETS" : "MACHINES") : sounds || isKick(current) || item.kind == Stop::Sample ? "SONS" : "",
                  depth == TrackLevel && used(current) ? "RECETTE" : ""};
        s.lit = 1u << depth;
    }
    s.panels[0] = chainPanel();
    s.panels[1] = picturePanel(item, s.knobs);
    s.right = stopName(item);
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
        s.panels[0].type = Panel::Words;
        const auto all = machineList();
        s.panels[0].text = listAt < int(all.size()) ? all[size_t(listAt)]->name + "\n" + all[size_t(listAt)]->text : "Ta recette :\nmachine, réglages, effets et courbes.";
        s.right = "MACHINES";
        s.rightInfo = std::to_string(rows.size());
        s.help = "Tourne l'encodeur, puis CHARGER : la machine va au début de la piste " + letterOf(current) + ".";
    } else {
        std::vector<Row> shelves;
        if (depth == PadLevel) {
            std::set<std::string> families;
            for (const auto* info : Catalogue::get().effects("KICK"))
                families.insert(info->family);
            for (const auto& family : families)
                shelves.push_back({family, ""});
        } else
            for (const auto& shelf : byFamily ? Catalogue::get().families() : Catalogue::get().shelves())
                shelves.push_back({shelf, std::to_string(Catalogue::get().effects(shelf).size())});
        const int count = std::max(1, int(shelves.size()));
        shelfAt = (shelfAt % count + count) % count;
        s.soft = {"‹ ÉTAGÈRE", "ÉTAGÈRE ›", depth == PadLevel ? "" : byFamily ? "PAR ORIGINE" : "PAR GENRE", "", "‹", "›", "ANNULER", "GARDER"};
        s.right = shelves.empty() ? "EFFETS" : shelves[size_t(shelfAt)].left;
        s.rightInfo = std::to_string(listAt + 1) + " / " + std::to_string(rows.size());
        s.panels[0] = list(shelves, shelfAt);
        s.help = "À gauche l'étagère, à droite l'effet. Tu tournes, tu entends, tu gardes. Quitter sans GARDER remet ce qu'il y avait.";
    }
    return s;
}
Facade::Screens Facade::channel() {
    Screens s;
    s.soft = {"MASTER", "PISTE", isKick(current) ? "PAD" : "", "", "", "", "", ""};
    s.lit = 1u << depth;
    s.right = "VOIE";
    if (depth == MasterLevel) {
        s.knobs = masterKnobs(0);
        s.right = "GÉNÉRAL";
    } else if (depth == PadLevel) {
        s.knobs = padKnobs(0);
        s.right = "PAD " + std::to_string(chosenPad + 1);
    } else if (used(current)) {
        const auto me = tracks[size_t(current)];
        const int track = current;
        s.knobs[0] = number("NIVEAU", levelText(me.level), me.level / 1.25, [this, me, track](double turns) {
            rack.setLevel(track, std::clamp(me.level + turns * 1.25, 0., 1.25));
            host.changed();
        });
        s.knobs[0].target = {StripTarget, 0};
        s.knobs[1] = number("PLACE", panText(me.pan), (me.pan + 1.) * .5, [this, me, track](double turns) {
            rack.setPan(track, std::clamp(me.pan + turns * 2., -1., 1.));
            host.changed();
        });
        s.knobs[1].target = {StripTarget, 1};
        s.knobs[2] = number("CALAGE DU SON", decimal(me.trim, 1, " dB"), (me.trim + 24.) / 48., [this, me, track](double turns) {
            rack.setTrim(track, std::clamp(me.trim + turns * 48., -24., 24.));
            host.changed();
        });
        const int swing = sequence().swing;
        s.knobs[3] = choice("SWING", std::to_string(swing) + " %", (swing - 50) / 25., [this, swing](int way) {
            engine().setSequenceSwing(std::clamp(swing + way, 50, 75));
            stale = true;
            host.changed();
        });
        s.knobs[4] = choice("MUET", me.mute ? "Oui" : "Non", me.mute, [this, me, track](int) {
            rack.setMute(track, !me.mute);
            host.changed();
        });
        s.knobs[5] = choice("SEUL", me.solo ? "Oui" : "Non", me.solo, [this, me, track](int) { rack.setSolo(track, !me.solo); });
        s.knobs[6] = choice("TOURS DU GEL", me.freezeRounds ? std::to_string(me.freezeRounds) : "Auto", me.freezeRounds / 16.,
                            [this, me, track](int way) { rack.setFreezeRounds(track, std::clamp(me.freezeRounds + way, 0, 16)); });
    }
    s.panels[0].type = Panel::Strips;
    for (int track = 0; track < 4; ++track)
        for (auto* panel : {&s.panels[0]}) {
            const int which = (current / 4) * 4 + track;
            const auto& me = tracks[size_t(which)];
            panel->rows.push_back({letterOf(which) + " " + (me.used ? me.name : "vide"), ""});
            panel->values.push_back(me.used ? me.level / 1.25 : 0.);
            panel->meters.push_back(status[size_t(which)].peak);
            panel->colours.push_back(me.mute ? Grey : trackColour(which));
        }
    s.panels[0].selected = current % 4;
    s.panels[1].type = Panel::Bars;
    s.panels[1].rows = {{"Processeur", std::to_string(status[size_t(current)].permille / 10) + " %"}};
    s.panels[1].values = {status[size_t(current)].permille / 1000.};
    s.help = "La voie elle-même : son niveau, sa place, son swing.";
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
            const char* state = me.frozen ? (status[size_t(column)].freezeStale ? "à regeler" : "gelée") : me.mute ? "muette" : me.solo ? "seule" : "";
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
    s.lit = 1u << stepTab;
    const int bars = sequence().bars;
    s.soft = {"PAS", "PISTE", "LFO", "SCÈNES", shown->viewBar > 0 ? "‹ MESURE" : "", shown->viewBar + 1 < bars ? "MESURE ›" : "", "DOUBLER", "GÉNÉRER"};
    s.panels[0] = noteGrid();
    s.leftInfo = "Mesure " + std::to_string(shown->viewBar + 1) + " / " + std::to_string(bars);
    std::string written;
    if (!melodic())
        written = padName(chosenPad);
    else if (isKit(current) && !isKick(current))
        written = "Pad " + std::to_string(chosenPad + 1);
    else
        for (const int note : here().notes)
            written += (written.empty() ? "" : "  ") + noteName(note);
    s.rightInfo = written;
    if (stepTab == 0) {
        StepEvent event = draft;
        const bool there = heldStep >= 0 && eventAtStep(heldStep, event);
        const int step = there ? heldStep : -1;
        s.right = there ? "PAS " + std::to_string(heldStep % Steps + 1) : "PROCHAINS PAS";
        const bool drums = !melodic() || (isKit(current) && !isKick(current));
        s.knobs[0] = choice(drums ? "SON" : "NOTE", cut(written, 14), .5, [this, step, drums](int way) {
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
        s.knobs[1] = choice("FORCE", std::to_string(event.velocity), event.velocity / 127.,
                            [this, step](int way) { editStep(step, [&](StepEvent& e) { e.velocity = std::clamp(e.velocity + way * 2, 1, 127); }); });
        s.knobs[2] = choice("DURÉE", std::to_string(event.length) + (event.length > 1 ? " pas" : " pas"), (event.length - 1) / 15.,
                            [this, step](int way) { editStep(step, [&](StepEvent& e) { e.length = std::clamp(e.length + way, 1, 16); }); });
        s.knobs[3] = choice("CHANCE", std::to_string(event.probability) + " %", event.probability / 100.,
                            [this, step](int way) { editStep(step, [&](StepEvent& e) { e.probability = std::clamp(e.probability + way * 5, 0, 100); }); });
        s.knobs[4] = choice("CONDITION", conditionName(event.condition), event.condition / double(ConditionCount - 1),
                            [this, step](int way) { editStep(step, [&](StepEvent& e) { e.condition = std::clamp(e.condition + way, 0, ConditionCount - 1); }); });
        s.knobs[5] = choice("DÉCALAGE", std::to_string(event.timingOffset) + " %", (event.timingOffset + 50) / 100.,
                            [this, step](int way) { editStep(step, [&](StepEvent& e) { e.timingOffset = std::clamp(e.timingOffset + way * 2, -50, 50); }); });
        s.knobs[6] = choice("ROULEMENT", "x" + std::to_string(event.ratchet), (event.ratchet - 1) / 7.,
                            [this, step](int way) { editStep(step, [&](StepEvent& e) { e.ratchet = std::clamp(e.ratchet + way, 1, 8); }); });
        bool slide = false;
        int locks = 0;
        for (const auto& lock : rack.motion(current).locks[size_t(shown->sequence)])
            if (lock.step == step) {
                slide = slide || lock.slide;
                ++locks;
            }
        if (locks)
            s.knobs[7] = choice("GLISSER", slide ? "Oui" : "Non", slide, [this, step, slide](int) {
                heldStepUsed = true;
                rack.editMotion(current, [&](TrackMotion& motion) {
                    for (auto& lock : motion.locks[size_t(shown->sequence)])
                        if (lock.step == step)
                            lock.slide = !slide;
                });
            });
        auto& tiles = s.panels[1];
        tiles.type = Panel::Tiles;
        tiles.rows.resize(Pads);
        tiles.colours.resize(Pads);
        const auto motion = rack.motion(current);
        for (int pad = 0; pad < Pads; ++pad) {
            const int at = shown->viewBar * Steps + pad;
            StepEvent one;
            const bool full = eventAtStep(at, one);
            int count = 0;
            for (const auto& lock : motion.locks[size_t(shown->sequence)])
                count += lock.step == at;
            for (const auto& lock : sequence().padLocks)
                count += lock.step == at && lock.pad == chosenPad;
            tiles.rows[size_t(tileOf(pad))] = {std::to_string(pad + 1), one.condition && full ? conditionName(one.condition)
                                                                        : count               ? std::to_string(count) + " régl."
                                                                                              : ""};
            bool other = false; // the same step holds other notes: dim, like the pad
            if (melodic() && !full && at < sequence().playedSteps())
                sequence().editMelody().forMelodyNotes(at, [&](int, const StepEvent&) { other = true; });
            tiles.colours[size_t(tileOf(pad))] = at >= sequence().playedSteps() ? 0x151517 : full ? colour() : other ? mix(colour(), Dark, .65) : Dark;
            if (shown->playing && shown->playBar == shown->viewBar && shown->step == pad)
                tiles.playing = tileOf(pad);
        }
        if (heldStep >= 0)
            tiles.selected = tileOf(heldStep % Steps);
        s.help = melodic() ? "Tu écris la dernière note jouée. Encodeur haut et bas : une autre note. Tiens un pas et tourne un potard : ce pas seulement."
                           : "Les 16 pads sont les 16 pas de ce son. Éteint, c'est vide. Tiens un pas et tourne un potard : ce pas seulement. PLUG-IN : tous les réglages.";
    } else if (stepTab == 1) {
        s.right = "PISTE";
        const int length = sequence().playedSteps(), all = bars * sequence().meter().stepsPerBar(), which = shown->sequence;
        s.knobs[0] = choice("LONGUEUR", std::to_string(length) + " pas", length / double(all), [this, length, all, which](int way) {
            const int next = std::clamp(length + way, 1, all);
            engine().setSequenceLength(next == all ? 0 : next, which);
            stale = true;
            host.changed();
        });
        s.knobs[1] = choice("MESURES", std::to_string(bars), bars / 16., [this, bars](int way) {
            engine().setSequenceBars(std::clamp(bars + way, 1, 64));
            stale = true;
            host.changed();
        });
        int speed = 4;
        for (size_t index = 0; index < Speeds.size(); ++index)
            if (std::abs(Speeds[index].value - tracks[size_t(current)].speed) < .01)
                speed = int(index);
        s.knobs[2] = choice("VITESSE", current ? Speeds[size_t(speed)].name : "x1 (guide)", speed / 8., [this, speed](int way) {
            if (!current) {
                say("La piste A mène le tempo : elle reste à x1.");
                return;
            }
            rack.setSpeed(current, Speeds[size_t(std::clamp(speed + way, 0, int(Speeds.size()) - 1))].value);
            host.changed();
        });
        const int swing = sequence().swing;
        s.knobs[3] = choice("SWING", std::to_string(swing) + " %", (swing - 50) / 25., [this, swing](int way) {
            engine().setSequenceSwing(std::clamp(swing + way, 50, 75));
            stale = true;
            host.changed();
        });
        s.panels[1].type = Panel::Bars;
        s.panels[1].rows = {{"Cette piste", std::to_string(length) + " pas " + (current ? Speeds[size_t(speed)].name : "x1")}, {"Une mesure", "16 pas"}};
        s.panels[1].values = {std::min(1., length / 64.), .25};
        s.help = "Chaque piste a sa longueur et sa vitesse. 13 pas contre 16 : le motif met 13 mesures à retomber pareil.";
    } else if (stepTab == 2) {
        s.right = "LFO DE LA PISTE";
        const auto lfo = rack.motion(current).lfo;
        const auto edit = [this](const std::function<void(TrackLfo&)>& job) {
            rack.editMotion(current, [&](TrackMotion& motion) { job(motion.lfo); });
            host.changed();
        };
        s.knobs[0] = choice("ONDE", lfoWaveName(lfo.wave), int(lfo.wave) / double(int(LfoWave::Count) - 1), [edit](int way) {
            edit([&](TrackLfo& l) { l.wave = LfoWave(std::clamp(int(l.wave) + way, 0, int(LfoWave::Count) - 1)); });
        });
        s.knobs[1] = choice("VITESSE", lfoSpeedName(lfo.speed), lfo.speed / double(LfoSpeeds - 1),
                            [edit](int way) { edit([&](TrackLfo& l) { l.speed = std::clamp(l.speed + way, 0, LfoSpeeds - 1); }); });
        s.knobs[2] = choice("CIBLE", cut(targetLabel(lfo.target), 14), 0., [this, edit, lfo](int way) {
            const auto next = nextTarget(lfo.target, way);
            edit([&](TrackLfo& l) { l.target = next; });
        });
        s.knobs[3] = number("PROFONDEUR", percent(lfo.depth), (lfo.depth + 1.) * .5,
                            [edit](double turns) { edit([&](TrackLfo& l) { l.depth = std::clamp(l.depth + turns * 2., -1., 1.); }); });
        s.knobs[4] = choice("DÉPART", lfoModeName(lfo.mode), int(lfo.mode) / 2., [edit](int way) {
            edit([&](TrackLfo& l) { l.mode = LfoMode(std::clamp(int(l.mode) + way, 0, int(LfoMode::Count) - 1)); });
        });
        s.panels[1].type = Panel::Curve;
        CurveData wave;
        for (int index = 0; index < CurvePoints; ++index)
            wave[size_t(index)] = float(.5 + .5 * lfo.depth * lfoValue(lfo.wave, index * 2. / CurvePoints, uint32_t(index * 2 / CurvePoints)));
        s.panels[1].curves = {wave};
        s.help = "Le LFO de la piste. Tourne d'abord le potard que tu veux faire bouger : il devient la première cible.";
    } else {
        const auto motion = rack.motion(current);
        s.soft[4] = "RETENIR A";
        s.soft[5] = "RETENIR B";
        s.soft[6] = "VIDER A";
        s.soft[7] = "VIDER B";
        s.right = "SCÈNES DE LA PISTE";
        s.knobs[0] = choice("SCÈNE A", std::to_string(motion.sceneA + 1), motion.sceneA / 7., [this](int way) {
            rack.editMotion(current, [&](TrackMotion& m) { m.sceneA = std::clamp(m.sceneA + way, 0, MotionScenes - 1); });
        });
        s.knobs[1] = choice("SCÈNE B", std::to_string(motion.sceneB + 1), motion.sceneB / 7., [this](int way) {
            rack.editMotion(current, [&](TrackMotion& m) { m.sceneB = std::clamp(m.sceneB + way, 0, MotionScenes - 1); });
        });
        s.knobs[2] = number("GLISSER", percent(motion.blend), motion.blend, [this](double turns) {
            rack.editMotion(current, [&](TrackMotion& m) { m.blend = std::clamp(m.blend + turns, 0., 1.); });
        });
        std::vector<Row> rows;
        for (const auto& value : motion.scenes[size_t(motion.sceneA)].values) {
            double other = value.value;
            for (const auto& second : motion.scenes[size_t(motion.sceneB)].values)
                if (second.target == value.target)
                    other = second.value;
            rows.push_back({targetLabel(value.target), rack.targetValue(current, value.target, value.value) + "  >  " +
                                                           rack.targetValue(current, value.target, other)});
        }
        if (rows.empty()) {
            s.panels[1].type = Panel::Words;
            s.panels[1].text = "Règle ton son : RETENIR A.\nChange-le : RETENIR B.\nLa bande tactile glisse de l'un à l'autre.";
        } else
            s.panels[1] = list(rows, -1);
        s.help = "Deux états de ta machine, et la bande tactile glisse de l'un à l'autre. C'est le crossfader de KINETAKT.";
    }
    return s;
}
Facade::Screens Facade::curves() {
    Screens s;
    const auto motion = rack.motion(current);
    const auto& now = motion.curves[size_t(lane)];
    s.soft = {"DESSIN", "FORMES", "MOTS", "LIGNES", "‹ LIGNE", "LIGNE ›", "VARIER", now.locked ? "VERROUILLÉE" : "VERROU"};
    s.lit = 1u << curveTab | (now.locked ? 128u : 0u);
    s.left = letterOf(current) + "  Ligne " + std::to_string(lane + 1) + " · " + targetLabel(now.target);
    s.leftInfo = barsText(now.bars) + (now.on ? "" : "  éteinte");
    s.panels[0].type = Panel::Curve;
    if (now.data)
        s.panels[0].curves = {*now.data};
    s.panels[0].selected = curveTab == 0 && !shown->playing ? point / 16 : -1;
    s.panels[0].from = shown->playing && now.data ? patternPhase(now.bars) : -1.;
    if (curveTab == 2) {
        std::vector<Row> said;
        std::string word;
        for (const char letter : now.words + " ")
            if (letter == ' ') {
                if (!word.empty())
                    said.push_back({word, ""});
                word.clear();
            } else
                word += letter;
        s.right = "TON MOUVEMENT";
        if (said.empty()) {
            s.panels[1].type = Panel::Words;
            s.panels[1].text = "Frappe des mots sur les pads :\nOuvre, Lent, Oscille, Rapide...";
        } else
            s.panels[1] = list(said, int(said.size()) - 1);
    } else {
        s.right = "8 LIGNES";
        auto& panel = s.panels[1];
        panel.type = Panel::Lanes;
        for (const auto& curve : motion.curves) {
            panel.rows.push_back({targetLabel(curve.target), curve.data ? barsText(curve.bars) + (curve.locked ? " •" : "") : ""});
            CurveData flat;
            flat.fill(.5f);
            panel.curves.push_back(curve.data ? *curve.data : flat);
            panel.values.push_back(curve.data ? (curve.on ? 1. : .4) : 0.);
        }
        panel.selected = lane;
    }
    const int bar = [&] {
        int best = 0;
        for (size_t index = 0; index < CurveBars.size(); ++index)
            if (std::abs(CurveBars[index] - now.bars) < std::abs(CurveBars[size_t(best)] - now.bars))
                best = int(index);
        return best;
    }();
    const auto bars = choice("LONGUEUR", barsText(now.bars), bar / double(CurveBars.size() - 1), [this, bar](int way) {
        editLane([&](Curve& c) { c.bars = CurveBars[size_t(std::clamp(bar + way, 0, int(CurveBars.size()) - 1))]; });
    });
    const auto part = [&](const char* label, double value, double Curve::*field, double low = 0., double high = 1.) {
        return number(label, percent(value), (value - low) / (high - low), [this, field, low, high](double turns) {
            editLane([&](Curve& c) { c.*field = std::clamp(c.*field + turns * (high - low), low, high); });
        });
    };
    const auto target = choice("CIBLE", cut(targetLabel(now.target), 14), 0., [this](int way) {
        const auto next = nextTarget(laneCurve().target, way);
        editLane([&](Curve& c) { c.target = next; });
    });
    if (curveTab == 3)
        s.knobs = {target,
                   choice("ACTIVE", now.on ? "Oui" : "Non", now.on, [this](int) { editLane([](Curve& c) { c.on = !c.on; }); }),
                   bars,
                   part("DÉCALAGE", now.offset, &Curve::offset),
                   part("MINI", now.low, &Curve::low),
                   part("MAXI", now.high, &Curve::high),
                   part("DOSAGE", now.depth, &Curve::depth, -1., 1.),
                   number("LISSAGE", decimal(now.smooth, 0, " ms"), std::sqrt(now.smooth / 500.), [this](double turns) {
                       editLane([&](Curve& c) {
                           const double next = std::clamp(std::sqrt(c.smooth / 500.) + turns, 0., 1.);
                           c.smooth = next * next * 500.;
                       });
                   })};
    else {
        const double height = now.data ? (*now.data)[size_t(point / 16 * 16)] : .5;
        s.knobs = {choice("POINT", std::to_string(point / 16 + 1) + " / 16", point / 256., [this](int way) { point = std::clamp(point / 16 + way, 0, 15) * 16; }),
                   number("HAUTEUR", percent(height), height,
                          [this, height](double turns) {
                              if (laneCurve().locked)
                                  return;
                              const auto aim = usualTarget();
                              editLane([&](Curve& c) {
                                  CurveData data;
                                  if (c.data)
                                      data = *c.data;
                                  else
                                      data.fill(.5f);
                                  setCurvePoint(data, point / 16, std::clamp(height + turns, 0., 1.));
                                  c.data = std::make_shared<const CurveData>(data);
                                  c.words.clear();
                                  if (!c.target)
                                      c.target = aim;
                              });
                          }),
                   target,
                   choice("ARRONDIR", "Tourne", 0.,
                          [this](int way) {
                              if (way > 0 && laneCurve().data && !laneCurve().locked)
                                  editLane([&](Curve& c) { c.data = std::make_shared<const CurveData>(smoothCurve(*c.data, .15)); });
                          }),
                   bars,
                   part("MINI", now.low, &Curve::low),
                   part("MAXI", now.high, &Curve::high),
                   part("DÉCALAGE", now.offset, &Curve::offset)};
    }
    static const char* const help[] = {
        "Un pad, un point : potard 2 pour sa hauteur. Ou laisse tourner et dessine avec le doigt sur la bande tactile.",
        "Seize formes sur les pads. Frappe, elle est sur la ligne. VARIER la fait bouger sans la casser.",
        "Le dictionnaire de Curve Editor, sur les pads. Frappe Ouvre, Lent, puis Oscille, Rapide : la courbe se dessine.",
        "Huit lignes par piste, chacune sa cible et sa longueur. Pads 9 à 16 : allumer ou éteindre."};
    s.help = help[curveTab];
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
    const auto division = shown->repeatDivision;
    s.knobs[0] = choice("GAMME", ScaleNames[size_t(me.scale)], me.scale / 11., [&me](int way) { me.scale = std::clamp(me.scale + way, 0, 11); });
    s.knobs[1] = choice("TONIQUE", NoteNames[size_t(me.root)], me.root / 11., [&me](int way) { me.root = std::clamp(me.root + way, 0, 11); });
    s.knobs[2] = choice("OCTAVE", std::to_string(me.octave - 1), (me.octave + 1) / 8., [&me](int way) { me.octave = std::clamp(me.octave + way, -1, 7); });
    s.knobs[3] = choice("ARPÈGE", "1/" + std::to_string(division), std::log2(division / 4.) / 3., [this, division](int way) {
        engine().setRepeatDivision(std::clamp(way > 0 ? division * 2 : division / 2, 4, 32));
        stale = true;
    });
    s.knobs[4] = choice("FORCE", fixed ? std::to_string(fixed) : "Tes doigts", fixed / 127.,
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
        s.soft = {"‹ FAMILLE", "FAMILLE ›", "ANNULER", listenAlways ? "ÉCOUTE AUTO" : "ÉCOUTE NON", "‹", "›", "MACHINE", "CHARGER"};
        s.lit = listenAlways ? 8u : 0u;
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
    s.soft = {"‹ LIEU", "LIEU ›", "DOSSIER PARENT", listenAlways ? "ÉCOUTE AUTO" : "ÉCOUTE NON", "‹", "›", "MACHINE", "CHARGER"};
    s.lit = listenAlways ? 8u : 0u;
    s.panels[0] = list(places, std::clamp(placeAt, 0, std::max(0, int(places.size()) - 1)));
    if (rows.empty()) {
        s.panels[1].type = Panel::Words;
        s.panels[1].text = "Rien ici.\nMets tes sons sur une clé USB ou une carte SD, dans un dossier « LABS ONE ».";
    } else
        s.panels[1] = list(rows, listAt);
    s.left = letterOf(current) + (isKick(current) ? "  Pad " + std::to_string(chosenPad + 1) + " · " + padName(chosenPad) : "  " + tracks[size_t(current)].name);
    const auto slash = folder.find_last_of("/\\");
    s.right = slash == std::string::npos ? folder : folder.substr(slash + 1);
    s.rightInfo = std::to_string(rows.empty() ? 0 : listAt + 1) + " / " + std::to_string(rows.size());
    s.knobs[7] = choice("FICHIER", std::to_string(listAt + 1), listAt / double(std::max<size_t>(1, rows.size())), [this](int way) { tryEntry(way); });
    s.help = "Frappe un pad pour le choisir, tourne pour écouter, CHARGER pour poser le son dessus.";
    return s;
}
Facade::Screens Facade::arranger() {
    Screens s;
    s.colour = White;
    s.lit = 1u << arrangerTab;
    if (!arrangerTab) {
        s.soft = {"IDÉES", "MORCEAU", "", "", "", "", "", "LANCER"};
        const int top = std::clamp(songAt - 1, 0, Sequences - 4);
        for (int screen = 0; screen < 2; ++screen) {
            auto& tiles = s.panels[size_t(screen)];
            tiles.type = Panel::Tiles;
            tiles.rows.resize(Pads);
            tiles.colours.resize(Pads);
            for (int column = 0; column < 4; ++column) {
                const int track = screen * 4 + column;
                std::unique_ptr<Snapshot> other;
                if (used(track) && track != current) {
                    other = std::make_unique<Snapshot>();
                    rack.engine(track).snapshotInto(*other);
                }
                const auto& view = other ? *other : *shown;
                for (int row = 0; row < 4; ++row) {
                    const int index = top + row;
                    const bool full = used(track) && filled(view.sequences[size_t(index)]);
                    const size_t at = size_t(row * 4 + column);
                    tiles.rows[at] = {letterOf(track) + std::to_string(index + 1),
                                      status[size_t(track)].queued == index ? "attend" : used(track) && status[size_t(track)].sequence == index ? "joue" : ""};
                    tiles.colours[at] = !used(track) ? 0x151517 : full ? trackColour(track) : Dark;
                }
            }
            tiles.first = songAt - top; // the line that LANCER plays
            tiles.selected = -2;
        }
        s.left = "IDÉES · scène " + std::to_string(songAt + 1);
        s.right = "PISTES E à H";
        s.knobs[0] = choice("SCÈNE", std::to_string(songAt + 1), songAt / 15., [this](int way) { songAt = std::clamp(songAt + way, 0, Sequences - 1); });
        s.help = "Chaque colonne est une piste, chaque ligne une scène. LANCER fait partir toute la ligne au bon moment.";
        return s;
    }
    s.soft = {"IDÉES", "MORCEAU", "AJOUTER", "RETIRER", "‹", "›", "VIDER", "JOUER"};
    std::vector<Row> rows;
    int total = 0;
    for (int index = 0; index < shown->songLength; ++index) {
        const auto& step = shown->song[size_t(index)];
        rows.push_back({std::to_string(index + 1) + ".  Scène " + std::to_string(step.sequence + 1),
                        "x" + std::to_string(step.repeats) + (shown->songPlaying && shown->songPosition == index ? "  ›" : "")});
        total += step.repeats * shown->sequences[size_t(step.sequence)].bars;
    }
    songAt = std::clamp(songAt, 0, std::max(0, shown->songLength - 1));
    if (rows.empty()) {
        s.panels[0].type = Panel::Words;
        s.panels[0].text = "Morceau vide.\nAJOUTER met une scène au bout.";
    } else
        s.panels[0] = list(rows, songAt);
    s.panels[1].type = Panel::Bars;
    for (int index = 0; index < std::min(7, shown->songLength); ++index) {
        const auto& step = shown->song[size_t(index)];
        s.panels[1].rows.push_back({"Scène " + std::to_string(step.sequence + 1), std::to_string(step.repeats * shown->sequences[size_t(step.sequence)].bars) + " mes."});
        s.panels[1].values.push_back(step.repeats * shown->sequences[size_t(step.sequence)].bars / double(std::max(1, total)));
    }
    s.left = "MORCEAU";
    s.right = std::to_string(total) + " MESURES";
    if (shown->songLength) {
        const auto step = shown->song[size_t(songAt)];
        s.knobs[0] = choice("SCÈNE", std::to_string(step.sequence + 1), step.sequence / 15., [this, step](int way) {
            rack.conductor().editSongStep(songAt, std::clamp(step.sequence + way, 0, Sequences - 1), step.repeats);
            stale = true;
            host.changed();
        });
        s.knobs[1] = choice("FOIS", std::to_string(step.repeats), step.repeats / 32., [this, step](int way) {
            rack.conductor().editSongStep(songAt, step.sequence, std::clamp(step.repeats + way, 1, 99));
            stale = true;
            host.changed();
        });
    }
    s.help = "Les scènes mises bout à bout. Potard 1 la scène, potard 2 combien de fois.";
    return s;
}
Facade::Screens Facade::scene() {
    Screens s;
    s.colour = White;
    s.soft = {"SCÈNE", "", "AU MORCEAU", "DOUBLER", "", "VIDER", "", ""};
    s.lit = 1;
    s.left = "SCÈNES";
    s.right = "TOUTES LES PISTES";
    std::vector<Row> rows;
    for (int track = 0; track < Tracks; ++track)
        if (used(track))
            rows.push_back({letterOf(track) + "  " + tracks[size_t(track)].name, "pattern " + std::to_string(status[size_t(track)].sequence + 1)});
    s.panels[0] = list(rows, -1);
    auto& tiles = s.panels[1];
    tiles.type = Panel::Tiles;
    tiles.rows.resize(Pads);
    tiles.colours.resize(Pads);
    for (int pad = 0; pad < Pads; ++pad) {
        tiles.rows[size_t(tileOf(pad))] = {"Scène " + std::to_string(pad + 1), shown->queuedSequence == pad ? "attend" : ""};
        tiles.colours[size_t(tileOf(pad))] = pad == shown->sequence ? White : padsOfPattern(pad) ? mix(White, Dark, .6) : Dark;
    }
    tiles.selected = tileOf(shown->sequence);
    s.help = "Tiens SCENE et frappe un pad : toutes les pistes passent à cette scène au bon moment.";
    return s;
}
Facade::Screens Facade::pattern() {
    Screens s;
    s.soft = {"PATTERN", "VIDER", "DOUBLER", "DUPLIQUER", "", "", "", ""};
    s.lit = 1;
    s.right = "PATTERNS DE LA PISTE";
    const int bars = sequence().bars, length = sequence().playedSteps();
    s.panels[0] = noteGrid();
    auto& tiles = s.panels[1];
    tiles.type = Panel::Tiles;
    tiles.rows.resize(Pads);
    tiles.colours.resize(Pads);
    for (int pad = 0; pad < Pads; ++pad) {
        tiles.rows[size_t(tileOf(pad))] = {std::to_string(pad + 1), shown->queuedSequence == pad ? "attend"
                                                                    : padsOfPattern(pad)       ? std::to_string(shown->sequences[size_t(pad)].bars) + " mes."
                                                                                               : ""};
        tiles.colours[size_t(tileOf(pad))] = pad == shown->sequence ? colour() : padsOfPattern(pad) ? mix(colour(), Dark, .6) : Dark;
    }
    tiles.selected = tileOf(shown->sequence);
    s.knobs[0] = choice("PATTERN", std::to_string(shown->sequence + 1), shown->sequence / 15., [this](int way) { patternPad(std::clamp(shown->sequence + way, 0, Sequences - 1)); });
    s.knobs[3] = choice("LONGUEUR", std::to_string(bars) + " mes.", bars / 16., [this, bars](int way) {
        engine().setSequenceBars(std::clamp(bars + way, 1, 64));
        stale = true;
        host.changed();
    });
    const int all = bars * sequence().meter().stepsPerBar();
    s.knobs[4] = choice("PAS", std::to_string(length), length / double(all), [this, length, all](int way) {
        const int next = std::clamp(length + way, 1, all);
        engine().setSequenceLength(next == all ? 0 : next, shown->sequence);
        stale = true;
        host.changed();
    });
    s.help = "Tiens PATTERN et frappe un pad : le pattern de cette piste. DUPLICATE tenu : copier l'un dans l'autre.";
    return s;
}
Facade::Screens Facade::events() {
    Screens s;
    const auto places = eventPlaces();
    const int count = int(places.size());
    eventAt = std::clamp(eventAt, -1, count - 1);
    s.soft = {"NOTES", "TOUTES", "", "", "‹", "›", "", "EFFACER"};
    s.lit = 1u | (eventAt < 0 ? 2u : 0u);
    s.right = eventAt < 0 ? "TOUTES LES NOTES" : "UNE NOTE";
    s.rightInfo = eventAt < 0 ? std::to_string(count) : std::to_string(eventAt + 1) + " / " + std::to_string(count);
    s.panels[0] = noteGrid();
    s.panels[1].type = Panel::Bars;
    s.panels[1].columns = 1; // drawn upright
    double velocity = 0., length = 0., chance = 0.;
    int ratchet = 1, chosen = 0;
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
            chance += event.probability;
            ratchet = event.ratchet;
            ++chosen;
        }
    }
    s.panels[1].selected = eventAt;
    if (chosen) {
        velocity /= chosen;
        length /= chosen;
        chance /= chosen;
        const auto edit = [this](const std::function<void(StepEvent&)>& job) {
            remember(false);
            editEvents([&](int, int&, StepEvent& event) { job(event); });
        };
        s.knobs[0] = choice("FORCE", decimal(velocity, 0), velocity / 127., [edit](int way) { edit([&](StepEvent& e) { e.velocity = std::clamp(e.velocity + way * 2, 1, 127); }); });
        if (melodic() && !(isKit(current) && !isKick(current)))
            s.knobs[1] = choice("HAUTEUR", eventAt < 0 ? "Tourne" : noteName(places[size_t(eventAt)].note), .5, [this](int way) {
                remember(false);
                editEvents([&](int, int& note, StepEvent&) { note = std::clamp(note + way, 0, 127); }, true);
            });
        s.knobs[2] = choice("DURÉE", decimal(length, 0, " pas"), length / 16., [edit](int way) { edit([&](StepEvent& e) { e.length = std::clamp(e.length + way, 1, 16); }); });
        s.knobs[3] = choice("CHANCE", decimal(chance, 0, " %"), chance / 100., [edit](int way) { edit([&](StepEvent& e) { e.probability = std::clamp(e.probability + way * 5, 0, 100); }); });
        s.knobs[4] = choice("ROULEMENT", "x" + std::to_string(ratchet), (ratchet - 1) / 7., [edit](int way) { edit([&](StepEvent& e) { e.ratchet = std::clamp(e.ratchet + way, 1, 8); }); });
        s.knobs[5] = choice("DÉCALAGE", "Tourne", .5, [edit](int way) { edit([&](StepEvent& e) { e.timingOffset = std::clamp(e.timingOffset + way * 2, -50, 50); }); });
    }
    s.help = "Les potards changent ensemble toutes les notes de ce son. L'encodeur en choisit une seule.";
    return s;
}
Facade::Screens Facade::variations() {
    Screens s;
    s.soft = {"HUMAIN", "HASARD", isKick(current) && !melodic() ? "KICK" : "", "", "", "", "ANNULER", "APPLIQUER"};
    s.lit = 1u << variationKind;
    s.right = "VARIATION";
    s.panels[0] = noteGrid();
    static const char* const names[] = {"FORCE MINI", "FORCE MAXI", "DÉCALAGE", "", "DENSITÉ", "ACCIDENTS", "ROULEMENTS", ""};
    for (int index = 0; index < 7; ++index) {
        const bool wanted = names[index][0] && (variationKind == 0 ? index < 3 : variationKind == 2 ? index == 4 : index != 2);
        if (wanted)
            s.knobs[size_t(index)] = number(names[index], percent(variation[size_t(index)]), variation[size_t(index)],
                                            [this, index](double turns) { variation[size_t(index)] = std::clamp(variation[size_t(index)] + turns, 0., 1.); });
    }
    static const char* const texts[] = {"HUMAIN\nLes mêmes notes, avec des forces et des retards qui respirent.",
                                        "HASARD\nD'autres notes, dans ta gamme, avec la densité que tu règles.",
                                        "KICK\nTon rythme, avec des coups légers en plus entre les autres."};
    s.panels[1].type = Panel::Words;
    s.panels[1].text = texts[std::clamp(variationKind, 0, 2)];
    s.help = "APPLIQUER change le pattern, ANNULER le rend comme avant. SHIFT + VARIATION : les pages du module sur les pads.";
    return s;
}
Facade::Screens Facade::pagesOnPads() {
    Screens s;
    const auto item = stopHere();
    const auto all = stops();
    s.soft = {"RETOUR", "", "", "", stop > 0 ? "‹" : "", stop + 1 < int(all.size()) ? cut(all[size_t(stop) + 1].name, 12) + " ›" : "", "", ""};
    s.knobs = plugKnobs(item);
    s.panels[0] = chainPanel();
    auto& tiles = s.panels[1];
    tiles.type = Panel::Tiles;
    tiles.rows.resize(Pads);
    tiles.colours.assign(Pads, 0x151517);
    static const char* const kick[] = {"Son", "Enveloppe", "Filtre", "LFO", "Couches", "Lecture"};
    for (int index = 0; index < std::min(Pads, item.pageCount); ++index) {
        std::string name = item.kind == Stop::Section ? item.device->pages()[size_t(item.pages[size_t(index)])].name
                           : (item.kind == Stop::PadPage || item.kind == Stop::Sample) && index < 6 ? kick[index]
                                                                                                    : "Page " + std::to_string(index + 1);
        tiles.rows[size_t(tileOf(index))] = {name, ""};
        tiles.colours[size_t(tileOf(index))] = mix(colour(), Dark, .6);
    }
    tiles.selected = page < Pads ? tileOf(page) : -1;
    s.right = "PAGES · " + stopName(item);
    s.rightInfo = std::to_string(item.pageCount);
    s.help = "Toutes les pages du module sur les pads. Un pad, et tu y es.";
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
    s.soft = {"PROJETS", "SORTIR", "", "", "NOUVEAU", fileSide ? "FAIRE" : "OUVRIR", "COPIE", "ENREGISTRER"};
    s.lit = 1u << fileSide;
    std::vector<Row> rows;
    for (const auto& project : projectsShown)
        rows.push_back({project.name, ""});
    const std::vector<Row> ways = {{"Exporter le morceau", "WAV"}, {"Exporter chaque piste", "WAV"}, {host.leaveName(), ""}, {"Éteindre la machine", ""}};
    projectAt = std::clamp(projectAt, 0, std::max(0, int(fileSide ? ways.size() : rows.size()) - 1));
    if (rows.empty()) {
        s.panels[0].type = Panel::Words;
        s.panels[0].text = "Aucun projet encore.\nENREGISTRER garde celui-ci.";
    } else
        s.panels[0] = list(rows, fileSide ? -1 : projectAt);
    s.panels[1] = list(ways, fileSide ? projectAt : -1);
    s.left = "PROJETS";
    s.right = "SORTIR";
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
    s.help = "La charge de chaque piste, en part d'un cœur. LOCK + sa lettre la gèle et rend la place.";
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
    const bool held1 = down[size_t(target)];
    if (target >= Button::GroupA && target <= Button::GroupH) {
        const int index = int(target) - int(Button::GroupA);
        if (!used(index))
            return {White, index == current ? Lamp::Dim : Lamp::Off};
        const auto& me = tracks[size_t(index)];
        if (status[size_t(index)].freeze == FreezeState::Working)
            return {Ice, Lamp::Flash};
        if (lockLatch)
            return {Ice, Lamp::Flash};
        return {me.frozen ? Ice : trackColour(index), me.mute && index != current ? Lamp::Off : index == current ? Lamp::Bright : Lamp::Dim};
    }
    switch (target) {
    case Button::Channel: return white(mode == View::Channel);
    case Button::Plugin: return white(mode == View::Plug);
    case Button::Ideas: return white(mode == View::Arranger);
    case Button::Mixer: return white(mode == View::Mixer);
    case Button::Browser: return white(mode == View::Browser || mode == View::Machine);
    case Button::FileSave: return white(mode == View::File);
    case Button::Settings: return white(mode == View::Settings);
    case Button::Auto: return held1 ? Lamp{Red, Lamp::Bright} : white(mode == View::Curves);
    case Button::Macro: return white(mode == View::Macro || held1);
    case Button::Volume:
    case Button::Swing:
    case Button::Tempo: return white(encoderRole == target);
    case Button::NoteRepeat: return white(shown->noteRepeat);
    case Button::Pitch:
    case Button::Mod:
    case Button::Perform:
    case Button::Notes: return white(stripRole == target);
    case Button::Lock: return lockLatch ? Lamp{White, Lamp::Flash} : white(false);
    case Button::PlayPause: return white(shown->playing);
    case Button::Record: return {White, recordArmed ? (shown->playing ? Lamp::Bright : Lamp::Flash) : Lamp::Dim};
    case Button::Follow: return white(follow);
    case Button::Shift: return white(shift);
    case Button::FixedVelocity: return white(fixed > 0 || sixteenVelocities);
    case Button::PadMode: return white(pads == PadMode::Pads);
    case Button::Keyboard: return white(pads == PadMode::Keys);
    case Button::Chords: return white(pads == PadMode::Chords);
    case Button::Step: return white(pads == PadMode::Step);
    case Button::Scene: return white(mode == View::Scene);
    case Button::Pattern: return white(mode == View::Pattern);
    case Button::Events: return white(mode == View::Events);
    case Button::Variation: return white(mode == View::Variation || mode == View::Pages);
    case Button::Tap: return {White, shown->metronome.mode != MetronomeMode::Off && shown->playing && shown->step % 4 == 0 ? Lamp::Bright : Lamp::Dim};
    case Button::ScreenA:
    case Button::ScreenB:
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
    case View::Curves: {
        const auto motion = rack.motion(current);
        if (curveTab == 1)
            return curveShapeName(pad);
        if (curveTab == 2)
            return pad < CurveWords ? curveWord(pad) : pad == 12 ? "Varier" : pad == 13 ? "Effacer mot" : pad == 14 ? "Tout vider" : "Redire";
        if (curveTab == 3)
            return pad < CurveLanes ? targetLabel(motion.curves[size_t(pad)].target) : motion.curves[size_t(pad - CurveLanes)].on ? "Allumée" : "Éteinte";
        const auto& now = motion.curves[size_t(lane)];
        return now.data ? percent((*now.data)[size_t(pad * 16)]) : "";
    }
    case View::Pages: {
        const auto item = stopHere();
        return pad < item.pageCount && item.kind == Stop::Section ? item.device->pages()[size_t(item.pages[size_t(pad)])].name
               : pad < item.pageCount                             ? "Page " + std::to_string(pad + 1)
                                                                  : "";
    }
    case View::Pattern: return "Pattern " + std::to_string(pad + 1);
    case View::Scene: return "Scène " + std::to_string(pad + 1);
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
    case View::Curves: {
        const auto motion = rack.motion(current);
        const auto& now = motion.curves[size_t(lane)];
        if (curveTab == 0)
            return {own, point / 16 == pad ? Lamp::Bright : now.data ? Lamp::Dim : Lamp::Off};
        if (curveTab == 3)
            return pad < CurveLanes ? Lamp{own, pad == lane ? Lamp::Bright : motion.curves[size_t(pad)].data ? Lamp::Dim : Lamp::Off}
                                    : Lamp{White, motion.curves[size_t(pad - CurveLanes)].data && motion.curves[size_t(pad - CurveLanes)].on ? Lamp::Bright : Lamp::Off};
        if (curveTab == 2)
            return {pad < 5 ? own : White, flash ? Lamp::Bright : Lamp::Dim};
        return {own, flash ? Lamp::Bright : Lamp::Dim};
    }
    case View::Pages: {
        const auto item = stopHere();
        return {own, pad == page ? Lamp::Bright : pad < item.pageCount ? Lamp::Dim : Lamp::Off};
    }
    case View::Pattern:
        return {own, shown->queuedSequence == pad ? Lamp::Flash : shown->sequence == pad ? Lamp::Bright : padsOfPattern(pad) ? Lamp::Dim : Lamp::Off};
    case View::Scene:
        return {White, shown->queuedSequence == pad ? Lamp::Flash : shown->sequence == pad ? Lamp::Bright : padsOfPattern(pad) ? Lamp::Dim : Lamp::Off};
    default: break;
    }
    if (!used(current))
        return {};
    if (pads == PadMode::Step) {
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
    const auto motion = rack.motion(current);
    if (mode == View::Curves) {
        const auto& now = motion.curves[size_t(lane)];
        const double value = now.data ? curveAt(*now.data, shown->playing ? patternPhase(now.bars) : point / 256.) : 0.;
        return {colour(), now.data && position <= value ? Lamp::Bright : Lamp::Off};
    }
    if (stripRole == Button::Perform || (mode == View::Step && stepTab == 3))
        return {colour(), position <= motion.blend ? Lamp::Bright : Lamp::Dim};
    if (stripRole == Button::Pitch)
        return {White, std::abs(position - .5) < .03 ? Lamp::Bright : Lamp::Off};
    if (stripRole != Button::Count)
        return {White, Lamp::Dim};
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
    void curve(double x, double y, double w, double h, const CurveData& data, uint32_t colour, double width, int step = 2) {
        std::vector<std::pair<double, double>> line;
        for (int index = 0; index < CurvePoints; index += step)
            line.push_back({x + w * index / double(CurvePoints - 1), y + h - h * data[size_t(index)]});
        line.push_back({x + w, y + h - h * data[CurvePoints - 1]});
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
    pen.words(11, 24, info.empty() ? 460 : 300, 21, title, 13.5, White, true);
    pen.words(300, 24, 172, 21, info, 12, Muted, false, Canvas::Right);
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
        canvas.fill(X + panel.from * (W - 2), Y, 2, H, White);
        canvas.fill(X + panel.to * (W - 2), Y, 2, H, White);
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
    case Panel::Curve: {
        canvas.fill(X, Y, W, H, Panel1);
        for (int index = 0; index < 16; ++index)
            canvas.fill(X + W * index / 16., Y, 1, H, index % 4 ? 0x1f1f23 : Line);
        if (panel.curves.empty())
            pen.words(X + 20, Y + 60, W - 40, 30, "Ligne vide. Frappe un pad, ou pose le doigt sur la bande.", 13, Muted, false, Canvas::Centre);
        else
            pen.curve(X, Y + 5, W, H - 10, panel.curves[0], own, 2.5, 1);
        if (panel.selected >= 0)
            canvas.fill(X + W * panel.selected / 16., Y, 2, H, White);
        if (panel.from >= 0. && !panel.curves.empty() && panel.selected < 0)
            canvas.fill(X + W * panel.from, Y, 2, H, White);
        break;
    }
    case Panel::Lanes:
        for (size_t index = 0; index < panel.rows.size(); ++index) {
            const double y = Y + double(index) * 19.7;
            const bool chosen = int(index) == panel.selected;
            canvas.fill(X, y, W, 18.5, chosen ? own : Panel1);
            pen.words(X + 5, y, 118, 18, std::to_string(index + 1) + "  " + panel.rows[index].left, 11.5, chosen ? Ink : White, chosen);
            if (panel.values[index] > 0.)
                pen.curve(X + 128, y + 2, 260, 14, panel.curves[index], chosen ? Ink : mix(own, Back, 1. - panel.values[index]), 1.6, 4);
            pen.words(X + 392, y, 72, 18, panel.rows[index].right, 11, chosen ? Ink : Muted, false, Canvas::Right);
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

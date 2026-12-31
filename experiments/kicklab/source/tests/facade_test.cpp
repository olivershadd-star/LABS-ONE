// SPDX-License-Identifier: AGPL-3.0-or-later
// The facade without any window: every button on every kind of track, then a
// long random session, then the gestures of the plan.
//   LabsOne-Facade-Test <cartridges or -> <demo kit> <folder to write in>
#include "facade.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <random>
#include <set>
#include <thread>
using namespace lab;
namespace fs = std::filesystem;
using B = Facade::Button;
using V = Facade::View;
static int failures = 0;
#define CHECK(condition)                                                                                       \
    do {                                                                                                       \
        if (!(condition)) {                                                                                    \
            std::printf("ÉCHEC %s:%d  %s\n", __FILE__, __LINE__, #condition);                                  \
            ++failures;                                                                                        \
        }                                                                                                      \
    } while (0)

struct Paper final : Canvas {
    int marks = 0, outside = 0;
    std::string all;
    void fill(double x, double y, double w, double h, uint32_t) override {
        ++marks;
        if (!(x >= -.5 && y >= -.5 && x + w <= 480.5 && y + h <= 272.5 && w >= 0. && h >= -1e-6))
            ++outside;
    }
    void lines(const std::vector<std::pair<double, double>>& points, uint32_t, double) override {
        ++marks;
        for (const auto& [x, y] : points)
            if (!(x >= -.5 && y >= -.5 && x <= 480.5 && y <= 272.5))
                ++outside;
    }
    void text(double x, double y, double w, double h, const std::string& words, double, uint32_t, bool, Align) override {
        ++marks;
        if (!(x >= -.5 && y >= -.5 && x + w <= 480.5 && y + h <= 273.) || words.empty())
            outside += !words.empty();
        all += words + "\n";
    }
};
struct Owner final : FacadeHost {
    fs::path work, kit;
    int saved = 0, dirty = 0;
    void changed() override { ++dirty; }
    bool fileJob(FileJob job, const std::string&) override { return saved += job == SaveProject, true; }
    std::vector<HostPlace> projects() override { return {{"Un", "un"}, {"Deux", "deux"}}; }
    std::vector<HostPlace> places() override { return {{"Kit", kit.u8string()}, {"Travail", work.u8string()}}; }
    std::string takeFolder() override { return (work / "prises").u8string(); }
    std::vector<HostPlace> takes() override {
        std::vector<HostPlace> all;
        std::error_code problem;
        for (const auto& file : fs::directory_iterator(work / "prises", problem))
            if (file.is_regular_file())
                all.push_back({file.path().stem().u8string(), file.path().u8string()});
        return all;
    }
    std::vector<HostSetting> settings(int) override { return {{"Un réglage", "1", [](int) {}}, {"Un texte", "2", nullptr}}; }
    bool askName(const std::string&, std::string& name) override { return name = "Essai", true; }
};
struct Desk {
    Rack rack;
    Owner owner;
    std::unique_ptr<Facade> face;
    std::string seen;
    explicit Desk(const fs::path& kit, const fs::path& work) {
        owner.kit = kit;
        owner.work = work;
        fs::create_directories(work / "prises");
        fs::create_directories(work / "bounces");
        rack.setFolders((work / "bounces").u8string(), (work / "prises").u8string());
        std::string error;
        int pad = 0;
        for (const char* name : {"01-Kick.wav", "02-Snare.wav", "03-Closed-Hat.wav", "04-Open-Hat.wav"})
            rack.conductor().load(pad++, (kit / name).u8string(), error);
        face = std::make_unique<Facade>(rack, owner);
    }
    void press(B button) {
        face->button(button, true);
        face->button(button, false);
    }
    void with(B held, B button) {
        face->button(held, true);
        press(button);
        face->button(held, false);
    }
    void hit(int pad, int velocity = 100) {
        face->pad(pad, velocity);
        face->pad(pad, 0);
    }
    void look(const char* where) {
        Paper paper;
        face->tick();
        face->paint(paper, 0);
        face->paint(paper, 1);
        seen = paper.all;
        if (paper.outside || paper.marks < 4) {
            std::printf("ÉCHEC dessin hors de l'écran (%d) : %s\n", paper.outside, where);
            ++failures;
        }
        for (int index = 0; index < int(B::Count); ++index)
            face->lamp(B(index));
        for (int pad = 0; pad < Pads; ++pad) {
            face->padLamp(pad);
            face->padText(pad);
        }
        for (int part = 0; part < 25; ++part)
            face->stripLamp(part / 24.);
        if (face->help().empty())
            std::printf("ÉCHEC sans aide : %s\n", where), ++failures;
    }
    bool shows(const std::string& text) {
        look("shows");
        return seen.find(text) != std::string::npos;
    }
    double play(int blocks) {
        std::vector<float> audio(Block * 2);
        double sum = 0.;
        for (int block = 0; block < blocks; ++block) {
            rack.render(audio.data());
            for (const float x : audio)
                sum += std::isfinite(x) ? double(x) * x : 1e9;
        }
        return std::sqrt(sum / (double(blocks) * Block * 2));
    }
    int notesOf(int track) {
        const auto shown = rack.engine(track).snapshot();
        const auto& sequence = shown.sequences[size_t(shown.sequence)];
        int count = 0;
        for (int step = 0; step < sequence.bars * Steps; ++step) {
            for (const auto& lane : sequence.drum)
                count += lane[step];
            sequence.forMelodyNotes(step, [&](int, const StepEvent&) { ++count; });
            for (const auto& lane : sequence.trackMelodies)
                lane.notes.forMelodyNotes(step, [&](int, const StepEvent&) { ++count; });
        }
        return count;
    }
};
// Adds one track of each kind that is there.
static std::vector<int> fillTracks(Desk& desk) {
    std::vector<int> tracks{0};
    std::string error;
    for (const char* id : {"sampler", "modular", "swarm", "rmc7.kit", "sxt", "morphor", "rmc7.synthe"}) {
        if (std::string(id) != "sampler" && !Catalogue::get().find(id))
            continue;
        const int track = desk.rack.addDeviceTrack(id, error);
        CHECK(track > 0);
        if (track > 0)
            tracks.push_back(track);
    }
    desk.face->reset();
    return tracks;
}
// The door of every page, as the hand would open it.
static bool enter(Desk& desk, V view) {
    auto& face = *desk.face;
    switch (view) {
    case V::Plug: desk.press(B::Plugin); break;
    case V::Channel: desk.press(B::Channel); break;
    case V::Machine: desk.with(B::Shift, B::Browser); break;
    case V::Browser: desk.press(B::Browser); break;
    case V::Mixer: desk.press(B::Mixer); break;
    case V::Pads: desk.press(B::PadMode); break;
    case V::Keys: desk.press(B::Keyboard); break;
    case V::Chords: desk.press(B::Chords); break;
    case V::Step: desk.press(B::Step); break;
    case V::Bounce:
        desk.press(B::PadMode);
        desk.with(B::Shift, B::Soft6);
        break;
    case V::Arranger: desk.press(B::Ideas); break;
    case V::Macro: desk.press(B::Macro); break;
    case V::File: desk.press(B::FileSave); break;
    case V::Settings: desk.press(B::Settings); break;
    case V::Sampling: desk.press(B::Sampling); break;
    case V::Grid: desk.with(B::Shift, B::Follow); break;
    case V::Scene: face.button(B::Scene, true); break;
    case V::Pattern: face.button(B::Pattern, true); break;
    case V::Events: face.button(B::Events, true); break;
    case V::Variation: face.button(B::Variation, true); break;
    case V::Repeat: face.button(B::NoteRepeat, true); break;
    case V::Mute: face.button(B::Mute, true); break;
    case V::Select: face.button(B::Select, true); break;
    case V::Duplicate: face.button(B::Duplicate, true); break;
    case V::Length: face.button(B::Record, true); break;
    default: break;
    }
    return face.view() == view;
}
static B door(V view) {
    static const std::array<B, int(V::Count)> doors = {B::Plugin, B::Browser, B::Channel, B::Mixer, B::PadMode, B::Keyboard, B::Chords, B::Step, B::PadMode,
                                                       B::Browser, B::Ideas, B::Macro, B::FileSave, B::Settings, B::Sampling, B::Follow, B::Scene,
                                                       B::Pattern, B::Events, B::Variation, B::NoteRepeat, B::Mute, B::Select, B::Duplicate, B::Record};
    return doors[size_t(view)];
}
static bool heldPage(V view) {
    return view >= V::Scene && view < V::Count;
}
static void letGo(Desk& desk) {
    for (int index = 0; index < int(B::Count); ++index)
        desk.face->button(B(index), false);
}
// From any page, the way out that the screen names brings back to the start.
static void noDeadEnd(const fs::path& kit, const fs::path& work) {
    Desk desk(kit, work);
    const auto tracks = fillTracks(desk);
    auto& face = *desk.face;
    int pages = 0;
    const auto start = [&](int track) {
        letGo(desk);
        desk.press(B::Plugin);
        face.choose(track);
        desk.press(B::Plugin);
        CHECK(face.view() == V::Plug && face.exitHint().empty());
    };
    for (const int track : tracks)
        for (int at = 1; at < int(V::Count); ++at) {
            const V view = V(at);
            start(track);
            const auto where = "piste " + std::to_string(track) + ", page " + std::to_string(at);
            if (!enter(desk, view)) {
                std::printf("ÉCHEC page fermée : %s, vue %d\n", where.c_str(), int(face.view()));
                ++failures;
                continue;
            }
            ++pages;
            if (view == V::Channel) // the second page of the start: PLUG-IN goes back
                continue;
            CHECK(!face.exitHint().empty() && desk.shows(face.exitHint()));
            if (heldPage(view)) {
                // Released: gone. Pinned with Button 1: it stays, then its button closes it.
                CHECK(face.exitHint() == "Relâche : sortir");
                face.button(door(view), false);
                CHECK(face.view() == V::Plug);
                start(track);
                enter(desk, view);
                desk.press(B::Soft1);
                face.button(door(view), false);
                CHECK(face.view() == view && face.pinnedPage());
                CHECK(desk.shows("FERMER") && desk.shows(face.exitHint()));
                desk.press(door(view));
                if (face.view() != V::Plug) {
                    std::printf("ÉCHEC page verrouillée sans sortie : %s\n", where.c_str());
                    ++failures;
                }
                start(track);
                enter(desk, view);
                desk.press(B::Soft1);
                face.button(door(view), false);
                desk.press(B::Soft1); // FERMER
                CHECK(face.view() == V::Plug);
            } else {
                // As on Maschine: the button of a page leads to it every time, PLUG-IN
                // leaves it. Only the pages of the pad modes close with their own button.
                const bool padMode = view == V::Pads || view == V::Keys || view == V::Chords || view == V::Step || view == V::Bounce;
                desk.press(door(view));
                if (!padMode) {
                    CHECK(face.view() == (view == V::Machine && desk.rack.track(track).used ? V::Browser : view));
                    desk.press(B::Plugin);
                }
                if (face.view() != V::Plug) {
                    std::printf("ÉCHEC sans sortie : %s, vue %d\n", where.c_str(), int(face.view()));
                    ++failures;
                }
            }
        }
    letGo(desk);
    std::printf("%d pages ouvertes puis quittées\n", pages);
}
static void everyButton(const fs::path& kit, const fs::path& work) {
    Desk desk(kit, work);
    const auto tracks = fillTracks(desk);
    int tried = 0;
    for (const int track : tracks)
        for (int view = 0; view < int(V::Count); ++view)
            for (const bool shift : {false, true})
                for (int index = 0; index < int(B::Slide); ++index) {
                    if (index == int(B::PlayPause) || index == int(B::Restart) || (index >= int(B::GroupA) && index <= int(B::GroupH) && index % 3))
                        continue;
                    letGo(desk);
                    if (!desk.rack.track(track).used) // DUPLICATE and ERASE do their work
                        break;
                    desk.press(B::Plugin);
                    desk.face->choose(track);
                    enter(desk, V(view));
                    const auto where = "piste " + std::to_string(track) + ", page " + std::to_string(view) + ", bouton " + std::to_string(index) + (shift ? " + SHIFT" : "");
                    if (index % 9 == 0)
                        desk.look(where.c_str());
                    if (shift)
                        desk.with(B::Shift, B(index));
                    else
                        desk.press(B(index));
                    if (index % 5 == 0) {
                        desk.face->knob(index % 8, .1);
                        desk.face->encoder(index % 2 ? 1 : -1);
                        desk.hit(index % 16);
                        desk.look(where.c_str());
                    }
                    ++tried;
                    // Whatever was pressed, PLUG-IN goes back to the start.
                    letGo(desk);
                    desk.press(B::Plugin);
                    if (desk.face->view() != V::Plug) {
                        std::printf("ÉCHEC sans retour : %s\n", where.c_str());
                        ++failures;
                    }
                }
    std::printf("%d appuis sur %zu sortes de pistes\n", tried, tracks.size());
}
static void monkey(const fs::path& kit, const fs::path& work, int gestures) {
    Desk desk(kit, work);
    fillTracks(desk);
    std::mt19937 random(1201);
    const auto any = [&](int count) { return int(random() % unsigned(count)); };
    for (int gesture = 0; gesture < gestures; ++gesture) {
        switch (any(9)) {
        case 0:
        case 1: {
            const B button = B(any(int(B::Slide)));
            desk.face->button(button, true);
            if (any(3))
                desk.face->button(button, false);
            break;
        }
        case 2: desk.face->button(B(any(int(B::Slide))), false); break;
        case 3: desk.face->pad(any(16), any(3) ? 1 + any(127) : 0); break;
        case 4: desk.face->knob(any(8), (any(200) - 100) / 300.); break;
        case 5: desk.face->encoder(any(5) - 2); break;
        case 6: desk.face->strip(any(5) ? any(1000) / 1000. : -1.); break;
        case 7: desk.play(1 + any(6)); break;
        default: desk.look(("geste " + std::to_string(gesture)).c_str());
        }
    }
    for (int index = 0; index < int(B::Count); ++index)
        desk.face->button(B(index), false);
    desk.look("fin");
    std::printf("%d gestes au hasard\n", gestures);
}
static void plan(const fs::path& kit, const fs::path& work) {
    Desk desk(kit, work);
    auto& face = *desk.face;
    // Drums: STEP writes on the chosen pad, and an empty step is dark.
    desk.hit(1);
    CHECK(face.selectedPad() == 1 && face.level() == Facade::PadLevel);
    desk.press(B::Step);
    for (int pad = 0; pad < 16; ++pad)
        CHECK(face.padLamp(pad).state == Facade::Lamp::Off);
    desk.hit(4);
    desk.hit(12);
    CHECK(desk.notesOf(0) == 2);
    CHECK(face.padLamp(4).state == Facade::Lamp::Bright && face.padLamp(5).state == Facade::Lamp::Off);
    // A step that is held and turned stays, one that is only touched leaves.
    face.pad(4, 100);
    face.knob(2, -.45);
    face.pad(4, 0);
    CHECK(desk.notesOf(0) == 2);
    CHECK(desk.rack.conductor().snapshot().sequences[0].drumEvents[1][4].velocity < 100);
    // The same with a setting of the sound: only this step.
    desk.press(B::Plugin);
    face.pad(12, 100);
    face.knob(2, .2);
    face.pad(12, 0);
    CHECK(desk.rack.conductor().snapshot().sequences[0].padLocks.size() == 1);
    CHECK(std::abs(desk.rack.conductor().padEdit(1).semitones) < 1e-9);
    desk.press(B::Step);
    desk.hit(12);
    CHECK(desk.notesOf(0) == 1);
    desk.with(B::Shift, B::Count); // nothing
    face.button(B::Shift, true);
    desk.hit(0); // Annuler
    face.button(B::Shift, false);
    CHECK(desk.notesOf(0) == 2);
    CHECK(desk.play(400) < 1e-3);
    desk.press(B::PlayPause);
    CHECK(desk.play(600) > 1e-3);
    // The mixer: eight tracks, then the pads by eight.
    desk.press(B::Mixer);
    CHECK(desk.shows("PISTES A à H"));
    desk.press(B::Down);
    CHECK(desk.shows("PADS 1 à 8"));
    desk.press(B::ScreenB);
    CHECK(desk.shows("PADS 9 à 16"));
    desk.press(B::Up);
    CHECK(desk.shows("PISTES A à H"));
    face.knob(0, -.3);
    CHECK(desk.rack.track(0).level < .8);
    if (!Catalogue::get().find("swarm") || !Catalogue::get().find("anksfx.crush"))
        return;
    // A new track: the letter, the machine, CHARGER.
    desk.press(B::GroupC);
    CHECK(face.view() == V::Machine && face.track() == 2);
    // The chosen machine is written alone, with its family; the list adds the number of sounds.
    face.encoder(-50);
    for (int turn = 0; turn < 20 && !desk.shows("SWARM\nleads, nappes\n"); ++turn)
        face.encoder(1);
    desk.press(B::Soft8);
    CHECK(desk.rack.track(2).source.id == "swarm");
    // An effect is heard while it is chosen, and leaves when it is not kept.
    desk.press(B::Plugin);
    for (int guard = 0; guard < 30; ++guard)
        desk.press(B::Right);
    CHECK(desk.shows("Place libre"));
    desk.with(B::Shift, B::Browser);
    face.encoder(1);
    CHECK(desk.rack.chainLength(2) == 1);
    desk.press(B::Soft7);
    CHECK(desk.rack.chainLength(2) == 0);
    desk.with(B::Shift, B::Browser);
    face.encoder(1);
    desk.press(B::Soft8);
    CHECK(desk.rack.chainLength(2) == 1);
    // The note that is played is the note that STEP writes, chords too.
    desk.press(B::Keyboard);
    desk.hit(3);
    const int note = [&] {
        desk.press(B::Step);
        desk.hit(0);
        const auto shown = desk.rack.engine(2).snapshot();
        return shown.sequences[0].melody[0];
    }();
    CHECK(note == 53); // Fa, fourth degree of Do minor
    desk.press(B::Up);
    desk.hit(8);
    CHECK(desk.rack.engine(2).snapshot().sequences[0].melody[8] == 55);
    desk.press(B::Chords);
    desk.hit(0);
    desk.press(B::Step);
    desk.hit(4);
    int voices = 0;
    desk.rack.engine(2).snapshot().sequences[0].forMelodyNotes(4, [&](int, const StepEvent&) { ++voices; });
    CHECK(voices == 3);
    // AUTO held and a knob: its gesture is written. MACRO held and a knob: the macro learns it.
    desk.press(B::Plugin);
    for (int guard = 0; guard < 30; ++guard)
        desk.press(B::Left);
    face.button(B::Auto, true);
    face.knob(0, .1);
    face.button(B::Auto, false);
    CHECK(desk.rack.motion(2).curves[0].data);
    CHECK(face.view() == V::Plug);
    face.button(B::Macro, true);
    face.knob(1, .2);
    face.button(B::Macro, false);
    CHECK(desk.rack.motion(2).macros[0].ways.size() == 1);
    // LOCK keeps the settings, LOCK again gives them back.
    const auto cutoff = [&] { return desk.rack.device(2, -1)->get(desk.rack.device(2, -1)->pages()[0].parameters[2]); };
    const double before = cutoff();
    desk.press(B::Lock);
    face.knob(2, before > .5 ? -.4 : .4);
    CHECK(std::abs(cutoff() - before) > .05);
    desk.press(B::Lock);
    CHECK(std::abs(cutoff() - before) < 1e-6);
    // The sounds of a machine.
    desk.press(B::Browser);
    face.encoder(3);
    CHECK(desk.rack.device(2, -1)->currentSound == 3);
    desk.with(B::Shift, B::FileSave);
    CHECK(desk.owner.saved == 1);
}
// The paths of Maschine that KICK had lost.
static void maschinePaths(const fs::path& kit, const fs::path& work) {
    Desk desk(kit, work);
    auto& face = *desk.face;
    auto& kick = desk.rack.engine(0);
    std::string error;
    CHECK(desk.rack.addTrack(Instrument::DrumKit, error, 1) == 1);
    // CHANNEL: Output, Groove, Macro of a letter; never the mixer; pressed again, still there.
    desk.press(B::Channel);
    desk.press(B::Channel);
    CHECK(face.view() == V::Channel && desk.shows("OUTPUT") && desk.shows("GROOVE") && desk.shows("MACRO"));
    face.knob(0, -.2);
    CHECK(desk.rack.track(0).level < .99);
    desk.press(B::Soft6);
    face.knob(0, .1);
    CHECK(kick.snapshot().sequences[0].swing > 50);
    // The sends of a pad, in every pattern, and the effect behind.
    desk.hit(2);
    desk.press(B::Channel);
    desk.press(B::Soft3);
    desk.press(B::ScreenB);
    face.knob(1, .5);
    const auto state = kick.snapshot();
    CHECK(state.sequences[0].tracks[2].sends[1] > .4 && state.sequences[5].tracks[2].sends[1] > .4);
    desk.press(B::ScreenB);
    desk.press(B::ScreenB);
    face.knob(0, .1);
    CHECK(kick.snapshot().returns[1].inserts[0].effect != InsertEffect::None);
    // PERFORM: the effects of the pad. An effect only tried goes away with the page.
    desk.press(B::Perform);
    CHECK(face.view() == V::Plug && desk.shows("Place libre"));
    face.button(B::Enter, true);
    face.button(B::Enter, false);
    face.encoder(1);
    CHECK(face.view() == V::Machine && !kick.padEdit(2).inserts[0].bypass);
    desk.press(B::Plugin);
    CHECK(kick.padEdit(2).inserts[0].bypass);
    desk.press(B::Perform);
    desk.with(B::Shift, B::Browser);
    face.encoder(1);
    desk.press(B::Soft8);
    CHECK(face.view() == V::Plug && !kick.padEdit(2).inserts[0].bypass);
    // BROWSER: the file types under Buttons 1 and 2, from one end to the other and back.
    desk.press(B::Browser);
    desk.press(B::Browser);
    CHECK(face.view() == V::Browser);
    for (int press = 0; press < 6; ++press)
        desk.press(B::Soft1);
    CHECK(face.view() == V::Browser && desk.shows("PROJETS") && desk.shows("Deux"));
    desk.press(B::Soft2);
    CHECK(desk.shows("KITS"));
    desk.press(B::Soft2);
    CHECK(face.view() == V::Machine && desk.shows("INSTRUMENTS"));
    // A letter keeps the page of the pads. STEP starts on the sounds, Button 3 on the notes.
    desk.press(B::Keyboard);
    desk.press(B::Step);
    CHECK(face.view() == V::Step && desk.shows("PAS · Closed-Hat"));
    desk.press(B::Soft3);
    CHECK(!desk.shows("PAS · Closed-Hat"));
    desk.press(B::GroupB);
    CHECK(face.view() == V::Step);
    desk.press(B::GroupC); // empty: its machine
    CHECK(face.view() == V::Machine);
    desk.press(B::GroupA);
    CHECK(face.view() == V::Plug);
}
static void song(const fs::path& kit, const fs::path& work) {
    Desk desk(kit, work);
    auto& face = *desk.face;
    const auto steps = [&](std::initializer_list<int> pads) {
        for (const int pad : pads)
            desk.hit(pad);
    };
    // Scene 1, pattern 1; then a second pattern: PATTERN and an unlit pad.
    desk.hit(0);
    desk.press(B::Step);
    steps({0, 4, 8, 12});
    face.button(B::Pattern, true);
    CHECK(face.view() == V::Pattern && face.padLamp(0).state == Facade::Lamp::Bright && face.padLamp(1).state == Facade::Lamp::Off);
    desk.hit(1);
    face.button(B::Pattern, false);
    CHECK(face.view() == V::Step);
    CHECK(desk.rack.song().scenes[0].patterns[0] == 1 && desk.notesOf(0) == 0);
    steps({2});
    CHECK(desk.notesOf(0) == 1);
    // A new scene, empty. Writing a step gives it a free pattern, the others keep theirs.
    face.button(B::Scene, true);
    desk.hit(1);
    face.button(B::Scene, false);
    CHECK(desk.rack.song().scene == 1 && desk.rack.song().scenes[1].patterns[0] == NoPattern);
    steps({0, 1});
    CHECK(desk.rack.song().scenes[1].patterns[0] == 2 && desk.notesOf(0) == 2);
    face.button(B::Scene, true);
    desk.hit(0);
    face.button(B::Scene, false);
    CHECK(desk.rack.song().scene == 0 && desk.notesOf(0) == 1);
    // The same while it plays, on a second letter that rests.
    std::string error;
    const int second = desk.rack.addTrack(Instrument::DrumKit, error, 1);
    CHECK(second == 1);
    for (int pad = 0; pad < 2; ++pad)
        desk.rack.engine(1).load(pad, (kit / "02-Snare.wav").u8string(), error);
    face.choose(1);
    face.button(B::Pattern, true);
    desk.press(B::Soft2); // RETIRER
    face.button(B::Pattern, false);
    CHECK(desk.rack.song().scenes[0].patterns[1] == NoPattern);
    desk.press(B::PlayPause);
    desk.play(40);
    desk.press(B::Plugin);
    desk.press(B::Step);
    steps({0, 8});
    CHECK(desk.rack.song().scenes[0].patterns[1] >= 0 && desk.notesOf(1) == 2 && !desk.rack.engine(1).resting());
    // Scenes wait for the grid, then start.
    face.button(B::Scene, true);
    desk.hit(1);
    desk.look("la scène attend");
    CHECK(face.padLamp(1).state == Facade::Lamp::Flash && desk.rack.song().scene == 0);
    face.button(B::Scene, false);
    desk.play(int(2.2 * 48000 / Block));
    CHECK(desk.rack.song().scene == 1);
    desk.press(B::Stop);
    // The song: APPEND and the scenes in their order.
    face.button(B::Scene, true);
    desk.press(B::Soft3);
    for (const int pad : {0, 1, 0})
        desk.hit(pad);
    face.button(B::Scene, false);
    CHECK(desk.rack.song().sections.size() == 3);
    desk.with(B::Shift, B::Scene);
    CHECK(desk.rack.song().songMode);
    desk.press(B::Ideas);
    CHECK(desk.shows("CHANSON") && desk.shows("3.  Scène 1"));
    face.button(B::Scene, true);
    desk.hit(3); // an unlit pad: one more section
    CHECK(desk.rack.song().sections.size() == 4);
    desk.press(B::Soft6); // RETIRER
    CHECK(desk.rack.song().sections.size() == 3);
    face.button(B::Scene, false);
    desk.with(B::Shift, B::Restart);
    CHECK(!desk.rack.song().loop);
    desk.press(B::Restart);
    desk.play(int(7. * 48000 / Block));
    CHECK(!desk.rack.conductor().snapshot().playing && desk.rack.song().section == 2);
}
static void bounce(const fs::path& kit, const fs::path& work) {
    Desk desk(kit, work);
    auto& face = *desk.face;
    desk.hit(0);
    desk.press(B::Step);
    for (const int pad : {0, 4, 8, 12})
        desk.hit(pad);
    std::string error;
    const int track = desk.rack.addTrack(Instrument::DrumKit, error, 1);
    CHECK(track == 1);
    desk.rack.engine(1).load(0, (kit / "02-Snare.wav").u8string(), error);
    face.choose(1);
    desk.press(B::PadMode);
    desk.press(B::Step);
    desk.hit(0);
    desk.hit(2);
    desk.press(B::PadMode);
    CHECK(face.view() == V::Pads);
    desk.with(B::Shift, B::Soft6);
    CHECK(face.view() == V::Bounce);
    for (int turn = 0; turn < 4; ++turn)
        face.knob(0, -.2);
    CHECK(desk.shows("MESURES"));
    const auto settle = [&](int blocks) {
        for (int part = 0; part < 100 && desk.rack.recording().state != RecordState::Idle; ++part) {
            desk.play(blocks / 20);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
            face.tick();
        }
        for (int part = 0; part < 20; ++part) {
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
            face.tick();
        }
    };
    const int bar = int(2. * 48000 / Block);
    // ANNULER, then FIGER: the audio goes on the first empty letter, the construction sleeps.
    desk.press(B::Soft2);
    CHECK(desk.rack.recording().state == RecordState::Waiting && desk.shows("PLAY"));
    desk.press(B::Soft8);
    CHECK(desk.rack.recording().state == RecordState::Idle && face.view() == V::Bounce);
    desk.press(B::Soft2);
    desk.press(B::PlayPause);
    settle(bar);
    CHECK(desk.rack.track(2).loop.on && desk.rack.track(2).loop.source == 1 && desk.rack.track(1).frozen);
    CHECK(desk.shows("dort"));
    // A sleeping letter takes no step.
    desk.press(B::PadMode);
    const int notes = desk.notesOf(1);
    desk.press(B::Step);
    desk.hit(6);
    CHECK(desk.notesOf(1) == notes);
    desk.press(B::PadMode);
    desk.with(B::Shift, B::Soft6);
    desk.press(B::Soft3); // REPRENDRE
    CHECK(!desk.rack.track(1).frozen && desk.rack.track(2).loop.live && desk.notesOf(1) == notes);
    desk.press(B::Soft4); // REBOUNCER
    settle(bar);
    CHECK(!desk.rack.track(2).loop.live && desk.rack.track(1).frozen);
    desk.press(B::Soft3);
    desk.press(B::Soft5); // AUDIO
    CHECK(!desk.rack.track(2).loop.live);
    CHECK(desk.play(bar) > 1e-3);
    desk.press(B::PadMode);
    CHECK(face.view() == V::Plug);
}
static void sampling(const fs::path& kit, const fs::path& work) {
    fs::remove_all(work / "prises"); // of the run before
    Desk desk(kit, work);
    auto& face = *desk.face;
    desk.hit(6); // an empty pad
    desk.press(B::Sampling);
    CHECK(desk.shows("DÉMARRER") && desk.shows("Aucune prise encore."));
    std::vector<float> silence(512), tone(512);
    for (int frame = 0; frame < 256; ++frame)
        tone[size_t(frame * 2)] = tone[size_t(frame * 2 + 1)] = float(.5 * std::sin(frame * .147262));
    const auto feed = [&](const std::vector<float>& sound, int times) {
        for (int at = 0; at < times; ++at) {
            desk.rack.feedInput(sound.data(), 256);
            desk.play(256 / Block);
        }
    };
    // It waits for the sound; ANNULER leaves the pad as it was.
    desk.press(B::Soft5);
    feed(silence, 20);
    CHECK(desk.rack.recording().state == RecordState::Waiting && desk.shows("ANNULER"));
    desk.press(B::Soft6);
    CHECK(desk.rack.recording().state == RecordState::Idle);
    desk.press(B::Soft5);
    feed(silence, 20);
    feed(tone, 190);
    CHECK(desk.rack.recording().state == RecordState::Recording);
    desk.press(B::Soft5);
    for (int part = 0; part < 60; ++part) {
        desk.play(4);
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        face.tick();
    }
    CHECK(!desk.rack.engine(0).snapshot().paths[6].empty());
    // EDIT: begin and end with two knobs, a job with Button 8.
    desk.press(B::Soft2);
    face.knob(0, .2);
    CHECK(desk.rack.engine(0).padEdit(6).start > .05);
    desk.press(B::Soft8);
    CHECK(desk.rack.engine(0).padEdit(6).start < .001 && desk.shows("DÉBUT"));
    // SLICE in eight, then on a free letter.
    desk.press(B::Soft3);
    face.knob(0, .07);
    CHECK(desk.shows("8 TRANCHES"));
    desk.hit(3);
    CHECK(desk.play(20) > 1e-3);
    desk.press(B::Soft8);
    CHECK(desk.shows("OÙ LES POSER ?"));
    desk.press(B::Soft8);
    CHECK(desk.rack.track(1).used && face.track() == 1);
    const auto shown = desk.rack.engine(1).snapshot();
    int count = 0;
    for (const auto& path : shown.paths)
        count += !path.empty();
    CHECK(count == 8);
    face.pad(5, 100);
    CHECK(desk.play(20) > 1e-3);
    face.pad(5, 0);
}
int main(int argc, char** argv) {
    if (argc < 4)
        return 2;
    const fs::path work = fs::u8path(argv[3]);
    fs::create_directories(work);
    if (std::string(argv[1]) != "-")
        Catalogue::get().open(argv[1]);
    const fs::path kit = fs::u8path(argv[2]);
    // One part at a time when it is named, so that they can run side by side.
    const std::string part = argc > 5 ? argv[5] : "tout";
    const auto wanted = [&](const char* name) { return part == "tout" || part == name; };
    if (wanted("gestes")) {
        plan(kit, work);
        maschinePaths(kit, work);
        song(kit, work);
        bounce(kit, work);
        sampling(kit, work);
        noDeadEnd(kit, work);
    }
    if (wanted("boutons"))
        everyButton(kit, work);
    if (wanted("hasard"))
        monkey(kit, work, argc > 4 ? std::atoi(argv[4]) : 6000);
    Catalogue::get().close();
    std::printf(failures ? "%d échecs\n" : "Façade : tout est bon\n", failures);
    return failures != 0;
}

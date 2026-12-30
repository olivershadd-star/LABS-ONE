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
    std::string recipeFolder() override { return (work / "recettes").u8string(); }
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
static void everyButton(const fs::path& kit, const fs::path& work) {
    Desk desk(kit, work);
    const auto tracks = fillTracks(desk);
    int tried = 0;
    for (const int track : tracks)
        for (int view = 0; view < int(V::Count); ++view)
            for (const bool shift : {false, true})
                for (int index = 0; index < int(B::Slide); ++index) {
                    static const std::array<B, int(V::Count)> doors = {B::Plugin, B::Browser, B::Channel, B::Mixer, B::Step, B::Auto,
                                                                      B::Keyboard, B::Chords, B::Browser, B::Ideas, B::Scene, B::Pattern,
                                                                      B::Events, B::Variation, B::Variation, B::Macro, B::FileSave, B::Settings};
                    if (index == int(B::PlayPause) || index == int(B::Restart) || (index >= int(B::GroupA) && index <= int(B::GroupH) && index % 3))
                        continue;
                    desk.face->choose(track);
                    if (view == int(V::Machine) || view == int(V::Pages))
                        desk.with(B::Shift, doors[size_t(view)]);
                    else
                        desk.press(doors[size_t(view)]);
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
                    // Freezing is tried apart.
                    for (int other = 0; other < Tracks; ++other)
                        if (desk.rack.track(other).frozen) {
                            std::string error;
                            desk.rack.thaw(other, error);
                        }
                    ++tried;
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
    face.knob(1, -.45);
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
    // A curve with words, a macro, a knob held by AUTO.
    desk.press(B::Plugin);
    for (int guard = 0; guard < 30; ++guard)
        desk.press(B::Left);
    face.button(B::Auto, true);
    face.knob(0, .1);
    face.button(B::Auto, false);
    CHECK(desk.rack.motion(2).curves[0].data);
    CHECK(face.view() == V::Plug);
    desk.press(B::Auto);
    CHECK(face.view() == V::Curves);
    desk.press(B::Soft3);
    desk.hit(0);
    desk.hit(3);
    CHECK(desk.rack.motion(2).curves[0].words == "Ouvre Oscille");
    desk.press(B::Plugin);
    face.button(B::Macro, true);
    face.knob(1, .2);
    face.button(B::Macro, false);
    CHECK(desk.rack.motion(2).macros[0].ways.size() == 1);
    // Two scenes under the touch strip.
    desk.with(B::Shift, B::Lock);
    desk.press(B::Soft5);
    desk.press(B::Plugin);
    face.knob(2, .3);
    desk.with(B::Shift, B::Lock);
    desk.press(B::Soft6);
    CHECK(desk.rack.motion(2).scenes[0].values.size() == 1);
    face.strip(.5);
    CHECK(std::abs(desk.rack.motion(2).blend - .5) < 1e-6);
    // LOCK and a letter freeze, the same gesture thaws.
    desk.press(B::Lock);
    desk.press(B::GroupC);
    for (int guard = 0; guard < 400 && !desk.rack.track(2).frozen; ++guard) {
        std::this_thread::sleep_for(std::chrono::milliseconds(25));
        face.tick();
    }
    CHECK(desk.rack.track(2).frozen);
    CHECK(desk.shows("Piste gelée."));
    CHECK(face.lamp(B::GroupC).colour == 0xa9dcff);
    desk.press(B::Lock);
    desk.press(B::GroupC);
    CHECK(!desk.rack.track(2).frozen && desk.rack.chainLength(2) == 1);
    // A recipe goes on another track.
    desk.press(B::Plugin);
    desk.press(B::Soft8);
    CHECK(fs::exists(work / "recettes" / "Essai.labsrecette"));
    desk.press(B::GroupF);
    face.encoder(100);
    desk.press(B::Soft8);
    CHECK(desk.rack.track(5).source.id == "swarm" && desk.rack.chainLength(5) == 1);
    // The sounds of a machine.
    desk.press(B::Browser);
    face.encoder(3);
    CHECK(desk.rack.device(5, -1)->currentSound == 3);
    desk.with(B::Shift, B::FileSave);
    CHECK(desk.owner.saved == 1);
}
int main(int argc, char** argv) {
    if (argc < 4)
        return 2;
    const fs::path work = fs::u8path(argv[3]);
    fs::create_directories(work);
    if (std::string(argv[1]) != "-")
        Catalogue::get().open(argv[1]);
    plan(fs::u8path(argv[2]), work);
    everyButton(fs::u8path(argv[2]), work);
    monkey(fs::u8path(argv[2]), work, argc > 4 ? std::atoi(argv[4]) : 6000);
    Catalogue::get().close();
    std::printf(failures ? "%d échecs\n" : "Façade : tout est bon\n", failures);
    return failures != 0;
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Scenes, Song, bounce and recorder, without any window.
//   LabsOne-Song-Test <demo kit> <folder to write in> [cartridges]
#include "rack.hpp"
#include <cmath>
#include <cstdio>
#include <filesystem>
using namespace lab;
namespace fs = std::filesystem;
static int failures = 0;
#define CHECK(condition)                                                                                       \
    do {                                                                                                       \
        if (!(condition)) {                                                                                    \
            std::printf("ÉCHEC %s:%d  %s\n", __FILE__, __LINE__, #condition);                                  \
            ++failures;                                                                                        \
        }                                                                                                      \
    } while (0)
using Sound = std::vector<float>;
static double level(const Sound& audio) {
    double sum = 0.;
    for (const float x : audio)
        sum += std::isfinite(x) ? double(x) * x : 1e9;
    return audio.empty() ? 0. : std::sqrt(sum / double(audio.size()));
}
static Sound play(Rack& rack, double quarters, double tempo = 120.) {
    const int blocks = int(std::ceil(quarters * 60. / tempo * Rate / Block));
    Sound audio(size_t(blocks) * Block * 2);
    for (int block = 0; block < blocks; ++block)
        rack.render(audio.data() + size_t(block) * Block * 2);
    return audio;
}
static fs::path kit, work;
static void load(Rack& rack, int track) {
    std::string error;
    int pad = 0;
    for (const char* name : {"01-Kick.wav", "02-Snare.wav", "03-Closed-Hat.wav", "04-Open-Hat.wav"})
        CHECK(rack.engine(track).load(pad++, (kit / name).u8string(), error));
}
static void beat(Rack& rack, int track, int pattern, int pad, int every) {
    auto& engine = rack.engine(track);
    const int before = engine.snapshot().sequence;
    engine.selectSequence(pattern);
    for (int step = 0; step < 16; step += every)
        engine.toggle(pad, step);
    engine.selectSequence(before);
}
static std::unique_ptr<Rack> make() {
    auto rack = std::make_unique<Rack>();
    std::string error;
    rack->conductor().setTempo(120);
    rack->addTrack(Instrument::DrumKit, error);
    load(*rack, 0);
    load(*rack, 1);
    rack->shareKits();
    beat(*rack, 0, 0, 0, 4); // kick
    beat(*rack, 0, 1, 1, 8); // snare
    beat(*rack, 1, 0, 2, 2); // hats
    rack->setFolders((work / "bounces").u8string(), (work / "takes").u8string());
    return rack;
}
static void scenes() {
    auto rack = make();
    CHECK(rack->conductor().snapshot().paths[0] != "");
    rack->conductor().selectSequence(1);
    CHECK(rack->conductor().snapshot().paths[0] != ""); // the same sixteen sounds in every pattern
    rack->conductor().selectSequence(0);
    rack->chooseScene(1);
    CHECK(rack->song().scene == 1 && rack->conductor().resting() && rack->engine(1).resting());
    rack->conductor().setPlaying(true);
    CHECK(level(play(*rack, 8)) < 1e-5); // an empty scene is silent
    rack->choosePattern(1, 0);
    play(*rack, 4.2);
    CHECK(rack->song().scenes[1].patterns[1] == 0 && !rack->engine(1).resting());
    CHECK(level(play(*rack, 4)) > 1e-3);
    // The change lands on the bar.
    rack->restartSong();
    play(*rack, 1.);
    rack->chooseScene(0);
    CHECK(rack->song().scene == 1);
    play(*rack, 2.9);
    CHECK(rack->song().scene == 1);
    play(*rack, .2);
    CHECK(rack->song().scene == 0 && !rack->conductor().resting());
    const auto place = rack->songPlace();
    CHECK(place.position < .3 && place.length == 4.);
    rack->editSong([](SongData& song) { song.grid = 0.; });
    rack->chooseScene(1);
    play(*rack, .05);
    CHECK(rack->song().scene == 1);
    rack->conductor().stop();
    // Unique, copy, delete.
    rack->chooseScene(0);
    CHECK(rack->uniqueScene(0) && rack->song().scenes[0].patterns[0] == 2 && rack->song().scenes[0].patterns[1] == 1);
    CHECK(rack->conductor().snapshot().sequence == 2 && (rack->conductor().filledPatterns() & 7) == 7);
    rack->copyScene(0, 5);
    CHECK(rack->song().scenes[5].used && rack->song().scenes[5].patterns[0] == 2);
    rack->deleteScene(5);
    CHECK(!rack->song().scenes[5].used);
    // An empty letter gets a pattern when it must write.
    rack->chooseScene(7);
    CHECK(rack->ensurePattern(0) == 3 && rack->song().scenes[7].patterns[0] == 3);
}
static void song() {
    auto rack = make();
    rack->chooseScene(1);
    rack->choosePattern(0, 1);
    rack->chooseScene(0);
    rack->editSong([](SongData& song) {
        song.sections = {{0, 0}, {1, 2}, {0, 1}};
        song.loop = false;
    });
    rack->setSongMode(true);
    rack->restartSong();
    rack->conductor().setPlaying(true);
    std::vector<int> seen;
    for (int beat = 0; beat < 18; ++beat) {
        play(*rack, 1.);
        seen.push_back(rack->conductor().snapshot().playing ? rack->song().section : -1);
    }
    CHECK((std::vector<int>(seen.begin(), seen.begin() + 3) == std::vector<int>{0, 0, 0}));
    CHECK(seen[4] == 1 && seen[10] == 1 && seen[12] == 2 && seen[14] == 2 && seen[17] == -1);
    rack->editSong([](SongData& song) { song.loop = true; });
    rack->restartSong();
    rack->conductor().setPlaying(true);
    play(*rack, 17.);
    CHECK(rack->conductor().snapshot().playing && rack->song().section == 0);
    // The project comes back whole.
    std::string error;
    std::vector<std::string> warnings;
    bool imported = false;
    const auto path = (work / "chanson.labsone").u8string();
    CHECK(rack->save(path, error));
    Rack other;
    CHECK(other.open(path, error, warnings, imported));
    CHECK(error.empty() && warnings.empty());
    const auto a = rack->song(), b = other.song();
    CHECK(b.songMode && b.sections.size() == 3 && b.sections[1].bars == 2 && b.scenes[1].patterns == a.scenes[1].patterns);
    CHECK(other.exportAudio((work / "chanson.wav").u8string(), true, error));
    CHECK(fs::file_size(work / "chanson.wav") == uintmax_t(44 + 4 * 2 * Rate * 6));
    CHECK(other.exportAudio((work / "scene.wav").u8string(), false, error));
    CHECK(fs::file_size(work / "scene.wav") == uintmax_t(44 + 2 * Rate * 6));
}
static std::string wait(Rack& rack, double quarters) {
    std::string said;
    for (double at = 0.; at < quarters && said.empty(); at += .25) {
        play(rack, .25);
        said = rack.service();
    }
    return said;
}
static Sound capture(Rack& rack, int solo) {
    for (int track = 0; track < Tracks; ++track)
        if (rack.track(track).used)
            rack.setSolo(track, track == solo);
    rack.conductor().stop();
    rack.conductor().setPlaying(true);
    play(rack, 0.01); // the gains of the solo settle
    rack.conductor().stop();
    rack.conductor().setPlaying(true);
    auto audio = play(rack, 8);
    rack.conductor().stop();
    for (int track = 0; track < Tracks; ++track)
        if (rack.track(track).used)
            rack.setSolo(track, false);
    return audio;
}
static double difference(const Sound& a, const Sound& b, size_t from) {
    // The live notes start on blocks: the best shift within one block.
    double best = 1e9;
    for (int shift = -Block; shift <= Block; ++shift) {
        double sum = 0.;
        size_t count = 0;
        for (size_t frame = from; frame + size_t(2 * Block) < a.size() / 2; frame += 7) {
            const double x = a[frame * 2] - b[size_t(int64_t(frame) + shift) * 2];
            sum += x * x;
            ++count;
        }
        best = std::min(best, std::sqrt(sum / double(count)));
    }
    return best;
}
static void bounce(const char* machine) {
    auto rack = make();
    std::string error;
    int source = 0;
    if (machine) {
        source = rack->addDeviceTrack(machine, error);
        CHECK(source > 0);
        for (int step : {0, 6, 10})
            rack->engine(source).addMelodyNote(0, step, 48 + step, StepEvent{100, 100});
        rack->setDevice(source, 0, "filtre", error);
    }
    CHECK(level(capture(*rack, source)) > 1e-3);
    CHECK(rack->startBounce(source, 2, BounceKind::Freeze, error));
    CHECK(rack->recording().state == RecordState::Waiting);
    // What is heard while it records is the reference.
    rack->setSolo(source, true);
    rack->conductor().stop();
    rack->conductor().setPlaying(true);
    const auto before = play(*rack, 8);
    rack->setSolo(source, false);
    const auto said = wait(*rack, 10.);
    std::printf("  %s\n", said.c_str());
    int track = -1;
    for (int index = 0; index < Tracks; ++index)
        if (rack->track(index).loop.on)
            track = index;
    CHECK(track > 0 && rack->track(source).frozen && !rack->device(source, -1));
    if (track < 0)
        return;
    const auto after = capture(*rack, track);
    const double kept = difference(before, after, size_t(Block) * 40);
    std::printf("  %s : son %.4f, écart avec le direct %.5f (%.1f dB)\n", machine ? machine : "KICK", level(before), kept,
                20. * std::log10(kept / level(before) + 1e-9));
    CHECK(kept < level(before) * .001);
    CHECK(std::abs(20. * std::log10(level(after) / level(before))) < 1.);
    // The source is silent, the project remembers everything.
    CHECK(level(capture(*rack, source)) < 1e-6);
    std::vector<std::string> warnings;
    bool imported = false;
    const auto path = (work / "bounce.labsone").u8string();
    CHECK(rack->save(path, error));
    Rack other;
    CHECK(other.open(path, error, warnings, imported));
    CHECK(warnings.empty() && other.track(source).frozen && other.track(track).loop.on);
    CHECK(level(capture(other, track)) > level(before) * .8);
    // The construction plays again, is changed, then bounced again or dropped.
    CHECK(other.resumeConstruction(track, error));
    if (!error.empty())
        std::printf("  %s\n", error.c_str());
    CHECK(!other.track(source).frozen && other.track(track).loop.live);
    CHECK(level(capture(other, track)) < 1e-6);
    CHECK(level(capture(other, source)) > level(before) * .8);
    other.setName(source, "changé");
    CHECK(other.returnToAudio(track, error) && other.track(source).frozen);
    CHECK(level(capture(other, track)) > level(before) * .8);
    CHECK(other.resumeConstruction(track, error) && other.track(source).name != "changé");
    other.setFolders((work / "bounces").u8string(), (work / "takes").u8string());
    CHECK(other.startBounce(track, 1, BounceKind::Again, error));
    other.conductor().setPlaying(true);
    std::printf("  %s\n", wait(other, 10.).c_str());
    CHECK(other.track(track).loop.bars == 1 && !other.track(track).loop.live && other.track(source).frozen);
    CHECK(level(capture(other, track)) > level(before) * .8);
    // Another tempo: as loud, no longer, no shorter.
    other.conductor().stop();
    other.conductor().setTempo(100);
    const auto slow = capture(other, track);
    std::printf("  à 100 au lieu de 120 : %.4f\n", level(slow));
    CHECK(level(slow) > level(before) * .6 && level(slow) < level(before) * 1.3);
}
static void refusals() {
    auto rack = make();
    std::string error;
    CHECK(rack->startBounce(0, 8, BounceKind::Bounce, error));
    CHECK(!rack->startBounce(1, 1, BounceKind::Bounce, error));
    rack->conductor().setPlaying(true);
    play(*rack, 6);
    CHECK(rack->recording().state == RecordState::Recording);
    rack->conductor().stop();
    play(*rack, .1);
    CHECK(rack->service().find("arrêtée") != std::string::npos && !rack->track(0).frozen);
    CHECK(rack->startBounce(0, 8, BounceKind::Bounce, error));
    rack->conductor().setPlaying(true);
    play(*rack, 6);
    rack->conductor().setTempo(130);
    play(*rack, .1);
    CHECK(rack->service().find("tempo") != std::string::npos);
    CHECK(rack->startBounce(0, 8, BounceKind::Bounce, error));
    play(*rack, 6);
    rack->setMute(0, true);
    play(*rack, .1);
    CHECK(rack->service().find("coupée") != std::string::npos);
    CHECK(!rack->startBounce(0, 1, BounceKind::Bounce, error));
    rack->setMute(0, false);
    CHECK(!rack->startBounce(0, 64, BounceKind::Bounce, error)); // more than a minute
    for (int track = 2; track < Tracks; ++track)
        rack->addTrack(Instrument::Sampler, error);
    CHECK(!rack->startBounce(0, 1, BounceKind::Bounce, error)); // no free letter
}
static void takes() {
    auto rack = make();
    std::string error;
    // The external input, with a threshold.
    RecordOrder order;
    order.source = FromInput;
    order.threshold = .1;
    CHECK(rack->startTake(order, 1, 5, error));
    Sound tone(Block * 2);
    double phase = 0.;
    const auto feed = [&](double gain, int blocks) {
        for (int block = 0; block < blocks; ++block) {
            for (int n = 0; n < Block; ++n, phase += .05)
                tone[size_t(n) * 2] = tone[size_t(n) * 2 + 1] = float(gain * std::sin(phase));
            rack->feedInput(tone.data(), Block);
            play(*rack, .001);
        }
    };
    feed(.01, 40);
    CHECK(rack->recording().state == RecordState::Waiting);
    feed(.5, 100);
    CHECK(rack->recording().state == RecordState::Recording && rack->inputPeak(FromInput) > .4f);
    rack->stopTake();
    play(*rack, .05);
    std::printf("  %s\n", rack->service().c_str());
    CHECK(!rack->engine(1).snapshot().paths[5].empty());
    // The master, one bar, as a loop on a new letter.
    order = {RecordOrder::Loop, FromMaster, 1, 0.};
    CHECK(rack->startTake(order, 0, 0, error));
    rack->conductor().setPlaying(true);
    std::printf("  %s\n", wait(*rack, 9.).c_str());
    CHECK(rack->track(2).loop.on && rack->track(2).loop.bars == 1);
    order = {RecordOrder::Sync, 0, 0, 0.};
    CHECK(rack->startTake(order, 1, 6, error));
    play(*rack, 6);
    rack->stopTake();
    std::printf("  %s\n", wait(*rack, 9.).c_str());
    CHECK(!rack->engine(1).snapshot().paths[6].empty());
}
int main(int argc, char** argv) {
    if (argc < 3)
        return 2;
    kit = fs::u8path(argv[1]);
    work = fs::u8path(argv[2]);
    fs::create_directories(work);
    if (argc > 3)
        Catalogue::get().open(argv[3]);
    scenes();
    song();
    bounce(nullptr);
    for (const char* machine : {"morphor", "swarm"})
        if (Catalogue::get().find(machine))
            bounce(machine);
    refusals();
    takes();
    Catalogue::get().close();
    std::printf(failures ? "%d échecs\n" : "Scènes, chanson et bounce : tout est bon\n", failures);
    return failures != 0;
}

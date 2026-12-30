// SPDX-License-Identifier: AGPL-3.0-or-later
#include "rack.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <atomic>
#include <thread>
#include <vector>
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

static std::vector<float> play(Rack& rack, int blocks) {
    std::vector<float> all(size_t(blocks) * Block * 2);
    for (int i = 0; i < blocks; ++i)
        rack.render(all.data() + size_t(i) * Block * 2);
    return all;
}
static float peakOf(const std::vector<float>& audio) {
    float peak = 0;
    for (float x : audio)
        peak = std::max(peak, std::isfinite(x) ? std::abs(x) : 1000.f);
    return peak;
}
static int firstSound(const std::vector<float>& audio, int from = 0) {
    for (size_t i = size_t(from) * 2; i < audio.size(); ++i)
        if (std::abs(audio[i]) > .002f)
            return int(i / 2);
    return -1;
}
static bool loadPad(Engine& engine, const fs::path& kit, int pad, const char* name) {
    std::string error;
    const bool loaded = engine.load(pad, (kit / name).u8string(), error);
    if (!loaded)
        std::printf("%s\n", error.c_str());
    return loaded;
}

static void testModules() {
    for (int type = 1; type < int(ModuleType::Count); ++type)
        for (int model = 0; model < moduleModelCount(ModuleType(type)); ++model) {
            const auto name = std::string(moduleTypeName(ModuleType(type))) + " / " +
                              moduleModelName(ModuleType(type), model);
            auto settings = makeModule(ModuleType(type), model);
            // Every knob at both ends, with a loud noise burst then silence.
            for (int round = 0; round < 2 * ModuleKnobs + 3; ++round) {
                auto test = settings;
                if (round < 2 * ModuleKnobs)
                    test.knobs[size_t(round / 2)] = round % 2;
                else if (round == 2 * ModuleKnobs) {
                    for (int knob = 0; knob < ModuleKnobs; ++knob) // an empty memory once frozen stays silent
                        test.knobs[size_t(knob)] = test.type == ModuleType::Granular && knob == 6 ? 0. : 1.;
                } else if (round == 2 * ModuleKnobs + 1) {
                    test.wave = MotionWave::Random;
                    test.depth = 1.;
                    test.rate = 1.;
                }
                auto processor = makeModuleDsp(test);
                CHECK(processor != nullptr);
                std::array<float, Block * 2> audio;
                uint32_t random = 1;
                float peak = 0, tail = 0;
                ModuleClock clock{133., 0., true};
                for (int block = 0; block < 1100; ++block) {
                    for (auto& x : audio) {
                        random = random * 1664525u + 1013904223u;
                        x = block < 60 ? float(int32_t(random)) / 2147483648.f * .8f : 0.f;
                    }
                    processor->process(audio.data(), test, clock);
                    clock.quarters += Block * clock.tempo / (Rate * 60.);
                    for (float x : audio) {
                        const float level = std::isfinite(x) ? std::abs(x) : 1000.f;
                        (block < 60 ? peak : tail) = std::max(block < 60 ? peak : tail, level);
                    }
                }
                if (peak > 16.01f || tail > 16.01f || std::max(peak, tail) <= 0.f) {
                    std::printf("ÉCHEC module %s essai %d : crête %.2f, fin %.2f\n", name.c_str(), round, peak,
                                tail);
                    ++failures;
                }
            }
            // The module is heard: something changes in the sound.
            {
                auto heard = settings;
                if (heard.type == ModuleType::Eq)
                    heard.knobs[0] = 1.;
                auto processor = makeModuleDsp(heard);
                double change = 0;
                for (int block = 0; block < 400; ++block) {
                    std::array<float, Block * 2> audio, dry;
                    for (int i = 0; i < Block * 2; ++i)
                        audio[size_t(i)] = dry[size_t(i)] = float(std::sin(.013 * (block * Block + i / 2)) * .5);
                    processor->process(audio.data(), heard, {});
                    for (int i = 0; i < Block * 2; ++i)
                        change += std::abs(audio[size_t(i)] - dry[size_t(i)]);
                }
                change /= 400. * Block * 2;
                if (change < .005) {
                    std::printf("ÉCHEC module %s muet : %.6f\n", name.c_str(), change);
                    ++failures;
                }
            }
            // Bypass gives the sound back untouched.
            settings.on = false;
            auto processor = makeModuleDsp(settings);
            std::array<float, Block * 2> audio, dry;
            float difference = 0;
            for (int block = 0; block < 4; ++block) {
                for (int i = 0; i < Block * 2; ++i)
                    audio[size_t(i)] = dry[size_t(i)] = float(std::sin(.02 * (block * Block + i / 2)) * .5);
                processor->process(audio.data(), settings, {});
                for (int i = 0; i < Block * 2; ++i)
                    difference = std::max(difference, std::abs(audio[size_t(i)] - dry[size_t(i)]));
            }
            CHECK(difference < 1e-5f);
            for (int knob = 0; knob < ModuleKnobs; ++knob)
                if (moduleKnobName(ModuleType(type), model, knob)[0])
                    CHECK(!moduleKnobText(ModuleType(type), model, knob, .5).empty());
        }
}

static void testSync(const fs::path& kit) {
    // The same click on two tracks: the sum has to be exactly twice as loud.
    std::string error;
    auto single = std::make_unique<Rack>(), twin = std::make_unique<Rack>();
    for (auto* rack : {single.get(), twin.get()}) {
        CHECK(loadPad(rack->conductor(), kit, 0, "09-Rim.wav") || loadPad(rack->conductor(), kit, 0, "01-Kick.wav"));
        rack->conductor().setVolume(.2);
        rack->conductor().setTempo(133.);
        for (int step : {0, 3, 7, 10, 15})
            rack->conductor().toggle(0, step);
        rack->conductor().setSequenceSwing(60);
    }
    const int track = twin->addTrack(Instrument::DrumKit, error);
    CHECK(track == 1);
    CHECK(loadPad(twin->engine(1), kit, 0, "09-Rim.wav") || loadPad(twin->engine(1), kit, 0, "01-Kick.wav"));
    for (int step : {0, 3, 7, 10, 15})
        twin->engine(1).toggle(0, step);
    twin->engine(1).setSequenceSwing(60);
    single->conductor().setPlaying(true);
    twin->engine(1).setPlaying(true); // forwarded to the conductor
    const auto a = play(*single, 1600), b = play(*twin, 1600);
    float worst = 0;
    for (size_t i = 0; i < a.size(); ++i)
        worst = std::max(worst, std::abs(b[i] - 2.f * a[i]));
    std::printf("synchronisation : écart max %.6f pour une crête de %.3f\n", worst, peakOf(b));
    CHECK(peakOf(a) > .01f);
    CHECK(worst < .002f);
    CHECK(twin->engine(1).snapshot().playing);
    // Mute, solo.
    twin->setMute(0, true);
    twin->setMute(1, true);
    play(*twin, 4);
    CHECK(peakOf(play(*twin, 400)) < 1e-6f);
    twin->setMute(0, false);
    twin->setMute(1, false);
    twin->setSolo(1, true);
    play(*twin, 4);
    CHECK(peakOf(play(*twin, 400)) > .01f);
    twin->engine(1).stop();
    CHECK(!twin->conductor().snapshot().playing);
    play(*twin, 200);
    CHECK(peakOf(play(*twin, 50)) < 1e-4f);
}

static void testPolymeterAndSong(const fs::path& kit) {
    std::string error;
    auto rack = std::make_unique<Rack>();
    auto& first = rack->conductor();
    first.setTempo(120.);
    CHECK(rack->addTrack(Instrument::Sampler, error) == 1);
    auto& second = rack->engine(1);
    CHECK(loadPad(second, kit, 0, "01-Kick.wav"));
    // Block A silent, block B plays its first step on track 2 only.
    StepEvent event;
    CHECK(second.addMelodyNote(1, 0, 48, event));
    first.addSongStep(0, 1);
    first.addSongStep(1, 1);
    first.addSongStep(0, 1);
    second.playSong();
    const auto audio = play(*rack, int(7. * Rate / Block));
    const int start = firstSound(audio);
    std::printf("Song : bloc B entendu à %d échantillons, attendu %d\n", start, 2 * Rate);
    CHECK(std::abs(start - 2 * Rate) < 120);
    CHECK(!first.snapshot().playing);
    CHECK(second.snapshot().group == 0);
    // Export contains every track.
    const auto path = (fs::temp_directory_path() / "labs-one-song.wav").u8string();
    CHECK(second.exportSongWav(path, error));
    std::ifstream wav(fs::u8path(path), std::ios::binary);
    std::string bytes((std::istreambuf_iterator<char>(wav)), {});
    CHECK(bytes.size() == size_t(44 + 6 * Rate * 6));
    int loud = 0;
    for (size_t i = 44 + size_t(2 * Rate) * 6 + 2; i < 44 + size_t(2 * Rate + 4800) * 6; i += 3)
        loud = std::max(loud, std::abs(int(static_cast<signed char>(bytes[i]))));
    CHECK(loud > 3);
    wav.close();
    fs::remove(fs::u8path(path));
}

static double loudness(const std::vector<float>& audio) {
    double sum = 0;
    for (float x : audio)
        sum += double(x) * x;
    return 10. * std::log10(sum / double(audio.size()) + 1e-12);
}
static void testSynth(bool details) {
    CHECK(synthSoundCount() == 30);
    // Every sound: heard, bounded, silent after its release; every knob at both ends.
    for (int sound = 0; sound < synthSoundCount(); ++sound) {
        const auto start = makeSynth(sound);
        CHECK(synthSoundName(sound)[0] && synthSoundFamily(sound)[0] && synthSoundText(sound)[0]);
        std::string line;
        for (int round = -1; round < 2 * SynthKnobs; ++round) {
            auto settings = start;
            if (round >= 0) {
                if (synthKnobName(settings, round / 2).empty())
                    continue;
                setSynthKnob(settings, round / 2, round % 2);
                CHECK(!synthKnobText(settings, round / 2).empty());
            }
            auto synth = makeSynthDsp();
            ModuleClock clock{128., 0., true};
            const int note = sound < 6 ? 36 : 60;
            const SynthNote on{0, note, 110}, off{100, note, 0};
            std::vector<float> all(size_t(Block * 2 * 190));
            for (int block = 0; block < 190; ++block) {
                float* out = all.data() + size_t(block) * Block * 2;
                synth->render(out, settings, clock, block == 0 ? &on : &off, block == 0 || block == 94);
                clock.quarters += Block * clock.tempo / (Rate * 60.);
            }
            const float peak = peakOf(all);
            CHECK(peak < 4.1f);
            if (round < 0) {
                const double level = loudness({all.begin(), all.begin() + Rate / 2});
                if (peak < .03f || peak > 1.6f) {
                    std::printf("ÉCHEC son %s : crête %.3f\n", synthSoundName(sound), peak);
                    ++failures;
                }
                if (details)
                    std::printf("  %2d %-22s crête %.2f  niveau %.1f dB\n", sound + 1, synthSoundName(sound), peak,
                                level);
                std::vector<float> rest(size_t(Block * 2), 0.f);
                int blocks = 0;
                for (; synth->voices() && blocks < 40 * Rate / Block; ++blocks) {
                    std::fill(rest.begin(), rest.end(), 0.f);
                    synth->render(rest.data(), settings, clock, nullptr, 0);
                }
                CHECK(!synth->voices()); // costs nothing once silent
            }
        }
    }
    // Twenty notes at once stay within six voices, and stop.
    auto synth = makeSynthDsp();
    auto settings = makeSynth(12);
    std::vector<SynthNote> chord;
    for (int i = 0; i < 20; ++i)
        chord.push_back({i * 10, 40 + i, 127});
    std::array<float, Block * 2> audio{};
    synth->render(audio.data(), settings, {}, chord.data(), 20);
    CHECK(synth->voices() == SynthVoices);
    // Another oscillator brings its own knobs.
    const auto name = synthKnobName(settings, SynthPageKnobs + 1);
    setSynthKnob(settings, SynthPageKnobs, 1. / 13.);
    CHECK(synthKnobText(settings, SynthPageKnobs) == "Table d'onde");
    CHECK(synthKnobName(settings, SynthPageKnobs + 1) == "TABLE" && name != "TABLE");
}
static void testSynthTrack(const fs::path& output) {
    std::string error;
    std::vector<std::string> warnings;
    bool imported = true;
    auto rack = std::make_unique<Rack>();
    rack->conductor().setTempo(120.);
    CHECK(rack->addTrack(Instrument::Modular, error) == 1);
    auto& engine = rack->engine(1);
    // Two short notes and a long one, then a note that is struck four times.
    StepEvent event;
    CHECK(engine.addMelodyNote(0, 0, 40, event));
    event.length = 4;
    CHECK(engine.addMelodyNote(0, 8, 40, event));
    rack->conductor().setPlaying(true);
    std::vector<float> bar = play(*rack, 2 * Rate / Block);
    const auto window = [&](double from, double to) {
        return peakOf({bar.begin() + long(from * Rate) * 2, bar.begin() + long(to * Rate) * 2});
    };
    CHECK(window(0., .12) > .02f);
    CHECK(window(.8, .99) < .002f);  // released at the end of its step
    CHECK(window(1.3, 1.45) > .02f); // still held by its length
    CHECK(window(1.9, 1.99) < .002f);
    rack->conductor().stop();
    play(*rack, 400);
    CHECK(rack->status()[1].voices == 0);
    // Live notes, the pads and note repeat, transport stopped.
    const auto live = engine.pressMelody(0, 52, 48, 100, 0, false);
    play(*rack, 40);
    CHECK(rack->status()[1].voices == 1);
    engine.releaseMelody(live);
    play(*rack, 300);
    CHECK(rack->status()[1].voices == 0);
    engine.triggerVelocity(3, 0, 100);
    play(*rack, 10);
    CHECK(rack->status()[1].voices == 1);
    engine.release(3);
    play(*rack, 300);
    CHECK(rack->status()[1].voices == 0);
    // The conductor can be a synth too.
    rack->setInstrument(0, Instrument::Modular);
    auto sound = makeSynth(11);
    setSynthKnob(sound, 0, .9);
    rack->setSynth(0, sound);
    CHECK(rack->conductor().addMelodyNote(0, 0, 60, {}));
    rack->setMute(1, true);
    rack->conductor().setPlaying(true);
    CHECK(peakOf(play(*rack, 200)) > .02f);
    const auto path = (output / "synth.labsone").u8string(), wav = (output / "synth.wav").u8string();
    CHECK(rack->conductor().exportCurrentPatternWav(wav, error));
    CHECK(rack->save(path, error));
    auto copy = std::make_unique<Rack>();
    CHECK(copy->open(path, error, warnings, imported) && !imported);
    CHECK(copy->track(0).instrument == Instrument::Modular && copy->track(0).synth == rack->track(0).synth);
    CHECK(copy->track(1).instrument == Instrument::Modular);
    copy->conductor().setPlaying(true);
    CHECK(peakOf(play(*copy, 200)) > .02f);
    copy->reset();
    CHECK(copy->track(0).instrument == Instrument::DrumKit);
}
// One core or four: the same samples.
static void testCoreList() {
    CHECK(Workers::coreList("\n").empty());
    CHECK((Workers::coreList("1-3\n") == std::vector<int>{1, 2, 3}));
    CHECK((Workers::coreList("0,2-3\n") == std::vector<int>{0, 2, 3}));
}
static void testCores(const fs::path& kit) {
    std::string error;
    std::array<std::vector<float>, 2> sound;
    for (int round = 0; round < 2; ++round) {
        auto rack = std::make_unique<Rack>();
        rack->setHelpers(round * 3);
        CHECK(rack->helpers() == round * 3);
        for (int track = 0; track < Tracks; ++track) {
            if (track)
                CHECK(rack->addTrack(Instrument(track % 3), error) == track);
            for (int slot = 0; slot < 3; ++slot)
                rack->setModule(track, slot, ModuleType(1 + (track * 3 + slot) % (int(ModuleType::Count) - 1)), 0, error);
            if (track % 3 != 2)
                CHECK(loadPad(rack->engine(track), kit, 0, "01-Kick.wav"));
            for (int step = track % 3; step < 16; step += 3)
                rack->engine(track).addMelodyNote(0, step, 40 + track, {});
        }
        rack->conductor().setTempo(141.);
        rack->conductor().setPlaying(true);
        sound[size_t(round)] = play(*rack, 1500);
    }
    float worst = 0;
    for (size_t i = 0; i < sound[0].size(); ++i)
        worst = std::max(worst, std::abs(sound[0][i] - sound[1][i]));
    std::printf("un coeur ou quatre : écart max %.8f pour une crête de %.3f\n", worst, peakOf(sound[0]));
    CHECK(peakOf(sound[0]) > .05f);
    CHECK(worst < 1e-4f);
}

static void testProject(const fs::path& output, const fs::path& kit) {
    std::string error;
    std::vector<std::string> warnings;
    bool imported = true;
    const auto folder = output / fs::u8path("projet é");
    fs::create_directories(folder / "sons");
    fs::copy_file(kit / "01-Kick.wav", folder / "sons" / "01-Kick.wav", fs::copy_options::overwrite_existing);
    auto rack = std::make_unique<Rack>();
    CHECK(loadPad(rack->conductor(), folder / "sons", 0, "01-Kick.wav"));
    CHECK(rack->addTrack(Instrument::Sampler, error) == 1);
    CHECK(rack->addTrack(Instrument::DrumKit, error) == 2);
    CHECK(rack->removeTrack(1));
    CHECK(rack->addTrack(Instrument::Sampler, error) == 1);
    CHECK(loadPad(rack->engine(1), folder / "sons", 0, "01-Kick.wav"));
    rack->setName(1, "Basse \"sale\" é");
    rack->setLevel(1, .7);
    rack->setPan(1, -.25);
    CHECK(rack->setModule(1, 0, ModuleType::Filter, 3, error));
    CHECK(rack->setModule(1, 4, ModuleType::Reverb, 2, error));
    auto module = rack->track(1).modules[0];
    module.knobs[0] = .33;
    module.wave = MotionWave::Triangle;
    module.depth = -.4;
    rack->updateModule(1, 0, module);
    StepEvent event;
    CHECK(rack->engine(1).addMelodyNote(2, 5, 40, event));
    CHECK(rack->engine(1).addMelodyNote(2, 5, 47, event));
    const auto path = folder / "essai.labsone";
    CHECK(rack->save(path.u8string(), error));
    // The project follows its folder.
    const auto moved = output / "ailleurs";
    fs::remove_all(moved);
    fs::rename(folder, moved);
    auto copy = std::make_unique<Rack>();
    CHECK(copy->open((moved / "essai.labsone").u8string(), error, warnings, imported));
    if (!error.empty())
        std::printf("%s\n", error.c_str());
    CHECK(!imported);
    const auto track = copy->track(1);
    CHECK(track.name == "Basse \"sale\" é" && track.level == .7 && track.pan == -.25);
    CHECK(track.instrument == Instrument::Sampler && copy->track(2).used && !copy->track(3).used);
    CHECK(track.modules[0].type == ModuleType::Filter && track.modules[0].model == 3);
    CHECK(track.modules[0].knobs[0] == .33 && track.modules[0].wave == MotionWave::Triangle &&
          track.modules[0].depth == -.4);
    CHECK(track.modules[4].type == ModuleType::Reverb);
    const auto snapshot = copy->engine(1).snapshot();
    CHECK(snapshot.sequences[2].melodyEvent(5, 40) && snapshot.sequences[2].melodyEvent(5, 47));
    CHECK(snapshot.durations[0] > 0.);
    // A broken file leaves the session as it is.
    std::ifstream in(moved / "essai.labsone", std::ios::binary);
    std::string text((std::istreambuf_iterator<char>(in)), {});
    std::ofstream(moved / fs::u8path("coupé.labsone"), std::ios::binary) << text.substr(0, text.size() / 2);
    CHECK(!copy->open((moved / fs::u8path("coupé.labsone")).u8string(), error, warnings, imported));
    CHECK(!error.empty());
    CHECK(copy->track(1).name == "Basse \"sale\" é");
    copy->reset();
    CHECK(copy->track(0).used && !copy->track(1).used);
}

static void testOldProject(const fs::path& project) {
    std::string error;
    std::vector<std::string> warnings;
    bool imported = false;
    auto rack = std::make_unique<Rack>();
    const bool opened = rack->open(project.u8string(), error, warnings, imported);
    CHECK(opened);
    if (!opened) {
        std::printf("%s\n", error.c_str());
        return;
    }
    CHECK(imported && !warnings.empty());
    const auto snapshot = rack->conductor().snapshot();
    CHECK(snapshot.tempo == 112. && snapshot.songLength > 0 && snapshot.durations[0] > 0.);
    int tracks = 0;
    for (const auto& track : rack->settings())
        if (track.used)
            std::printf("ancien projet : piste %d « %s »\n", ++tracks, track.name.c_str());
    rack->conductor().setPlaying(true);
    CHECK(peakOf(play(*rack, 400)) > .05f);
    if (tracks > 1) {
        CHECK(rack->track(1).instrument == Instrument::Modular);
        rack->setMute(0, true);
        play(*rack, 20);
        CHECK(peakOf(play(*rack, 800)) > .01f); // the old synth lanes are heard
    }
}

// The demo of the ZIP, as it is in this checkout, then with Windows line endings.
static void testDemo(const fs::path& folder) {
    std::string error;
    std::vector<std::string> warnings;
    bool imported = true;
    std::ifstream in(folder / "LABS-ONE-Demo.labsone", std::ios::binary);
    std::string text((std::istreambuf_iterator<char>(in)), {});
    CHECK(text.rfind("LABSONE 2\n", 0) == 0);
    std::string windows;
    for (char c : text)
        windows += c == '\n' ? std::string("\r\n") : std::string(1, c);
    std::ofstream(folder / "windows.labsone", std::ios::binary) << windows;
    for (const char* name : {"LABS-ONE-Demo.labsone", "windows.labsone"}) {
        auto rack = std::make_unique<Rack>();
        const bool opened = rack->open((folder / name).u8string(), error, warnings, imported);
        CHECK(opened && !imported && warnings.empty());
        if (!opened) {
            std::printf("%s : %s\n", name, error.c_str());
            continue;
        }
        CHECK(rack->track(3).used && rack->conductor().snapshot().durations[0] > 0.);
        rack->conductor().setPlaying(true);
        CHECK(peakOf(play(*rack, 400)) > .1f);
    }
}

// The interface changes everything while the sound runs.
static void testLive(const fs::path& output, const fs::path& kit) {
    auto rack = std::make_unique<Rack>();
    rack->setHelpers(3);
    loadPad(rack->conductor(), kit, 0, "01-Kick.wav");
    for (int step = 0; step < 16; step += 2)
        rack->conductor().toggle(0, step);
    std::atomic<bool> alive{true};
    std::atomic<float> peak{0.f};
    std::thread audio([&] {
        std::array<float, Block * 2> block;
        while (alive) {
            rack->render(block.data());
            for (float x : block)
                peak = std::max(peak.load(), std::isfinite(x) ? std::abs(x) : 1000.f);
        }
    });
    rack->conductor().setPlaying(true);
    std::string error;
    std::vector<std::string> warnings;
    bool imported = false;
    const auto path = (output / "direct.labsone").u8string();
    auto snapshot = std::make_unique<Snapshot>();
    for (int round = 0; round < 40; ++round) {
        const int track = rack->addTrack(Instrument(round % 3), error);
        CHECK(track > 0);
        if (round % 3 != 2)
            loadPad(rack->engine(track), kit, 0, "09-Rim.wav");
        rack->engine(track).triggerVelocity(0, 0, 100);
        rack->setSynth(track, makeSynth(round % 30));
        if (round % 7 == 3)
            rack->setInstrument(track, Instrument(round % 2 + 1));
        rack->setModule(track, round % ModuleSlots, ModuleType(1 + round % (int(ModuleType::Count) - 1)), 0, error);
        rack->moveModule(track, 0, 1 + round % 5);
        rack->setGroupAll(round % 8);
        rack->engine(track).snapshotInto(*snapshot);
        rack->status();
        if (round % 10 == 4)
            CHECK(rack->save(path, error));
        if (round % 10 == 9)
            CHECK(rack->open(path, error, warnings, imported));
        else if (round % 4 == 3)
            rack->removeTrack(1);
        if (rack->track(7).used)
            for (int extra = 4; extra < Tracks; ++extra)
                rack->removeTrack(extra);
        rack->conductor().setPlaying(true);
    }
    alive = false;
    audio.join();
    CHECK(peak > .01f && peak <= 1.f);
}

static void measure(const fs::path& kit) {
    std::string error;
    auto rack = std::make_unique<Rack>();
    const std::array<const char*, 4> files = {"01-Kick.wav", "02-Snare.wav", "05-Clap.wav", "01-Kick.wav"};
    for (int track = 0; track < Tracks; ++track) {
        if (track)
            rack->addTrack(track % 2 ? Instrument::Sampler : Instrument::DrumKit, error);
        for (int pad = 0; pad < 4; ++pad) {
            loadPad(rack->engine(track), kit, pad, files[size_t(pad)]);
            for (int step = pad % 2; step < 16; step += 2)
                rack->engine(track).toggle(pad, step);
        }
        for (int slot = 0; slot < 4; ++slot)
            rack->setModule(track, slot, ModuleType(1 + (track + slot) % 6), 0, error);
    }
    std::printf("mémoire audio : %u blocs sur 16384\n", audioPoolUsed());
    CHECK(audioPoolUsed() < 12000);
    rack->conductor().setPlaying(true);
    const auto time = [&](const char* what) {
        for (int helpers : {0, 1, 3}) {
            rack->setHelpers(helpers);
            play(*rack, 400);
            const auto start = std::chrono::steady_clock::now();
            play(*rack, 1875);
            const double seconds =
                std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
            std::printf("%s, %d coeur(s) : %.1f %% du temps\n", what, helpers + 1, seconds * 10.);
        }
    };
    time("8 pistes, 32 modules");
    for (int track = 0; track < Tracks; ++track) {
        rack->setInstrument(track, Instrument::Modular);
        rack->setSynth(track, makeSynth(track * 4));
        for (int step = 0; step < 16; step += 2)
            for (int voice = 0; voice < 3; ++voice)
                rack->engine(track).addMelodyNote(0, step, 40 + voice * 5, {});
    }
    time("8 pistes MODULAR en accords, 32 modules");
    for (int type = 1; type < int(ModuleType::Count); ++type)
        for (int model = 0; model < moduleModelCount(ModuleType(type)); ++model) {
            const auto settings = makeModule(ModuleType(type), model);
            auto processor = makeModuleDsp(settings);
            std::array<float, Block * 2> audio;
            double total = 0;
            for (int block = 0; block < 1000; ++block) {
                for (int i = 0; i < Block * 2; ++i)
                    audio[size_t(i)] = float(std::sin(.05 * (block * Block + i / 2)) * .5);
                const auto begin = std::chrono::steady_clock::now();
                processor->process(audio.data(), settings, {});
                total += std::chrono::duration<double>(std::chrono::steady_clock::now() - begin).count();
            }
            std::printf("  %-8s %-22s %.2f %%\n", moduleTypeName(ModuleType(type)),
                        moduleModelName(ModuleType(type), model), total * 100. * Rate / (1000. * Block));
        }
}

static int run(int count, char** arguments) {
    if (count < 4) {
        std::puts("usage : dossier-de-sortie demo-kit ancien-projet");
        return 2;
    }
    const fs::path output = fs::u8path(arguments[1]), kit = fs::u8path(arguments[2]);
    fs::remove_all(output);
    fs::create_directories(output);
    // "direct" runs only the test for a thread checker; "court" skips the measurements.
    if (count > 4 && std::string(arguments[4]) == "direct") {
        testLive(output, kit);
        return failures ? 1 : 0;
    }
    testModules();
    testSync(kit);
    testPolymeterAndSong(kit);
    testSynth(count < 5);
    testSynthTrack(output);
    testCoreList();
    testCores(kit);
    testProject(output, kit);
    fs::create_directories(output / "ancien");
    fs::copy_file(fs::u8path(arguments[3]), output / "ancien" / "ancien.kicklab");
    fs::copy(kit, output / "ancien" / "demo-kit");
    testOldProject(output / "ancien" / "ancien.kicklab");
    fs::create_directories(output / "demo");
    fs::copy_file(fs::u8path(arguments[3]).parent_path().parent_path() / "LABS-ONE-Demo.labsone",
                  output / "demo" / "LABS-ONE-Demo.labsone");
    fs::copy(kit, output / "demo" / "demo-kit");
    testDemo(output / "demo");
    testLive(output, kit);
    if (count < 5)
        measure(kit);
    std::puts(failures ? "DES TESTS ONT ÉCHOUÉ" : "Rack : tout est bon");
    return failures ? 1 : 0;
}

int main(int count, char** arguments) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    try {
        return run(count, arguments);
    } catch (const std::exception& error) {
        std::printf("ÉCHEC : %s\n", error.what());
        return 1;
    }
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// Writes demo/LABS-ONE-Demo.labsone. The samples are found next to the project.
// usage: make-demo <folder that holds demo-kit>
#include "rack.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
using namespace lab;
int main(int count, char** arguments) {
    if (count < 2)
        return 2;
    const auto folder = std::filesystem::absolute(std::filesystem::u8path(arguments[1]));
    const auto kit = folder / "demo-kit";
    auto rack = std::make_unique<Rack>();
    std::string error;
    const auto load = [&](Engine& engine, int pad, const char* file) {
        if (!engine.load(pad, (kit / file).u8string(), error))
            throw std::runtime_error(error);
    };
    const auto knob = [&](int track, int slot, std::initializer_list<std::pair<int, double>> values, MotionWave wave = MotionWave::Off,
                          double rate = .5, double depth = 0., int target = 0, double level = .5) {
        auto module = rack->track(track).modules[size_t(slot)];
        for (const auto& [index, value] : values)
            module.knobs[size_t(index)] = value;
        module.wave = wave;
        module.rate = rate;
        module.depth = depth;
        module.target = target;
        module.level = level;
        rack->updateModule(track, slot, module);
    };
    auto& drums = rack->conductor();
    drums.setTempo(134.);
    drums.setVolume(.7);
    // The kit is the same in blocks A and B.
    for (int block = 1; block < 4; ++block)
        drums.assignProgramToSequence(block, 0);
    const std::array<const char*, 16> files = {
        "01-Kick.wav",   "02-Snare.wav",  "03-Closed-Hat.wav", "04-Open-Hat.wav", "05-Clap.wav", "06-Low-Tom.wav",
        "07-Mid-Tom.wav", "08-High-Tom.wav", "09-Rim.wav", "10-Shaker.wav", "11-Claves.wav", "12-Cowbell.wav",
        "13-Bass-C.wav", "14-Bass-E.wav", "15-Bass-G.wav", "16-Chime.wav"};
    for (int pad = 0; pad < 16; ++pad)
        load(drums, pad, files[size_t(pad)]);
    const auto hits = [&](int block, int pad, std::initializer_list<int> steps, int velocity) {
        for (int step : steps) {
            drums.toggle(pad, step, block, 0);
            StepEvent event;
            event.velocity = velocity;
            drums.setStepEvent(pad, step, event, false, -1, block);
        }
    };
    for (int block = 0; block < 2; ++block) {
        hits(block, 0, {0, 4, 8, 12}, 127);
        hits(block, 3, {2, 6, 10, 14}, 74);
        hits(block, 8, {3, 11}, 62);
        hits(block, 5, {7, 15}, 70);
    }
    hits(1, 4, {4, 12}, 88);
    hits(1, 2, {0, 1, 3, 4, 5, 7, 8, 9, 11, 12, 13, 15}, 46);
    rack->setModule(0, 0, ModuleType::Drive, 1, error);
    knob(0, 0, {{0, .55}, {1, .45}, {7, .7}}, MotionWave::Off, .5, 0., 0, .46);
    rack->setName(0, "Batterie");

    const int bass = rack->addTrack(Instrument::Modular, error);
    auto sound = makeSynth(1); // Bielle EBM
    setSynthKnob(sound, 0, .42);
    setSynthKnob(sound, 1, .62);
    setSynthKnob(sound, 4, .4);
    rack->setSynth(bass, sound);
    rack->setName(bass, "Basse");
    rack->setLevel(bass, .95);
    for (int block = 0; block < 2; ++block)
        for (const auto& [step, note] : std::initializer_list<std::pair<int, int>>{
                 {2, 36}, {3, 36}, {6, 36}, {7, 39}, {10, 36}, {11, 36}, {14, block ? 43 : 35}, {15, 36}}) {
            StepEvent event;
            event.velocity = step % 4 == 3 ? 84 : 112;
            rack->engine(bass).addMelodyNote(block, step, note, event);
        }
    rack->setModule(bass, 0, ModuleType::Drive, 2, error);
    knob(bass, 0, {{0, .5}, {1, 6. / 7.}, {7, .55}}, MotionWave::Off, .5, 0., 0, .44);
    rack->setModule(bass, 1, ModuleType::Filter, 3, error);
    knob(bass, 1, {{0, .62}, {1, .5}, {2, .35}}, MotionWave::Sine, 1. / 9., .2, 0);

    const int bell = rack->addTrack(Instrument::Sampler, error);
    load(rack->engine(bell), 0, "16-Chime.wav");
    rack->setName(bell, "Cloche");
    rack->setLevel(bell, .85);
    rack->setPan(bell, .15);
    for (const auto& [step, note] : std::initializer_list<std::pair<int, int>>{{0, 36}, {19, 35}}) {
        rack->engine(bell).setPatternSettings(0, 2, 50);
        rack->engine(bell).setPatternSettings(1, 2, 50);
        for (int block = 0; block < 2; ++block)
            rack->engine(bell).addMelodyNote(block, step, note, {});
    }
    rack->setModule(bell, 0, ModuleType::Delay, 2, error);
    knob(bell, 0, {{0, 8. / 12.}, {1, .5}, {7, .6}});
    rack->setModule(bell, 1, ModuleType::Filter, 1, error);
    knob(bell, 1, {{0, .55}, {1, .5}}, MotionWave::Triangle, 0., .2, 0);
    rack->setModule(bell, 2, ModuleType::Reverb, 1, error);
    knob(bell, 2, {{1, .3}, {2, .5}, {7, .5}});

    const int haze = rack->addTrack(Instrument::Modular, error);
    sound = makeSynth(15); // Resonance fantome
    setSynthKnob(sound, 6, .5);
    rack->setSynth(haze, sound);
    rack->setName(haze, "Brume");
    rack->setLevel(haze, 1.1);
    for (int block = 0; block < 2; ++block) {
        rack->engine(haze).setPatternSettings(block, 4, 50);
        for (const auto& [step, note] : std::initializer_list<std::pair<int, int>>{{0, 48}, {0, 55}, {32, 47}, {32, 56}}) {
            StepEvent event;
            event.velocity = 96;
            event.length = 16;
            rack->engine(haze).addMelodyNote(block, step, note, event);
        }
    }
    rack->setModule(haze, 0, ModuleType::Granular, 0, error);
    knob(haze, 0, {{0, .7}, {1, .6}, {2, .4}, {3, .5}, {7, .5}}, MotionWave::Off, .5, 0., 0, .68);
    rack->setModule(haze, 1, ModuleType::RingMod, 0, error);
    knob(haze, 1, {{0, .45}, {5, .1}, {7, .25}});
    rack->setModule(haze, 2, ModuleType::Reverb, 1, error);
    knob(haze, 2, {{1, .3}, {2, .4}, {7, .5}});

    drums.addSongStep(0, 4);
    drums.addSongStep(1, 8);
    drums.addSongStep(0, 4);
    if (!error.empty()) {
        std::puts(error.c_str());
        return 1;
    }
    // Level of each track alone, to balance them.
    if (count > 3)
        for (int track = 0; track < Tracks; ++track) {
            if (!rack->track(track).used)
                continue;
            for (int other = 0; other < Tracks; ++other)
                rack->setSolo(other, other == track);
            drums.setPlaying(true);
            double sum = 0, peak = 0;
            std::array<float, Block * 2> audio;
            for (int block = 0; block < 1500; ++block) {
                rack->render(audio.data());
                for (float x : audio) {
                    sum += double(x) * x;
                    peak = std::max<double>(peak, std::abs(x));
                }
            }
            drums.stop();
            rack->setSolo(track, false);
            std::printf("%s : %.1f dB, crête %.2f\n", rack->track(track).name.c_str(),
                        10. * std::log10(sum / (1500. * Block * 2) + 1e-12), peak);
        }
    if (!rack->save((folder / "LABS-ONE-Demo.labsone").u8string(), error) ||
        (count > 2 && !drums.exportSongWav(arguments[2], error))) {
        std::puts(error.c_str());
        return 1;
    }
    return 0;
}

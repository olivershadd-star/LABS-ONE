// SPDX-License-Identifier: AGPL-3.0-or-later
// The cartridges, the motion, the freeze and the recipes of LABS ONE.
//   LabsOne-Device-Test <folder of the cartridges> <folder to write in> [all]
#include "rack.hpp"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <set>
#include <thread>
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
static double rms(const std::vector<float>& audio, size_t from = 0, size_t to = 0) {
    double sum = 0;
    to = to ? std::min(to, audio.size()) : audio.size();
    for (size_t i = from; i < to; ++i)
        sum += std::isfinite(audio[i]) ? double(audio[i]) * audio[i] : 1e6;
    return to > from ? std::sqrt(sum / double(to - from)) : 0.;
}
static double db(double value) {
    return 20 * std::log10(value + 1e-9);
}
static void notes(Rack& rack, int track, int offset = 0) {
    auto& engine = rack.engine(track);
    for (int step = 0; step < 16; step += 4)
        CHECK(engine.addMelodyNote(0, step, 48 + offset + step / 4 * 3, StepEvent{100, 100}));
}
static int blocksOfBar(double tempo) {
    return int(std::ceil(Rate * 240. / tempo / Block));
}
static void instruments() {
    for (const auto* info : Catalogue::get().instruments()) {
        Rack rack;
        std::string error;
        const int track = rack.addDeviceTrack(info->id, error);
        CHECK(track == 1);
        if (track < 0) {
            std::printf("%s : %s\n", info->id.c_str(), error.c_str());
            continue;
        }
        const auto device = rack.device(track, -1);
        CHECK(device && !device->pages().empty());
        CHECK(device->sounds() == info->sounds || !info->sounds);
        const auto silent = play(rack, 300);
        if (rms(silent) > 1e-5)
            std::printf("ÉCHEC %s joue tout seul : %.1f dB\n", info->id.c_str(), db(rms(silent))), ++failures;
        notes(rack, track, info->id == "rmc7.kit" ? -12 : 0);
        rack.conductor().setPlaying(true);
        std::vector<double> levels;
        for (int sound = 0; sound < std::max(1, device->sounds()); sound += std::max(1, device->sounds() / 8)) {
            if (device->sounds())
                CHECK(rack.loadSound(track, -1, sound));
            play(rack, blocksOfBar(133));
            levels.push_back(db(rms(play(rack, blocksOfBar(133)))));
        }
        const auto [low, high] = std::minmax_element(levels.begin(), levels.end());
        std::printf("%-16s %3d sons, %3zu pages, niveaux %.1f à %.1f dB\n", info->id.c_str(), device->sounds(),
                    device->pages().size(), *low, *high);
        CHECK(*high > -45. && *high < -3.);
        // It must become silent again.
        rack.conductor().setPlaying(false);
        play(rack, 48000 * 12 / Block);
        const double tail = db(rms(play(rack, 100)));
        if (tail > -70.)
            std::printf("  %s sonne encore 12 s après l'arrêt : %.1f dB\n", info->id.c_str(), tail);
        // Every knob of every page answers.
        std::set<std::string> mute;
        for (const auto& page : device->pages())
            for (int knob = 0; knob < PageKnobs; ++knob)
                if (const int index = page.parameters[size_t(knob)]; index >= 0) {
                    CHECK(!page.labels[size_t(knob)].empty());
                    if (device->text(index, device->get(index)).empty())
                        mute.insert(page.labels[size_t(knob)]);
                }
        if (!mute.empty())
            std::printf("  sans valeur écrite : %zu réglages, dont %s\n", mute.size(), mute.begin()->c_str());
    }
}
static void effects() {
    int tried = 0;
    std::vector<float> tone(Block * 2);
    for (const auto& info : Catalogue::get().all()) {
        if (info.instrument)
            continue;
        std::string error;
        auto device = Catalogue::get().make(info.id, error);
        if (!device) {
            std::printf("ÉCHEC %s : %s\n", info.id.c_str(), error.c_str());
            ++failures;
            continue;
        }
        ++tried;
        ModuleClock clock{133., 0., true};
        double energy = 0;
        bool finite = true;
        for (int block = 0; block < 500; ++block) {
            for (int i = 0; i < Block; ++i) {
                const double at = (block * Block + i) / double(Rate), beat = std::fmod(at * 133. / 60., 1.);
                tone[size_t(i) * 2] = tone[size_t(i) * 2 + 1] =
                    float(.4 * std::sin(at * 2 * 3.14159265 * 110.) * std::exp(-beat * 4.));
            }
            device->render(tone.data(), nullptr, 0, clock);
            clock.quarters += Block * clock.tempo / (Rate * 60.);
            for (float x : tone) {
                finite = finite && std::isfinite(x) && std::abs(x) < 64.f;
                if (block > 100)
                    energy += double(x) * x;
            }
        }
        const double level = db(std::sqrt(energy / (399. * Block * 2)));
        if (!finite || level > 9.) {
            std::printf("ÉCHEC effet %s (%s) : %.1f dB\n", info.id.c_str(), info.name.c_str(), level);
            ++failures;
        } else if (level < -70.)
            std::printf("  effet muet au départ : %s (%s) %.1f dB\n", info.id.c_str(), info.name.c_str(), level);
        const auto state = device->save();
        CHECK(device->restore(state));
        CHECK(!device->pages().empty() && state.find_first_of(" \n\r") == std::string::npos);
    }
    std::printf("%d effets essayés\n", tried);
}
static void wait(Rack& rack) {
    for (int i = 0; i < 1200 && rack.service().empty(); ++i)
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
}
static void freezing(const fs::path& work) {
    // Without the other cartridges, two effects of KICK do the same work.
    const auto effect = [](const char* wanted, size_t instead) {
        return Catalogue::get().find(wanted) ? std::string(wanted) : Catalogue::get().effects("KICK")[instead]->id;
    };
    const std::string one = effect("anksfx.crush", 20), two = effect("rmc7.fx.13", 60);
    for (const std::string id : {"swarm", "modular", "rmc7.synthe", "rmc7.kit", "sxt", "morphor"}) {
        if (!Catalogue::get().find(id))
            continue;
        Rack rack;
        std::string error;
        const int track = rack.addDeviceTrack(id, error);
        CHECK(track == 1);
        CHECK(rack.setDevice(track, 0, one, error));
        CHECK(rack.setDevice(track, 1, two, error));
        notes(rack, track, id == "rmc7.kit" ? -12 : 0);
        const int bar = blocksOfBar(133);
        const auto listen = [&] {
            rack.conductor().stop();
            play(rack, 600);
            rack.conductor().setPlaying(true);
            play(rack, bar * 2);
            return play(rack, bar * 2);
        };
        const auto live = listen();
        const auto before = std::chrono::steady_clock::now();
        CHECK(rack.freeze(track, error));
        wait(rack);
        const double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - before).count();
        CHECK(rack.track(track).frozen);
        CHECK(!rack.device(track, -1));
        const auto cold = listen();
        // Free phases and a random LFO change each take: MORPHOR alone moves by 4 dB from bar to bar.
        double worst = 0;
        for (int part = 0; part < 16; ++part) {
            const size_t length = live.size() / 16;
            const double a = db(rms(live, part * length, (part + 1) * length)),
                         b = db(rms(cold, part * length, (part + 1) * length));
            if (a > -50. || b > -50.)
                worst = std::max(worst, std::abs(a - b));
        }
        std::printf("gel %-12s %.1f s, vivant %.1f dB, gelé %.1f dB, écart maximal d'un temps %.1f dB, charge %d ‰\n", id.c_str(),
                    seconds, db(rms(live)), db(rms(cold)), worst, rack.status()[size_t(track)].permille);
        CHECK(std::abs(db(rms(live)) - db(rms(cold))) < (id == "morphor" ? 4. : 2.) && worst < 12.);
        // The fader is alive, the project keeps the frozen sound.
        rack.setLevel(track, .5);
        CHECK(rms(listen()) < rms(cold) * .8);
        rack.setLevel(track, 1.);
        const auto file = (work / ("gel-" + id + ".labsone")).u8string();
        CHECK(rack.save(file, error));
        Rack other;
        std::vector<std::string> warnings;
        bool imported = false;
        CHECK(other.open(file, error, warnings, imported));
        CHECK(other.track(track).frozen && !other.device(track, -1));
        other.conductor().setPlaying(true);
        play(other, bar * 2);
        CHECK(std::abs(db(rms(play(other, bar * 2))) - db(rms(cold))) < 1.);
        CHECK(other.thaw(track, error));
        if (!error.empty())
            std::printf("%s\n", error.c_str());
        CHECK(other.device(track, -1) && other.device(track, 0) && other.device(track, 1));
        play(other, bar * 2);
        CHECK(std::abs(db(rms(play(other, bar * 2))) - db(rms(live))) < 2.5);
        // Another tempo: the track says that its ice is old.
        rack.conductor().setTempo(150.);
        rack.service();
        play(rack, 200);
        CHECK(rack.status()[size_t(track)].freezeStale);
        CHECK(rack.thaw(track, error));
        CHECK(!rack.track(track).frozen);
    }
}
static void moving(const fs::path& work) {
    if (!Catalogue::get().find("swarm"))
        return;
    Rack rack;
    std::string error;
    const int track = rack.addDeviceTrack("swarm", error);
    CHECK(rack.setDevice(track, 0, "kick.Capacitor2", error) || rack.setDevice(track, 0, "anksfx.filter", error));
    notes(rack, track);
    const auto swarm = rack.device(track, -1);
    const int cutoff = swarm->find("cutoff");
    CHECK(cutoff >= 0);
    const double base = swarm->get(cutoff);
    rack.editMotion(track, [&](TrackMotion& motion) {
        auto& curve = motion.curves[0];
        curve.target = {swarm->uid(), cutoff};
        curve.bars = 1.;
        CurveData data;
        CHECK(curveFromWords("Ouvre Lent", data));
        curve.data = std::make_shared<const CurveData>(data);
    });
    rack.conductor().setPlaying(true);
    const int bar = blocksOfBar(133);
    play(rack, bar);
    // The knob keeps its own value under the curve.
    CHECK(std::abs(swarm->get(cutoff) - base) < 1e-6);
    const auto moved = play(rack, bar);
    const auto bright = [&](size_t from, size_t to) {
        double sum = 0.;
        for (size_t i = from + 2; i < to; ++i)
            sum += std::abs(moved[i] - moved[i - 2]);
        return sum / (rms(moved, from, to) + 1e-9);
    };
    std::printf("filtre ouvert par la courbe : %.1f puis %.1f\n", bright(0, moved.size() / 4) / 1000,
                bright(moved.size() * 3 / 4, moved.size()) / 1000);
    CHECK(bright(0, moved.size() / 4) * 1.2 < bright(moved.size() * 3 / 4, moved.size()));
    rack.editMotion(track, [&](TrackMotion& motion) {
        motion.curves[0].on = false;
        motion.locks[0].push_back({4, {swarm->uid(), cutoff}, 0., false});
        motion.lfo.target = {swarm->uid(), swarm->find("mix")};
        motion.lfo.depth = .5;
        motion.scenes[0].values = {{{swarm->uid(), cutoff}, 1.}};
        motion.scenes[1].values = {{{swarm->uid(), cutoff}, .2}};
    });
    play(rack, bar);
    const auto locked = play(rack, bar);
    CHECK(rms(locked) > 0.);
    const auto recipe = (work / "recette.labsrecette").u8string();
    CHECK(rack.saveRecipe(track, recipe, error));
    const int copy = rack.openRecipe(recipe, -1, error);
    CHECK(copy == 2);
    CHECK(rack.device(copy, -1) && rack.device(copy, -1)->info().id == "swarm" && rack.device(copy, 0));
    const auto motion = rack.motion(copy);
    CHECK(motion.curves[0].data && motion.lfo.target && motion.scenes[1].values.size() == 1);
    CHECK(motion.curves[0].target.device == rack.device(copy, -1)->uid());
    const auto file = (work / "mouvement.labsone").u8string();
    CHECK(rack.save(file, error));
    Rack other;
    std::vector<std::string> warnings;
    bool imported = false;
    CHECK(other.open(file, error, warnings, imported) && !imported && warnings.empty());
    const auto back = other.motion(track);
    CHECK(back.locks[0].size() == 1 && back.locks[0][0].step == 4 && back.lfo.depth == .5 && !back.curves[0].on);
}
static void sequencing() {
    if (!Catalogue::get().find("rmc7.kit"))
        return;
    Rack rack;
    std::string error;
    const int track = rack.addDeviceTrack("rmc7.kit", error);
    auto& engine = rack.engine(track);
    CHECK(engine.addMelodyNote(0, 0, 36, StepEvent{100, 100}));
    const int bar = blocksOfBar(133);
    rack.conductor().setPlaying(true);
    const auto energy = [&](int bars) {
        std::vector<double> all;
        for (int i = 0; i < bars; ++i)
            all.push_back(rms(play(rack, bar)));
        return all;
    };
    CHECK(energy(2)[1] > 1e-3);
    // One loop out of two.
    int half = 0;
    for (int condition = 0; condition < ConditionCount; ++condition)
        if (std::string(conditionName(condition)) == "1:2")
            half = condition;
    CHECK(half > 0);
    engine.setStepCondition(0, 0, -1, 36, half);
    rack.conductor().stop();
    play(rack, bar);
    rack.conductor().setPlaying(true);
    const auto loops = energy(4);
    CHECK(loops[0] > loops[1] * 3. && loops[2] > loops[3] * 3.);
    // Seven steps against sixteen, and a track twice as fast.
    engine.setStepCondition(0, 0, -1, 36, 0);
    engine.setSequenceLength(7, 0);
    CHECK(engine.snapshot().sequences[0].playedSteps() == 7);
    rack.setSpeed(track, 2.);
    CHECK(rms(play(rack, bar * 2)) > 1e-3);
}
int main(int argc, char** argv) {
    if (argc < 3)
        return 2;
    const fs::path work = fs::u8path(argv[2]);
    fs::create_directories(work);
    Catalogue::get().open(argv[1]);
    std::printf("%zu machines et effets\n", Catalogue::get().all().size());
    sequencing();
    moving(work);
    freezing(work);
    instruments();
    effects();
    Catalogue::get().close();
    std::printf(failures ? "%d échecs\n" : "Cartouches : tout est bon\n", failures);
    return failures != 0;
}

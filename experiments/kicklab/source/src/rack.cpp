// SPDX-License-Identifier: AGPL-3.0-or-later
#include "rack.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace lab {
namespace {
using Clock = std::chrono::steady_clock;
constexpr double PanCentre = 1.4142135623730951;
constexpr double MaxLevel = 1.25;
double cost(Clock::time_point since) {
    return std::chrono::duration<double>(Clock::now() - since).count() * Rate / Block;
}
} // namespace

const char* instrumentName(Instrument instrument) {
    static const std::array<const char*, size_t(Instrument::Count)> names = {"Drum Kit", "Sampler"};
    return names[size_t(std::clamp(int(instrument), 0, int(Instrument::Count) - 1))];
}

struct Rack::Strip {
    TrackSettings settings;
    std::array<std::unique_ptr<ModuleDsp>, ModuleSlots> modules;
    double left = -1., right = -1.; // gains at the end of the last block
    double engineCost = 0., load = 0.;
    float peak = 0.f;

    void rebuild() {
        for (int slot = 0; slot < ModuleSlots; ++slot)
            modules[size_t(slot)] = makeModuleDsp(settings.modules[size_t(slot)]);
    }
};

Rack::Rack() {
    for (auto& strip : strips)
        strip = std::make_unique<Strip>();
    engines[0] = std::make_unique<Engine>();
    engines[0]->setMixHook(this);
    strips[0]->settings.used = true;
    strips[0]->settings.name = instrumentName(Instrument::DrumKit);
}
Rack::~Rack() {
    engines[0]->setMixHook(nullptr);
}
Engine& Rack::engine(int track) {
    return track > 0 && track < Tracks && engines[size_t(track)] ? *engines[size_t(track)] : *engines[0];
}

int Rack::addTrack(Instrument instrument, std::string& error) {
    int track = 1;
    while (track < Tracks && engines[size_t(track)])
        ++track;
    if (track == Tracks) {
        error = "Les huit pistes sont déjà utilisées.";
        return -1;
    }
    auto created = std::make_unique<Engine>();
    created->follow(engines[0].get());
    if (instrument == Instrument::Sampler)
        created->setSamplerDefaults();
    auto strip = std::make_unique<Strip>();
    strip->settings.used = true;
    strip->settings.instrument = instrument;
    strip->settings.name = instrumentName(instrument);
    std::lock_guard<std::mutex> lock(mutex);
    engines[size_t(track)].swap(created);
    strips[size_t(track)].swap(strip);
    return track;
}
bool Rack::removeTrack(int track) {
    if (track <= 0 || track >= Tracks || !engines[size_t(track)])
        return false;
    std::unique_ptr<Engine> engine;
    auto strip = std::make_unique<Strip>();
    std::lock_guard<std::mutex> lock(mutex);
    engine.swap(engines[size_t(track)]);
    strip.swap(strips[size_t(track)]);
    return true;
}
void Rack::setInstrument(int track, Instrument instrument) {
    if (track < 0 || track >= Tracks || !engines[size_t(track)])
        return;
    if (instrument == Instrument::Sampler)
        engines[size_t(track)]->setSamplerDefaults();
    std::lock_guard<std::mutex> lock(mutex);
    auto& settings = strips[size_t(track)]->settings;
    if (settings.name == instrumentName(settings.instrument))
        settings.name = instrumentName(instrument);
    settings.instrument = instrument;
}
void Rack::setName(int track, const std::string& name) {
    if (track < 0 || track >= Tracks || name.empty() || name.size() > 128)
        return;
    std::lock_guard<std::mutex> lock(mutex);
    strips[size_t(track)]->settings.name = name;
}
void Rack::setLevel(int track, double level) {
    if (track < 0 || track >= Tracks || !std::isfinite(level))
        return;
    std::lock_guard<std::mutex> lock(mutex);
    strips[size_t(track)]->settings.level = std::clamp(level, 0., MaxLevel);
}
void Rack::setPan(int track, double pan) {
    if (track < 0 || track >= Tracks || !std::isfinite(pan))
        return;
    std::lock_guard<std::mutex> lock(mutex);
    strips[size_t(track)]->settings.pan = std::clamp(pan, -1., 1.);
}
void Rack::setMute(int track, bool mute) {
    if (track < 0 || track >= Tracks)
        return;
    std::lock_guard<std::mutex> lock(mutex);
    strips[size_t(track)]->settings.mute = mute;
}
void Rack::setSolo(int track, bool solo) {
    if (track < 0 || track >= Tracks)
        return;
    std::lock_guard<std::mutex> lock(mutex);
    strips[size_t(track)]->settings.solo = solo;
}
bool Rack::setModule(int track, int slot, ModuleType type, int model, std::string& error) {
    if (track < 0 || track >= Tracks || slot < 0 || slot >= ModuleSlots)
        return false;
    const auto next = makeModule(type, model);
    std::unique_ptr<ModuleDsp> processor;
    try {
        processor = makeModuleDsp(next);
    } catch (const std::exception& problem) {
        error = std::string("Module non chargé : ") + problem.what();
        return false;
    }
    std::lock_guard<std::mutex> lock(mutex);
    auto& strip = *strips[size_t(track)];
    auto& current = strip.settings.modules[size_t(slot)];
    const auto before = current;
    current = next;
    if (before.type == type) { // another model keeps the movement and the level
        current.on = before.on;
        current.level = before.level;
        current.wave = before.wave;
        current.rate = before.rate;
        current.depth = before.depth;
        current.target = moduleKnobName(type, model, before.target)[0] ? before.target : 0;
    }
    strip.modules[size_t(slot)].swap(processor);
    return true;
}
void Rack::updateModule(int track, int slot, const ModuleSettings& next) {
    if (track < 0 || track >= Tracks || slot < 0 || slot >= ModuleSlots)
        return;
    std::lock_guard<std::mutex> lock(mutex);
    auto& current = strips[size_t(track)]->settings.modules[size_t(slot)];
    if (current.type != next.type || current.model != next.model)
        return;
    current = next;
    for (auto& knob : current.knobs)
        knob = std::isfinite(knob) ? std::clamp(knob, 0., 1.) : 0.;
    current.level = std::clamp(current.level, 0., 1.);
    current.rate = std::clamp(current.rate, 0., 1.);
    current.depth = std::clamp(current.depth, -1., 1.);
    current.target = std::clamp(current.target, 0, ModuleKnobs - 1);
}
void Rack::moveModule(int track, int from, int to) {
    if (track < 0 || track >= Tracks || from < 0 || from >= ModuleSlots || to < 0 || to >= ModuleSlots)
        return;
    std::lock_guard<std::mutex> lock(mutex);
    auto& strip = *strips[size_t(track)];
    std::swap(strip.settings.modules[size_t(from)], strip.settings.modules[size_t(to)]);
    strip.modules[size_t(from)].swap(strip.modules[size_t(to)]);
}
void Rack::setGroupAll(int group) {
    for (auto& engine : engines)
        if (engine)
            engine->setGroup(group);
}
void Rack::reset() {
    std::array<std::unique_ptr<Engine>, Tracks> oldEngines;
    std::array<std::unique_ptr<Strip>, Tracks> oldStrips;
    for (auto& strip : oldStrips)
        strip = std::make_unique<Strip>();
    oldStrips[0]->settings.used = true;
    oldStrips[0]->settings.name = instrumentName(Instrument::DrumKit);
    {
        std::lock_guard<std::mutex> lock(mutex);
        for (int track = 1; track < Tracks; ++track)
            engines[size_t(track)].swap(oldEngines[size_t(track)]);
        strips.swap(oldStrips);
    }
    engines[0]->resetProject();
}

std::array<TrackSettings, Tracks> Rack::settings() {
    std::array<TrackSettings, Tracks> result;
    std::lock_guard<std::mutex> lock(mutex);
    for (int track = 0; track < Tracks; ++track)
        result[size_t(track)] = strips[size_t(track)]->settings;
    return result;
}
TrackSettings Rack::track(int index) {
    std::lock_guard<std::mutex> lock(mutex);
    return strips[size_t(std::clamp(index, 0, Tracks - 1))]->settings;
}
std::array<TrackStatus, Tracks> Rack::status() {
    std::array<TrackStatus, Tracks> result;
    // Never hold the track lock while asking an engine: the audio thread takes
    // these locks in the other order.
    for (int track = 0; track < Tracks; ++track)
        if (engines[size_t(track)])
            engines[size_t(track)]->readPosition(result[size_t(track)].sequence, result[size_t(track)].step,
                                                 result[size_t(track)].playBar, result[size_t(track)].bars,
                                                 result[size_t(track)].queued);
    std::lock_guard<std::mutex> lock(mutex);
    for (int track = 0; track < Tracks; ++track) {
        result[size_t(track)].peak = strips[size_t(track)]->peak;
        result[size_t(track)].permille = int(std::lround(strips[size_t(track)]->load * 1000.));
    }
    return result;
}

// Audio thread, with the conductor locked.
void Rack::processStrip(int track, float* audio, const ModuleClock& clock, bool audible) {
    auto& strip = *strips[size_t(track)];
    const auto& settings = strip.settings;
    for (int slot = 0; slot < ModuleSlots; ++slot)
        if (strip.modules[size_t(slot)])
            strip.modules[size_t(slot)]->process(audio, settings.modules[size_t(slot)], clock);
    const double level = audible ? settings.level * settings.level : 0.;
    const double angle = (settings.pan + 1.) * .78539816339744831;
    const double left = level * std::cos(angle) * PanCentre, right = level * std::sin(angle) * PanCentre;
    if (strip.left < 0.) {
        strip.left = left;
        strip.right = right;
    }
    const double leftStep = (left - strip.left) / Block, rightStep = (right - strip.right) / Block;
    float peak = 0.f;
    for (int n = 0; n < Block; ++n) {
        strip.left += leftStep;
        strip.right += rightStep;
        audio[n * 2] = float(audio[n * 2] * strip.left);
        audio[n * 2 + 1] = float(audio[n * 2 + 1] * strip.right);
        peak = std::max({peak, std::abs(audio[n * 2]), std::abs(audio[n * 2 + 1])});
    }
    strip.left = left;
    strip.right = right;
    strip.peak = std::max(peak, strip.peak * .9f);
}
void Rack::mix(float* bus, const MixContext& context) {
    std::lock_guard<std::mutex> lock(mutex);
    const double framesPerQuarter = Rate * 60. / context.tempo;
    bool discontinuity = false;
    if (context.playing) {
        // A new start, or the conductor went back to its first step at once.
        discontinuity = context.restarted || context.quarters + 1e-6 < lastQuarters ||
                        (!wasPlaying && context.quarters == 0.);
        if (discontinuity)
            origin = context.quarters;
        lastQuarters = context.quarters;
    }
    // In Song mode every track follows the block of the conductor.
    const bool songStarts = context.playing && context.songPlaying && !wasSong;
    const bool songMoves = songStarts || (context.songPlaying && context.transitionFrame >= 0) ||
                           (context.songPlaying && context.sequence != songSequence);
    if (songMoves) {
        origin = context.quarters + std::max(0, context.transitionFrame) / framesPerQuarter;
        for (int track = 1; track < Tracks; ++track)
            if (engines[size_t(track)])
                engines[size_t(track)]->jumpToSequence(context.sequence);
        songSequence = context.sequence;
    }
    wasSong = context.playing ? context.songPlaying : false;
    wasPlaying = context.playing;

    bool anySolo = false;
    for (const auto& strip : strips)
        anySolo = anySolo || (strip->settings.used && strip->settings.solo);
    const ModuleClock clock{context.tempo, context.quarters, context.playing};
    std::array<float, Block * 2> audio;
    for (int track = 0; track < Tracks; ++track) {
        auto& strip = *strips[size_t(track)];
        if (!strip.settings.used)
            continue;
        const auto start = Clock::now();
        const bool audible = !strip.settings.mute && (!anySolo || strip.settings.solo);
        if (track == 0)
            processStrip(0, bus, clock, audible);
        else if (engines[size_t(track)]) {
            auto& engine = *engines[size_t(track)];
            engine.followHost(context.tempo, context.playing, context.quarters - origin,
                              discontinuity || songMoves);
            engine.renderFollower(audio.data());
            processStrip(track, audio.data(), clock, audible);
            for (int i = 0; i < Block * 2; ++i)
                bus[i] += audio[size_t(i)];
        }
        strip.load += .02 * (cost(start) - strip.load);
    }
}
void Rack::stopped() {
    std::vector<Engine*> followers;
    {
        std::lock_guard<std::mutex> lock(mutex);
        wasPlaying = wasSong = false;
        origin = lastQuarters = 0.;
        songSequence = -1;
        for (int track = 1; track < Tracks; ++track)
            if (engines[size_t(track)])
                followers.push_back(engines[size_t(track)].get());
    }
    for (auto* follower : followers)
        follower->stopFollower();
}
void Rack::exportStarts() {
    // An export never begins with the tail of what was playing.
    std::array<std::unique_ptr<Strip>, Tracks> fresh;
    {
        std::lock_guard<std::mutex> lock(mutex);
        for (int track = 0; track < Tracks; ++track) {
            fresh[size_t(track)] = std::make_unique<Strip>();
            fresh[size_t(track)]->settings = strips[size_t(track)]->settings;
        }
    }
    for (auto& strip : fresh)
        strip->rebuild();
    std::lock_guard<std::mutex> lock(mutex);
    strips.swap(fresh);
}
double Rack::longestPattern() {
    double longest = 0.;
    for (int track = 1; track < Tracks; ++track)
        if (engines[size_t(track)])
            longest = std::max(longest, engines[size_t(track)]->patternQuarters());
    return longest;
}

// Projects ---------------------------------------------------------------------
bool Rack::save(const std::string& path, std::string& error) {
    std::error_code ignored;
    const auto destination = std::filesystem::absolute(std::filesystem::u8path(path), ignored);
    const auto folder = destination.parent_path().lexically_normal().u8string();
    std::ofstream file(destination, std::ios::binary | std::ios::trunc);
    if (!file) {
        error = "Impossible d’enregistrer.";
        return false;
    }
    const auto tracks = settings();
    int count = 0;
    for (const auto& track : tracks)
        count += track.used;
    file << std::setprecision(17) << "LABSONE 1\nTRACKS " << count << '\n';
    for (int index = 0; index < Tracks; ++index) {
        const auto& track = tracks[size_t(index)];
        if (!track.used)
            continue;
        file << "TRACK " << index << ' ' << int(track.instrument) << ' ' << std::quoted(track.name) << ' '
             << track.level << ' ' << track.pan << ' ' << track.mute << ' ' << track.solo << "\nMODULES "
             << ModuleSlots << '\n';
        for (const auto& module : track.modules) {
            file << int(module.type) << ' ' << module.model << ' ' << module.on << ' ' << ModuleKnobs;
            for (double knob : module.knobs)
                file << ' ' << knob;
            file << ' ' << module.level << ' ' << int(module.wave) << ' ' << module.rate << ' ' << module.depth
                 << ' ' << module.target << '\n';
        }
        std::ostringstream content;
        if (!engines[size_t(index)]->save(content, error, folder))
            return false;
        const auto text = content.str();
        file << "ENGINE " << text.size() << '\n' << text << '\n';
    }
    file << "END\n";
    file.close();
    if (!file) {
        error = "L'écriture du projet n'a pas pu être terminée.";
        return false;
    }
    return true;
}

bool Rack::open(const std::string& path, std::string& error, std::vector<std::string>& warnings,
                bool& imported, const std::string& sampleRoot) {
    warnings.clear();
    imported = false;
    const auto source = std::filesystem::u8path(path);
    std::error_code problem;
    const auto size = std::filesystem::file_size(source, problem);
    if (problem || size > uintmax_t(512) * 1024 * 1024) {
        error = "Projet introuvable ou trop volumineux.";
        return false;
    }
    std::string text;
    {
        std::ifstream file(source, std::ios::binary);
        text.resize(size_t(size));
        if (!file.read(text.data(), std::streamsize(size))) {
            error = "Projet illisible.";
            return false;
        }
    }
    if (text.rfind("KICKLAB", 0) == 0) {
        imported = true;
        return openLegacy(path, text, error, warnings, sampleRoot);
    }
    const auto folder = std::filesystem::absolute(source, problem).parent_path().u8string();
    std::istringstream file(text);
    std::string tag;
    int version = 0, count = 0;
    if (!(file >> tag >> version) || tag != "LABSONE") {
        error = "Ce fichier n'est pas un projet LABS ONE.";
        return false;
    }
    if (version > 1) {
        error = "Ce projet vient d'une version plus récente de LABS ONE.";
        return false;
    }
    error = "Projet LABS ONE incomplet.";
    if (version < 1 || !(file >> tag >> count) || tag != "TRACKS" || count < 1 || count > Tracks)
        return false;
    std::array<std::unique_ptr<Engine>, Tracks> newEngines;
    std::array<std::unique_ptr<Strip>, Tracks> newStrips;
    std::string conductorText;
    for (auto& strip : newStrips)
        strip = std::make_unique<Strip>();
    for (int entry = 0; entry < count; ++entry) {
        int index = -1, instrument = 0, slots = 0;
        TrackSettings track;
        if (!(file >> tag >> index >> instrument >> std::quoted(track.name) >> track.level >> track.pan >>
              track.mute >> track.solo) ||
            tag != "TRACK" || index < 0 || index >= Tracks || newStrips[size_t(index)]->settings.used ||
            instrument < 0 || instrument >= int(Instrument::Count) || track.name.size() > 128 ||
            !std::isfinite(track.level) || track.level < 0. || track.level > MaxLevel ||
            !std::isfinite(track.pan) || track.pan < -1. || track.pan > 1. || !(file >> tag >> slots) ||
            tag != "MODULES" || slots != ModuleSlots)
            return false;
        track.used = true;
        track.instrument = Instrument(instrument);
        for (auto& module : track.modules) {
            int type = 0, knobs = 0, wave = 0;
            if (!(file >> type >> module.model >> module.on >> knobs) || type < 0 ||
                type >= int(ModuleType::Count) || knobs != ModuleKnobs)
                return false;
            module.type = ModuleType(type);
            if (type && (module.model < 0 || module.model >= moduleModelCount(module.type)))
                return false;
            for (auto& knob : module.knobs)
                if (!(file >> knob) || !(knob >= 0. && knob <= 1.))
                    return false;
            if (!(file >> module.level >> wave >> module.rate >> module.depth >> module.target) ||
                !(module.level >= 0. && module.level <= 1.) || wave < 0 || wave >= int(MotionWave::Count) ||
                !(module.rate >= 0. && module.rate <= 1.) || !(module.depth >= -1. && module.depth <= 1.) ||
                module.target < 0 || module.target >= ModuleKnobs)
                return false;
            module.wave = MotionWave(wave);
        }
        size_t length = 0;
        if (!(file >> tag >> length) || tag != "ENGINE" || file.get() != '\n')
            return false;
        const auto start = size_t(file.tellg());
        if (length > text.size() - start)
            return false;
        auto content = text.substr(start, length);
        file.seekg(std::streamoff(start + length));
        if (index == 0)
            conductorText = std::move(content);
        else {
            auto created = std::make_unique<Engine>();
            std::istringstream stream(content);
            if (!created->open(stream, error, sampleRoot, folder))
                return false;
            created->follow(engines[0].get());
            newEngines[size_t(index)] = std::move(created);
        }
        newStrips[size_t(index)]->settings = track;
        newStrips[size_t(index)]->rebuild();
    }
    if (!(file >> tag) || tag != "END" || conductorText.empty())
        return false;
    engines[0]->stop();
    std::istringstream stream(conductorText);
    if (!engines[0]->open(stream, error, sampleRoot, folder))
        return false;
    error.clear();
    std::lock_guard<std::mutex> lock(mutex);
    for (int track = 1; track < Tracks; ++track)
        engines[size_t(track)].swap(newEngines[size_t(track)]);
    strips.swap(newStrips);
    return true;
}

// LABS ONE 0.9 and older wrote "KICKLAB 21" to "KICKLAB 28" with sections that
// KICK does not know. Their common part is the format 20 of KICK.
namespace {
struct OldNote {
    int step = 0, note = 0;
    StepEvent event;
};
struct OldLane {
    std::string name;
    double level = 1.;
    int group = 0;
    std::array<int, Groups> bars{}, swing{};
    std::array<std::vector<OldNote>, Groups> notes;
};
size_t section(const std::string& text, const char* name) {
    return text.find(std::string("\n") + name + ' ');
}
// Versions 25 and later add a fade and a flag to each event, and long notes.
std::string shortEvents(const std::string& line, int leading) {
    std::istringstream in(line);
    std::ostringstream out;
    std::string word;
    for (int i = 0; i < leading && in >> word; ++i)
        out << (i ? " " : "") << word;
    int velocity, probability, ratchet, length, fade, timed;
    while (in >> velocity >> probability >> ratchet >> length >> fade >> timed)
        out << ' ' << velocity << ' ' << probability << ' ' << ratchet << ' ' << std::clamp(length, 1, 16);
    return out.str();
}
std::string commonPart(const std::string& text, int version, size_t extras, size_t song) {
    const auto line = text.find('\n');
    std::string common = "KICKLAB 20" + text.substr(line, extras + 1 - line);
    const auto end = section(text, "SYNTH_TRACKS");
    common += text.substr(song + 1, end == std::string::npos ? std::string::npos : end - song);
    if (version < 25)
        return common;
    std::istringstream in(common);
    std::ostringstream out;
    bool harmony = false;
    for (std::string row; std::getline(in, row);) {
        if (row.rfind("DEVT ", 0) == 0)
            row = shortEvents(row, 2);
        else if (row.rfind("MEVT", 0) == 0)
            row = shortEvents(row, 1);
        else if (row == "HARMONY")
            harmony = true;
        else if (harmony && !row.empty() && (row[0] < '0' || row[0] > '9'))
            harmony = false;
        else if (harmony && row.find(' ') != std::string::npos)
            row = shortEvents(row, 2);
        out << row << '\n';
    }
    return out.str();
}
} // namespace

bool Rack::openLegacy(const std::string& path, const std::string& text, std::string& error,
                      std::vector<std::string>& warnings, const std::string& sampleRoot) {
    std::error_code ignored;
    const auto folder =
        std::filesystem::absolute(std::filesystem::u8path(path), ignored).parent_path().u8string();
    int version = 0;
    {
        std::string tag;
        std::istringstream(text) >> tag >> version;
    }
    const auto tones = section(text, "TONES");
    const auto song = text.rfind("\nSONG ");
    const bool labs = version >= 21 && version <= 28 && tones != std::string::npos &&
                      song != std::string::npos && song > tones;
    double firstLevel = 1.;
    std::vector<OldLane> lanes;
    std::string content = labs ? commonPart(text, version, tones, song) : text;
    if (labs) {
        // Pads that held a synth: their notes become a track of their own.
        std::vector<int> tonePads;
        for (size_t at = section(text, "TONE"); at != std::string::npos && at < song;
             at = text.find("\nTONE ", at + 1)) {
            std::string tag;
            int program = 0, pad = 0;
            std::istringstream row(text.substr(at + 1, 64));
            if (row >> tag >> program >> pad && pad >= 0 && pad < Pads &&
                std::find(tonePads.begin(), tonePads.end(), pad) == tonePads.end())
                tonePads.push_back(pad);
        }
        const auto lanesAt = section(text, "SYNTH_TRACKS");
        if (lanesAt != std::string::npos) {
            std::istringstream in(text.substr(lanesAt + 1));
            std::string tag;
            std::array<double, 4> levels{1., 1., 1., 1.};
            in >> tag >> levels[0] >> levels[1] >> levels[2] >> levels[3];
            firstLevel = std::sqrt(std::clamp(levels[0], 0., 1.));
            for (int index = 0; index < 3 && in >> tag && tag == "LANE"; ++index) {
                bool present = false, hasTone = false;
                if (!(in >> present) || !present)
                    continue;
                OldLane lane;
                lane.name = "Tone " + std::to_string(index + 2);
                lane.level = std::sqrt(std::clamp(levels[size_t(index) + 1], 0., 1.));
                in >> lane.group >> hasTone;
                for (int group = 0; group < Groups; ++group) {
                    while (in >> tag && tag != "RIFF") {
                    }
                    int count = 0;
                    if (!(in >> lane.bars[size_t(group)] >> lane.swing[size_t(group)] >> count))
                        break;
                    for (int i = 0; i < count; ++i) {
                        OldNote note;
                        int fade = 0;
                        if (!(in >> note.step >> note.note >> note.event.velocity >> note.event.length >> fade >>
                              note.event.probability >> note.event.ratchet))
                            break;
                        lane.notes[size_t(group)].push_back(note);
                    }
                }
                lanes.push_back(std::move(lane));
            }
        }
        const auto pitches = section(text, "PADPITCHES");
        if (pitches != std::string::npos) {
            std::istringstream in(text.substr(pitches + 1, song - pitches));
            std::string tag;
            int count = 0;
            in >> tag >> count;
            std::array<OldLane, Pads> pads;
            for (int i = 0; i < count; ++i) {
                int sequence = 0, pad = 0;
                OldNote note;
                if (!(in >> sequence >> pad >> note.step >> note.note))
                    break;
                if (sequence >= 0 && sequence < Groups && pad >= 0 && pad < Pads)
                    pads[size_t(pad)].notes[size_t(sequence)].push_back(note);
            }
            for (int pad : tonePads) {
                auto& lane = pads[size_t(pad)];
                if (std::all_of(lane.notes.begin(), lane.notes.end(),
                                [](const auto& notes) { return notes.empty(); }))
                    continue;
                lane.name = "Tone pad " + std::to_string(pad + 1);
                lanes.push_back(std::move(lane));
            }
        }
        if (!tonePads.empty() || !lanes.empty())
            warnings.push_back(
                "Les synthés Modular et MS1 de ce projet ne sont pas encore dans LABS ONE 0.10. Leurs notes "
                "sont gardées sur des pistes Sampler, sans son tant que tu n'y mets pas de sample.");
        warnings.push_back("Ton ancien fichier n'est pas modifié. Enregistre pour créer un nouveau projet.");
    }
    engines[0]->stop();
    std::istringstream stream(content);
    if (!engines[0]->open(stream, error, sampleRoot, folder))
        return false;
    // The conductor is loaded: the other tracks are replaced.
    std::array<std::unique_ptr<Engine>, Tracks> oldEngines;
    std::array<std::unique_ptr<Strip>, Tracks> newStrips;
    for (auto& strip : newStrips)
        strip = std::make_unique<Strip>();
    auto& first = newStrips[0]->settings;
    first.used = true;
    first.name = instrumentName(Instrument::DrumKit);
    first.level = firstLevel;
    {
        std::lock_guard<std::mutex> lock(mutex);
        for (int track = 1; track < Tracks; ++track)
            engines[size_t(track)].swap(oldEngines[size_t(track)]);
        strips.swap(newStrips);
    }
    const auto before = engines[0]->snapshot();
    for (const auto& lane : lanes) {
        std::string problem;
        const int track = addTrack(Instrument::Sampler, problem);
        if (track < 0) {
            warnings.push_back("Plus de huit pistes : « " + lane.name + " » n'a pas été reprise.");
            continue;
        }
        setName(track, lane.name);
        setLevel(track, lane.level);
        for (int group = 0; group < Groups; ++group) {
            const bool own = lane.bars[size_t(group)] > 0;
            const auto& pattern = before.sequences[size_t(group)];
            engines[size_t(track)]->setPatternSettings(group, own ? lane.bars[size_t(group)] : pattern.bars,
                                                       own ? lane.swing[size_t(group)] : pattern.swing);
            for (const auto& note : lane.notes[size_t(group)]) {
                auto event = note.event;
                event.length = std::clamp(event.length, 1, 16);
                event.velocity = std::clamp(event.velocity, 1, 127);
                event.probability = std::clamp(event.probability, 0, 100);
                event.ratchet = std::clamp(event.ratchet, 1, 8);
                engines[size_t(track)]->addMelodyNote(group, note.step, note.note, event);
            }
        }
        engines[size_t(track)]->setGroup(lane.group ? lane.group : before.group);
    }
    return true;
}
} // namespace lab

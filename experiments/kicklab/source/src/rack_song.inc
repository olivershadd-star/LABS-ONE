// SPDX-License-Identifier: AGPL-3.0-or-later
// Scenes, Song, bounce and recorder of the rack. Included at the end of rack.cpp.

// Scenes and Song ------------------------------------------------------------------------
// A track that arrives plays its first pattern in the current scene.
void Rack::trackArrives(int track) {
    timeline.scenes[size_t(timeline.scene)].patterns[size_t(track)] = 0;
    origins[size_t(track)] = sceneStart;
}
void Rack::trackLeaves(int track) {
    for (auto& scene : timeline.scenes)
        scene.patterns[size_t(track)] = NoPattern;
    queuedPatterns[size_t(track)] = SamePattern;
}
SongData Rack::song() {
    std::lock_guard<std::mutex> lock(mutex);
    return timeline;
}
SongPlace Rack::songPlace() {
    SongPlace result;
    int scene = 0, section = -1;
    {
        std::lock_guard<std::mutex> lock(mutex);
        result.queuedScene = queuedScene;
        result.queuedSection = queuedSection;
        result.queuedPatterns = queuedPatterns;
        result.position = std::max(0., blockQuarters);
        scene = timeline.scene;
        if (timeline.songMode && timeline.section < int(timeline.sections.size()))
            section = timeline.section;
    }
    result.length = section >= 0 ? sectionQuarters(section) : sceneQuarters(scene);
    return result;
}
void Rack::editSong(const std::function<void(SongData&)>& job) {
    SongData before = song(), after = before;
    after.sections.reserve(MaxSections);
    job(after);
    if (after.sections.size() > size_t(MaxSections))
        after.sections.resize(size_t(MaxSections));
    std::lock_guard<std::mutex> lock(mutex);
    // The place moves on while the interface works.
    after.scene = timeline.scene;
    after.section = std::clamp(timeline.section, 0, std::max(0, int(after.sections.size()) - 1));
    after.scenes[size_t(after.scene)].used = true;
    std::swap(timeline, after);
}
// With the transport stopped: every engine shows the pattern of the scene.
void Rack::applyScene() {
    SceneData scene;
    {
        std::lock_guard<std::mutex> lock(mutex);
        scene = timeline.scenes[size_t(timeline.scene)];
        queuedScene = queuedSection = -1;
        queuedPatterns.fill(SamePattern);
    }
    for (int track = 0; track < Tracks; ++track) {
        auto* engine = engines[size_t(track)].get();
        if (!engine)
            continue;
        const int pattern = scene.patterns[size_t(track)];
        if (pattern >= 0)
            engine->jumpToSequence(pattern);
        engine->setResting(pattern < 0);
    }
}
void Rack::chooseScene(int scene) {
    if (scene < 0 || scene >= Scenes)
        return;
    const bool playing = engines[0]->transport().playing;
    {
        std::lock_guard<std::mutex> lock(mutex);
        timeline.scenes[size_t(scene)].used = true;
        if (playing) {
            queuedScene = scene == timeline.scene ? -1 : scene;
            queuedSection = -1;
            return;
        }
        timeline.scene = scene;
    }
    applyScene();
}
void Rack::chooseSection(int section) {
    const bool playing = engines[0]->transport().playing;
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (section < 0 || section >= int(timeline.sections.size()))
            return;
        songOver = false;
        if (playing && timeline.songMode) {
            queuedSection = section == timeline.section ? -1 : section;
            queuedScene = -1;
            return;
        }
        timeline.section = section;
        if (!timeline.songMode)
            return;
        timeline.scene = timeline.sections[size_t(section)].scene;
    }
    applyScene();
}
void Rack::choosePattern(int track, int pattern) {
    if (track < 0 || track >= Tracks || !engines[size_t(track)] || pattern < NoPattern || pattern >= Sequences)
        return;
    const bool playing = engines[0]->transport().playing;
    {
        std::lock_guard<std::mutex> lock(mutex);
        auto& now = timeline.scenes[size_t(timeline.scene)].patterns[size_t(track)];
        if (playing) {
            queuedPatterns[size_t(track)] = now == pattern ? SamePattern : pattern;
            return;
        }
        now = pattern;
    }
    if (pattern >= 0)
        engines[size_t(track)]->jumpToSequence(pattern);
    engines[size_t(track)]->setResting(pattern < 0);
}
void Rack::setSongMode(bool on) {
    const bool playing = engines[0]->transport().playing;
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (timeline.songMode == on)
            return;
        timeline.songMode = on;
        songOver = false;
        queuedScene = queuedSection = -1;
        if (!on || timeline.sections.empty())
            return;
        timeline.section = std::clamp(timeline.section, 0, int(timeline.sections.size()) - 1);
        if (playing) {
            queuedSection = timeline.section;
            return;
        }
        timeline.scene = timeline.sections[size_t(timeline.section)].scene;
    }
    applyScene();
}
void Rack::play(bool on) {
    bool over = false;
    {
        std::lock_guard<std::mutex> lock(mutex);
        over = on && songOver;
    }
    if (over)
        restartSong();
    engines[0]->setPlaying(on);
}
void Rack::halt() {
    engines[0]->stop();
    const auto waits = songPlace();
    if (waits.queuedSection >= 0)
        chooseSection(waits.queuedSection);
    else if (waits.queuedScene >= 0)
        chooseScene(waits.queuedScene);
    else
        for (int track = 0; track < Tracks; ++track)
            if (waits.queuedPatterns[size_t(track)] != SamePattern)
                choosePattern(track, waits.queuedPatterns[size_t(track)]);
    std::lock_guard<std::mutex> lock(mutex);
    queuedScene = queuedSection = -1;
    queuedPatterns.fill(SamePattern);
}
void Rack::restartSong() {
    const bool playing = engines[0]->snapshot().playing;
    engines[0]->stop();
    {
        std::lock_guard<std::mutex> lock(mutex);
        songOver = false;
        if (timeline.songMode && !timeline.sections.empty()) {
            const int last = int(timeline.sections.size()) - 1;
            timeline.section = timeline.loop ? std::clamp(timeline.loopFirst, 0, last) : 0;
            timeline.scene = timeline.sections[size_t(timeline.section)].scene;
        }
    }
    applyScene();
    if (playing)
        engines[0]->setPlaying(true);
}
int Rack::freePattern(int track) {
    if (track < 0 || track >= Tracks || !engines[size_t(track)])
        return NoPattern;
    unsigned taken = engines[size_t(track)]->filledPatterns();
    const auto arrangement = song();
    for (const auto& scene : arrangement.scenes)
        if (scene.used && scene.patterns[size_t(track)] >= 0)
            taken |= 1u << scene.patterns[size_t(track)];
    for (int index = 0; index < Sequences; ++index)
        if (!(taken >> index & 1u))
            return index;
    return NoPattern;
}
int Rack::ensurePattern(int track) {
    if (track < 0 || track >= Tracks || !engines[size_t(track)])
        return NoPattern;
    {
        std::lock_guard<std::mutex> lock(mutex);
        const int now = timeline.scenes[size_t(timeline.scene)].patterns[size_t(track)];
        if (now >= 0)
            return now;
        if (const int soon = queuedPatterns[size_t(track)]; soon >= 0)
            return soon;
    }
    const int free = freePattern(track);
    if (free < 0)
        return free;
    if (track && engines[0]->transport().playing) { // it rests: nothing is cut, so it lands at once, in time with the scene
        {
            std::lock_guard<std::mutex> lock(mutex);
            timeline.scenes[size_t(timeline.scene)].patterns[size_t(track)] = free;
            queuedPatterns[size_t(track)] = SamePattern;
        }
        engines[size_t(track)]->jumpToSequence(free);
        engines[size_t(track)]->setResting(false);
    } else
        choosePattern(track, free);
    return free;
}
double Rack::sceneQuarters(int index) {
    SceneData scene;
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (index < 0 || index >= Scenes)
            return 4.;
        scene = timeline.scenes[size_t(index)];
    }
    double longest = 0.;
    for (int track = 0; track < Tracks; ++track)
        if (engines[size_t(track)] && scene.patterns[size_t(track)] >= 0)
            longest = std::max(longest, engines[size_t(track)]->patternQuarters(scene.patterns[size_t(track)]) /
                                            strips[size_t(track)]->settings.speed);
    return longest > 0. ? longest : 4.;
}
double Rack::sectionQuarters(int index) {
    SectionData section;
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (index < 0 || index >= int(timeline.sections.size()))
            return 4.;
        section = timeline.sections[size_t(index)];
    }
    return section.bars > 0 ? section.bars * 4. : sceneQuarters(section.scene);
}
bool Rack::uniqueScene(int index) {
    if (index < 0 || index >= Scenes)
        return false;
    auto scene = song().scenes[size_t(index)];
    for (int track = 0; track < Tracks; ++track) {
        const int pattern = scene.patterns[size_t(track)];
        if (pattern < 0 || !engines[size_t(track)])
            continue;
        const int free = freePattern(track);
        if (free < 0)
            return false;
        engines[size_t(track)]->copySequence(pattern, free);
        editMotion(track, [&](TrackMotion& motion) { motion.locks[size_t(free)] = motion.locks[size_t(pattern)]; });
        scene.patterns[size_t(track)] = free;
        editSong([&](SongData& data) { data.scenes[size_t(index)].patterns[size_t(track)] = free; });
    }
    if (index == song().scene)
        for (int track = 0; track < Tracks; ++track)
            if (engines[size_t(track)] && scene.patterns[size_t(track)] >= 0) {
                if (engines[0]->transport().playing) {
                    // The copy goes on where the pattern was at the next line of the grid.
                    std::lock_guard<std::mutex> lock(mutex);
                    queuedPatterns[size_t(track)] = scene.patterns[size_t(track)];
                } else
                    engines[size_t(track)]->jumpToSequence(scene.patterns[size_t(track)]);
            }
    return true;
}
void Rack::deleteScene(int scene) {
    if (scene < 0 || scene >= Scenes)
        return;
    editSong([&](SongData& data) {
        data.scenes[size_t(scene)] = {};
        data.sections.erase(std::remove_if(data.sections.begin(), data.sections.end(),
                                           [&](const auto& section) { return section.scene == scene; }),
                            data.sections.end());
    });
    if (scene != song().scene)
        return;
    if (engines[0]->transport().playing) { // it falls silent, the transport goes on
        std::lock_guard<std::mutex> lock(mutex);
        queuedPatterns.fill(NoPattern);
        turn.on = false;
    } else
        applyScene();
}
void Rack::copyScene(int from, int to) {
    if (from < 0 || from >= Scenes || to < 0 || to >= Scenes || from == to)
        return;
    editSong([&](SongData& data) { data.scenes[size_t(to)] = data.scenes[size_t(from)]; });
    if (to == song().scene && !engines[0]->transport().playing)
        applyScene();
}
bool Rack::duplicateTrack(int from, int to, bool notes, std::string& error) {
    if (from < 0 || from >= Tracks || to < 0 || to >= Tracks || from == to || !engines[size_t(from)])
        return false;
    const auto here = track(from);
    if (here.loop.on) {
        if (engines[size_t(to)] && !removeTrack(to)) {
            error = "La lettre A mène le tempo : un bounce ne va pas dessus.";
            return false;
        }
        return addLoop(here.loop.file, here.loop.bars, here.loop.tempo, to, error);
    }
    const auto text = construction(from, error);
    if (text.empty())
        return false;
    if (to > 0 && engines[size_t(to)])
        removeTrack(to);
    if (!engines[size_t(to)] && addTrack(Instrument::Sampler, error, to) != to)
        return false;
    if (!rebuildFrom(to, text, error))
        return false;
    setLevel(to, here.level);
    setPan(to, here.pan);
    if (!notes) {
        const auto blank = std::make_unique<Engine>();
        for (int sequence = 0; sequence < Sequences; ++sequence) {
            EditTarget target;
            target.scope = EditScope::Sequence;
            target.sequence = sequence;
            const auto empty = blank->captureEdit(target);
            engines[size_t(to)]->applyEdit(target, empty.get(), error);
        }
        editMotion(to, [](TrackMotion& motion) {
            for (auto& locks : motion.locks)
                locks.clear();
        });
    }
    editSong([&](SongData& data) {
        for (int scene = 0; scene < Scenes; ++scene)
            data.scenes[size_t(scene)].patterns[size_t(to)] =
                notes ? data.scenes[size_t(scene)].patterns[size_t(from)] : scene == data.scene ? 0 : NoPattern;
    });
    const int now = song().scenes[size_t(song().scene)].patterns[size_t(to)];
    if (now >= 0)
        engines[size_t(to)]->jumpToSequence(now);
    engines[size_t(to)]->setResting(now < 0);
    return true;
}
void Rack::shareKits() {
    for (int track = 0; track < Tracks; ++track)
        if (engines[size_t(track)] && this->track(track).instrument == Instrument::DrumKit)
            engines[size_t(track)]->shareKit();
}
// Projects of 0.12 and before: the pattern N of every track is the scene N, and
// the steps of the Song are its sections.
void Rack::songFromOldProject() {
    SongData data;
    data.sections.reserve(MaxSections);
    std::array<int, Tracks> now{};
    unsigned filled = 1;
    for (int track = 0; track < Tracks; ++track)
        if (engines[size_t(track)]) {
            filled |= engines[size_t(track)]->filledPatterns();
            now[size_t(track)] = engines[size_t(track)]->snapshot().sequence;
        } else
            now[size_t(track)] = NoPattern;
    const auto shown = engines[0]->snapshot();
    for (int step = 0; step < shown.songLength; ++step)
        filled |= 1u << shown.song[size_t(step)].sequence;
    for (int index = 0; index < Sequences; ++index) {
        if (!(filled >> index & 1u))
            continue;
        auto& scene = data.scenes[size_t(index)];
        scene.used = true;
        scene.colour = index;
        for (int track = 0; track < Tracks; ++track)
            scene.patterns[size_t(track)] = engines[size_t(track)] ? index : NoPattern;
    }
    for (int step = 0; step < shown.songLength; ++step) {
        const auto& item = shown.song[size_t(step)];
        const auto& sequence = shown.sequences[size_t(item.sequence)];
        const double quarters = (sequence.endPlaybackBar(true) - sequence.firstPlaybackBar(true)) * sequence.meter().quarterNotes();
        for (int repeat = 0; repeat < item.repeats && data.sections.size() < size_t(MaxSections); ++repeat)
            data.sections.push_back({item.sequence, std::max(1, int(std::lround(quarters / 4.)))});
    }
    int scene = 0;
    while (scene < Scenes && !(data.scenes[size_t(scene)].used && data.scenes[size_t(scene)].patterns == now))
        ++scene;
    if (scene == Scenes) { // the tracks were on different patterns
        scene = 0;
        while (data.scenes[size_t(scene)].used)
            ++scene;
        data.scenes[size_t(scene)].used = true;
        data.scenes[size_t(scene)].patterns = now;
    }
    data.scene = scene;
    {
        std::lock_guard<std::mutex> lock(mutex);
        std::swap(timeline, data);
    }
    applyScene();
}
// Audio thread, before the block: does a scene, a section or a pattern start in it ?
void Rack::prepare() {
    const auto now = engines[0]->transport();
    int force = SamePattern;
    double frame = 0.;
    bool over = false;
    {
        std::lock_guard<std::mutex> lock(mutex);
        turn.on = false;
        if (!now.playing || now.song || now.restarting || now.quarters + 1e-6 < lastQuarters ||
            (!wasPlaying && now.quarters == 0.))
            return;
        const double framesPerQuarter = Rate * 60. / now.tempo;
        const double reach = now.quarters + (Block - .5) / framesPerQuarter, slack = 1. / framesPerQuarter;
        const auto lengthOf = [&](const SectionData& section) {
            if (section.bars > 0)
                return section.bars * 4.;
            double longest = 0.;
            const auto& scene = timeline.scenes[size_t(section.scene)];
            for (int track = 0; track < Tracks; ++track)
                if (engines[size_t(track)] && scene.patterns[size_t(track)] >= 0)
                    longest = std::max(longest, engines[size_t(track)]->patternQuarters(scene.patterns[size_t(track)]) /
                                                    strips[size_t(track)]->settings.speed);
            return longest > 0. ? longest : 4.;
        };
        const auto line = [&]() {
            if (timeline.grid == 0.)
                return now.quarters;
            if (timeline.grid < 0.) {
                const double length = timeline.songMode && timeline.section < int(timeline.sections.size())
                                          ? lengthOf(timeline.sections[size_t(timeline.section)])
                                          : lengthOf({timeline.scene, 0});
                return sceneStart + std::ceil((now.quarters - slack - sceneStart) / length) * length;
            }
            return sceneStart + std::ceil((now.quarters - slack - sceneStart) / timeline.grid) * timeline.grid;
        };
        const int sections = int(timeline.sections.size());
        double at = -1.;
        int scene = -1;
        if (timeline.songMode && sections && queuedSection < 0) {
            timeline.section = std::min(timeline.section, sections - 1);
            const double end = sceneStart + lengthOf(timeline.sections[size_t(timeline.section)]);
            if (end < reach) {
                at = std::max(end, now.quarters);
                const int last = std::min(timeline.loopLast, sections - 1), first = std::clamp(timeline.loopFirst, 0, last);
                int next = timeline.section + 1;
                if (timeline.loop && (timeline.section == last || next >= sections))
                    next = first;
                if (next >= sections)
                    over = true;
                else {
                    timeline.section = next;
                    scene = timeline.sections[size_t(next)].scene;
                }
            }
        }
        const bool waits = queuedScene >= 0 || queuedSection >= 0 ||
                           std::any_of(queuedPatterns.begin(), queuedPatterns.end(), [](int p) { return p != SamePattern; });
        if (at < 0. && waits) {
            const double next = line();
            if (next < reach) {
                at = std::max(next, now.quarters);
                if (queuedSection >= 0 && queuedSection < sections) {
                    timeline.section = queuedSection;
                    scene = timeline.sections[size_t(queuedSection)].scene;
                } else if (queuedScene >= 0)
                    scene = queuedScene;
                queuedScene = queuedSection = -1;
            }
        }
        if (at < 0. && !over)
            return;
        if (!over) {
            turn.patterns.fill(SamePattern);
            if (scene >= 0) {
                timeline.scene = scene;
                sceneStart = at;
                turn.patterns = timeline.scenes[size_t(scene)].patterns;
            }
            auto& patterns = timeline.scenes[size_t(timeline.scene)].patterns;
            for (int track = 0; track < Tracks; ++track)
                if (const int wanted = std::exchange(queuedPatterns[size_t(track)], SamePattern); wanted != SamePattern && scene < 0)
                    patterns[size_t(track)] = turn.patterns[size_t(track)] = wanted;
            turn.on = true;
            turn.at = at;
            force = turn.patterns[0];
            frame = (at - now.quarters) * framesPerQuarter;
        }
    }
    if (over) {
        songOver = true;
        engines[0]->setPlaying(false);
        return;
    }
    if (force != SamePattern)
        engines[0]->forceChange(force < 0 ? engines[0]->position().sequence : force, frame, force < 0);
}
bool Rack::exportAudio(const std::string& path, bool wholeSong, std::string& error) {
    const auto before = song();
    if (wholeSong && before.sections.empty()) {
        error = "La chanson est vide : pose d'abord des scènes.";
        return false;
    }
    double quarters = 0.;
    if (wholeSong)
        for (int index = 0; index < int(before.sections.size()); ++index)
            quarters += sectionQuarters(index);
    else
        quarters = sceneQuarters(before.scene);
    const bool playing = engines[0]->snapshot().playing;
    engines[0]->stop();
    const double tempo = engines[0]->snapshot().tempo;
    const bool done = engines[0]->exportRendered(path, quarters * Rate * 60. / tempo, error, [&] {
        {
            std::lock_guard<std::mutex> lock(mutex);
            timeline.songMode = wholeSong;
            timeline.loop = false;
            if (wholeSong) {
                timeline.section = 0;
                timeline.scene = timeline.sections[0].scene;
            }
        }
        applyScene();
        engines[0]->setPlaying(true);
    });
    {
        std::lock_guard<std::mutex> lock(mutex);
        timeline.songMode = before.songMode;
        timeline.loop = before.loop;
        timeline.scene = before.scene;
        timeline.section = before.section;
        songOver = false;
    }
    applyScene();
    if (playing)
        engines[0]->setPlaying(true);
    return done;
}

// The recorder ---------------------------------------------------------------------------
void Rack::setFolders(const std::string& bounces, const std::string& takes) {
    bounceFolder = bounces;
    takeFolder = takes;
}
// Audio thread. `quarters` counts from the start of the pattern of the source.
void Rack::capture(Take& now, const float* audio, double quarters, double tempo, bool playing, bool moved, bool audible) {
    const auto state = RecordState(now.state.load());
    if (state != RecordState::Waiting && state != RecordState::Recording)
        return;
    const double framesPerQuarter = Rate * 60. / tempo;
    const bool timed = now.order.mode != RecordOrder::Detect;
    if (now.bounce && !audible) {
        now.state = int(RecordState::Muted);
        return;
    }
    const auto line = [&] { return std::ceil((quarters - 1. / framesPerQuarter) / 4.) * 4.; };
    int first = 0;
    if (state == RecordState::Waiting) {
        first = -1;
        if (!timed) {
            for (int n = 0; n < Block && first < 0; ++n)
                if (std::max(std::abs(audio[n * 2]), std::abs(audio[n * 2 + 1])) >= now.order.threshold)
                    first = n;
        } else if (playing) {
            const double start = line(), frame = (start - quarters) * framesPerQuarter;
            if (frame < Block - .5) {
                first = std::max(0, int(std::lround(frame)));
                now.first = start;
            }
        }
        if (first < 0)
            return;
        now.tempo = tempo;
        const auto longest = int64_t(now.audio.size() / 2);
        now.wanted = timed && now.order.bars ? std::min(longest, int64_t(std::llround(now.order.bars * 4. * framesPerQuarter)) + LoopTail)
                                             : longest;
        now.state = int(RecordState::Recording);
    } else if (timed) {
        const auto reason = !playing ? RecordState::Stopped : tempo != now.tempo ? RecordState::TempoChanged
                                                          : moved && now.bounce  ? RecordState::Moved
                                                                                 : RecordState::Recording;
        if (reason != RecordState::Recording) {
            // A sample keeps what it has; a bounce must be whole.
            now.state = int(now.bounce ? reason : RecordState::Ready);
            return;
        }
        if (now.stop.exchange(false)) {
            const double end = line();
            now.wanted = std::min(now.wanted.load(), int64_t(std::llround((end - now.first) * framesPerQuarter)) + LoopTail);
        }
    } else if (now.stop.exchange(false)) {
        now.state = int(RecordState::Ready);
        return;
    }
    const auto at = now.written.load(), wanted = now.wanted.load();
    const int count = int(std::clamp<int64_t>(wanted - at, 0, Block - first));
    std::copy_n(audio + first * 2, size_t(count) * 2, now.audio.data() + at * 2);
    now.written = at + count;
    if (at + count >= wanted)
        now.state = int(RecordState::Ready);
}
void Rack::finished(float* audio) {
    std::array<float, Block * 2> input;
    const int mode = inputMode;
    const auto size = uint64_t(ring.size() / 2);
    const auto written = ringWritten.load(std::memory_order_acquire);
    auto read = ringRead.load(std::memory_order_relaxed);
    if (written - read > uint64_t(Block) * 8) // the two clocks are not the same: catch up
        read = written - uint64_t(Block) * 2;
    if (written - read >= uint64_t(Block)) {
        for (int n = 0; n < Block; ++n, ++read) {
            const auto place = size_t(read % size) * 2;
            input[size_t(n) * 2] = ring[place + (mode == 2)];
            input[size_t(n) * 2 + 1] = ring[place + (mode != 1)];
        }
    } else
        input.fill(0.f);
    ringRead.store(read, std::memory_order_release);
    const auto peakOf = [](const float* data) {
        float peak = 0.f;
        for (int n = 0; n < Block * 2; ++n)
            peak = std::max(peak, std::abs(data[n]));
        return peak;
    };
    const auto meter = [&](size_t index, float peak) { sourcePeaks[index] = std::max(peak, sourcePeaks[index].load() * .93f); };
    meter(0, peakOf(audio));
    meter(size_t(Tracks) + 1, peakOf(input.data()));
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (take && !take->bounce && (take->order.source == FromMaster || take->order.source == FromInput))
            capture(*take, take->order.source == FromMaster ? audio : input.data(), blockQuarters, blockTempo, blockPlaying, blockMoved,
                    true);
    }
    if (inputMonitor)
        for (int n = 0; n < Block * 2; ++n)
            audio[n] = std::clamp(audio[n] + input[size_t(n)], -1.f, 1.f);
}
void Rack::feedInput(const float* interleaved, int frames) {
    const auto size = uint64_t(ring.size() / 2);
    auto written = ringWritten.load(std::memory_order_relaxed);
    for (int frame = 0; frame < frames; ++frame, ++written) {
        const auto place = size_t(written % size) * 2;
        ring[place] = interleaved[frame * 2];
        ring[place + 1] = interleaved[frame * 2 + 1];
    }
    ringWritten.store(written, std::memory_order_release);
}
float Rack::inputPeak(int source) {
    if (source >= 0 && source < Tracks) {
        std::lock_guard<std::mutex> lock(mutex);
        return strips[size_t(source)]->peak;
    }
    return sourcePeaks[source == FromMaster ? 0 : size_t(Tracks) + 1];
}
RecordStatus Rack::recording() {
    std::lock_guard<std::mutex> lock(mutex);
    RecordStatus result;
    if (!take)
        return result;
    result.state = RecordState(take->state.load());
    result.bounce = take->bounce;
    result.seconds = double(take->written) / Rate;
    if (take->order.mode != RecordOrder::Detect && take->order.bars)
        result.wanted = double(take->wanted) / Rate;
    return result;
}
void Rack::stopTake() {
    std::lock_guard<std::mutex> lock(mutex);
    if (!take)
        return;
    if (take->state == int(RecordState::Waiting) || take->bounce)
        take->state = int(RecordState::Cancelled);
    else
        take->stop = true;
}
void Rack::cancelTake() {
    std::shared_ptr<Take> gone;
    std::lock_guard<std::mutex> lock(mutex);
    gone.swap(take);
}
bool Rack::startTake(const RecordOrder& order, int track, int pad, std::string& error) {
    if (recording().state != RecordState::Idle) {
        error = "Un enregistrement est déjà en cours.";
        return false;
    }
    auto next = std::make_shared<Take>();
    next->order = order;
    next->track = track;
    next->pad = pad;
    try {
        next->audio.assign(size_t(Rate) * 60 * 2, 0.f);
    } catch (const std::bad_alloc&) {
        error = "Il n'y a plus assez de mémoire pour enregistrer.";
        return false;
    }
    std::lock_guard<std::mutex> lock(mutex);
    take.swap(next);
    return true;
}
std::string Rack::construction(int track, std::string& error) {
    std::ostringstream stream;
    stream << std::setprecision(17);
    {
        std::lock_guard<std::mutex> lock(mutex);
        auto& strip = *strips[size_t(track)];
        if (!strip.settings.frozen)
            strip.describe();
    }
    auto& strip = *strips[size_t(track)];
    stream << int(strip.settings.instrument) << ' ' << std::quoted(strip.settings.name) << '\n';
    writeStrip(stream, strip, engines[size_t(track)].get());
    if (!engines[size_t(track)]->save(stream, error))
        return {};
    return stream.str();
}
bool Rack::startBounce(int track, int bars, BounceKind kind, std::string& error) {
    if (track < 0 || track >= Tracks || !engines[size_t(track)] || bars < 1)
        return false;
    if (recording().state != RecordState::Idle) {
        error = "Un enregistrement est déjà en cours.";
        return false;
    }
    int source = track;
    const auto here = this->track(track);
    if (kind == BounceKind::Again) {
        if (!here.loop.on || !here.loop.live) {
            error = "Reprends d'abord la construction : REPRENDRE.";
            return false;
        }
        source = here.loop.source;
    } else {
        if (here.loop.on) {
            error = "Cette piste est déjà un bounce.";
            return false;
        }
        bool free = false;
        for (int other = 1; other < Tracks; ++other)
            free = free || !engines[size_t(other)];
        if (!free) {
            error = "Aucune lettre libre pour poser l'audio.";
            return false;
        }
    }
    if (source < 0 || !engines[size_t(source)] || this->track(source).frozen) {
        error = "La construction de cette piste dort.";
        return false;
    }
    if (this->track(source).mute) {
        error = "La piste est coupée : rien à bouncer.";
        return false;
    }
    const double tempo = engines[0]->snapshot().tempo;
    const double frames = bars * 4. * Rate * 60. / tempo;
    if (frames > Rate * 60.) {
        error = "Plus de 60 secondes : choisis moins de mesures.";
        return false;
    }
    auto next = std::make_shared<Take>();
    next->order.mode = RecordOrder::Loop;
    next->order.source = source;
    next->order.bars = bars;
    next->bounce = true;
    next->kind = kind;
    next->track = track;
    next->built = construction(source, error);
    if (next->built.empty())
        return false;
    try {
        next->audio.assign((size_t(Rate) * 60 + LoopTail) * 2, 0.f);
    } catch (const std::bad_alloc&) {
        error = "Il n'y a plus assez de mémoire pour le bounce.";
        return false;
    }
    std::lock_guard<std::mutex> lock(mutex);
    take.swap(next);
    return true;
}
namespace {
// Bars of the source in the order of the bars of the project, and an end that meets its start.
std::vector<float> closedLoop(const std::vector<float>& audio, int64_t frames, int64_t shift) {
    std::vector<float> loop(size_t(frames) * 2);
    for (int64_t frame = 0; frame < frames; ++frame)
        for (int channel = 0; channel < 2; ++channel) {
            float value = audio[size_t(frame * 2 + channel)];
            if (frame < LoopTail) {
                const float in = (float(frame) + .5f) / LoopTail;
                value = value * in + audio[size_t((frames + frame) * 2 + channel)] * (1.f - in);
            }
            loop[size_t((frame + shift) % frames * 2 + channel)] = value;
        }
    return loop;
}
std::string dated() {
    const auto now = std::time(nullptr);
    std::tm local{};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char text[32];
    std::strftime(text, sizeof text, "%y%m%dT%H%M%S", &local);
    return text;
}
std::string freeFile(const std::string& folder, const std::string& name) {
    std::error_code problem;
    const auto root = std::filesystem::u8path(folder);
    std::filesystem::create_directories(root, problem);
    auto path = root / std::filesystem::u8path(name + ".wav");
    for (int number = 2; std::filesystem::exists(path, problem); ++number)
        path = root / std::filesystem::u8path(name + "-" + std::to_string(number) + ".wav");
    return path.u8string();
}
} // namespace
// A letter that only plays a loop, in the current scene.
int Rack::loopTrack(int at, std::string& error) {
    if (at < 0 || engines[size_t(at)]) {
        at = 1;
        while (at < Tracks && engines[size_t(at)])
            ++at;
    }
    if (at >= Tracks) {
        error = "Aucune lettre libre pour poser l'audio.";
        return -1;
    }
    return addTrack(Instrument::Sampler, error, at);
}
bool Rack::addLoop(const std::string& file, int bars, double tempo, int at, std::string& error) {
    auto sound = std::make_shared<LoopSound>();
    sound->bars = std::max(1, bars);
    sound->tempo = tempo;
    if (!readSound(std::filesystem::u8path(file), sound->audio) || sound->audio.empty()) {
        error = "Ce son ne se lit pas.";
        return false;
    }
    const int track = loopTrack(at, error);
    if (track < 0)
        return false;
    engines[size_t(track)]->setPatternSettings(0, std::clamp(sound->bars, 1, MaxBars), 50);
    std::lock_guard<std::mutex> lock(mutex);
    auto& strip = *strips[size_t(track)];
    strip.settings.name = std::filesystem::u8path(file).stem().u8string();
    strip.settings.loop = {true, false, -1, sound->bars, tempo, file};
    strip.loop = std::move(sound);
    return true;
}
// The devices leave the memory; what they were stays in `stored`.
void Rack::sleepTrack(int track) {
    std::array<std::string, ChainSlots + 1> states;
    for (int slot = -1; slot < ChainSlots; ++slot)
        if (const auto place = device(track, slot))
            states[size_t(slot + 1)] = std::to_string(place->currentSound.load()) + " " + place->save();
    std::array<std::shared_ptr<Device>, ChainSlots + 1> gone;
    {
        std::lock_guard<std::mutex> lock(mutex);
        auto& strip = *strips[size_t(track)];
        if (strip.settings.frozen)
            return;
        strip.describe();
        strip.stored = std::move(states);
        gone[0].swap(strip.source);
        for (int slot = 0; slot < ChainSlots; ++slot)
            gone[size_t(slot) + 1].swap(strip.chain[size_t(slot)]);
        strip.settings.frozen = true;
        auto quiet = std::make_shared<FrozenSound>();
        quiet->tempo = blockTempo;
        strip.frozen = std::move(quiet);
        strip.frozenAt = -1;
        strip.peak = 0.f;
    }
    engines[size_t(track)]->setSilent(true);
}
// The interface: a take that is ready becomes a file and a sound.
std::string Rack::finishTake() {
    std::shared_ptr<Take> done;
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (!take)
            return {};
        const auto state = RecordState(take->state.load());
        if (state == RecordState::Waiting || state == RecordState::Recording)
            return {};
        done.swap(take);
    }
    const auto state = RecordState(done->state.load());
    if (state != RecordState::Ready)
        return std::string(done->bounce ? "Bounce annulé" : "Enregistrement annulé") +
               (state == RecordState::Stopped        ? " : lecture arrêtée."
                : state == RecordState::TempoChanged ? " : le tempo a changé."
                : state == RecordState::Moved        ? " : la scène a changé."
                : state == RecordState::Muted        ? " : la piste a été coupée."
                                                     : ".");
    std::string error;
    const auto frames = done->written.load();
    if (!done->bounce) {
        const bool timed = done->order.mode != RecordOrder::Detect;
        const double barFrames = done->tempo > 0. ? 4. * Rate * 60. / done->tempo : 0.;
        const int bars = timed ? int(std::lround(double(frames - LoopTail) / barFrames)) : 0;
        std::vector<float> audio;
        const auto whole = int64_t(std::llround(bars * barFrames));
        if (bars > 0 && frames >= whole + LoopTail)
            audio = closedLoop(done->audio, whole, 0);
        else
            audio.assign(done->audio.begin(), done->audio.begin() + frames * 2);
        if (audio.empty())
            return "Rien n'a été enregistré.";
        lastFile = freeFile(takeFolder, dated());
        if (!writeSound(std::filesystem::u8path(lastFile), audio)) {
            lastFile.clear();
            return "Le son n'a pas pu être écrit : plus de place ?";
        }
        if (done->order.mode == RecordOrder::Loop && bars > 0)
            return addLoop(lastFile, bars, done->tempo, -1, error) ? "Boucle enregistrée sur une nouvelle lettre." : error;
        if (done->track < 0 || done->track >= Tracks || !engines[size_t(done->track)])
            return "Enregistré.";
        auto& engine = *engines[size_t(done->track)];
        if (!engine.load(done->pad, lastFile, error))
            return error;
        return "Enregistré sur le pad " + std::to_string(done->pad + 1) + ".";
    }
    auto sound = std::make_shared<LoopSound>();
    sound->bars = done->order.bars;
    sound->tempo = done->tempo;
    const auto whole = std::max<int64_t>(1, std::min<int64_t>(frames - LoopTail, std::llround(sound->bars * 4. * Rate * 60. / done->tempo)));
    const int turned = int(std::llround(done->first / 4.)) % sound->bars;
    sound->audio = closedLoop(done->audio, whole, int64_t(std::llround(double(whole) * turned / sound->bars)));
    const int source = done->order.source;
    int track = done->track;
    const std::string letter(1, char('A' + source));
    if (done->kind != BounceKind::Again) {
        track = loopTrack(-1, error);
        if (track < 0)
            return error;
        engines[size_t(track)]->setPatternSettings(0, sound->bars, 50);
    }
    const auto file = freeFile(bounceFolder, "Bounce " + letter + " " + std::to_string(sound->bars) + " mes " + dated());
    const bool written = writeSound(std::filesystem::u8path(file), sound->audio);
    const bool sleeps = done->kind != BounceKind::Bounce;
    {
        std::lock_guard<std::mutex> lock(mutex);
        auto& strip = *strips[size_t(track)];
        auto& origin = *strips[size_t(source)];
        if (done->kind != BounceKind::Again) {
            strip.settings.name = "Bounce " + letter;
            // It comes out of the same place of the mixer.
            strip.settings.level = origin.settings.level;
            strip.settings.pan = origin.settings.pan;
        }
        strip.settings.loop = {true, false, source, sound->bars, sound->tempo, file};
        strip.loop = std::move(sound);
        strip.loopAt = -1;
        strip.grainAge = -1;
        strip.built = std::move(done->built);
        origins[size_t(track)] = origins[size_t(source)];
        if (sleeps)
            origin.hushed = true;
    }
    if (sleeps)
        sleepTrack(source);
    if (!written)
        return "Le bounce joue, mais son fichier n'a pas pu être écrit : plus de place ?";
    return "Piste " + letter + (done->kind == BounceKind::Freeze ? " figée sur " : " bouncée sur ") + std::string(1, char('A' + track)) + ".";
}
// Puts back the instrument, the chain, the curves and the notes. The mixer stays.
bool Rack::rebuildFrom(int track, const std::string& text, std::string& error) {
    std::istringstream stream(text);
    int instrument = 0;
    std::string name, line;
    if (!(stream >> instrument >> std::quoted(name)) || instrument < 0 || instrument >= int(Instrument::Count)) {
        error = "La construction ne se lit plus.";
        return false;
    }
    stream.get();
    const auto records = size_t(stream.tellg());
    auto fresh = std::make_unique<Strip>();
    if (!readStrip(stream, line, *fresh, nullptr, error))
        return false;
    const auto start = (stream.eof() ? text.size() : size_t(stream.tellg())) - line.size() - 1;
    std::istringstream content(text.substr(start)), again(text.substr(records));
    auto engine = std::make_unique<Engine>();
    if (!engine->open(content, error) || !readStrip(again, line, *fresh, engine.get(), error))
        return false;
    auto& mine = *engines[size_t(track)];
    mine.adopt(*engine);
    fresh->settings.instrument = Instrument(instrument);
    mine.setSynth(needsSynth(fresh->settings));
    mine.setSilent(false);
    std::lock_guard<std::mutex> lock(mutex);
    auto& strip = *strips[size_t(track)];
    strip.source.swap(fresh->source);
    strip.chain.swap(fresh->chain);
    std::swap(strip.motion, fresh->motion);
    strip.settings.instrument = fresh->settings.instrument;
    strip.settings.name = name;
    strip.settings.trim = fresh->settings.trim;
    strip.settings.speed = fresh->settings.speed;
    strip.settings.frozen = false;
    strip.frozen.reset();
    strip.stored = {};
    strip.hushed = false;
    strip.describe();
    return true;
}
bool Rack::resumeConstruction(int track, std::string& error) {
    const auto here = this->track(track);
    if (!here.loop.on || strips[size_t(track)]->built.empty()) {
        error = "Cette piste n'a pas de construction.";
        return false;
    }
    if (here.loop.live) {
        error = "La construction joue déjà.";
        return false;
    }
    int source = here.loop.source;
    const auto& built = strips[size_t(track)]->built;
    if (!engines[size_t(source)]) {
        // The letter was emptied: it comes back.
        if (addTrack(Instrument::Sampler, error, source) != source)
            return false;
        choosePattern(source, 0);
    }
    if (!rebuildFrom(source, built, error))
        return false;
    std::lock_guard<std::mutex> lock(mutex);
    strips[size_t(track)]->settings.loop.live = true;
    return true;
}
bool Rack::returnToAudio(int track, std::string& error) {
    const auto here = this->track(track);
    if (!here.loop.on || !strips[size_t(track)]->loop) {
        error = "Cette piste n'a pas d'audio.";
        return false;
    }
    if (!here.loop.live) {
        error = "L'audio joue déjà.";
        return false;
    }
    const int source = here.loop.source;
    {
        std::lock_guard<std::mutex> lock(mutex);
        strips[size_t(track)]->settings.loop.live = false;
        strips[size_t(track)]->loopAt = -1;
        if (engines[size_t(source)])
            strips[size_t(source)]->hushed = true;
    }
    if (engines[size_t(source)])
        sleepTrack(source);
    return true;
}
// Audio thread. The loop follows the bars of the project, at any tempo, without
// changing its pitch: at another tempo short pieces of it overlap (WSOLA).
void Rack::playLoop(Strip& strip, float* audio, double quarters, double tempo, bool playing) {
    const auto& loop = *strip.loop;
    const auto total = loop.frames();
    if (!playing || total < 1) {
        strip.loopAt = -1;
        strip.grainAge = -1;
        return;
    }
    const double cycle = loop.bars * 4., framesPerQuarter = Rate * 60. / tempo;
    // A scene can start inside this block.
    const int first = quarters < 0. ? std::min(Block, int(std::lround(-quarters * framesPerQuarter))) : 0;
    const double phase = std::fmod(std::max(0., quarters) / cycle, 1.);
    const auto* data = loop.audio.data();
    const auto wrap = [&](int64_t place) { return size_t((place % total + total) % total) * 2; };
    if (std::abs(tempo - loop.tempo) < 1e-9) {
        strip.grainAge = -1;
        const double wanted = phase * double(total);
        double drift = std::abs(double(strip.loopAt) - wanted);
        drift = std::min(drift, std::abs(drift - double(total)));
        const bool jump = strip.loopAt < 0 || drift > 1.5;
        const bool starts = strip.loopAt < 0 && wanted < 1.; // its attack stays whole
        if (jump)
            strip.loopAt = std::llround(wanted);
        for (int frame = first; frame < Block; ++frame, ++strip.loopAt) {
            const float gain = jump && !starts ? std::min(1.f, float(frame - first + 1) / 48.f) : 1.f;
            const auto place = wrap(strip.loopAt);
            audio[frame * 2] += data[place] * gain;
            audio[frame * 2 + 1] += data[place + 1] * gain;
        }
        strip.loopAt %= total;
        return;
    }
    strip.loopAt = -1;
    constexpr int Hop = 1920, Blend = 960, Reach = 480;
    const double speed = tempo / loop.tempo;
    for (int frame = first; frame < Block; ++frame) {
        if (strip.grainAge < 0 || strip.grainAge >= Hop) {
            const double wanted = std::fmod(phase * double(total) + (frame - first) * speed, double(total));
            if (strip.grainAge < 0) {
                strip.grain = wanted;
                strip.grainBefore = -1.;
            } else {
                // The place near the wanted one that continues best what is sounding.
                const auto ends = int64_t(strip.grain) + Hop;
                double best = -1e30;
                int64_t chosen = int64_t(wanted);
                for (int offset = -Reach; offset <= Reach; offset += 8) {
                    double match = 0., power = 1e-9;
                    for (int n = 0; n < Blend; n += 16) {
                        const auto a = wrap(ends + n), b = wrap(int64_t(wanted) + offset + n);
                        const double x = data[a] + data[a + 1], y = data[b] + data[b + 1];
                        match += x * y;
                        power += y * y;
                    }
                    const double score = match / std::sqrt(power) - std::abs(offset) * 1e-7;
                    if (score > best) {
                        best = score;
                        chosen = int64_t(wanted) + offset;
                    }
                }
                strip.grainBefore = double(ends);
                strip.grain = double(chosen);
            }
            strip.grainAge = 0;
        }
        const int age = strip.grainAge++;
        const auto place = wrap(int64_t(strip.grain) + age);
        float left = data[place], right = data[place + 1];
        if (age < Blend && strip.grainBefore >= 0.) {
            const float in = (float(age) + .5f) / Blend;
            const auto old = wrap(int64_t(strip.grainBefore) + age);
            left = left * in + data[old] * (1.f - in);
            right = right * in + data[old + 1] * (1.f - in);
        }
        audio[frame * 2] += left;
        audio[frame * 2 + 1] += right;
    }
}

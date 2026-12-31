// SPDX-License-Identifier: AGPL-3.0-or-later
// The buttons of the facade, and the pages of Maschine that need them: Ideas and
// Song, Pattern, Note Repeat, Mute, Sampling, Grid, and the bounce of MODULAR.
#include "facade.hpp"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <filesystem>

namespace lab {
namespace fs = std::filesystem;
namespace {
constexpr uint32_t White = 0xf2f1ef, Dark = 0x2a2a2d, Faint = 0x151517;
constexpr std::array<double, 7> Grids = {4., 2., 1., .5, .25, -1., 0.};
constexpr const char* GridNames[] = {"1 mesure", "1/2", "1/4", "1/8", "1/16", "Fin de scène", "Aussitôt"};
constexpr std::array<int, 4> BounceBars = {1, 2, 4, 8};
constexpr std::array<int, 6> TakeBars = {1, 2, 4, 8, 16, 0};
constexpr std::array<int, 4> Rates = {4, 8, 16, 32};
struct EditJob {
    SampleEditAction action;
    const char* name;
};
constexpr std::array<EditJob, 8> EditJobs = {{{SampleEditAction::KeepRegion, "TRONQUER"},
                                              {SampleEditAction::Normalize, "NORMALISER"},
                                              {SampleEditAction::Reverse, "RETOURNER"},
                                              {SampleEditAction::FadeIn, "FONDU ENTRÉE"},
                                              {SampleEditAction::FadeOut, "FONDU SORTIE"},
                                              {SampleEditAction::Silence, "SILENCE"},
                                              {SampleEditAction::DeleteRegion, "COUPER"},
                                              {SampleEditAction::StereoToMono, "EN MONO"}}};
uint32_t mix(uint32_t a, uint32_t b, double amount) {
    const auto part = [&](int shift) {
        const double x = a >> shift & 255, y = b >> shift & 255;
        return uint32_t(std::lround(x + (y - x) * amount)) << shift;
    };
    return part(16) | part(8) | part(0);
}
constexpr int tileOf(int pad) {
    return (3 - pad / 4) * 4 + pad % 4;
}
std::string letterOf(int track) {
    return std::string(1, char('A' + track));
}
std::string barsText(double quarters) {
    const double bars = quarters / 4.;
    char text[32];
    if (std::abs(bars - std::round(bars)) < 1e-6)
        std::snprintf(text, sizeof text, "%d mes.", int(std::lround(bars)));
    else
        std::snprintf(text, sizeof text, "%.2f mes.", bars);
    return text;
}
std::string seconds(double value) {
    char text[32];
    std::snprintf(text, sizeof text, "%.1f s", value);
    return text;
}
std::string stem(const std::string& path) {
    return fs::u8path(path).stem().u8string();
}
const char* buttonName(MidiCommandTarget target) {
    using B = MidiCommandTarget;
    switch (target) {
    case B::Scene: return "SCENE";
    case B::Pattern: return "PATTERN";
    case B::Events: return "EVENTS";
    case B::Variation: return "VARIATION";
    case B::Duplicate: return "DUPLICATE";
    case B::Select: return "SELECT";
    case B::Mute: return "MUTE";
    case B::Solo: return "SOLO";
    case B::NoteRepeat: return "NOTE REPEAT";
    case B::Record: return "REC";
    case B::Volume: return "VOLUME";
    case B::Swing: return "SWING";
    case B::Tempo: return "TEMPO";
    default: return "";
    }
}
} // namespace

// The way out, always written on the right screen.
std::string Facade::exitHint() const {
    if (holder != Button::Count)
        return pinned ? std::string(buttonName(holder)) + " : sortir" : "Relâche : sortir";
    switch (mode) {
    case View::Machine:
    case View::Browser:
    case View::Mixer:
    case View::Arranger:
    case View::Macro:
    case View::File:
    case View::Settings:
    case View::Sampling:
    case View::Grid: return "PLUG-IN : sortir";
    case View::Bounce: return "PAD MODE : sortir";
    case View::Pads: return "PAD MODE : cacher";
    case View::Keys: return "KEYBOARD : cacher";
    case View::Chords: return "CHORDS : cacher";
    case View::Step: return "STEP : cacher";
    default: return "";
    }
}

// Buttons -------------------------------------------------------------------------------------------
void Facade::padPage(PadMode wanted, View view) {
    if (base() == view && holder == Button::Count) { // the pads keep their mode, the page goes away
        home();
        return;
    }
    setPadMode(wanted);
    open(view);
}
void Facade::released(Button target) {
    if (holder == target && !pinned) {
        unhold();
        if (target == Button::Record && armedBefore && !usedHold) {
            recordArmed = replacing = false;
            engine().setRecordArmed(false);
            engine().finishMelodyRecording();
            say("Enregistrement arrêté.");
        }
        return;
    }
    switch (target) {
    case Button::Auto:
        recordingLane = -1;
        if (!usedHold) {
            autoLatch = !autoLatch;
            say(autoLatch ? "AUTO : tourne un potard, son geste s'écrit. AUTO pour arrêter." : "AUTO arrêté.");
        }
        break;
    case Button::Macro:
        if (!usedHold)
            open(View::Macro);
        macroKnob = -1;
        break;
    case Button::Volume:
    case Button::Swing:
    case Button::Tempo:
        if (usedHold && encoderRole == target) { // it was held for one gesture
            encoderRole = Button::Count;
            roleTrack = -1;
        }
        break;
    case Button::NoteRepeat: endRepeat(); break;
    case Button::Duplicate: duplicateFrom = duplicateTrack = -1; break;
    default: break;
    }
}
void Facade::button(Button target, bool pressed) {
    renew();
    const int index = int(target);
    if (index < 0 || index >= int(Button::Count))
        return;
    const bool was = down[size_t(index)];
    down[size_t(index)] = pressed;
    read();
    if (target == Button::Shift) {
        shift = pressed;
        return;
    }
    stale = true;
    if (!pressed) {
        if (was)
            released(target);
        return;
    }
    words.clear();
    if (target != Button::Erase)
        usedHold = false;
    if (target >= Button::Soft1 && target <= Button::Soft8) {
        soft(index - int(Button::Soft1));
        return;
    }
    if (target >= Button::GroupA && target <= Button::GroupH) {
        letter(index - int(Button::GroupA));
        return;
    }
    if (encoderRole != Button::Count &&
        (target == Button::Up || target == Button::Down || target == Button::Left || target == Button::Right || target == Button::Enter)) {
        encoderRole = Button::Count;
        roleTrack = -1;
        if (target == Button::Enter)
            return;
    }
    // An empty track has nothing to play or to write: first its machine.
    if (!used(current) && (target == Button::Step || target == Button::Keyboard || target == Button::Chords || target == Button::PadMode ||
                           target == Button::Macro || target == Button::Sampling || (target == Button::Browser && base() != View::Machine))) {
        open(View::Machine);
        say("La piste " + letterOf(current) + " est vide. Choisis d'abord sa machine.");
        return;
    }
    if (!used(current) && (target == Button::Events || target == Button::Variation || target == Button::Auto || target == Button::NoteRepeat)) {
        say("La piste " + letterOf(current) + " est vide. BROWSER lui donne une machine.");
        return;
    }
    switch (target) {
    case Button::Plugin: open(View::Plug); break;
    case Button::Channel: open(View::Channel); break;
    case Button::Ideas: open(View::Arranger); break;
    case Button::Mixer: open(View::Mixer); break;
    case Button::Browser:
        // BROWSER: the files. SHIFT + BROWSER: what this place of the chain can hold.
        if (shift ? base() == View::Machine : base() == View::Browser || !used(current))
            unhold();
        else if (shift) {
            if (depth == MasterLevel)
                depth = TrackLevel, stop = 0;
            open(View::Machine);
        } else {
            const auto item = stopHere();
            openType(item.device && item.slot < 0 && item.device->sounds() ? FileType::Sounds : fileType);
        }
        break;
    case Button::Sampling: open(View::Sampling); break;
    case Button::ScreenA: turnPage(-1); break;
    case Button::ScreenB: turnPage(1); break;
    case Button::FileSave:
        if (shift)
            host.fileJob(FacadeHost::SaveProject);
        else
            open(View::File);
        break;
    case Button::Settings: open(View::Settings); break;
    case Button::Up:
    case Button::Down:
    case Button::Left:
    case Button::Right: arrow(target); break;
    case Button::Enter: push(); break;
    case Button::Back: home(); break;
    case Button::Volume:
    case Button::Swing:
    case Button::Tempo:
        roleTrack = -1;
        encoderRole = encoderRole == target ? Button::Count : target;
        if (encoderRole == target)
            say(target == Button::Volume  ? "Volume général : tourne l'encodeur."
                : target == Button::Swing ? "Swing : " + std::to_string(sequence().swing) + " %. Tourne l'encodeur."
                                          : "Tempo. Tourne l'encodeur.");
        break;
    case Button::NoteRepeat:
        if (shift && pads == PadMode::Pads && !(pinned && holder == target)) // the arpeggiator needs notes
            setPadMode(PadMode::Keys);
        hold(target);
        if (holder == target) {
            setRepeat(0, 0);
            engine().setNoteRepeat(true, melodic());
        }
        break;
    case Button::Pitch:
    case Button::Mod:
    case Button::Notes:
        stripRole = stripRole == target ? Button::Count : target;
        say(stripRole != target         ? "Bande tactile éteinte."
            : target == Button::Pitch ? "Bande tactile : hauteur de la note."
            : target == Button::Mod   ? "Bande tactile : modulation du synthé."
                                      : "Bande tactile : elle joue les pads, ou ceux que tu tiens.");
        break;
    case Button::Perform: openEffects(); break;
    case Button::Lock: lockKey(); break;
    case Button::Restart:
        if (shift) {
            rack.editSong([](SongData& data) { data.loop = !data.loop; });
            host.changed();
            say(rack.song().loop ? "La chanson tourne en boucle." : "La chanson s'arrête à sa fin.");
        } else {
            rack.restartSong();
            rack.play(true);
        }
        break;
    case Button::Tap:
        if (shift) {
            auto click = shown->metronome;
            click.mode = click.mode == MetronomeMode::Off ? MetronomeMode::Both : MetronomeMode::Off;
            rack.conductor().setMetronome(click);
            say(click.mode == MetronomeMode::Off ? "Métronome coupé." : "Métronome.");
        } else
            tapTempo();
        break;
    case Button::Follow:
        if (shift)
            open(View::Grid);
        else {
            follow = !follow;
            say(follow ? "L'écran suit la lecture." : "L'écran ne suit plus la lecture.");
        }
        break;
    case Button::PlayPause: rack.play(!shown->playing); break;
    case Button::Stop:
        rack.halt();
        for (int pad = 0; pad < Pads; ++pad)
            releasePad(pad);
        break;
    case Button::Record: recordKey(); break;
    case Button::PadMode:
        if (base() == View::Bounce) {
            home();
            break;
        }
        padNotes = false;
        padPage(isKit(current) ? PadMode::Pads : PadMode::Keys, View::Pads);
        break;
    case Button::Keyboard: padPage(PadMode::Keys, View::Keys); break;
    case Button::Chords: padPage(PadMode::Chords, View::Chords); break;
    case Button::Step:
        if (base() != View::Step)
            padNotes = false; // the sounds first; Button 3 goes to the notes of the pad
        padPage(PadMode::Step, View::Step);
        adoptNote();
        break;
    case Button::FixedVelocity:
        if (shift) {
            sixteenVelocities = !sixteenVelocities;
            say(sixteenVelocities ? "Les 16 pads jouent le même son à 16 forces." : "Les pads sont redevenus normaux.");
        } else {
            fixed = fixed ? 0 : 110;
            say(fixed ? "Tous les coups ont la même force." : "La force de tes doigts compte.");
        }
        break;
    case Button::Scene:
        if (shift) {
            rack.setSongMode(!timeline.songMode);
            host.changed();
            say(rack.song().songMode ? "Vue CHANSON." : "Vue IDÉES.");
        } else
            hold(target);
        break;
    case Button::Mute:
        if (shift) { // everything falls silent, the transport goes on
            for (int pad = 0; pad < Pads; ++pad)
                releasePad(pad);
            for (int track = 0; track < Tracks; ++track)
                if (used(track))
                    for (int pad = 0; pad < Pads; ++pad)
                        rack.engine(track).release(pad);
            say("Silence.");
            break;
        }
        [[fallthrough]];
    case Button::Solo:
    case Button::Duplicate:
        // Over the mixer, a scene or a pattern they only change what a press does.
        if ((target == Button::Duplicate ? mode == View::Scene || mode == View::Pattern : base() == View::Mixer) && !(pinned && holder == target)) {
            duplicateFrom = -1;
            break;
        }
        hold(target);
        break;
    case Button::Pattern:
    case Button::Events:
    case Button::Variation:
    case Button::Select: hold(target); break;
    default: break;
    }
}
void Facade::recordKey() {
    armedBefore = recordArmed && !shift && !down[size_t(Button::Erase)];
    if (shift) {
        auto click = shown->metronome;
        click.countInBars = 1;
        click.mode = click.mode == MetronomeMode::Off ? MetronomeMode::Record : click.mode;
        rack.conductor().setMetronome(click);
    }
    replacing = down[size_t(Button::Erase)];
    if (replacing)
        usedHold = true;
    if (!armedBefore && used(current) && !frozen() && !tracks[size_t(current)].loop.on) {
        recordArmed = true;
        remember();
        engine().setRecordArmed(true);
        if (shift)
            rack.play(true);
        say(replacing ? "REC remplace : ce qui passe est effacé, ce que tu joues reste."
                      : shown->playing || shift ? "REC : joue, ça s'écrit." : "REC : appuie sur PLAY et joue.");
    } else if (!armedBefore) {
        say(used(current) ? "Pas de notes à écrire sur cette lettre." : "Cette lettre est vide.");
        return;
    }
    hold(Button::Record); // its page: the length of the pattern
    usedHold = usedHold && replacing;
}

// The eight buttons above the screens -----------------------------------------------------------------
void Facade::soft(int index) {
    const auto screens = compose();
    if (screens.soft[size_t(index)].empty() || screens.off >> index & 1)
        return;
    if (holder != Button::Count && !index) { // Button 1 pins the page of a held button
        if (pinned)
            unhold();
        else
            pinned = true;
        return;
    }
    usedHold = true;
    const auto level = [&](int which) {
        depth = which;
        stop = page = 0;
        if (which == PadLevel)
            padNotes = false;
    };
    switch (mode) {
    case View::Plug:
        if (shift && depth != MasterLevel) {
            if (index == 2)
                insertHere();
            else if (index == 4 || index == 5)
                moveModule(index == 4 ? -1 : 1);
            else if (index == 6)
                bypassModule();
            else if (index == 7)
                removeModule();
            break;
        }
        if (index < 3)
            level(index);
        else if (index == 4 || index == 5)
            moveStop(index == 4 ? -1 : 1);
        break;
    case View::Channel:
        if (index < 3) {
            level(index);
            property = propertyPage = 0;
        } else if (index == 4 || index == 5)
            moveProperty(index == 4 ? -1 : 1);
        break;
    case View::Machine:
        if (index < 2)
            turnType(index ? 1 : -1);
        else if (index == 4 || index == 5)
            tryMachine(index == 4 ? -1 : 1);
        else if (index == 6)
            home();
        else if (index == 7)
            loadMachine();
        break;
    case View::Browser:
        if (shift) {
            if (index == 7)
                listenAlways = !listenAlways;
        } else if (index < 2)
            turnType(index ? 1 : -1);
        else if (index == 2 && soundList.sounds.empty()) {
            const auto parent = fs::u8path(folder).parent_path();
            if (!parent.empty() && parent != fs::u8path(folder)) {
                folder = parent.u8string();
                listAt = 0;
                readFiles();
            }
        } else if (index == 2 && !soundBefore.empty()) {
            const auto item = stopHere();
            if (item.device && item.device->restore(soundBefore))
                item.device->currentSound = soundBeforeNumber;
            home();
            say("Le son d'avant est revenu.");
        } else if (index == 4 || index == 5)
            tryEntry(index == 4 ? -1 : 1);
        else if (index == 7)
            loadEntry();
        break;
    case View::Mixer:
        if (mixerPads) {
            const int pad = mixerPage * 8 + index;
            if (holds(Button::Mute))
                engine().togglePadMute(pad);
            else if (holds(Button::Solo))
                engine().setTrackSolo(pad, !engine().trackData(pad).solo);
            else
                selectPad(pad);
        } else
            letter(index);
        break;
    case View::Step:
        if (index == 2) { // KEYBOARD: the notes of this pad
            padNotes = !padNotes;
            if (padNotes)
                useLane();
            adoptNote();
        } else
            arrow(index == 4 ? Button::Left : Button::Right);
        break;
    case View::Pads:
        if (shift && index == 5) {
            open(View::Bounce);
            break;
        }
        if (isKick(current)) {
            const double by = index == 4 ? -12. : index == 5 ? 12. : index == 6 ? -1. : 1.;
            editPad([&](PadEdit& edit) { edit.semitones = std::clamp(edit.semitones + by, -24., 24.); });
            break;
        }
        [[fallthrough]];
    case View::Keys:
    case View::Chords: {
        auto& me = here();
        if (mode == View::Chords && index < 3)
            me.chordMode = index;
        else if (index == 4 || index == 5)
            me.octave = std::clamp(me.octave + (index == 4 ? -1 : 1), -1, 7);
        else if (index == 6 || index == 7) {
            me.root += index == 6 ? -1 : 1;
            if (me.root < 0 || me.root > 11) {
                me.octave = std::clamp(me.octave + (me.root < 0 ? -1 : 1), -1, 7);
                me.root = (me.root + 12) % 12;
            }
        }
        break;
    }
    case View::Bounce: bounceKey(index); break;
    case View::Sampling: samplingKey(index); break;
    case View::Grid: break;
    case View::Repeat:
        if (index == 1) {
            repeatLock = !repeatLock;
            say(repeatLock ? "NOTE REPEAT reste en marche." : "NOTE REPEAT s'arrête quand tu relâches.");
        } else if (index >= 4) {
            repeatPreset = index - 4;
            setRepeat(0, 0);
        }
        break;
    case View::Mute:
        if (index == 7) { // everything sounds again
            for (int track = 0; track < Tracks; ++track)
                if (used(track)) {
                    rack.setMute(track, false);
                    rack.setSolo(track, false);
                }
            host.changed();
        }
        break;
    case View::Duplicate: copyNotes = !copyNotes; break;
    case View::Length: setLength(2 << (index - 4)); break;
    case View::Arranger:
        rack.setSongMode(index == 1);
        host.changed();
        break;
    case View::Scene: sceneKey(index); break;
    case View::Pattern: patternKey(index); break;
    case View::Events:
        if (index == 1)
            eventAt = -1;
        else if (index == 4 || index == 5)
            eventAt = std::clamp(eventAt + (index == 4 ? -1 : 1), -1, int(eventPlaces().size()) - 1);
        else if (index == 7 && writable()) {
            remember();
            const auto places = eventPlaces();
            for (size_t at = 0; at < places.size(); ++at)
                if (eventAt < 0 || int(at) == eventAt)
                    engine().deleteStepEvent(chosenPad, places[at].step, melodic(), places[at].note);
            eventAt = -1;
            host.changed();
        }
        break;
    case View::Variation:
        if (index < 3)
            variationKind = index - 1;
        else if (index == 6)
            undo(undone, redone);
        else if (index == 7 && writable())
            applyVariation();
        break;
    case View::Macro: {
        const int which = index;
        if (shift) {
            rack.editMotion(current, [&](TrackMotion& motion) { motion.macros[size_t(which)] = {}; });
            say("Macro " + std::to_string(which + 1) + " vidée.");
            host.changed();
        } else {
            macroAt = which;
            say("Macro " + std::to_string(which + 1) + " : va sur PLUG-IN, tiens MACRO et tourne un potard pour lui donner ce réglage.", 4.);
        }
        break;
    }
    case View::File:
        if (index == 0 || index == 1) {
            fileSide = index;
            projectAt = 0;
        } else if (index == 4)
            host.fileJob(FacadeHost::NewProject);
        else if (index == 5) {
            if (fileSide) {
                static constexpr FacadeHost::FileJob jobs[] = {FacadeHost::SaveKit, FacadeHost::ExportSong, FacadeHost::ExportScene, FacadeHost::ExportTracks,
                                                              FacadeHost::LeaveProgram, FacadeHost::PowerOff};
                const int job = std::clamp(projectAt, 0, 5);
                if (!job && !(used(current) && isKick(current) && !frozen()))
                    say("Choisis d'abord une lettre qui joue KICK.");
                else
                    host.fileJob(jobs[job]);
            } else if (projectAt < int(projectsShown.size()))
                host.fileJob(FacadeHost::OpenProject, projectsShown[size_t(projectAt)].path);
            else
                host.fileJob(FacadeHost::OpenProject);
        } else if (index == 6)
            host.fileJob(FacadeHost::SaveProjectAs);
        else if (index == 7)
            host.fileJob(FacadeHost::SaveProject);
        if (mode == View::File)
            projectsShown = host.projects();
        break;
    case View::Settings:
        if (index < 3) {
            settingsTab = index;
            settingAt = 0;
        }
        break;
    default: break;
    }
    stale = true;
    read(true);
}

// Patterns ------------------------------------------------------------------------------------------------
int Facade::patternHere() const {
    const int soon = place.queuedPatterns[size_t(current)];
    return soon != SamePattern ? soon : timeline.scenes[size_t(timeline.scene)].patterns[size_t(current)];
}
// A pattern to write in. While the transport runs, a new one lands with the grid.
bool Facade::writable() {
    if (!used(current) || frozen() || tracks[size_t(current)].loop.on)
        return false;
    const int wanted = rack.ensurePattern(current);
    if (wanted < 0) {
        say("Les seize patterns de cette piste sont pris.");
        return false;
    }
    stale = true;
    read(true);
    if (!engine().resting() && shown->sequence == wanted)
        return true;
    say("Le nouveau pattern arrive avec la prochaine mesure.", 1.5);
    return false;
}
void Facade::choosePattern(int index) {
    if (!used(current))
        return;
    rack.choosePattern(current, index);
    stale = true;
    host.changed();
    say("Piste " + letterOf(current) + " : pattern " + std::to_string(index + 1) + (shown->playing ? ", au bon moment." : "."), 1.5);
}
void Facade::copyPattern(int from, int to) {
    engine().copySequence(from, to);
    rack.editMotion(current, [&](TrackMotion& motion) { motion.locks[size_t(to)] = motion.locks[size_t(from)]; });
    stale = true;
    host.changed();
}
void Facade::clearPatternMotion() {
    rack.editMotion(current, [&](TrackMotion& motion) { motion.locks[size_t(shown->sequence)].clear(); });
    for (int step = 0; step < sequence().bars * Steps; ++step)
        for (int pad = 0; pad < Pads; ++pad)
            engine().clearPadLocks(shown->sequence, step, pad);
}
void Facade::setLength(int bars) {
    usedHold = true;
    if (!writable())
        return;
    remember(false);
    engine().setSequenceBars(std::clamp(bars, 1, MaxBars));
    engine().setSequenceLength(0, shown->sequence);
    stale = true;
    host.changed();
}
void Facade::patternKey(int index) {
    if (index == 1) {
        rack.choosePattern(current, NoPattern);
        say("La piste " + letterOf(current) + " se tait dans cette scène. Son pattern est gardé.");
    } else if (index == 2 && writable()) {
        const int bars = sequence().bars, now = shown->sequence;
        if (bars * 2 > MaxBars)
            return;
        remember();
        engine().setSequenceBars(bars * 2);
        for (int bar = 0; bar < bars; ++bar)
            engine().copyBar(now, bar, now, bars + bar);
        say("Pattern doublé : " + std::to_string(bars * 2) + " mesures.");
    } else if (index == 3) {
        if (!writable())
            return;
        const int now = shown->sequence, free = rack.freePattern(current);
        if (free < 0)
            say("Les seize patterns de cette piste sont pris.");
        else {
            copyPattern(now, free);
            choosePattern(free);
            say("Pattern " + std::to_string(now + 1) + " copié en " + std::to_string(free + 1) + ".");
        }
    } else if (index == 5 && patternHere() >= 0 && writable()) {
        remember();
        const int now = shown->sequence;
        engine().clearPattern();
        clearPatternMotion();
        rack.choosePattern(current, NoPattern);
        say("Pattern " + std::to_string(now + 1) + " supprimé. SHIFT + pad 1 le rend.");
    }
    host.changed();
}
void Facade::copyPad(int from, int to) {
    std::string error;
    if (from == to)
        return;
    if (!engine().copyProgramPad(from, to, error)) {
        say(error);
        return;
    }
    if (copyNotes && patternHere() >= 0 && writable()) {
        remember();
        for (int step = 0; step < sequence().bars * Steps; ++step) {
            const bool there = sequence().drum[size_t(from)][step];
            if (sequence().drum[size_t(to)][step] && !there)
                engine().deleteStepEvent(to, step);
            if (there) {
                const auto event = sequence().drumEvents[size_t(from)][step];
                engine().insertStepEvent(to, step);
                engine().setStepEvent(to, step, event);
            }
        }
    }
    say("Pad " + std::to_string(from + 1) + " copié en " + std::to_string(to + 1) + (copyNotes ? ", notes comprises." : "."));
    stale = true;
    host.changed();
}
// ERASE + REC: what the playhead is about to meet goes away.
void Facade::replaceAhead() {
    const int total = sequence().playedSteps();
    if (total < 1 || patternHere() != shown->sequence)
        return;
    const int now = (shown->playBar * Steps + shown->step + 2) % total;
    if (replacedTo < 0)
        replacedTo = now;
    for (int guard = 0; replacedTo != now && guard < Steps; ++guard) {
        replacedTo = (replacedTo + 1) % total;
        if (isKick(current) && !melodic())
            for (int pad = 0; pad < Pads; ++pad)
                engine().deleteStepEvent(pad, replacedTo);
        else {
            std::vector<int> notes;
            sequence().editMelody().forMelodyNotes(replacedTo, [&](int note, const StepEvent&) { notes.push_back(note); });
            for (const int note : notes)
                engine().deleteStepEvent(chosenPad, replacedTo, true, note);
        }
        stale = true;
    }
}

// Scenes and Song ---------------------------------------------------------------------------------------------
int Facade::sceneBanks() const {
    if (timeline.songMode)
        return std::max(1, std::min(int(timeline.sections.size()), MaxSections - 1) / Pads + 1);
    return Scenes / Pads;
}
void Facade::scenePad(int index) {
    const int at = sceneBank * Pads + index;
    if (timeline.songMode) {
        const int count = int(timeline.sections.size());
        if (down[size_t(Button::Duplicate)]) {
            if (duplicateFrom < 0 && at < count) {
                duplicateFrom = at;
                say("Section " + std::to_string(at + 1) + " : maintenant sa nouvelle place.");
            } else if (duplicateFrom >= 0) {
                const int from = std::exchange(duplicateFrom, -1);
                rack.editSong([&](SongData& data) {
                    const auto copy = data.sections[size_t(std::min(from, count - 1))];
                    data.sections.insert(data.sections.begin() + std::min(at, int(data.sections.size())), copy);
                });
                host.changed();
            }
            return;
        }
        if (at >= count) { // an unlit pad: the next place of the song
            const int scene = append && count ? timeline.sections.back().scene : timeline.scene;
            rack.editSong([&](SongData& data) { data.sections.push_back({scene, 0}); });
            host.changed();
            if (!shown->playing)
                rack.chooseSection(count);
            say("Section " + std::to_string(count + 1) + " : scène " + std::to_string(scene + 1) + ".");
            return;
        }
        rack.chooseSection(at);
        return;
    }
    const auto& scene = timeline.scenes[size_t(at)];
    if (down[size_t(Button::Duplicate)]) {
        if (duplicateFrom < 0) {
            if (scene.used) {
                duplicateFrom = at;
                say("Scène " + std::to_string(at + 1) + " : maintenant sa nouvelle place.");
            }
        } else {
            const int from = std::exchange(duplicateFrom, -1);
            rack.copyScene(from, at);
            say("Scène " + std::to_string(from + 1) + " copiée en " + std::to_string(at + 1) + ".");
            host.changed();
        }
        return;
    }
    if (append) {
        if (!scene.used)
            return;
        rack.editSong([&](SongData& data) { data.sections.push_back({at, 0}); });
        host.changed();
        say("Scène " + std::to_string(at + 1) + " ajoutée au bout de la chanson : " + std::to_string(timeline.sections.size() + 1) + " sections.");
        return;
    }
    if (!scene.used)
        rack.editSong([&](SongData& data) {
            data.scenes[size_t(at)] = {};
            data.scenes[size_t(at)].used = true;
            data.scenes[size_t(at)].colour = at % 8;
        });
    rack.chooseScene(at);
    host.changed();
    say(scene.used ? "Scène " + std::to_string(at + 1) + (shown->playing ? ", au bon moment." : ".")
                   : "Scène " + std::to_string(at + 1) + " créée, vide. PATTERN + un pad la remplit, lettre par lettre.",
        scene.used ? 1.5 : 3.5);
}
void Facade::sceneKey(int index) {
    if (index == 6 || index == 7) {
        sceneBank = std::clamp(sceneBank + (index == 6 ? -1 : 1), 0, sceneBanks() - 1);
        return;
    }
    const int section = place.queuedSection >= 0 ? place.queuedSection : timeline.section;
    const int scene = timeline.songMode && section < int(timeline.sections.size()) ? timeline.sections[size_t(section)].scene
                      : place.queuedScene >= 0                                      ? place.queuedScene
                                                                                    : timeline.scene;
    if (index == 1) {
        say(rack.uniqueScene(scene) ? "Scène " + std::to_string(scene + 1) + " : ses patterns sont à elle seule."
                                    : "Il ne reste pas assez de patterns libres.",
            3.);
    } else if (timeline.songMode) {
        if (section >= int(timeline.sections.size()))
            return;
        if (index == 2)
            rack.editSong([&](SongData& data) { data.sections[size_t(section)].bars = 0; });
        else if (index == 3)
            rack.editSong([&](SongData& data) {
                const auto copy = data.sections[size_t(section)];
                data.sections.insert(data.sections.begin() + section, copy);
            });
        else if (index == 5) {
            rack.editSong([&](SongData& data) { data.sections.erase(data.sections.begin() + section); });
            if (!shown->playing && !rack.song().sections.empty())
                rack.chooseSection(std::min(section, int(rack.song().sections.size()) - 1));
        }
    } else if (index == 2) {
        append = !append;
        if (append)
            say("APPEND : frappe les scènes dans l'ordre, elles se posent au bout de la chanson.", 4.);
    } else if (index == 3) {
        int free = 0;
        while (free < Scenes && timeline.scenes[size_t(free)].used)
            ++free;
        if (free < Scenes) {
            rack.copyScene(scene, free);
            say("Scène " + std::to_string(scene + 1) + " copiée en " + std::to_string(free + 1) + ".");
        }
    } else if (index == 5) {
        rack.deleteScene(scene);
        say("Scène " + std::to_string(scene + 1) + " supprimée. Les patterns restent.");
    }
    host.changed();
}
int Facade::gridAt() const {
    int best = 0;
    for (int index = 0; index < GridChoices; ++index)
        if (std::abs(Grids[size_t(index)] - timeline.grid) < 1e-6)
            best = index;
    return best;
}
void Facade::chooseGrid(int index) {
    index = std::clamp(index, 0, GridChoices - 1);
    rack.editSong([&](SongData& data) { data.grid = Grids[size_t(index)]; });
    host.changed();
}

// Note Repeat and LOCK -------------------------------------------------------------------------------------------
bool Facade::repeats() const {
    return repeatLock || holds(Button::NoteRepeat);
}
void Facade::setRepeat(int rate, int unit) {
    auto& now = presets[size_t(repeatPreset)];
    now.rate = std::clamp(now.rate + rate, 0, 3);
    if (unit)
        now.triplet = unit > 0;
    engine().setRepeatDivision(Rates[size_t(now.rate)] * (now.triplet ? 3 : 2) / 2);
    stale = true;
}
std::string Facade::repeatText(int preset) const {
    const auto& one = presets[size_t(preset)];
    return "1/" + std::to_string(Rates[size_t(one.rate)]) + (one.triplet ? " T" : "");
}
// LOCK keeps the settings; LOCK again gives them back.
void Facade::lockKey() {
    if (snapshot.on) {
        for (int track = 0; track < Tracks; ++track) {
            if (!used(track))
                continue;
            for (const auto& value : snapshot.values[size_t(track)])
                for (int slot = -1; slot < ChainSlots; ++slot)
                    if (const auto device = rack.device(track, slot); device && device->uid() == value.target.device)
                        device->set(value.target.parameter, value.value);
            if (snapshot.used[size_t(track)]) {
                rack.setLevel(track, snapshot.levels[size_t(track)]);
                rack.setPan(track, snapshot.pans[size_t(track)]);
                if (isKick(track))
                    for (int pad = 0; pad < Pads; ++pad)
                        rack.engine(track).setEdit(pad, snapshot.edits[size_t(track)][size_t(pad)]);
            }
        }
        snapshot = {};
        say("LOCK : tous les réglages sont revenus.");
        stale = true;
        host.changed();
        return;
    }
    snapshot.on = true;
    for (int track = 0; track < Tracks; ++track) {
        if (!used(track))
            continue;
        const auto& me = tracks[size_t(track)];
        snapshot.used[size_t(track)] = true;
        snapshot.levels[size_t(track)] = me.level;
        snapshot.pans[size_t(track)] = me.pan;
        if (isKick(track))
            for (int pad = 0; pad < Pads; ++pad)
                snapshot.edits[size_t(track)][size_t(pad)] = rack.engine(track).padEdit(pad);
        for (int slot = -1; slot < ChainSlots; ++slot)
            if (const auto device = rack.device(track, slot))
                for (const auto& one : device->pages())
                    for (const int parameter : one.parameters)
                        if (parameter >= 0)
                            snapshot.values[size_t(track)].push_back({{device->uid(), parameter}, device->get(parameter)});
    }
    say("LOCK : réglages retenus. Tords le son, puis LOCK pour tout retrouver.", 4.);
}
void Facade::sleeping() {
    say("La construction de la piste " + letterOf(current) + " dort. PAD MODE, puis SHIFT + bouton 6 : REPRENDRE la rouvre.", 4.);
}

// The bounce of MODULAR ----------------------------------------------------------------------------------------------
// The letter that holds the audio of this one, or -1.
int Facade::audioTrack() const {
    if (tracks[size_t(current)].loop.on)
        return current;
    int found = -1;
    for (int track = 0; track < Tracks; ++track)
        if (tracks[size_t(track)].loop.on && tracks[size_t(track)].loop.source == current)
            found = track;
    return found;
}
void Facade::bounceKey(int index) {
    const int audio = audioTrack(), bars = BounceBars[size_t(bounceBars)];
    std::string error;
    bool done = true;
    if (index == 7) {
        if (rack.recording().state != RecordState::Idle) {
            rack.cancelTake();
            say("Bounce annulé. Rien n'a changé.");
        } else
            home();
        return;
    }
    if (index == 0 || index == 1 || index == 3) {
        done = rack.startBounce(index == 3 ? audio : current, bars, index == 0 ? BounceKind::Bounce : index == 1 ? BounceKind::Freeze : BounceKind::Again, error);
        if (done)
            say(shown->playing ? "Le bounce part à la prochaine mesure." : "Prêt : appuie sur PLAY, le bounce part avec la mesure.", 4.);
    } else if (index == 2) {
        const int source = audio >= 0 ? tracks[size_t(audio)].loop.source : -1;
        if (used(std::max(0, source)) && source >= 0 && !tracks[size_t(source)].frozen &&
            !host.confirm("La piste " + letterOf(source) + " est ouverte. La remettre comme au moment du bounce ?"))
            return;
        done = rack.resumeConstruction(audio, error);
        if (done)
            say("Construction de retour sur " + letterOf(source) + ". REBOUNCER refait l'audio, AUDIO y revient sans rien changer.", 5.);
    } else if (index == 4) {
        done = rack.returnToAudio(audio, error);
        if (done)
            say("L'audio joue de nouveau. Les retouches ne sont pas gardées.", 4.);
    }
    if (!done)
        say(error, 4.);
    stop = page = 0;
    host.changed();
}

// Sampling --------------------------------------------------------------------------------------------------------------
int Facade::samplePad() const {
    return isKick(current) ? chosenPad : 0;
}
int Facade::samplingPages() const {
    return sampleTab == 0 ? 3 : sampleTab == 1 ? 2 : 1;
}
RecordOrder Facade::takeOrder() const {
    RecordOrder order;
    order.mode = RecordOrder::Mode(recMode);
    order.source = recSource < 2 ? FromInput : recInput ? recInput - 1 : FromMaster;
    order.bars = recMode == 0 ? 0 : TakeBars[size_t(recMode == 2 ? std::min(recBars, 4) : recBars)];
    order.threshold = recThreshold <= -61 ? 0. : std::pow(10., recThreshold / 20.);
    return order;
}
void Facade::setInput() {
    rack.setInput(recSource == 1 ? 1 + std::clamp(recInput, 0, 1) : 0, recMonitor && recSource < 2);
}
// The wave and the cuts of the sample under the fingers.
void Facade::refreshSample() {
    const int pad = samplePad();
    const auto& path = shown->paths[size_t(pad)];
    const auto& edit = shown->edits[size_t(pad)];
    if (slices.path != path) {
        slices = {};
        slices.path = path;
        std::string error;
        if (!path.empty())
            slices.sound = Engine::readPreview(path, error);
        zoom = 0;
        scroll = 0.;
    }
    if (sampleTab != 2 || !slices.sound || sliceMode == 3)
        return;
    const std::array<double, 6> key = {double(sliceMode), double(sliceSense), double(sliceCount), double(sliceGrid), edit.start + 10. * edit.end, edit.sourceBpm};
    if (slices.key == key)
        return;
    slices.key = key;
    const int setting = sliceMode == 0 ? sliceSense : sliceMode == 1 ? sliceCount : sliceGrid;
    slices.cuts = Engine::previewCuts(*slices.sound, sliceMode == 0 ? SampleSplitMode::Threshold : sliceMode == 1 ? SampleSplitMode::Equal : SampleSplitMode::Beat,
                                      setting, edit.sourceBpm, edit.start, edit.end);
    slices.at = std::min(slices.at, int(slices.cuts.size()));
}
std::pair<double, double> Facade::sliceAt(int index) const {
    const auto& edit = shown->edits[size_t(samplePad())];
    const double from = index <= 0 ? edit.start : slices.cuts[size_t(index - 1)];
    const double to = index < int(slices.cuts.size()) ? slices.cuts[size_t(index)] : edit.end;
    return {from, to};
}
void Facade::playSlice(int index) {
    refreshSample();
    if (!slices.sound || index > int(slices.cuts.size()))
        return;
    slices.at = index;
    const auto [from, to] = sliceAt(index);
    engine().playPreview(*slices.sound, from, to);
}
void Facade::loadTake(int way) {
    if (takes.empty()) {
        say("Aucune prise encore.");
        return;
    }
    takeAt = way ? std::clamp(takeAt + way, 0, int(takes.size()) - 1) : std::clamp(takeAt, 0, int(takes.size()) - 1);
    std::string error;
    if (!takesSamples())
        say("Choisis un pad de KICK ou une piste SAMPLER pour y poser la prise.");
    else if (engine().load(samplePad(), takes[size_t(takeAt)].path, error)) {
        say("Prise " + takes[size_t(takeAt)].name + (isKick(current) ? " sur le pad " + std::to_string(chosenPad + 1) + "." : " chargée."));
        host.changed();
    } else
        say(error);
    stale = true;
}
void Facade::samplingKey(int index) {
    std::string error;
    if (index < 4) {
        sampleTab = index;
        samplePage = 0;
        sliceTarget = false;
        return;
    }
    if (sampleTab == 0) {
        const auto state = rack.recording();
        const bool busy = state.state != RecordState::Idle;
        if (index == 4 && !busy) {
            if (!takesSamples() && recMode != 2) {
                say("Choisis d'abord un pad de KICK ou une piste SAMPLER : la prise s'y pose.", 4.);
                return;
            }
            setInput();
            takeAt = 1 << 20; // the new one will be the last
            if (!rack.startTake(takeOrder(), current, samplePad(), error))
                say(error);
            else if (recMode && !shown->playing)
                say("Prêt : appuie sur PLAY, la prise part avec la mesure.", 4.);
        } else if (index == 4 && state.state == RecordState::Recording)
            rack.stopTake();
        else if (index == 5 && busy) {
            rack.cancelTake();
            say("Enregistrement annulé.");
        } else if (index == 5 && !takes.empty()) {
            takeAt = std::clamp(takeAt, 0, int(takes.size()) - 1);
            const auto gone = takes[size_t(takeAt)];
            if (!host.confirm("Effacer la prise " + gone.name + " pour toujours ?"))
                return;
            say(host.removeTake(gone.path) ? "Prise effacée." : "La prise n'a pas pu être effacée.");
            takes = host.takes();
            takeAt = std::clamp(takeAt, 0, std::max(0, int(takes.size()) - 1));
        } else if (index >= 6 && !busy)
            loadTake(index == 6 ? -1 : 1);
        return;
    }
    refreshSample();
    const auto& path = shown->paths[size_t(samplePad())];
    if (sampleTab == 1) {
        if (index == 4 || index == 5)
            editAt = (editAt + (index == 4 ? int(EditJobs.size()) - 1 : 1)) % int(EditJobs.size());
        else if (!path.empty()) {
            say("Un instant...", 30.);
            host.showNow();
            const auto action = index == 6 ? SampleEditAction::StretchToTempo : EditJobs[size_t(editAt)].action;
            if (engine().editSample(samplePad(), action, host.takeFolder(), error))
                say(std::string(index == 6 ? "ÉTIRER" : EditJobs[size_t(editAt)].name) + " : fait. SHIFT + pad 1 pour revenir.");
            else
                say(error, 4.);
            host.changed();
        }
        return;
    }
    if (sampleTab != 2 || !slices.sound)
        return;
    if (sliceTarget) {
        if (index == 4 || index == 5)
            sliceHere = index == 5;
        else if (index == 6)
            sliceTarget = false;
        else
            applySlices();
        return;
    }
    if (index == 4 || index == 5 || index == 6)
        sliceMode = 3; // from now on they are moved by hand
    if (index == 4) {
        const auto [from, to] = sliceAt(slices.at);
        if (slices.cuts.size() < 255 && to - from > .0005)
            slices.cuts.insert(slices.cuts.begin() + slices.at, (from + to) / 2.);
    } else if (index == 5) {
        if (!slices.cuts.empty())
            slices.cuts.erase(slices.cuts.begin() + std::clamp(slices.at - 1, 0, int(slices.cuts.size()) - 1));
        slices.at = std::clamp(slices.at - 1, 0, int(slices.cuts.size()));
    } else if (index == 6) {
        slices.cuts.clear();
        slices.at = 0;
    } else if (slices.cuts.empty())
        say("Aucune coupe encore : tourne le potard 2, ou COUPER.");
    else {
        sliceTarget = true;
        sliceHere = isKick(current) && sliceHere;
    }
}
void Facade::applySlices() {
    sliceTarget = false;
    auto cuts = slices.cuts;
    const bool more = cuts.size() > size_t(Pads - 1);
    if (more)
        say("Seize tranches au plus : les premières sont posées.", 4.);
    std::string error;
    if (sliceHere && !host.confirm("Les tranches remplacent les sons des pads 1 à " + std::to_string(std::min<size_t>(Pads, cuts.size() + 1)) + ". Continuer ?"))
        return;
    int target = current;
    if (!sliceHere) {
        target = -1;
        for (int track = 0; track < Tracks && target < 0; ++track)
            if (!used(track))
                target = track;
        if (target < 0) {
            say("Aucune lettre libre pour les tranches.", 4.);
            return;
        }
    }
    say("Découpe...", 30.);
    host.showNow();
    // A folder of its own: the slices come out in their order.
    const auto root = fs::u8path(host.takeFolder());
    std::error_code problem;
    fs::path folder;
    for (int number = 1; folder.empty() || fs::exists(folder, problem); ++number)
        folder = root / fs::u8path("Tranches " + std::to_string(number));
    if (!engine().splitSampleAtMarkers(samplePad(), cuts, folder.u8string(), nullptr, error)) {
        say(error, 4.);
        return;
    }
    std::vector<std::string> made;
    for (fs::directory_iterator it(folder, problem), end; !problem && it != end; it.increment(problem))
        if (it->path().extension() == ".wav")
            made.push_back(it->path().u8string());
    std::sort(made.begin(), made.end());
    if (!sliceHere) {
        target = rack.addTrack(Instrument::DrumKit, error, target);
        if (target < 0) {
            say(error, 4.);
            return;
        }
        rack.shareKits();
        rack.setName(target, "Tranches");
        memory[size_t(target)] = {};
        memory[size_t(target)].pads = PadMode::Pads;
        forget(target);
    }
    auto& where = rack.engine(target);
    int count = 0;
    for (size_t pad = 0; pad < std::min<size_t>(Pads, made.size()); ++pad)
        count += where.load(int(pad), made[pad], error);
    read(true);
    if (!sliceHere)
        choose(target);
    setPadMode(PadMode::Pads);
    home();
    say(count ? std::to_string(count) + " tranches sur les pads de la piste " + letterOf(target) + (more ? ", les premières." : ".") : error, 5.);
    host.changed();
}
void Facade::samplingKnob(int index, int way) {
    if (sampleTab == 0 && index == 5)
        loadTake(way);
    else if (sampleTab == 1 && index == 5)
        scroll = std::clamp(scroll + way * .1 / (1 << zoom), 0., 1. - 1. / (1 << zoom));
    else if (sampleTab == 2 && index == 5) {
        refreshSample();
        if (slices.sound)
            playSlice(std::clamp(slices.at + way, 0, int(slices.cuts.size())));
    }
}

// Pages -----------------------------------------------------------------------------------------------------------------
Facade::Panel Facade::tiles(const std::function<void(int pad, Row& row, uint32_t& colour)>& job) {
    Panel panel;
    panel.type = Panel::Tiles;
    panel.rows.resize(Pads);
    panel.colours.assign(Pads, Faint);
    for (int pad = 0; pad < Pads; ++pad)
        job(pad, panel.rows[size_t(tileOf(pad))], panel.colours[size_t(tileOf(pad))]);
    return panel;
}
Facade::Panel Facade::soundTiles() {
    if (!isKit(current))
        return tiles([&](int pad, Row& row, uint32_t& back) {
            row.left = noteName(noteOf(pad));
            back = mix(trackColour(current), Dark, .65);
        });
    auto panel = tiles([&](int pad, Row& row, uint32_t& back) {
        const bool kick = isKick(current), there = !kick || !shown->paths[size_t(pad)].empty();
        row = {padName(pad), kick && shown->edits[size_t(pad)].mute ? "muet" : ""};
        back = !there ? Faint : kick && shown->edits[size_t(pad)].mute ? Dark : mix(trackColour(current), Dark, .35);
    });
    panel.selected = tileOf(chosenPad);
    return panel;
}
Facade::Panel Facade::trackTiles() {
    Panel panel;
    panel.type = Panel::List;
    for (int track = 0; track < Tracks; ++track) {
        const auto& me = tracks[size_t(track)];
        panel.rows.push_back({letterOf(track) + "  " + (me.used ? me.name : "vide"), !me.used ? "" : me.mute ? "muette" : me.solo ? "seule" : "joue"});
    }
    panel.selected = current;
    panel.first = std::clamp(current - 3, 0, 1);
    return panel;
}
Facade::Screens Facade::padsPage() {
    Screens s;
    const bool kick = isKick(current);
    if (shift)
        s.soft = {"", "", "", "", "", "BOUNCE", "", ""};
    else
        s.soft = {"", "", "", "", "OCTAVE −", "OCTAVE +", "DEMI-TON −", "DEMI-TON +"};
    s.right = kick ? "PADS · " + padName(chosenPad) : "PADS";
    s.panels[0] = soundTiles();
    s.panels[1].type = Panel::Words;
    s.panels[1].text = (kick ? "Un son par pad.\nBoutons 5 à 8 : la hauteur du son choisi." : "Les pads jouent " + tracks[size_t(current)].name + ".\nBoutons 5 à 8 : octave et demi-ton.") +
                       "\nSHIFT + bouton 6 : BOUNCE.\nKEYBOARD : des notes. CHORDS : des accords. STEP : les pas.";
    if (kick) {
        using P = PadLockParameter;
        s.knobs[0] = padKnob(P::Pitch, "HAUTEUR");
        const auto edit = shown->edits[size_t(chosenPad)];
        s.knobs[1] = choice("COUPE GROUPE", edit.chokeGroup < 0 ? "Aucun" : std::to_string(edit.chokeGroup + 1), (edit.chokeGroup + 1) / 8.,
                            [this](int way) { editPad([&](PadEdit& e) { e.chokeGroup = std::clamp(e.chokeGroup + way, -1, 7); }); });
    }
    s.help = "PAD MODE : chaque pad joue son son. Encore PAD MODE cache la page, les pads continuent.";
    return s;
}
Facade::Screens Facade::bouncePage() {
    Screens s;
    const auto recording = rack.recording();
    const bool busy = recording.state != RecordState::Idle;
    const int audio = audioTrack();
    const auto& me = tracks[size_t(current)];
    const bool live = audio >= 0 && tracks[size_t(audio)].loop.live;
    const int source = audio >= 0 ? tracks[size_t(audio)].loop.source : -1;
    const bool ready = me.used && !me.loop.on && !me.frozen && !live;
    s.soft = {"BOUNCE", "FIGER", "REPRENDRE", "REBOUNCER", "AUDIO", "", "", "ANNULER"};
    s.off = (ready && !busy ? 0u : 3u) | (audio >= 0 && !live && !busy ? 0u : 4u) | (live && !busy ? 0u : 24u);
    s.lit = busy ? 128u : 0u;
    s.right = "BOUNCE";
    const int bars = BounceBars[size_t(bounceBars)];
    s.knobs[0] = choice("MESURES", std::to_string(bars), bounceBars / 3., [this](int way) { bounceBars = std::clamp(bounceBars + way, 0, 3); });
    auto& state = s.panels[0];
    state.type = Panel::Words;
    if (busy) {
        const bool waits = recording.state == RecordState::Waiting;
        state.text = waits ? (shown->playing ? "J'attends la mesure...\nLe bounce part tout seul." : "Prêt.\nAppuie sur PLAY : le bounce part avec la mesure.")
                           : "Bounce en cours...\n" + seconds(recording.seconds) + (recording.wanted > 0. ? " sur " + seconds(recording.wanted) : "") + ". Ne touche ni STOP ni au tempo.";
        s.rightInfo = waits ? "en attente" : "enregistre";
    } else if (me.loop.on)
        state.text = "Cette lettre joue de l'audio.\nLa construction de " + letterOf(source) + (live ? " est rouverte." : " est gardée avec lui.");
    else if (live)
        state.text = "Construction rouverte.\nRetouche-la, puis REBOUNCER. AUDIO revient au dernier rendu, sans garder les retouches.";
    else if (me.frozen)
        state.text = "Cette piste dort.\nSon audio joue sur la lettre " + letterOf(std::max(0, audio)) + ". REPRENDRE la rouvre telle quelle.";
    else
        state.text = "La piste devient de l'audio.\nIl va sur la première lettre vide, rien n'est écrasé.";
    s.panels[1].type = Panel::Words;
    s.panels[1].text = "Les boutons\nBOUNCE : l'audio, la piste reste ouverte.\nFIGER : l'audio, puis la piste dort.\nREPRENDRE : la construction revient.\nREBOUNCER : refait l'audio.\nAUDIO : revient au dernier rendu.";
    s.help = "Potard 1 : combien de mesures. Le son enregistré est exactement celui que tu entends.";
    return s;
}
Facade::Screens Facade::repeatPage() {
    Screens s;
    s.soft = {"", repeatLock ? "VERROUILLÉ" : "VERROU", "", "", repeatText(0), repeatText(1), repeatText(2), repeatText(3)};
    s.lit = (repeatLock ? 2u : 0u) | 1u << (4 + repeatPreset);
    s.right = melodic() ? "ARPÈGE" : "NOTE REPEAT";
    const auto now = presets[size_t(repeatPreset)];
    s.knobs[2] = choice("VITESSE", "1/" + std::to_string(Rates[size_t(now.rate)]), now.rate / 3., [this](int way) { setRepeat(way, 0); });
    s.knobs[3] = choice("UNITÉ", now.triplet ? "Triolet" : "Note", now.triplet, [this](int way) { setRepeat(0, way); });
    s.panels[0] = soundTiles();
    s.panels[1].type = Panel::Words;
    s.panels[1].text = melodic() ? "Tiens des pads.\nL'arpège joue leurs notes, l'une après l'autre." : "Tiens un pad.\nIl se répète à cette vitesse, à la force de ton doigt.";
    s.help = "VERROU garde la répétition quand tu relâches NOTE REPEAT.";
    return s;
}
Facade::Screens Facade::mutePage() {
    Screens s;
    const bool solo = holder == Button::Solo;
    s.soft = {"", "", "", "", "", "", "", "TOUT JOUE"};
    s.left = solo ? "SOLO · les pistes" : "MUTE · les pistes";
    s.right = isKick(current) ? "SONS DE " + letterOf(current) : "PADS";
    s.panels[0] = trackTiles();
    s.panels[1] = tiles([&](int pad, Row& row, uint32_t& back) {
        if (!isKick(current))
            return;
        const bool quiet = shown->edits[size_t(pad)].mute, alone = sequence().tracks[size_t(pad)].solo;
        row = {padName(pad), alone ? "seul" : quiet ? "muet" : ""};
        back = shown->paths[size_t(pad)].empty() ? Faint : quiet && !alone ? Dark : mix(trackColour(current), Dark, alone ? 0. : .35);
    });
    s.help = solo ? "SOLO + une lettre ou un pad : lui seul s'entend." : "MUTE + une lettre ou un pad : il se tait, ou revient.";
    return s;
}
Facade::Screens Facade::selectPage() {
    Screens s;
    s.right = "CHOISIR";
    s.panels[0] = soundTiles();
    s.panels[1] = trackTiles();
    s.help = "SELECT + un pad : tu le choisis sans l'entendre.";
    return s;
}
Facade::Screens Facade::duplicatePage() {
    Screens s;
    s.soft[4] = "+ NOTES";
    s.lit = copyNotes ? 16u : 0u;
    s.right = "DUPLIQUER";
    s.rightInfo = duplicateFrom >= 0 ? "pad " + std::to_string(duplicateFrom + 1) : duplicateTrack >= 0 ? "piste " + letterOf(duplicateTrack) : "";
    s.panels[0] = soundTiles();
    if (duplicateFrom >= 0)
        s.panels[0].selected = tileOf(duplicateFrom);
    s.panels[1] = trackTiles();
    if (duplicateTrack >= 0)
        s.panels[1].selected = duplicateTrack;
    s.help = "DUPLICATE, le pad à copier, sa nouvelle place. Pareil avec deux lettres. + NOTES copie aussi le rythme.";
    return s;
}
Facade::Screens Facade::lengthPage() {
    Screens s;
    const int bars = sequence().bars;
    s.soft = {"", "", "", "", "2 MESURES", "4 MESURES", "8 MESURES", "16 MESURES"};
    s.lit = bars == 2 ? 16u : bars == 4 ? 32u : bars == 8 ? 64u : bars == 16 ? 128u : 0u;
    s.right = "LONGUEUR DU PATTERN";
    s.knobs[3] = choice("LONGUEUR", std::to_string(bars) + " mes.", bars / 16., [this, bars](int way) { setLength(bars + way); });
    s.panels[0] = noteGrid();
    s.panels[1].type = Panel::Words;
    s.panels[1].text = std::string(recordArmed ? "REC est armé.\n" : "REC est éteint.\n") + "Tiens REC : la longueur du pattern.\nSHIFT + REC : une mesure de décompte.\nERASE + REC : ce que tu joues remplace.";
    s.help = "REC : ce que tu joues s'écrit. REC tenu : la longueur.";
    return s;
}
Facade::Screens Facade::gridPage() {
    Screens s;
    s.colour = White;
    s.left = "QUAND LES SCÈNES CHANGENT";
    s.right = "GRILLE · PERFORM";
    const int now = gridAt();
    s.soft[1] = "PERFORM";
    s.lit = 2u;
    s.knobs[0] = choice("PERFORM", GridNames[now], now / double(GridChoices - 1), [this, now](int way) { chooseGrid(now + way); });
    s.panels[0].type = Panel::Words;
    s.panels[0].text = std::string(GridNames[now]) + "\nUne scène, une section ou un pattern que tu lances attend ce moment. Pad 16 : aussitôt.";
    s.panels[1] = tiles([&](int pad, Row& row, uint32_t& back) {
        const int choice = pad == Pads - 1 ? GridChoices - 1 : pad < GridChoices - 1 ? pad : -1;
        if (choice < 0)
            return;
        row.left = GridNames[choice];
        back = choice == now ? White : Dark;
    });
    s.help = "La grille de lancement. Un pad la choisit.";
    return s;
}
std::string Facade::patternText(int track, int scene) const {
    const int pattern = timeline.scenes[size_t(scene)].patterns[size_t(track)];
    if (!used(track))
        return "";
    return tracks[size_t(track)].loop.on ? (pattern < 0 ? "–" : "audio") : pattern < 0 ? "–" : "pattern " + std::to_string(pattern + 1);
}
Facade::Panel Facade::sceneTiles(int bank) {
    auto panel = tiles([&](int pad, Row& row, uint32_t& back) {
        const int at = bank * Pads + pad;
        const auto& scene = timeline.scenes[size_t(at)];
        if (!scene.used)
            return;
        row = {scene.name.empty() ? "Scène " + std::to_string(at + 1) : scene.name,
               place.queuedScene == at ? "attend" : at == timeline.scene ? (shown->playing ? "joue" : "ici") : ""};
        back = mix(trackColour(scene.colour % Tracks), Dark, at == timeline.scene ? 0. : .6);
    });
    if (timeline.scene / Pads == bank)
        panel.selected = tileOf(timeline.scene % Pads);
    return panel;
}
Facade::Panel Facade::sectionTiles(int bank) {
    auto panel = tiles([&](int pad, Row& row, uint32_t& back) {
        const int at = bank * Pads + pad;
        if (at >= int(timeline.sections.size()))
            return;
        const auto& section = timeline.sections[size_t(at)];
        row = {std::to_string(at + 1) + ". Sc. " + std::to_string(section.scene + 1),
               place.queuedSection == at ? "attend" : barsText(rack.sectionQuarters(at))};
        back = mix(trackColour(timeline.scenes[size_t(section.scene)].colour % Tracks), Dark, at == timeline.section ? 0. : .6);
    });
    if (timeline.section / Pads == bank && timeline.section < int(timeline.sections.size()))
        panel.selected = tileOf(timeline.section % Pads);
    return panel;
}
Facade::Panel Facade::sceneLines(int scene) {
    std::vector<Row> rows;
    for (int track = 0; track < Tracks; ++track)
        if (used(track))
            rows.push_back({letterOf(track) + "  " + tracks[size_t(track)].name, patternText(track, scene)});
    return list(rows, -1);
}
Facade::Panel Facade::songLines() {
    std::vector<Row> rows;
    double at = 0.;
    const int last = int(timeline.sections.size()) - 1;
    for (int index = 0; index <= last; ++index) {
        const double length = rack.sectionQuarters(index);
        const bool loops = timeline.loop && index >= timeline.loopFirst && index <= timeline.loopLast;
        rows.push_back({std::to_string(index + 1) + ".  Scène " + std::to_string(timeline.sections[size_t(index)].scene + 1) + (loops ? "" : "  (hors boucle)"),
                        "mesure " + std::to_string(int(at / 4.) + 1) + "  ·  " + barsText(length)});
        at += length;
    }
    return list(rows, std::min(timeline.section, last));
}
Facade::Screens Facade::arranger() {
    Screens s;
    s.colour = White;
    s.soft = {"IDÉES", "CHANSON", "", "", "", "", "", ""};
    s.lit = timeline.songMode ? 2u : 1u;
    if (!timeline.songMode) {
        s.left = "IDÉES";
        s.right = "SCÈNE " + std::to_string(timeline.scene + 1);
        s.rightInfo = barsText(place.length);
        s.panels[0] = sceneTiles(timeline.scene / Pads);
        s.panels[1] = sceneLines(timeline.scene);
        s.help = "Tiens SCENE et frappe un pad pour lancer une scène. PATTERN + un pad change la ligne de la lettre choisie.";
        return s;
    }
    s.left = "CHANSON";
    s.leftInfo = timeline.loop ? "en boucle" : "jusqu'à la fin";
    if (timeline.sections.empty()) {
        s.panels[0].type = Panel::Words;
        s.panels[0].text = "Chanson vide.\nTiens SCENE et frappe un pad éteint : la scène du moment se pose au bout.\nOu bien, en vue IDÉES : SCENE + bouton 3 (APPEND), puis les scènes dans l'ordre.";
        s.right = "SECTIONS";
        s.panels[1] = sceneLines(timeline.scene);
        s.help = "SCENE + un pad éteint ajoute une section.";
        return s;
    }
    s.panels[0] = songLines();
    const auto section = std::min(timeline.section, int(timeline.sections.size()) - 1);
    const int scene = timeline.sections[size_t(section)].scene;
    s.right = "SECTION " + std::to_string(section + 1) + " · SCÈNE " + std::to_string(scene + 1);
    s.panels[1] = sceneLines(scene);
    s.help = "SCENE + un pad : une section. SHIFT + RESTART : boucle. SHIFT + encodeur : la boucle se déplace.";
    return s;
}
Facade::Screens Facade::scene() {
    Screens s;
    s.colour = White;
    sceneBank = std::clamp(sceneBank, 0, sceneBanks() - 1);
    const std::string bank = "banque " + std::to_string(sceneBank + 1);
    if (timeline.songMode) {
        const int count = int(timeline.sections.size()), at = place.queuedSection >= 0 ? place.queuedSection : timeline.section;
        s.soft = {"", "UNIQUE", "LONGUEUR AUTO", "DUPLIQUER", "", "RETIRER", sceneBank ? "‹ BANQUE" : "", sceneBank + 1 < sceneBanks() ? "BANQUE ›" : ""};
        s.left = "SECTIONS";
        s.leftInfo = bank;
        s.panels[1] = sectionTiles(sceneBank);
        if (at < count) {
            const auto section = timeline.sections[size_t(at)];
            s.right = "SECTION " + std::to_string(at + 1);
            s.lit = section.bars ? 0u : 4u;
            s.panels[0] = songLines();
            s.knobs[0] = choice("POSITION", std::to_string(at + 1), at / double(std::max(1, count - 1)), [this, at, count](int way) {
                const int next = std::clamp(at + way, 0, count - 1);
                if (next == at)
                    return;
                rack.editSong([&](SongData& data) { std::swap(data.sections[size_t(at)], data.sections[size_t(next)]); });
                if (!shown->playing)
                    rack.chooseSection(next);
                host.changed();
            });
            s.knobs[1] = choice("SCÈNE", std::to_string(section.scene + 1), section.scene / 63., [this, at, section](int way) {
                int next = section.scene;
                do
                    next += way > 0 ? 1 : -1;
                while (next >= 0 && next < Scenes && !timeline.scenes[size_t(next)].used);
                if (next < 0 || next >= Scenes)
                    return;
                rack.editSong([&](SongData& data) { data.sections[size_t(at)].scene = next; });
                if (!shown->playing)
                    rack.chooseSection(at);
                host.changed();
            });
            const int bars = std::max(1, int(std::ceil(rack.sectionQuarters(at) / 4. - 1e-6)));
            s.knobs[3] = choice("LONGUEUR", std::to_string(bars) + (section.bars ? " mes." : " mes. auto"), bars / 32., [this, at, bars](int way) {
                rack.editSong([&](SongData& data) { data.sections[size_t(at)].bars = std::clamp(bars + way, 1, 256); });
                host.changed();
            });
        } else {
            s.right = "SECTIONS";
            s.off = 46u;
            s.panels[0].type = Panel::Words;
            s.panels[0].text = "Chanson vide.\nFrappe le premier pad : la scène " + std::to_string(timeline.scene + 1) + " s'y pose.";
        }
        s.help = "SCENE + un pad : aller à cette section. Un pad éteint en ajoute une.";
        return s;
    }
    const int now = place.queuedScene >= 0 ? place.queuedScene : timeline.scene;
    s.soft = {"", "UNIQUE", "APPEND", "DUPLIQUER", "", "SUPPRIMER", sceneBank ? "‹ BANQUE" : "", sceneBank + 1 < sceneBanks() ? "BANQUE ›" : ""};
    s.lit = append ? 4u : 0u;
    s.left = "SCÈNE " + std::to_string(now + 1);
    s.leftInfo = bank;
    s.right = append ? "POSER AU BOUT" : "SCÈNES";
    s.panels[0] = sceneLines(now);
    s.panels[1] = sceneTiles(sceneBank);
    const int hue = timeline.scenes[size_t(now)].colour % Tracks;
    static const char* const names[] = {"Jaune", "Rouge", "Turquoise", "Bleu", "Orange", "Violet", "Vert", "Blanc"};
    s.knobs[0] = choice("COULEUR", names[hue], hue / 7., [this, now, hue](int way) {
        rack.editSong([&](SongData& data) { data.scenes[size_t(now)].colour = ((hue + way) % Tracks + Tracks) % Tracks; });
        host.changed();
    });
    s.help = "Tiens SCENE et frappe un pad : la scène part au bon moment. Un pad éteint en crée une, vide.";
    return s;
}
Facade::Screens Facade::pattern() {
    Screens s;
    const int now = patternHere();
    s.soft = {"", "RETIRER", "DOUBLER", "DUPLIQUER", "", "SUPPRIMER", "", ""};
    s.off = now < 0 ? 46u : 0u;
    s.right = "PATTERNS DE " + letterOf(current);
    const int bars = sequence().bars, length = sequence().playedSteps();
    if (now < 0) {
        s.panels[0].type = Panel::Words;
        s.panels[0].text = !used(current) ? "Cette lettre est vide.\nBROWSER lui donne une machine."
                                          : "Pas de pattern ici.\nLa piste " + letterOf(current) + " se tait dans la scène " + std::to_string(timeline.scene + 1) +
                                                ". Frappe un pad : un pattern s'y pose.";
    } else
        s.panels[0] = noteGrid();
    s.panels[1] = tiles([&](int pad, Row& row, uint32_t& back) {
        const bool full = padsOfPattern(pad);
        row = {std::to_string(pad + 1), place.queuedPatterns[size_t(current)] == pad ? "attend"
                                        : full || pad == now ? std::to_string(shown->sequences[size_t(pad)].bars) + " mes."
                                                             : ""};
        back = pad == now ? colour() : full ? mix(colour(), Dark, .6) : Faint;
    });
    if (now >= 0)
        s.panels[1].selected = tileOf(now);
    if (now >= 0 && used(current) && !tracks[size_t(current)].loop.on) {
        s.knobs[3] = choice("LONGUEUR", std::to_string(bars) + " mes.", bars / 16., [this, bars](int way) { setLength(bars + way); });
        const int all = bars * sequence().meter().stepsPerBar();
        s.knobs[4] = choice("PAS", std::to_string(length), length / double(all), [this, length, all](int way) {
            if (!writable())
                return;
            const int next = std::clamp(length + way, 1, all);
            engine().setSequenceLength(next == all ? 0 : next, shown->sequence);
            stale = true;
            host.changed();
        });
    }
    s.help = "Tiens PATTERN et frappe un pad : le pattern de cette lettre dans la scène. Un pad éteint en commence un nouveau.";
    return s;
}
Facade::Screens Facade::sampling() {
    Screens s;
    s.soft = {"ENREGISTRER", "ÉDITER", "DÉCOUPER", "ZONE", "", "", "", ""};
    s.lit = 1u << sampleTab;
    const int pad = samplePad();
    const auto edit = shown->edits[size_t(pad)];
    const auto& path = shown->paths[size_t(pad)];
    if (samplingPages() > 1)
        s.rightInfo = std::to_string(samplePage + 1) + " / " + std::to_string(samplingPages());
    if (sampleTab == 0) {
        const auto now = rack.recording();
        const bool waits = now.state == RecordState::Waiting, busy = now.state != RecordState::Idle;
        s.soft[4] = !busy ? "DÉMARRER" : waits ? "EN ATTENTE" : "ARRÊTER";
        s.soft[5] = busy ? "ANNULER" : takes.empty() ? "" : "EFFACER";
        s.soft[6] = busy || takes.empty() ? "" : "‹ PRISE";
        s.soft[7] = busy || takes.empty() ? "" : "PRISE ›";
        s.lit |= busy ? 16u : 0u;
        static const char* const sources[] = {"Ext. stéréo", "Ext. mono", "Interne"};
        static const char* const modes[] = {"Détection", "Synchro", "Boucle"};
        s.right = sources[recSource];
        const auto order = takeOrder();
        if (samplePage == 0) {
            s.knobs[0] = choice("SOURCE", sources[recSource], recSource / 2., [this](int way) {
                recSource = std::clamp(recSource + way, 0, 2);
                recInput = 0;
                setInput();
            });
            const std::string input = recSource == 0 ? "Entrée 1 + 2" : recSource == 1 ? (recInput ? "Entrée 2" : "Entrée 1") : recInput ? "Piste " + letterOf(recInput - 1) : "Master";
            s.knobs[1] = choice("ENTRÉE", input, recInput / 8., [this](int way) {
                recInput = std::clamp(recInput + way, 0, recSource == 0 ? 0 : recSource == 1 ? 1 : Tracks);
                setInput();
            });
        } else if (samplePage == 1) {
            s.knobs[0] = choice("MODE", modes[recMode], recMode / 2., [this](int way) { recMode = std::clamp(recMode + way, 0, 2); });
            if (!recMode)
                s.knobs[1] = choice("SEUIL", recThreshold <= -61 ? "OFF" : std::to_string(recThreshold) + " dB", (recThreshold + 61) / 61.,
                                    [this](int way) { recThreshold = std::clamp(recThreshold + way, -61, 0); });
            else
                s.knobs[1] = choice("LONGUEUR", order.bars ? std::to_string(order.bars) + " mes." : "Libre", recBars / 5.,
                                    [this](int way) { recBars = std::clamp(recBars + way, 0, recMode == 2 ? 4 : 5); });
        } else
            s.knobs[0] = choice("MONITEUR", recMonitor ? "Oui" : "Non", recMonitor, [this](int way) {
                recMonitor = way > 0;
                setInput();
            });
        const double peak = rack.inputPeak(order.source);
        s.panels[0].type = Panel::Bars;
        const double loud = peak > 0. ? std::clamp(1. + std::log10(peak) / 3., 0., 1.) : 0.;
        s.panels[0].rows = {{"Niveau", peak > 0. ? std::to_string(int(std::lround(20. * std::log10(peak)))) + " dB" : "silence"},
                            {recMode ? "Longueur" : "Prise", busy && !waits ? seconds(now.seconds) : recMode && order.bars ? std::to_string(order.bars) + " mes." : ""}};
        s.panels[0].values = {loud, now.wanted > 0. ? std::min(1., now.seconds / now.wanted) : std::min(1., now.seconds / 60.)};
        if (waits || takes.empty()) {
            s.panels[1].type = Panel::Words;
            s.panels[1].text = waits ? (recMode ? (shown->playing ? "J'attends la mesure..." : "Prêt.\nAppuie sur PLAY.") : "J'attends le son...\nIl part au-dessus du seuil.")
                                     : "Aucune prise encore.\nDÉMARRER enregistre ; la prise se pose sur " +
                                           std::string(isKick(current) ? "le pad " + std::to_string(chosenPad + 1) + "." : "cette piste.");
        } else {
            std::vector<Row> rows;
            for (const auto& take : takes)
                rows.push_back({take.name, ""});
            s.panels[1] = list(rows, std::clamp(takeAt, 0, int(takes.size()) - 1));
        }
        s.help = "Frappe un pad pour choisir où la prise se pose. PAGE : mode, seuil, moniteur. 60 secondes au plus.";
        return s;
    }
    refreshSample();
    const auto noSample = [&] {
        s.panels[0].type = Panel::Words;
        s.panels[0].text = !takesSamples() ? "Pas de sample sur cette piste.\nSAMPLING travaille sur KICK et SAMPLER."
                                           : "Pas de son ici.\nBROWSER en charge un, ENREGISTRER en fait un.";
    };
    const auto wave = [&](double from, double to) {
        Panel panel;
        panel.type = Panel::Wave;
        panel.values = Engine::previewPeaks(*slices.sound, from, to, 234);
        panel.from = (edit.start - from) / (to - from);
        panel.to = (edit.end - from) / (to - from);
        return panel;
    };
    if (sampleTab == 1) {
        s.soft[4] = "‹";
        s.soft[5] = "›";
        s.soft[6] = "ÉTIRER";
        s.soft[7] = "APPLIQUER";
        s.right = EditJobs[size_t(editAt)].name;
        if (!slices.sound || !takesSamples()) {
            s.off = 240u;
            noSample();
            return s;
        }
        const double length = Engine::previewSeconds(*slices.sound), shownPart = 1. / (1 << zoom);
        const auto region = [&](const char* label, double value, bool end) {
            return number(label, seconds(value * length), value, [this, value, shownPart, end](double turns) {
                const double next = value + turns * shownPart;
                editPad([&](PadEdit& e) {
                    if (end)
                        e.end = std::clamp(next, e.start + .0005, 1.);
                    else
                        e.start = std::clamp(next, 0., e.end - .0005);
                });
            });
        };
        if (samplePage == 0) {
            s.knobs[0] = region("DÉBUT", edit.start, false);
            s.knobs[1] = region("FIN", edit.end, true);
        } else {
            s.knobs[0] = choice("AU TEMPO", edit.loopSync ? "Oui" : "Non", edit.loopSync, [this](int) { editPad([](PadEdit& e) { e.loopSync = !e.loopSync; }); });
            s.knobs[1] = choice("TEMPO DU SON", std::to_string(int(std::lround(edit.sourceBpm))), (edit.sourceBpm - 40.) / 200.,
                                [this](int way) { editPad([&](PadEdit& e) { e.sourceBpm = std::clamp(e.sourceBpm + way, 40., 240.); }); });
        }
        s.knobs[4] = choice("ZOOM", "x" + std::to_string(1 << zoom), zoom / 8., [this](int way) {
            zoom = std::clamp(zoom + way, 0, 8);
            scroll = std::clamp(scroll, 0., 1. - 1. / (1 << zoom));
        });
        s.knobs[5] = number("DÉFILER", std::to_string(int(std::lround(scroll * 100.))) + " %", zoom ? scroll / (1. - shownPart) : 0.,
                            [this, shownPart](double turns) { scroll = std::clamp(scroll + turns * shownPart, 0., 1. - shownPart); });
        s.panels[0] = wave(0., 1.);
        s.panels[1] = wave(scroll, scroll + shownPart);
        s.left = stem(path);
        s.leftInfo = seconds(length);
        s.help = "Potards 1 et 2 : le début et la fin. Boutons 5 et 6 : quoi faire, 8 : le faire. SHIFT + pad 1 revient en arrière.";
        return s;
    }
    if (sampleTab == 2) {
        if (!slices.sound || !takesSamples()) {
            s.soft[7] = "APPLIQUER";
            s.off = 128u;
            s.right = "TRANCHES";
            noSample();
            return s;
        }
        const int count = int(slices.cuts.size()) + 1;
        s.right = std::to_string(count) + (count > 1 ? " TRANCHES" : " TRANCHE");
        s.left = stem(path);
        s.panels[0] = wave(0., 1.);
        s.panels[0].marks = slices.cuts;
        const auto [from, to] = sliceAt(std::min(slices.at, count - 1));
        s.panels[0].from = from;
        s.panels[0].to = to;
        if (sliceTarget) {
            s.soft = {"", "", "", "", "LETTRE LIBRE", isKick(current) ? "CETTE PISTE" : "", "ANNULER", "OK"};
            s.lit = sliceHere ? 32u : 16u;
            s.right = "OÙ LES POSER ?";
            s.panels[1].type = Panel::Words;
            s.panels[1].text = sliceHere ? "Sur cette piste.\nLes tranches prennent la place des sons des pads." : "Sur une lettre libre.\nUn nouveau KICK, une tranche par pad. Rien n'est écrasé.";
            s.help = "OK pose les tranches. ANNULER revient à la découpe.";
            return s;
        }
        s.soft[4] = "COUPER";
        s.soft[5] = "RETIRER";
        s.soft[6] = "TOUT ENLEVER";
        s.soft[7] = "APPLIQUER";
        static const char* const modes[] = {"Détection", "Division", "Grille", "Manuel"};
        s.knobs[0] = choice("MODE", modes[sliceMode], sliceMode / 3., [this](int way) { sliceMode = std::clamp(sliceMode + way, 0, 3); });
        if (sliceMode == 0)
            s.knobs[1] = choice("SENSIBILITÉ", std::to_string(sliceSense), sliceSense / 60., [this](int way) { sliceSense = std::clamp(sliceSense + way, 1, 60); });
        else if (sliceMode == 1)
            s.knobs[1] = choice("PARTS", std::to_string(sliceCount), sliceCount / 16., [this](int way) { sliceCount = std::clamp(sliceCount + way, 2, 16); });
        else if (sliceMode == 2) {
            s.knobs[1] = choice("GRILLE", "1/" + std::to_string(sliceGrid), std::log2(sliceGrid / 4.) / 2.,
                                [this](int way) { sliceGrid = std::clamp(way > 0 ? sliceGrid * 2 : sliceGrid / 2, 4, 16); });
            s.knobs[2] = choice("TEMPO DU SON", std::to_string(int(std::lround(edit.sourceBpm))), (edit.sourceBpm - 40.) / 200.,
                                [this](int way) { editPad([&](PadEdit& e) { e.sourceBpm = std::clamp(e.sourceBpm + way, 40., 240.); }); });
        }
        if (slices.at > 0 && slices.at <= int(slices.cuts.size())) {
            const double cut = slices.cuts[size_t(slices.at - 1)];
            s.knobs[4] = number("COUPE", seconds(cut * Engine::previewSeconds(*slices.sound)), cut, [this, cut](double turns) {
                sliceMode = 3;
                const auto at = size_t(slices.at - 1);
                const auto& e = shown->edits[size_t(samplePad())];
                const double low = at ? slices.cuts[at - 1] : e.start, high = at + 1 < slices.cuts.size() ? slices.cuts[at + 1] : e.end;
                slices.cuts[at] = std::clamp(cut + turns * .2, low + (high - low) * .01, high - (high - low) * .01);
            });
        }
        s.panels[1] = tiles([&](int at, Row& row, uint32_t& back) {
            if (at >= count)
                return;
            row.left = std::to_string(at + 1);
            const auto [a, b] = sliceAt(at);
            row.right = seconds((b - a) * Engine::previewSeconds(*slices.sound));
            back = mix(colour(), Dark, at == slices.at ? 0. : .55);
        });
        if (slices.at < Pads)
            s.panels[1].selected = tileOf(slices.at);
        s.help = "Chaque pad joue sa tranche. Potard 1 : comment couper. APPLIQUER, puis où les poser.";
        return s;
    }
    s.right = "ZONES DU PAD";
    if (path.empty() || !takesSamples()) {
        noSample();
        return s;
    }
    s.knobs = padKnobs(4);
    s.left = stem(path);
    s.panels[0].type = Panel::Wave;
    for (const float x : shown->waveforms[size_t(pad)])
        s.panels[0].values.push_back(x);
    s.panels[0].from = edit.start;
    s.panels[0].to = edit.end;
    std::vector<Row> rows;
    for (int layer = 0; layer < PadLayers; ++layer) {
        const auto& one = shown->layers[size_t(pad)][size_t(layer)];
        rows.push_back({"Couche " + std::to_string(layer + 1) + "  " + (one.loaded ? one.name : "vide"),
                        one.loaded ? std::to_string(one.velocityStart) + " à " + std::to_string(one.velocityEnd) : ""});
    }
    s.panels[1] = list(rows, layerAt);
    s.help = "Quatre couches par pad, chacune pour ses forces de frappe.";
    return s;
}
} // namespace lab

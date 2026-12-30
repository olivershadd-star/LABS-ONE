// SPDX-License-Identifier: AGPL-3.0-or-later
// The face of LABS ONE: two screens, eight knobs, sixteen pads and the buttons
// of Maschine. It knows neither Windows nor Linux: a host sends the gestures,
// gives a canvas, and lights the lamps. Tracks are A to H, a chain goes from
// left to right, and every setting is under one of the eight knobs.
#pragma once

#include "control_surface.hpp"
#include "rack.hpp"
#include <chrono>
#include <deque>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace lab {

class Canvas {
public:
    enum Align {
        Left,
        Centre,
        Right
    };
    virtual ~Canvas() = default;
    virtual void fill(double x, double y, double w, double h, uint32_t colour) = 0;
    virtual void lines(const std::vector<std::pair<double, double>>& points, uint32_t colour, double width) = 0;
    virtual void text(double x, double y, double w, double h, const std::string& words, double size, uint32_t colour,
                      bool bold, Align align) = 0;
};

// One line of the settings page, made by the host.
struct HostSetting {
    std::string name, value;
    std::function<void(int)> turn; // empty: only a text
};
struct HostPlace {
    std::string name, path;
};
class FacadeHost {
public:
    enum FileJob {
        NewProject,
        OpenProject,
        SaveProject,
        SaveProjectAs,
        ExportSong,
        ExportTracks,
        LeaveProgram,
        PowerOff
    };
    virtual ~FacadeHost() = default;
    virtual void changed() {}                                  // the project is not the saved one any more
    virtual bool fileJob(FileJob, const std::string& = {}) { return false; } // a path for OpenProject
    virtual std::vector<HostPlace> projects() { return {}; }
    virtual std::vector<HostPlace> places() { return {}; }     // where the samples are: USB key, SD card, library
    virtual std::string recipeFolder() { return {}; }
    virtual std::string sampleFolder() { return {}; }          // the root of the relative paths of a kit
    virtual void sampling(int /*track*/, int /*pad*/) {}       // records and cuts a sample
    virtual std::vector<HostSetting> settings(int /*tab*/) { return {}; }
    virtual void showNow() {} // draws at once, before a long job
    virtual std::string leaveName() { return "Quitter LABS ONE"; }
    virtual bool confirm(const std::string&) { return true; }
    virtual bool askName(const std::string&, std::string&) { return false; }
    virtual void trackChosen(int) {}
};

class Facade {
public:
    using Button = MidiCommandTarget;
    enum class View {
        Plug,
        Machine,
        Channel,
        Mixer,
        Step,
        Curves,
        Keys,
        Chords,
        Browser,
        Arranger,
        Scene,
        Pattern,
        Events,
        Variation,
        Pages,
        Macro,
        File,
        Settings,
        Count
    };
    enum class PadMode {
        Pads,
        Keys,
        Chords,
        Step
    };
    enum Level {
        MasterLevel,
        TrackLevel,
        PadLevel
    };
    struct Lamp {
        uint32_t colour = 0xffffff;
        enum State {
            Off,
            Dim,
            Bright,
            Flash
        } state = Off;
    };

    Facade(Rack& rack, FacadeHost& host);
    ~Facade();

    // Gestures.
    void button(Button target, bool down);
    void pad(int pad, int velocity); // 0: released
    void knob(int index, double turns); // 1: a whole turn
    void touch(int index, bool down);
    void encoder(int steps);
    void strip(double position); // 0..1, negative: the finger is gone
    // About thirty times a second.
    void tick();
    void reset(); // another project is open

    // What the lamps and the screens show.
    void paint(Canvas& canvas, int screen); // 480 x 272
    std::string softLabel(int index);       // 0..7
    Lamp lamp(Button target);
    Lamp padLamp(int pad);
    std::string padText(int pad); // for a screen that draws the pads
    Lamp stripLamp(double position);
    std::string help();

    View view() const { return mode; }
    PadMode padMode() const { return pads; }
    int track() const { return current; }
    int selectedPad() const { return chosenPad; }
    int level() const { return depth; }
    std::string message() const { return words; }
    void say(const std::string& text, double seconds = 2.5);
    void choose(int track);
    bool recording() const { return recordArmed; }
    int fixedVelocity() const { return fixed; }
    // A press that the host has already played for a shorter delay.
    bool playsDirectly() const;
    bool alreadySounds = false;
    static uint32_t trackColour(int track);

private:
    struct Knob {
        std::string label, value;
        double ratio = 0.;
        bool moving = false, locked = false;
        MotionTarget target;
        std::function<void(double)> slide; // in turns
        std::function<void(int)> step;     // lists
        explicit operator bool() const { return !label.empty(); }
    };
    using Knobs = std::array<Knob, 8>;
    struct Row {
        std::string left, right;
    };
    struct Panel {
        enum Type {
            Nothing,
            Words,
            Chain,
            Picture,
            List,
            Tiles,
            Grid,
            Strips,
            Curve,
            Lanes,
            Bars,
            Wave
        } type = Nothing;
        std::string text;
        std::vector<Row> rows;          // List, Tiles, Strips (name | below), Grid (name)
        int selected = -1, first = 0;
        std::vector<uint32_t> colours;  // Tiles, Strips
        std::vector<double> values;     // Strips (levels), Bars, Picture (ratios)
        std::vector<double> meters;     // Strips
        std::vector<std::vector<int>> cells; // Grid: 0 empty, 1 note, 2 note with a condition
        int playing = -1, columns = Steps, picture = 0;
        std::vector<CurveData> curves;
        double from = 0., to = 1.;
    };
    struct Screens {
        std::array<std::string, 8> soft;
        unsigned lit = 0, off = 0;
        std::string left, leftInfo, right, rightInfo;
        std::array<Panel, 2> panels;
        Knobs knobs;
        std::string help;
        uint32_t colour = 0xffffff;
    };
    // One place of the chain that the encoder visits.
    struct Stop {
        enum Kind {
            Kit,     // KICK as a whole
            PadPage, // the sound of a pad
            Insert,  // one of its four effects
            Sample,  // the sound of a sampler track
            Section, // one section of a device
            Master,
            Empty
        } kind = Empty;
        int slot = -2, section = 0, insert = 0;
        std::string name;
        int picture = 0;
        std::shared_ptr<Device> device;
        std::vector<int> pages; // of the device
        bool on = true;
        int pageCount = 1;
    };
    struct HeldNotes {
        std::array<LiveMelodyNote, PadChordVoices> notes{};
        MelodyNotes arpeggio = NoMelodyNotes;
        uint64_t generation = 0;
        int repeatPad = -1, padPlayed = -1;
        bool active = false;
    };
    struct Undo {
        int track = 0, sequence = 0;
        std::shared_ptr<const Engine::EditContents> contents;
    };

    // State --------------------------------------------------------------------
    Rack& rack;
    FacadeHost& host;
    std::unique_ptr<Snapshot> shown;
    std::array<TrackSettings, Tracks> tracks{};
    std::array<TrackStatus, Tracks> status{};
    bool stale = true;
    View mode = View::Plug, before = View::Plug;
    PadMode pads = PadMode::Pads;
    int current = 0, depth = TrackLevel, stop = 0, page = 0, chosenPad = 0;
    bool shift = false, lockLatch = false, recordArmed = false, follow = false, usedHold = false;
    std::array<bool, int(MidiCommandTarget::Count)> down{};
    std::array<double, 8> travel{};
    int touched = -1;
    std::string words;
    std::chrono::steady_clock::time_point wordsUntil{}, messageAt{};
    struct TrackMemory {
        PadMode pads = PadMode::Keys;
        int stop = 0, page = 0, depth = TrackLevel, pad = 0;
        std::vector<int> notes{48};
        int root = 0, scale = 1, octave = 3, chord = 0, chordMode = 0, inversion = 0;
        bool played = false; // else STEP starts with a note of the pattern
    };
    std::array<TrackMemory, Tracks> memory;
    TrackMemory& here() { return memory[size_t(current)]; }
    std::array<HeldNotes, Pads> held;
    std::vector<int> heldOrder; // of the pads, for the strum
    int fixed = 0;
    bool sixteenVelocities = false;
    Button encoderRole = Button::Count, stripRole = Button::Count;
    int roleTrack = -1;
    std::vector<std::chrono::steady_clock::time_point> taps;
    // Steps
    int stepTab = 0;
    StepEvent draft{100, 100};
    int heldStep = -1; // absolute
    bool heldStepWasThere = false, heldStepUsed = false;
    // Lists
    int listAt = 0, shelfAt = 0, familyAt = 0, placeAt = 0, eventAt = -1, songAt = 0, settingsTab = 0, settingAt = 0,
        projectAt = 0, fileSide = 0, macroAt = 0, mixerPage = 0, arrangerTab = 0, variationKind = 0, layerAt = 0;
    bool mixerPads = false, mixerPan = false, byFamily = false, listenAlways = true, repeatWasOn = false;
    int duplicateFrom = -1;
    // Curves
    int curveTab = 0, lane = 0, point = 0;
    // The effect that is only tried
    struct Trial {
        int track = -1, slot = -1;
        std::string id, state; // what was there
        int sound = -1;
        bool wasEmpty = true;
    } trial;
    std::string soundBefore; // of the browser
    int soundBeforeNumber = -1;
    struct SoundList {
        int uid = -1, track = -1;
        std::string id;
        std::vector<DeviceSound> sounds;
        std::vector<std::string> families;
        std::vector<int> visible;
        int family = -1;
    } soundList;
    std::string folder;
    struct FileEntry {
        std::string name, path;
        bool folder = false;
    };
    std::vector<FileEntry> files;
    std::vector<HostPlace> placesShown, projectsShown;
    std::deque<Undo> undone, redone;
    std::chrono::steady_clock::time_point rememberedAt{};
    std::array<double, 8> variation{.3, .9, .08, .1, .3, .1, .15, .1};
    uint32_t seed = 1;
    std::array<std::chrono::steady_clock::time_point, Pads> flashes{};
    std::chrono::steady_clock::time_point pagesReadAt{};
    int recordingLane = -1, macroKnob = -1;
    MotionTarget lastTarget;
    std::string lastName;
    std::array<std::vector<SceneValue>, 2> captured;
    double macroStart = 0.;

    // Reading --------------------------------------------------------------------
    void read(bool all = false);
    void renew() { kept.reset(); }
    Engine& engine() { return rack.engine(current); }
    bool used(int track) const { return tracks[size_t(track)].used; }
    bool isKit(int track) const;   // sixteen different sounds
    bool isKick(int track) const { return tracks[size_t(track)].instrument == Instrument::DrumKit; }
    bool frozen() const { return tracks[size_t(current)].frozen; }
    const SequenceData& sequence() const { return shown->sequences[size_t(shown->sequence)]; }
    // The notes of the pads: a lane of its own for each pad of KICK.
    bool melodic() const { return !isKick(current) || pads == PadMode::Keys || pads == PadMode::Chords || padNotes; }
    bool padNotes = false; // STEP writes the notes of a pad of KICK
    void useLane();
    std::vector<Stop> stops();
    Stop stopHere();
    std::string stopName(const Stop& stop) const;
    int noteOf(int pad) const;
    MelodyNotes chordOf(int pad) const;
    static std::string noteName(int note);
    std::string padName(int pad) const;
    uint32_t colour() const;

    // Knobs ------------------------------------------------------------------------
    Knob deviceKnob(const std::shared_ptr<Device>& device, int parameter, const std::string& label);
    Knob padKnob(PadLockParameter parameter, const char* label = nullptr);
    Knob number(const std::string& label, const std::string& value, double ratio, std::function<void(double)> slide);
    Knob choice(const std::string& label, const std::string& value, double ratio, std::function<void(int)> step);
    Knobs plugKnobs(const Stop& stop);
    Knobs masterKnobs(int page);
    Knobs padKnobs(int page);
    Knobs insertKnobs(int slot, int page);
    void editPad(const std::function<void(PadEdit&)>& job);
    int masterPages() const { return 4; }
    void motionKnob(MotionTarget target, double value);
    void eraseMotion(MotionTarget target);
    double lockedValue(MotionTarget target) const; // NaN without a lock on the held step

    // Pages --------------------------------------------------------------------------
    Screens compose();
    const Screens& look(); // the same, kept for one frame
    std::unique_ptr<Screens> kept;
    std::chrono::steady_clock::time_point keptAt{};
    Screens plug();
    Screens machine();
    Screens channel();
    Screens mixer();
    Screens steps();
    Screens curves();
    Screens keyboard();
    Screens chords();
    Screens browser();
    Screens arranger();
    Screens scene();
    Screens pattern();
    Screens events();
    Screens variations();
    Screens pagesOnPads();
    Screens macros();
    Screens filePage();
    Screens settingsPage();
    Panel chainPanel();
    Panel picturePanel(const Stop& stop, const Knobs& knobs);
    Panel noteGrid();
    static Panel list(std::vector<Row> rows, int selected);

    // Actions -------------------------------------------------------------------------
    void open(View next);
    void leave(View next);
    void soft(int index);
    void arrow(Button way);
    void push();
    void turnPage(int way);
    void letter(int track);
    void moveStop(int way);
    void insertHere();
    void moveModule(int way);
    void removeModule();
    void bypassModule();
    std::vector<const DeviceInfo*> machineList();
    std::vector<Row> machineRows();
    void tryMachine(int way);
    void loadMachine();
    void cancelTrial();
    void readFiles();
    void readSounds();
    void tryEntry(int way);
    void loadEntry();
    void freezeTrack(int track);
    void pressPad(int pad, int velocity);
    void releasePad(int pad);
    void playNotes(int pad, const MelodyNotes& notes, int velocity);
    void stepPad(int pad);
    void stepReleased();
    void shiftPad(int pad);
    void curvePad(int pad);
    void patternPad(int pad);
    void remember(bool always = true);
    void undo(std::deque<Undo>& from, std::deque<Undo>& to);
    void adoptNote();
    std::vector<int> writtenNotes() const;
    bool eventAtStep(int step, StepEvent& event) const; // of the written note
    void editStep(int step, const std::function<void(StepEvent&)>& job);
    void editEvents(const std::function<void(int step, int& note, StepEvent&)>& job, bool rewriteNotes = false);
    struct EventPlace {
        int step, note;
    };
    std::vector<EventPlace> eventPlaces() const;
    void applyVariation();
    void tapTempo();
    void changeTempo(double tempo);
    void saveRecipe();
    void captureScene(int side);
    std::vector<MotionTarget> targetChoices();
    MotionTarget nextTarget(MotionTarget now, int way);
    MotionTarget usualTarget(); // of a new curve: the last knob, a filter, or the level
    std::string targetLabel(MotionTarget target);
    void queueAll(int index);
    void selectPad(int pad);
    void setPadMode(PadMode next);
    void eraseWhilePlaying(int pad);
    Curve laneCurve() const;
    void editLane(const std::function<void(Curve&)>& job);
    void touchCurve(double value);
    double patternPhase(double bars) const;
    int padsOfPattern(int index) const; // 0 empty, 1 filled
    static bool filled(const SequenceData& pattern);
};

} // namespace lab

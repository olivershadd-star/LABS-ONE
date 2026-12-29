// SPDX-License-Identifier: AGPL-3.0-or-later
// LABS ONE : les pistes, leur chaîne de modules, leur mixeur et la jauge du processeur.
// Fichier inclus dans la classe App de windows.cpp (fonctions membres uniquement).

// What the interface remembers of a track while another one is shown.
struct TrackView {
    int selected = 0, padMode = 0, editBlock = -1, editMeasure = 0, stepTrack = 0, slot = 0;
};
int track = 0;
std::array<TrackView, lab::Tracks> trackViews{};
int moduleSlot = 0, choiceType = 1, choiceModel = 0;
lab::SynthSettings synthBefore; // given back when the choice of a sound is cancelled
bool allTracks = false; // A-H act on every track
int touchedKnob = -1;   // encoder of Maschine+ under a finger
std::array<lab::TrackSettings, lab::Tracks> shownTracks{};
std::array<lab::TrackStatus, lab::Tracks> shownStatusOfTracks{};
ULONGLONG tracksReadAt = 0;

static COLORREF trackColor(int index) {
    static constexpr std::array<COLORREF, lab::Tracks> colors = {
        RGB(250, 214, 44), RGB(218, 73, 98),   RGB(76, 201, 176), RGB(92, 150, 240),
        RGB(240, 140, 60), RGB(176, 118, 232), RGB(130, 205, 90), RGB(215, 215, 220)};
    return colors[size_t(std::clamp(index, 0, lab::Tracks - 1))];
}
static bool isTrackModule(lab::DisplayModule module) {
    using M = lab::DisplayModule;
    return module == M::Tracks || module == M::Chain || module == M::ModuleChoice || module == M::ModuleEdit ||
           module == M::TrackLevels || module == M::SynthEdit || module == M::SynthChoice;
}
bool synthTrack() const { return shownTracks[size_t(track)].instrument == lab::Instrument::Modular; }
void readTracks(bool now = true) {
    if (!now && GetTickCount64() < tracksReadAt + 30)
        return;
    tracksReadAt = GetTickCount64();
    shownTracks = rack.settings();
    shownStatusOfTracks = rack.status();
}
std::wstring trackLabel(int index) const {
    return number(index + 1) + L" · " + wide(shownTracks[size_t(index)].name);
}
static std::wstring levelText(double level) {
    return level <= 0. ? L"−∞ dB" : shortDecimal(40. * std::log10(level), 1) + L" dB";
}
static std::wstring shortDecimal(double value, int digits) {
    wchar_t text[32];
    std::swprintf(text, 32, L"%.*f", digits, value);
    return text;
}

// Navigation -------------------------------------------------------------------
void showTracks(int focus = 0) {
    readTracks();
    tab = 0;
    surface.bindDisplay(0, lab::DisplayModule::Tracks);
    surface.bindDisplay(1, lab::DisplayModule::Chain);
    surface.focusDisplay(focus);
}
void showTrackLevels() {
    readTracks();
    for (int display = 0; display < lab::SurfaceDisplays; ++display)
        surface.bindDisplay(display, lab::DisplayModule::TrackLevels);
    surface.focusDisplay(track / 4);
}
void showModuleEdit(int page = 0) {
    readTracks();
    if (shownTracks[size_t(track)].modules[size_t(moduleSlot)].type == lab::ModuleType::None) {
        showModuleChoice();
        return;
    }
    for (int display = 0; display < lab::SurfaceDisplays; ++display)
        surface.bindDisplay(display, lab::DisplayModule::ModuleEdit, 0, 0, page);
    surface.focusDisplay(0);
}
void showModuleChoice() {
    readTracks();
    const auto& module = shownTracks[size_t(track)].modules[size_t(moduleSlot)];
    choiceType = module.type == lab::ModuleType::None ? 1 : int(module.type);
    choiceModel = module.type == lab::ModuleType::None ? 0 : module.model;
    for (int display = 0; display < lab::SurfaceDisplays; ++display)
        surface.bindDisplay(display, lab::DisplayModule::ModuleChoice);
    surface.focusDisplay(0);
}
// MIXER: the tracks, then the sixteen lines of the shown track. Shift: its pads.
void openMixer() {
    if (surface.shift && surface.displays[0].module != lab::DisplayModule::TrackLevels)
        showSurfacePadMixer(0);
    else if (surface.displays[0].module == lab::DisplayModule::TrackLevels)
        showSurfaceMixer(0);
    else
        showTrackLevels();
}
void releaseHeldNotes() {
    endLiveMelody(mouseMelody);
    for (auto& held : computerMelody)
        endLiveMelody(held);
    for (auto& [key, held] : midiMelody)
        endLiveMelody(held);
    for (int pad = 0; pad < lab::Pads; ++pad)
        engine().release(pad);
}
void chooseTrack(int index) {
    readTracks();
    if (index < 0 || index >= lab::Tracks || !shownTracks[size_t(index)].used || index == track)
        return;
    releaseHeldNotes();
    if (engine().snapshot().noteRepeat)
        engine().setNoteRepeat(false);
    waveInput.stop(window);
    trackViews[size_t(track)] = {selected, padMode, editBlock, editMeasure, stepTrack, moduleSlot};
    track = index;
    adoptTrack();
    if (!isTrackModule(surface.displays[size_t(surface.focusedDisplay)].module))
        status = L"Piste " + trackLabel(track) + L".";
}
// Shows the state of the engine of `track`.
void adoptTrack() {
    const auto view = trackViews[size_t(track)];
    const auto snapshot = engine().snapshot();
    editBlock = view.editBlock;
    editMeasure = view.editMeasure;
    stepTrack = view.stepTrack;
    selected = view.selected;
    surface.selectPad(selected);
    engine().selectTrack(stepTrack);
    moduleSlot = view.slot;
    padMode = view.padMode;
    padGroup = snapshot.group;
    programSelected = snapshot.program;
    duplicateSourceSequence = -1;
    lastEffectPad = lastEffectSlot = lastEffectParameter = -1;
    songSelected = 0;
    engine().setRecordArmed(recordArmed);
    paintSnapshotDirty = true;
}
void addTrack(lab::Instrument instrument) {
    std::string error;
    const int added = rack.addTrack(instrument, error);
    if (added < 0) {
        status = wide(error);
        return;
    }
    trackViews[size_t(added)] = {};
    trackViews[size_t(added)].padMode = lab::playsNotes(instrument) ? 1 : 0;
    markProjectDirty();
    chooseTrack(added);
    if (instrument == lab::Instrument::Modular)
        showSynth();
    else
        showTracks();
    status = L"Piste " + trackLabel(added) + L" ajoutée. BROWSER charge ses sons.";
}
void instrumentMenu(bool adding) {
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, 1, L"Drum Kit · seize pads, un son par pad");
    AppendMenuW(menu, MF_STRING, 2, L"Sampler · un son joué en notes");
    AppendMenuW(menu, MF_STRING, 3, L"MODULAR · synthé, trente sons de départ");
    POINT point;
    GetCursorPos(&point);
    const int choice = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY, point.x, point.y, 0, window, nullptr);
    DestroyMenu(menu);
    if (choice < 1 || choice > int(lab::Instrument::Count))
        return;
    const auto instrument = lab::Instrument(choice - 1);
    if (adding) {
        addTrack(instrument);
        return;
    }
    rack.setInstrument(track, instrument);
    if (instrument == lab::Instrument::DrumKit)
        engine().setPerformanceMode(lab::PerformanceMode::Drum);
    padMode = lab::playsNotes(instrument) ? 1 : 0;
    selected = stepTrack = 0;
    surface.selectPad(0);
    markProjectDirty();
    readTracks();
    if (synthTrack())
        showSynth();
    status = L"Piste " + trackLabel(track) + L".";
}
void removeTrack() {
    if (track == 0) {
        status = L"La piste 1 mène le tempo : elle reste toujours là.";
        return;
    }
    const auto question = L"Retirer la piste " + trackLabel(track) + L", ses notes et ses modules ?";
    if (MessageBoxW(window, question.c_str(), L"Retirer une piste", MB_YESNO | MB_ICONWARNING) != IDYES)
        return;
    const int removed = track;
    chooseTrack(0);
    rack.removeTrack(removed);
    trackViews[size_t(removed)] = {};
    markProjectDirty();
    readTracks();
    status = L"Piste retirée.";
}
void toggleTrackMuteStrip(int index) {
    if (!shownTracks[size_t(index)].used)
        return;
    rack.setMute(index, !shownTracks[size_t(index)].mute);
    markProjectDirty();
    readTracks();
}
void toggleTrackSoloStrip(int index) {
    if (!shownTracks[size_t(index)].used)
        return;
    rack.setSolo(index, !shownTracks[size_t(index)].solo);
    markProjectDirty();
    readTracks();
}
// The instrument of the track, on the pads.
void openInstrument() {
    readTracks();
    if (shownTracks[size_t(track)].instrument == lab::Instrument::Sampler) {
        selected = 0;
        surface.selectPad(0);
        padMode = 1;
        showSurfaceProgram(0);
        surface.bindDisplay(1, lab::DisplayModule::Sample, 0, 0, 1, true);
        status = L"Sampler — les pads jouent les notes. BROWSER change le son.";
    } else if (synthTrack()) {
        padMode = std::max(1, padMode);
        showSynth();
        status = L"MODULAR — les pads jouent les notes. BROWSER ouvre les sons.";
    } else
        openPadWorkspace();
}

// The MODULAR instrument ----------------------------------------------------------
void showSynth(int page = 0) {
    readTracks();
    tab = 0;
    for (int display = 0; display < lab::SurfaceDisplays; ++display)
        surface.bindDisplay(display, lab::DisplayModule::SynthEdit, 0, 0, page);
    surface.focusDisplay(0);
}
void showSoundChoice() {
    readTracks();
    tab = 0;
    synthBefore = shownTracks[size_t(track)].synth;
    for (int display = 0; display < lab::SurfaceDisplays; ++display)
        surface.bindDisplay(display, lab::DisplayModule::SynthChoice);
    surface.focusDisplay(1);
    status = L"Joue les pads : le son choisi s'entend tout de suite.";
}
void storeSynth(const lab::SynthSettings& settings) {
    rack.setSynth(track, settings);
    markProjectDirty();
    readTracks();
}
void loadSound(int sound) {
    const int count = lab::synthSoundCount();
    storeSynth(lab::makeSynth((sound + count) % count));
}
void changeSound(int delta) {
    loadSound(shownTracks[size_t(track)].synth.sound + (delta > 0 ? 1 : -1));
}
void leaveSoundChoice(bool keep) {
    if (!keep)
        storeSynth(synthBefore);
    showSynth();
    status = L"Son : " + wide(lab::synthSoundName(shownTracks[size_t(track)].synth.sound)) + L".";
}
static const std::vector<std::vector<int>>& soundFamilies() {
    static const auto list = [] {
        std::vector<std::vector<int>> families;
        std::string last;
        for (int sound = 0; sound < lab::synthSoundCount(); ++sound) {
            if (families.empty() || last != lab::synthSoundFamily(sound))
                families.emplace_back();
            last = lab::synthSoundFamily(sound);
            families.back().push_back(sound);
        }
        return families;
    }();
    return list;
}
int shownFamily() const {
    const auto& families = soundFamilies();
    for (int i = 0; i < int(families.size()); ++i)
        if (families[size_t(i)].back() >= shownTracks[size_t(track)].synth.sound)
            return i;
    return 0;
}
void setSynthKnob(int knob, double value) {
    auto settings = rack.track(track).synth;
    lab::setSynthKnob(settings, knob, value);
    storeSynth(settings);
}
void turnSynthKnob(int knob, int delta) {
    const auto settings = rack.track(track).synth;
    double step = lab::synthKnobStep(settings, knob);
    if (step > .011)
        delta = delta > 0 ? 1 : -1; // one entry of a list at a time
    else if (surface.shift)
        step *= .2;
    setSynthKnob(knob, settings.knobs[size_t(knob)] + delta * step);
}
int synthKnobAt(int display, int knob) const {
    return surface.displays[size_t(display)].page * lab::SynthPageKnobs + display * 4 + knob;
}

// Modules ----------------------------------------------------------------------
// The modules in the order of the page: character, treatment, then "empty".
static constexpr std::array<lab::ModuleType, int(lab::ModuleType::Count)> moduleOrder = {
    lab::ModuleType::Filter,   lab::ModuleType::Drive,   lab::ModuleType::Body, lab::ModuleType::Granular,
    lab::ModuleType::RingMod,  lab::ModuleType::Crusher, lab::ModuleType::Fm,   lab::ModuleType::Eq,
    lab::ModuleType::Delay,    lab::ModuleType::Reverb,  lab::ModuleType::Chorus, lab::ModuleType::None};
static int moduleRow(int type) {
    return int(std::find(moduleOrder.begin(), moduleOrder.end(), lab::ModuleType(type)) - moduleOrder.begin());
}
lab::ModuleSettings currentModule() {
    return rack.track(track).modules[size_t(moduleSlot)];
}
void storeModule(const lab::ModuleSettings& settings) {
    rack.updateModule(track, moduleSlot, settings);
    markProjectDirty();
    readTracks();
}
void loadModule(lab::ModuleType type, int model) {
    std::string error;
    if (!rack.setModule(track, moduleSlot, type, model, error)) {
        status = wide(error);
        return;
    }
    markProjectDirty();
    readTracks();
}
void confirmModuleChoice() {
    if (choiceType == 0) {
        loadModule(lab::ModuleType::None, 0);
        showTracks(1);
        status = L"Emplacement " + number(moduleSlot + 1) + L" vidé.";
        return;
    }
    loadModule(lab::ModuleType(choiceType), choiceModel);
    showModuleEdit();
}
void changeModel(int delta) {
    const auto module = currentModule();
    const int count = lab::moduleModelCount(module.type);
    if (count < 2)
        return;
    loadModule(module.type, (module.model + delta + count) % count);
    status = wide(lab::moduleModelName(module.type, currentModule().model));
}
void toggleModule() {
    auto module = currentModule();
    if (module.type == lab::ModuleType::None)
        return;
    module.on = !module.on;
    storeModule(module);
}
void moveModule(int delta) {
    const int destination = std::clamp(moduleSlot + delta, 0, lab::ModuleSlots - 1);
    if (destination == moduleSlot)
        return;
    rack.moveModule(track, moduleSlot, destination);
    moduleSlot = destination;
    markProjectDirty();
    readTracks();
}
// The controls of the movement page, in the order of the knobs.
static constexpr int MotionPage = 1;
static double knobValue(const lab::ModuleSettings& module, int page, int knob) {
    if (page != MotionPage)
        return module.knobs[size_t(knob)];
    switch (knob) {
        case 0:
            return int(module.wave) / double(int(lab::MotionWave::Count) - 1);
        case 1:
            return module.rate;
        case 2:
            return (module.depth + 1.) * .5;
        case 3:
            return module.target / double(lab::ModuleKnobs - 1);
        case 4:
            return module.level;
        default:
            return 0.;
    }
}
static std::wstring knobName(const lab::ModuleSettings& module, int page, int knob) {
    if (module.type == lab::ModuleType::None)
        return {};
    if (page != MotionPage)
        return wide(lab::moduleKnobName(module.type, module.model, knob));
    static const std::array<const wchar_t*, 8> names = {L"FORME", L"VITESSE", L"PROFOND.", L"CIBLE",
                                                        L"SORTIE", L"", L"", L""};
    return names[size_t(knob)];
}
static std::wstring knobText(const lab::ModuleSettings& module, int page, int knob) {
    if (page != MotionPage)
        return wide(lab::moduleKnobText(module.type, module.model, knob, module.knobs[size_t(knob)]));
    switch (knob) {
        case 0:
            return wide(lab::motionWaveName(module.wave));
        case 1:
            return wide(lab::motionRateText(module.wave, module.rate));
        case 2:
            return number(int(std::lround(module.depth * 100.))) + L" %";
        case 3:
            return wide(lab::moduleKnobName(module.type, module.model, module.target));
        case 4:
            return shortDecimal((module.level - .5) * 48., 1) + L" dB";
        default:
            return {};
    }
}
void setModuleKnob(int page, int knob, double ratio) {
    auto module = currentModule();
    if (knobName(module, page, knob).empty())
        return;
    ratio = std::clamp(ratio, 0., 1.);
    if (page != MotionPage)
        module.knobs[size_t(knob)] = ratio;
    else if (knob == 0)
        module.wave = lab::MotionWave(int(std::lround(ratio * (int(lab::MotionWave::Count) - 1))));
    else if (knob == 1)
        module.rate = ratio;
    else if (knob == 2)
        module.depth = ratio * 2. - 1.;
    else if (knob == 3) {
        const int wanted = int(std::lround(ratio * (lab::ModuleKnobs - 1)));
        if (lab::moduleKnobName(module.type, module.model, wanted)[0])
            module.target = wanted;
    } else
        module.level = ratio;
    storeModule(module);
}
void turnModuleKnob(int page, int knob, int delta) {
    auto module = currentModule();
    if (knobName(module, page, knob).empty() || !delta)
        return;
    if (page == MotionPage && knob == 3) {
        int target = module.target;
        for (int i = 0; i < lab::ModuleKnobs; ++i) {
            target = (target + (delta > 0 ? 1 : lab::ModuleKnobs - 1)) % lab::ModuleKnobs;
            if (lab::moduleKnobName(module.type, module.model, target)[0])
                break;
        }
        module.target = target;
        storeModule(module);
        return;
    }
    double step = .01;
    if (page != MotionPage)
        step = lab::moduleKnobStep(module.type, module.model, knob);
    else if (knob == 0)
        step = 1. / (int(lab::MotionWave::Count) - 1);
    else if (knob == 1)
        step = lab::motionRateStep(module.wave);
    if (step > .011)
        delta = delta > 0 ? 1 : -1; // one entry of a list at a time
    else if (surface.shift)
        step *= .2;
    setModuleKnob(page, knob, knobValue(module, page, knob) + delta * step);
}

// The knob moves in a list: the encoders of Maschine+ then turn further per entry.
bool knobChoosesFromList(int display, int knob) const {
    const auto module = surface.displays[size_t(display)].module;
    const auto& current = shownTracks[size_t(track)].modules[size_t(moduleSlot)];
    if (module == lab::DisplayModule::Tracks)
        return knob == 0 || knob == 3;
    if (module == lab::DisplayModule::ModuleChoice || module == lab::DisplayModule::SynthChoice)
        return true;
    if (module == lab::DisplayModule::SynthEdit)
        return lab::synthKnobStep(shownTracks[size_t(track)].synth, synthKnobAt(display, knob)) > .011;
    if (module == lab::DisplayModule::Chain || surface.displays[size_t(display)].page != MotionPage)
        return (module == lab::DisplayModule::Chain || module == lab::DisplayModule::ModuleEdit) &&
               lab::moduleKnobStep(current.type, current.model,
                                   module == lab::DisplayModule::Chain ? knob : display * 4 + knob) > .011;
    return module == lab::DisplayModule::ModuleEdit && display == 0 &&
           (knob == 0 || knob == 3 || (knob == 1 && current.wave != lab::MotionWave::Envelope));
}

// Controls of the five pages -----------------------------------------------------
bool trackKnob(int display, int knob, double& ratio) const {
    const auto module = surface.displays[size_t(display)].module;
    const int index = display * 4 + knob;
    const auto& settings = shownTracks[size_t(track)];
    if (module == lab::DisplayModule::Tracks) {
        ratio = knob == 0   ? track / double(lab::Tracks - 1)
                : knob == 1 ? settings.level / 1.25
                : knob == 2 ? (settings.pan + 1.) * .5
                            : padGroup / 7.;
        return true;
    }
    if (module == lab::DisplayModule::TrackLevels) {
        const auto& strip = shownTracks[size_t(index)];
        ratio = surface.shift ? (strip.pan + 1.) * .5 : strip.level / 1.25;
        return strip.used;
    }
    if (module == lab::DisplayModule::Chain || module == lab::DisplayModule::ModuleEdit) {
        const auto& current = settings.modules[size_t(moduleSlot)];
        const int page = module == lab::DisplayModule::Chain ? 0 : surface.displays[size_t(display)].page;
        const int shown = module == lab::DisplayModule::Chain ? knob : index;
        ratio = knobValue(current, page, shown);
        return !knobName(current, page, shown).empty();
    }
    if (module == lab::DisplayModule::SynthEdit) {
        const int at = synthKnobAt(display, knob);
        ratio = settings.synth.knobs[size_t(at)];
        return !lab::synthKnobName(settings.synth, at).empty();
    }
    ratio = .5;
    return knob == 0;
}
void turnTrackKnob(int display, int knob, int delta) {
    const auto module = surface.displays[size_t(display)].module;
    readTracks();
    const auto& settings = shownTracks[size_t(track)];
    if (module == lab::DisplayModule::Tracks) {
        if (knob == 0)
            stepTrackChoice(delta);
        else if (knob == 1)
            rack.setLevel(track, settings.level + delta * .01);
        else if (knob == 2)
            rack.setPan(track, settings.pan + delta * .02);
        else
            selectGroupBlock(padGroup + (delta > 0 ? 1 : -1));
        readTracks();
    } else if (module == lab::DisplayModule::TrackLevels) {
        const int index = display * 4 + knob;
        const auto& strip = shownTracks[size_t(index)];
        if (!strip.used)
            return;
        if (surface.shift)
            rack.setPan(index, strip.pan + delta * .02);
        else
            rack.setLevel(index, strip.level + delta * .01);
        readTracks();
    } else if (module == lab::DisplayModule::Chain)
        turnModuleKnob(0, knob, delta);
    else if (module == lab::DisplayModule::ModuleEdit)
        turnModuleKnob(surface.displays[size_t(display)].page, display * 4 + knob, delta);
    else if (module == lab::DisplayModule::SynthEdit)
        turnSynthKnob(synthKnobAt(display, knob), delta);
    else {
        surface.focusDisplay(display);
        turnTrackPage(delta);
    }
}
void setTrackKnob(int display, int knob, double ratio) {
    double current = 0.;
    if (!trackKnob(display, knob, current))
        return;
    const auto module = surface.displays[size_t(display)].module;
    if (module == lab::DisplayModule::TrackLevels) {
        const int index = display * 4 + knob;
        if (surface.shift)
            rack.setPan(index, ratio * 2. - 1.);
        else
            rack.setLevel(index, ratio * 1.25);
    } else if (module == lab::DisplayModule::Tracks && knob == 1)
        rack.setLevel(track, ratio * 1.25);
    else if (module == lab::DisplayModule::Tracks && knob == 2)
        rack.setPan(track, ratio * 2. - 1.);
    else if (module == lab::DisplayModule::Tracks && knob == 0)
        chooseTrack(int(std::lround(ratio * (lab::Tracks - 1))));
    else if (module == lab::DisplayModule::Chain)
        setModuleKnob(0, knob, ratio);
    else if (module == lab::DisplayModule::ModuleEdit)
        setModuleKnob(surface.displays[size_t(display)].page, display * 4 + knob, ratio);
    else if (module == lab::DisplayModule::SynthEdit)
        setSynthKnob(synthKnobAt(display, knob), ratio);
    readTracks();
}
void stepTrackChoice(int delta) {
    for (int next = track + (delta > 0 ? 1 : -1); next >= 0 && next < lab::Tracks; next += delta > 0 ? 1 : -1)
        if (shownTracks[size_t(next)].used) {
            chooseTrack(next);
            return;
        }
}
void turnTrackPage(int delta) {
    if (!delta)
        return;
    readTracks();
    const auto module = surface.displays[size_t(surface.focusedDisplay)].module;
    const int way = delta > 0 ? 1 : -1;
    if (module == lab::DisplayModule::Tracks || module == lab::DisplayModule::TrackLevels) {
        stepTrackChoice(way);
        if (module == lab::DisplayModule::TrackLevels)
            surface.focusDisplay(track / 4);
    } else if (module == lab::DisplayModule::Chain)
        moduleSlot = std::clamp(moduleSlot + way, 0, lab::ModuleSlots - 1);
    else if (module == lab::DisplayModule::ModuleEdit)
        changeModel(way);
    else if (module == lab::DisplayModule::SynthEdit)
        changeSound(way);
    else if (module == lab::DisplayModule::SynthChoice) {
        const auto& families = soundFamilies();
        const int sound = shownTracks[size_t(track)].synth.sound, family = shownFamily();
        if (surface.focusedDisplay == 0)
            loadSound(families[size_t(std::clamp(family + way, 0, int(families.size()) - 1))].front());
        else if (sound + way >= 0 && sound + way < lab::synthSoundCount())
            loadSound(sound + way);
    } else if (surface.focusedDisplay == 0) {
        choiceType = int(moduleOrder[size_t(std::clamp(moduleRow(choiceType) + way, 0, int(moduleOrder.size()) - 1))]);
        choiceModel = 0;
    } else
        choiceModel =
            std::clamp(choiceModel + way, 0, std::max(0, lab::moduleModelCount(lab::ModuleType(choiceType)) - 1));
}
void moveTrackPage(int dx, int dy) {
    readTracks();
    const auto module = surface.displays[size_t(surface.focusedDisplay)].module;
    if (module == lab::DisplayModule::Tracks) {
        if (dx > 0 && track % 2 == 1) {
            surface.focusDisplay(1);
            return;
        }
        const int next = track + dx + dy * 2;
        if (next >= 0 && next < lab::Tracks)
            chooseTrack(next);
    } else if (module == lab::DisplayModule::Chain) {
        if (dx < 0 && moduleSlot == 0)
            surface.focusDisplay(0);
        else
            moduleSlot = std::clamp(moduleSlot + dx + dy * 3, 0, lab::ModuleSlots - 1);
    } else if (module == lab::DisplayModule::SynthEdit) {
        showSynth(std::clamp(surface.displays[0].page + (dx + dy > 0 ? 1 : -1), 0, lab::SynthPages - 1));
    } else if (module == lab::DisplayModule::ModuleChoice || module == lab::DisplayModule::SynthChoice) {
        if (dx)
            surface.focusDisplay(dx > 0 ? 1 : 0);
        else
            turnTrackPage(dy);
    } else if (module == lab::DisplayModule::ModuleEdit) {
        if (dy)
            showModuleEdit(dy > 0 ? MotionPage : 0);
        else
            nextUsedSlot(dx);
    } else
        turnTrackPage(dx + dy);
}
void nextUsedSlot(int way) {
    for (int slot = moduleSlot + way; way && slot >= 0 && slot < lab::ModuleSlots; slot += way)
        if (shownTracks[size_t(track)].modules[size_t(slot)].type != lab::ModuleType::None) {
            moduleSlot = slot;
            return;
        }
}
void pushTrackPage() {
    const auto module = surface.displays[size_t(surface.focusedDisplay)].module;
    if (module == lab::DisplayModule::Tracks)
        openInstrument();
    else if (module == lab::DisplayModule::TrackLevels)
        showTracks();
    else if (module == lab::DisplayModule::Chain)
        showModuleEdit();
    else if (module == lab::DisplayModule::ModuleEdit)
        showModuleEdit(surface.displays[0].page ? 0 : MotionPage);
    else if (module == lab::DisplayModule::SynthEdit)
        showSoundChoice();
    else if (module == lab::DisplayModule::SynthChoice)
        leaveSoundChoice(true);
    else if (surface.focusedDisplay == 0 && choiceType != 0)
        surface.focusDisplay(1);
    else
        confirmModuleChoice();
}
std::wstring trackSoftLabel(int display, int soft) const {
    const auto module = surface.displays[size_t(display)].module;
    const auto& settings = shownTracks[size_t(track)];
    using Labels = std::array<std::wstring, 4>;
    if (module == lab::DisplayModule::Tracks)
        return (surface.shift ? Labels{L"INSTRUMENT", L"RENOMMER", L"RETIRER", allTracks ? L"A-H : TOUT" : L"A-H : PISTE"}
                              : Labels{L"PISTE +", L"MUTE", L"SOLO", L"MIXEUR"})[size_t(soft)];
    if (module == lab::DisplayModule::Chain) {
        const bool empty = settings.modules[size_t(moduleSlot)].type == lab::ModuleType::None;
        return (surface.shift ? Labels{L"VIDER", L"< DÉPLACER", L"DÉPLACER >", L"MOUVEMENT"}
                              : Labels{empty ? L"AJOUTER" : L"CHANGER", L"MODÈLE >",
                                       settings.modules[size_t(moduleSlot)].on ? L"COUPER" : L"ACTIVER",
                                       L"RÉGLER"})[size_t(soft)];
    }
    if (module == lab::DisplayModule::ModuleEdit)
        return (display == 0
                    ? Labels{L"PISTES", L"< MODÈLE", L"MODÈLE >",
                             settings.modules[size_t(moduleSlot)].on ? L"COUPER" : L"ACTIVER"}
                    : Labels{L"< MODULE", L"MODULE >", L"RÉGLAGES", L"MOUVEMENT"})[size_t(soft)];
    if (module == lab::DisplayModule::SynthEdit)
        return (display == 0 ? Labels{L"PISTES", L"< SON", L"SON >", surface.shift ? L"D'ORIGINE" : L"CHOISIR"}
                             : Labels{L"SON", L"OSCILLAT.", L"ENVELOPPE", L"CHAÎNE"})[size_t(soft)];
    if (module == lab::DisplayModule::SynthChoice)
        return (display == 0 ? Labels{L"ANNULER", L"", L"", L""} : Labels{L"", L"", L"", L"GARDER"})[size_t(soft)];
    if (module == lab::DisplayModule::ModuleChoice)
        return (display == 0 ? Labels{L"RETOUR", L"", L"", L""} : Labels{L"", L"", L"", L"CHARGER"})[size_t(soft)];
    const auto& strip = shownTracks[size_t(display * 4 + soft)];
    return strip.used ? (surface.shift ? L"SOLO " : L"MUTE ") + number(display * 4 + soft + 1) : L"";
}
bool trackSoftLit(int display, int soft) const {
    const auto module = surface.displays[size_t(display)].module;
    const auto& settings = shownTracks[size_t(track)];
    if (module == lab::DisplayModule::Tracks)
        return (soft == 1 && settings.mute && !surface.shift) || (soft == 2 && settings.solo && !surface.shift) ||
               (soft == 3 && surface.shift && allTracks);
    if (module == lab::DisplayModule::ModuleEdit && display == 1)
        return soft == 2 + surface.displays[1].page;
    if (module == lab::DisplayModule::SynthEdit)
        return display == 1 && soft == surface.displays[1].page;
    if (module == lab::DisplayModule::TrackLevels) {
        const auto& strip = shownTracks[size_t(display * 4 + soft)];
        return strip.used && (surface.shift ? strip.solo : strip.mute);
    }
    return false;
}
void pushTrackSoft(int display, int soft) {
    readTracks();
    const auto module = surface.displays[size_t(display)].module;
    if (module == lab::DisplayModule::Tracks) {
        if (surface.shift) {
            if (soft == 0)
                instrumentMenu(false);
            else if (soft == 1) {
                const auto name = chooseLibraryName(L"Nom de la piste", wide(shownTracks[size_t(track)].name));
                if (!name.empty()) {
                    rack.setName(track, utf8(name));
                    markProjectDirty();
                }
            } else if (soft == 2)
                removeTrack();
            else {
                allTracks = !allTracks;
                status = allTracks ? L"A à H changent le bloc de toutes les pistes."
                                   : L"A à H changent le bloc de la piste choisie.";
            }
            readTracks();
        } else if (soft == 0)
            instrumentMenu(true);
        else if (soft == 1)
            toggleTrackMuteStrip(track);
        else if (soft == 2)
            toggleTrackSoloStrip(track);
        else
            showTrackLevels();
        return;
    }
    if (module == lab::DisplayModule::Chain) {
        if (surface.shift) {
            if (soft == 0)
                loadModule(lab::ModuleType::None, 0);
            else if (soft == 3)
                showModuleEdit(MotionPage);
            else
                moveModule(soft == 1 ? -1 : 1);
        } else if (soft == 0)
            showModuleChoice();
        else if (soft == 1)
            changeModel(1);
        else if (soft == 2)
            toggleModule();
        else
            showModuleEdit();
        return;
    }
    if (module == lab::DisplayModule::ModuleEdit) {
        if (display == 0) {
            if (soft == 0)
                showTracks(1);
            else if (soft == 3)
                toggleModule();
            else
                changeModel(soft == 1 ? -1 : 1);
        } else if (soft < 2)
            nextUsedSlot(soft == 0 ? -1 : 1);
        else
            showModuleEdit(soft == 3 ? MotionPage : 0);
        return;
    }
    if (module == lab::DisplayModule::SynthEdit) {
        if (display == 1) {
            if (soft == 3)
                showTracks(1);
            else
                showSynth(soft);
        } else if (soft == 0)
            showTracks();
        else if (soft < 3)
            changeSound(soft == 1 ? -1 : 1);
        else if (surface.shift)
            loadSound(shownTracks[size_t(track)].synth.sound);
        else
            showSoundChoice();
        return;
    }
    if (module == lab::DisplayModule::SynthChoice) {
        if ((display == 0 && soft == 0) || (display == 1 && soft == 3))
            leaveSoundChoice(display == 1);
        return;
    }
    if (module == lab::DisplayModule::ModuleChoice) {
        if (display == 0 && soft == 0)
            showTracks(1);
        else if (display == 1 && soft == 3)
            confirmModuleChoice();
        return;
    }
    const int index = display * 4 + soft;
    if (surface.shift)
        toggleTrackSoloStrip(index);
    else
        toggleTrackMuteStrip(index);
}

// Drawing ------------------------------------------------------------------------
static COLORREF loadColor(int permille) {
    return permille > 850 ? carmine : permille > 600 ? RGB(240, 140, 60) : RGB(130, 205, 90);
}
void paintBar(HDC dc, Box b, double value, COLORREF color) {
    fill(dc, b, recess);
    const int lit = int(std::lround(b.w * std::clamp(value, 0., 1.)));
    if (lit > 0)
        fill(dc, {b.x, b.y, lit, b.h}, color);
}
void paintLoad(HDC dc, Box b) {
    const int load = int(audio.renderPermille.load());
    text(dc, {b.x, b.y, 54, b.h}, L"CPU", 12, muted, FW_SEMIBOLD);
    paintBar(dc, {b.x + 36, b.y + b.h / 2 - 4, b.w - 92, 8}, load / 1000., loadColor(load));
    text(dc, {b.x + b.w - 52, b.y, 52, b.h}, number((load + 5) / 10) + L" %", 13, loadColor(load), FW_BOLD,
         DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
}
void paintPageTitle(HDC dc, Box box, const std::wstring& title, bool focused, int width = 330) {
    text(dc, {box.x + 14, box.y + 6, width, 26}, title, 15, focused ? accent : ink, FW_BOLD);
    fill(dc, {box.x + 14, box.y + 35, box.w - 28, 1}, line);
}
Box trackTileBox(int index) const {
    const auto box = surfaceDisplayBox(0);
    return {box.x + 12 + (index % 2) * 266, box.y + 43 + (index / 2) * 62, 260, 56};
}
Box chainTileBox(int slot) const { // -1 is the instrument, ModuleSlots the output
    const auto box = surfaceDisplayBox(1);
    const int place = slot + 1;
    return {box.x + 12 + (place % 4) * 133, box.y + 43 + (place / 4) * 70, 127, 60};
}
void paintTracksPage(HDC dc, Box box, bool focused) {
    paintPageTitle(dc, box, L"PISTES", focused, 90);
    paintLoad(dc, {box.x + 330, box.y + 6, 208, 26});
    if (audio.lateBlocks.load())
        text(dc, {box.x + 120, box.y + 6, 200, 26}, L"Retards : " + number(int(audio.lateBlocks.load())), 12, carmine,
             FW_SEMIBOLD);
    bool offered = false;
    for (int index = 0; index < lab::Tracks; ++index) {
        const auto b = trackTileBox(index);
        const auto& settings = shownTracks[size_t(index)];
        const auto& state = shownStatusOfTracks[size_t(index)];
        if (!settings.used) {
            round(dc, b, screen, RGB(44, 44, 48));
            if (!offered)
                text(dc, b, L"+ PISTE", 14, muted, FW_SEMIBOLD, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            offered = true;
            continue;
        }
        const auto color = trackColor(index);
        const bool current = index == track;
        round(dc, b, current ? metalRaised : rowDark, current ? color : line);
        fill(dc, {b.x + 6, b.y + 7, 24, 24}, settings.mute ? dimColor(color, .35) : color);
        text(dc, {b.x + 6, b.y + 7, 24, 24}, number(index + 1), 14, darkInk, FW_BOLD,
             DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        text(dc, {b.x + 37, b.y + 5, 150, 20}, wide(settings.name), 14, settings.mute ? muted : ink, FW_SEMIBOLD);
        int modules = 0;
        for (const auto& module : settings.modules)
            modules += module.type != lab::ModuleType::None;
        text(dc, {b.x + 37, b.y + 24, 150, 17},
             wide(settings.instrument == lab::Instrument::Modular ? lab::synthSoundName(settings.synth.sound)
                                                                  : lab::instrumentName(settings.instrument)) +
                 (modules && settings.instrument != lab::Instrument::Modular ? L" · " + number(modules) + L" mod." : L""),
             12, muted);
        const bool queued = state.queued >= 0 && state.queued != state.sequence;
        text(dc, {b.x + 188, b.y + 5, 62, 20},
             std::wstring(1, wchar_t(L'A' + state.sequence % 8)) +
                 (queued ? L" > " + std::wstring(1, wchar_t(L'A' + state.queued % 8)) : L""),
             14, queued ? accent : ink, FW_BOLD, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        text(dc, {b.x + 176, b.y + 24, 74, 17},
             settings.solo   ? L"SOLO"
             : settings.mute ? L"MUTE"
                             : shortDecimal(state.permille / 10., 1) + L" %",
             12, settings.solo ? accent : settings.mute ? carmine : muted, FW_SEMIBOLD,
             DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        // Level on the left, place in the loop on the right.
        paintBar(dc, {b.x + 6, b.y + 45, 118, 5}, std::sqrt(state.peak), color);
        const double loop =
            state.step < 0 ? 0. : (state.playBar * 16 + state.step + 1) / double(std::max(1, state.bars) * 16);
        paintBar(dc, {b.x + 132, b.y + 45, 118, 5}, loop, RGB(150, 150, 156));
    }
}
void paintChainPage(HDC dc, Box box, bool focused) {
    const auto& settings = shownTracks[size_t(track)];
    paintPageTitle(dc, box, L"CHAÎNE · " + trackLabel(track), focused, 500);
    const auto color = trackColor(track);
    for (int slot = -1; slot <= lab::ModuleSlots; ++slot) {
        const auto b = chainTileBox(slot);
        const bool module = slot >= 0 && slot < lab::ModuleSlots;
        const bool current = slot == moduleSlot;
        const auto content = module ? settings.modules[size_t(slot)] : lab::ModuleSettings{};
        const bool empty = module && content.type == lab::ModuleType::None;
        round(dc, b, empty ? screen : current ? metalRaised : rowDark, current ? (focused ? accent : steel) : line);
        if (!module) {
            fill(dc, {b.x + 8, b.y + 6, b.w - 16, 3}, color);
            text(dc, {b.x + 8, b.y + 12, b.w - 16, 22},
                 slot < 0 ? wide(lab::instrumentName(settings.instrument)) : L"Sortie", 14, ink, FW_BOLD);
            text(dc, {b.x + 8, b.y + 34, b.w - 16, 18},
                 slot >= 0      ? levelText(settings.level)
                 : synthTrack() ? wide(lab::synthSoundName(settings.synth.sound))
                                : L"Instrument",
                 12, muted);
            continue;
        }
        if (empty) {
            text(dc, b, current ? L"+ MODULE" : number(slot + 1), 13, muted, FW_SEMIBOLD,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            continue;
        }
        const bool character = lab::moduleFamily(content.type) == lab::ModuleFamily::Character;
        fill(dc, {b.x + 8, b.y + 6, b.w - 16, 3}, !content.on ? steel : character ? carmine : RGB(92, 150, 240));
        text(dc, {b.x + 8, b.y + 12, b.w - 16, 22}, wide(lab::moduleTypeName(content.type)), 14,
             content.on ? ink : muted, FW_BOLD);
        text(dc, {b.x + 8, b.y + 34, b.w - 16, 18}, wide(lab::moduleModelName(content.type, content.model)), 12,
             muted);
        if (content.wave != lab::MotionWave::Off)
            text(dc, {b.x + b.w - 26, b.y + 12, 18, 20}, L"~", 16, accent, FW_BOLD, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    }
    const auto& current = settings.modules[size_t(moduleSlot)];
    if (current.type == lab::ModuleType::None) {
        text(dc, {box.x + 16, box.y + 200, box.w - 32, 60},
             L"Emplacement " + number(moduleSlot + 1) + L" libre. AJOUTER ouvre les modules.", 14, muted, FW_NORMAL,
             DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        return;
    }
    for (int knob = 0; knob < 4; ++knob)
        paintKnobCell(dc, {box.x + 12 + knob * 133, box.y + 188, 127, 94}, current, 0, knob);
}
void paintKnobCell(HDC dc, Box b, const lab::ModuleSettings& module, int page, int knob) {
    const int physical = surface.displays[1].module == lab::DisplayModule::Chain ? knob + 4 : knob;
    paintKnob(dc, b, knobName(module, page, knob), knobText(module, page, knob), knobValue(module, page, knob),
              module.on, touchedKnob == physical,
              page != MotionPage && module.wave != lab::MotionWave::Off && module.target == knob, module.depth);
}
void paintKnob(HDC dc, Box b, const std::wstring& name, const std::wstring& shown, double value, bool on, bool touched,
               bool moving = false, double depth = 0.) {
    if (name.empty())
        return;
    round(dc, b, touched ? metalRaised : rowDark, touched ? accent : line);
    text(dc, {b.x + 6, b.y + 6, b.w - 12, 18}, name, 12, touched || moving ? accent : muted, FW_SEMIBOLD,
         DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    text(dc, {b.x + 4, b.y + b.h / 2 - 14, b.w - 8, 30}, shown, shown.size() > 12 ? 13 : touched ? 21 : 17, ink, FW_BOLD,
         DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    const Box bar{b.x + 10, b.y + b.h - 15, b.w - 20, 6};
    paintBar(dc, bar, value, on ? accent : steel);
    if (moving) { // the range covered by the movement
        const double low = std::clamp(value - std::abs(depth), 0., 1.), high = std::clamp(value + std::abs(depth), 0., 1.);
        fill(dc, {bar.x + int(bar.w * low), bar.y + 8, std::max(2, int(bar.w * (high - low))), 2}, carmine);
    }
}
void paintMotionCurve(HDC dc, Box b, const lab::ModuleSettings& module) {
    round(dc, b, recess, line);
    if (module.wave == lab::MotionWave::Off) {
        text(dc, b, L"Pas de mouvement. P1 choisit une forme.", 13, muted, FW_NORMAL,
             DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        return;
    }
    constexpr int points = 97;
    std::array<POINT, points> curve{};
    for (int i = 0; i < points; ++i) {
        const double x = i / double(points - 1), phase = x * 2. - std::floor(x * 2.);
        double y = 0.;
        switch (module.wave) {
            case lab::MotionWave::Sine:
                y = std::sin(phase * 6.283185307179586);
                break;
            case lab::MotionWave::Triangle:
                y = phase < .5 ? 4. * phase - 1. : 3. - 4. * phase;
                break;
            case lab::MotionWave::Saw:
                y = 1. - 2. * phase;
                break;
            case lab::MotionWave::Square:
                y = phase < .5 ? 1. : -1.;
                break;
            case lab::MotionWave::Random:
                y = std::array<double, 8>{.4, -.7, .9, -.1, -.9, .6, .1, -.5}[size_t(std::min(7, int(x * 8.)))];
                break;
            default:
                y = 2. * std::exp(-phase * 5.) - 1.;
                break;
        }
        curve[size_t(i)] = {LONG(b.x + 8 + x * (b.w - 16)),
                            LONG(std::lround(b.y + b.h / 2. - y * module.depth * (b.h / 2. - 8)))};
    }
    HPEN pen = CreatePen(PS_SOLID, 2, carmine);
    const auto old = SelectObject(dc, pen);
    Polyline(dc, curve.data(), points);
    SelectObject(dc, old);
    DeleteObject(pen);
}
void paintModuleEditPage(HDC dc, int display, Box box, bool focused) {
    const auto& settings = shownTracks[size_t(track)];
    const auto& module = settings.modules[size_t(moduleSlot)];
    const int page = surface.displays[size_t(display)].page;
    if (display == 0) {
        paintPageTitle(dc, box,
                       number(track + 1) + L"." + number(moduleSlot + 1) + L"  " +
                           wide(lab::moduleTypeName(module.type)) + L" · " +
                           wide(lab::moduleModelName(module.type, module.model)),
                       focused, 400);
        text(dc, {box.x + 350, box.y + 6, 188, 26}, module.on ? L"" : L"COUPÉ", 14, carmine, FW_BOLD,
             DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        for (int slot = 0; slot < lab::ModuleSlots; ++slot) {
            const Box b{box.x + 12 + slot * 89, box.y + 44, 83, 34};
            const auto& other = settings.modules[size_t(slot)];
            const bool current = slot == moduleSlot;
            round(dc, b, current ? accent : rowDark, current ? accent : line);
            text(dc, b,
                 other.type == lab::ModuleType::None ? number(slot + 1) : wide(lab::moduleTypeName(other.type)), 13,
                 current ? darkInk : other.type == lab::ModuleType::None ? steel : ink, FW_SEMIBOLD,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        text(dc, {box.x + 14, box.y + 84, box.w - 28, 22},
             L"Son d'origine : " + wide(lab::moduleModelOrigin(module.type, module.model)), 12, muted);
    } else {
        paintPageTitle(dc, box, page ? L"MOUVEMENT" : L"RÉGLAGES", focused, 200);
        text(dc, {box.x + 220, box.y + 6, 318, 26},
             module.wave == lab::MotionWave::Off
                 ? L""
                 : wide(lab::motionWaveName(module.wave)) + L" · " +
                       wide(lab::motionRateText(module.wave, module.rate)) + L" > " +
                       wide(lab::moduleKnobName(module.type, module.model, module.target)),
             12, accent, FW_SEMIBOLD, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
        paintMotionCurve(dc, {box.x + 12, box.y + 44, box.w - 24, 62}, module);
    }
    for (int knob = 0; knob < 4; ++knob)
        paintKnobCell(dc, {box.x + 12 + knob * 133, box.y + 116, 127, 166}, module, page, display * 4 + knob);
}
Box choiceBox(int display, int row) const {
    const auto box = surfaceDisplayBox(display);
    if (display == 1)
        return {box.x + 12, box.y + 43 + row * 49, box.w - 24, 44};
    // Two columns: character, treatment. The empty entry is under the second one.
    const int treatments = moduleRow(int(lab::ModuleType::Eq));
    if (moduleOrder[size_t(row)] == lab::ModuleType::None)
        return {box.x + 282, box.y + 68 + 6 * 31, 258, 28};
    return row < treatments ? Box{box.x + 12, box.y + 68 + row * 31, 258, 28}
                            : Box{box.x + 282, box.y + 68 + (row - treatments) * 31, 258, 28};
}
void paintModuleChoicePage(HDC dc, int display, Box box, bool focused) {
    if (display == 0) {
        paintPageTitle(dc, box, L"MODULE POUR " + number(track + 1) + L"." + number(moduleSlot + 1), focused, 400);
        text(dc, {box.x + 14, box.y + 44, 240, 24}, L"CARACTÈRE", 13, carmine, FW_BOLD);
        text(dc, {box.x + 284, box.y + 44, 240, 24}, L"TRAITEMENT", 13, RGB(92, 150, 240), FW_BOLD);
        for (int row = 0; row < int(moduleOrder.size()); ++row) {
            const int type = int(moduleOrder[size_t(row)]);
            const auto b = choiceBox(0, row);
            const bool current = type == choiceType;
            round(dc, b, current ? accent : rowDark, current ? accent : line);
            text(dc, {b.x + 14, b.y, b.w - 28, b.h}, type ? wide(lab::moduleTypeName(lab::ModuleType(type))) : L"Vider l'emplacement",
                 15, current ? darkInk : ink, FW_SEMIBOLD);
        }
        return;
    }
    const auto type = lab::ModuleType(choiceType);
    paintPageTitle(dc, box, choiceType ? L"MODÈLES · " + wide(lab::moduleTypeName(type)) : L"MODÈLES", focused, 400);
    for (int model = 0; model < lab::moduleModelCount(type); ++model) {
        const auto b = choiceBox(1, model);
        const bool current = model == choiceModel;
        const bool strong = current && focused;
        round(dc, b, strong ? accent : current ? metalRaised : rowDark, current ? accent : line);
        text(dc, {b.x + 14, b.y, 230, b.h}, wide(lab::moduleModelName(type, model)), 15, strong ? darkInk : ink,
             FW_SEMIBOLD);
        text(dc, {b.x + 250, b.y, b.w - 264, b.h}, wide(lab::moduleModelOrigin(type, model)), 12,
             strong ? darkInk : muted, FW_NORMAL, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    }
}
Box synthTabBox(int page) const {
    const auto box = surfaceDisplayBox(0);
    return {box.x + 12 + page * 178, box.y + 44, 172, 34};
}
void paintSynthPage(HDC dc, int display, Box box, bool focused) {
    const auto& synth = shownTracks[size_t(track)].synth;
    const int page = surface.displays[size_t(display)].page;
    if (display == 0) {
        paintPageTitle(dc, box, number(track + 1) + L"  MODULAR · " + wide(lab::synthSoundName(synth.sound)), focused,
                       520);
        for (int i = 0; i < lab::SynthPages; ++i) {
            const auto b = synthTabBox(i);
            round(dc, b, i == page ? accent : rowDark, i == page ? accent : line);
            text(dc, b, wide(lab::synthPageName(i)), 13, i == page ? darkInk : ink, FW_SEMIBOLD,
                 DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        }
        text(dc, {box.x + 14, box.y + 84, box.w - 28, 24}, wide(lab::synthSoundText(synth.sound)), 12, muted);
    } else {
        paintPageTitle(dc, box, wide(lab::synthSoundFamily(synth.sound)), focused, 260);
        text(dc, {box.x + 300, box.y + 6, 238, 26},
             L"Son " + number(synth.sound + 1) + L" / " + number(lab::synthSoundCount()), 12, muted, FW_NORMAL,
             DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        const int voices = shownStatusOfTracks[size_t(track)].voices;
        text(dc, {box.x + 14, box.y + 58, 60, 28}, L"VOIX", 12, muted, FW_SEMIBOLD);
        for (int i = 0; i < lab::SynthVoices; ++i)
            fill(dc, {box.x + 72 + i * 78, box.y + 66, 70, 12}, i < voices ? trackColor(track) : recess);
    }
    for (int knob = 0; knob < 4; ++knob) {
        const int at = synthKnobAt(display, knob);
        paintKnob(dc, {box.x + 12 + knob * 133, box.y + 116, 127, 166}, wide(lab::synthKnobName(synth, at)),
                  wide(lab::synthKnobText(synth, at)), synth.knobs[size_t(at)], true, touchedKnob == display * 4 + knob);
    }
}
Box soundBox(int display, int row) const {
    const auto box = surfaceDisplayBox(display);
    return {box.x + 12, box.y + 43 + row * 40, box.w - 24, 36};
}
void paintSoundChoicePage(HDC dc, int display, Box box, bool focused) {
    const auto& synth = shownTracks[size_t(track)].synth;
    const auto& families = soundFamilies();
    const int family = shownFamily();
    const auto row = [&](int index, bool current, const std::wstring& name, const std::wstring& note) {
        const auto b = soundBox(display, index);
        const bool strong = current && focused;
        round(dc, b, strong ? accent : current ? metalRaised : rowDark, current ? accent : line);
        text(dc, {b.x + 14, b.y, 260, b.h}, name, 15, strong ? darkInk : ink, FW_SEMIBOLD);
        text(dc, {b.x + 280, b.y, b.w - 294, b.h}, note, 12, strong ? darkInk : muted, FW_NORMAL,
             DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    };
    if (display == 0) {
        paintPageTitle(dc, box, L"SONS DE MODULAR", focused, 400);
        for (int i = 0; i < int(families.size()); ++i)
            row(i, i == family, wide(lab::synthSoundFamily(families[size_t(i)].front())),
                number(int(families[size_t(i)].size())) + L" sons");
        text(dc, {box.x + 14, box.y + 250, box.w - 28, 28}, wide(lab::synthSoundText(synth.sound)), 12, muted);
        return;
    }
    paintPageTitle(dc, box, wide(lab::synthSoundFamily(synth.sound)), focused, 400);
    const auto& sounds = families[size_t(family)];
    for (int i = 0; i < int(sounds.size()); ++i)
        row(i, sounds[size_t(i)] == synth.sound, wide(lab::synthSoundName(sounds[size_t(i)])),
            number(sounds[size_t(i)] + 1));
}
Box levelStripBox(int index) const {
    const auto box = surfaceDisplayBox(index / 4);
    return {box.x + 12 + (index % 4) * 133, box.y + 43, 127, 239};
}
void paintTrackLevelsPage(HDC dc, int display, Box box, bool focused) {
    paintPageTitle(dc, box, display ? L"MIXEUR · 5 À 8" : L"MIXEUR · 1 À 4", focused, 220);
    if (display == 1)
        paintLoad(dc, {box.x + 330, box.y + 6, 208, 26});
    for (int index = display * 4; index < display * 4 + 4; ++index) {
        const auto b = levelStripBox(index);
        const auto& strip = shownTracks[size_t(index)];
        const auto color = trackColor(index);
        round(dc, b, strip.used ? rowDark : screen, index == track ? color : line);
        if (!strip.used)
            continue;
        fill(dc, {b.x + 8, b.y + 8, 24, 22}, strip.mute ? dimColor(color, .35) : color);
        text(dc, {b.x + 8, b.y + 8, 24, 22}, number(index + 1), 14, darkInk, FW_BOLD,
             DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        text(dc, {b.x + 38, b.y + 8, b.w - 44, 22}, wide(strip.name), 13, ink, FW_SEMIBOLD);
        const Box rail{b.x + 24, b.y + 42, 14, 146};
        fill(dc, rail, recess);
        const int lit = int(rail.h * std::clamp(strip.level / 1.25, 0., 1.));
        fill(dc, {rail.x, rail.y + rail.h - lit, rail.w, lit}, strip.mute ? steel : color);
        fill(dc, {rail.x - 8, rail.y + rail.h - lit - 2, rail.w + 16, 5}, ink);
        fill(dc, {rail.x - 5, rail.y + int(rail.h * .2), 4, 1}, muted); // 0 dB
        const double peak = std::sqrt(std::clamp(double(shownStatusOfTracks[size_t(index)].peak), 0., 1.));
        const int meter = int(rail.h * peak);
        fill(dc, {b.x + 52, rail.y, 10, rail.h}, recess);
        fill(dc, {b.x + 52, rail.y + rail.h - meter, 10, meter}, peak > .97 ? carmine : RGB(130, 205, 90));
        text(dc, {b.x + 66, b.y + 46, 56, 20}, L"PAN", 12, muted, FW_NORMAL, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        const int pan = int(std::lround(strip.pan * 100.));
        text(dc, {b.x + 66, b.y + 66, 56, 22}, pan ? (pan < 0 ? L"L " : L"R ") + number(std::abs(pan)) : L"C", 14, ink,
             FW_SEMIBOLD, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        text(dc, {b.x + 66, b.y + 110, 56, 22}, strip.solo ? L"SOLO" : strip.mute ? L"MUTE" : L"", 13,
             strip.solo ? accent : carmine, FW_BOLD, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        text(dc, {b.x + 6, b.y + 200, b.w - 12, 26}, levelText(strip.level), 16, ink, FW_BOLD,
             DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
}
void paintTrackDisplay(HDC dc, int display) {
    readTracks(false);
    const auto box = surfaceDisplayBox(display);
    const bool focused = surface.focusedDisplay == display;
    switch (surface.displays[size_t(display)].module) {
        case lab::DisplayModule::Tracks:
            paintTracksPage(dc, box, focused);
            break;
        case lab::DisplayModule::Chain:
            paintChainPage(dc, box, focused);
            break;
        case lab::DisplayModule::ModuleEdit:
            paintModuleEditPage(dc, display, box, focused);
            break;
        case lab::DisplayModule::ModuleChoice:
            paintModuleChoicePage(dc, display, box, focused);
            break;
        case lab::DisplayModule::SynthEdit:
            paintSynthPage(dc, display, box, focused);
            break;
        case lab::DisplayModule::SynthChoice:
            paintSoundChoicePage(dc, display, box, focused);
            break;
        default:
            paintTrackLevelsPage(dc, display, box, focused);
            break;
    }
}
bool clickTrackDisplay(int x, int y, bool right, int display) {
    readTracks();
    const auto module = surface.displays[size_t(display)].module;
    if (module == lab::DisplayModule::Tracks) {
        for (int index = 0; index < lab::Tracks; ++index)
            if (trackTileBox(index).contains(x, y)) {
                if (!shownTracks[size_t(index)].used)
                    instrumentMenu(true);
                else if (right)
                    toggleTrackMuteStrip(index);
                else
                    chooseTrack(index);
                break;
            }
    } else if (module == lab::DisplayModule::Chain) {
        if (chainTileBox(-1).contains(x, y))
            openInstrument();
        else if (chainTileBox(lab::ModuleSlots).contains(x, y))
            showTrackLevels();
        for (int slot = 0; slot < lab::ModuleSlots; ++slot)
            if (chainTileBox(slot).contains(x, y)) {
                const bool again = slot == moduleSlot;
                moduleSlot = slot;
                if (right)
                    toggleModule();
                else if (again || currentModule().type == lab::ModuleType::None)
                    showModuleEdit();
                break;
            }
    } else if (module == lab::DisplayModule::ModuleChoice) {
        const int rows = display == 0 ? int(lab::ModuleType::Count)
                                      : lab::moduleModelCount(lab::ModuleType(choiceType));
        for (int row = 0; row < rows; ++row)
            if (choiceBox(display, row).contains(x, y)) {
                if (display == 1) {
                    choiceModel = row;
                    confirmModuleChoice();
                } else {
                    choiceType = int(moduleOrder[size_t(row)]);
                    choiceModel = 0;
                    if (choiceType == 0)
                        confirmModuleChoice();
                }
                break;
            }
    } else if (module == lab::DisplayModule::SynthEdit) {
        for (int page = 0; display == 0 && page < lab::SynthPages; ++page)
            if (synthTabBox(page).contains(x, y)) {
                showSynth(page);
                break;
            }
    } else if (module == lab::DisplayModule::SynthChoice) {
        const auto& families = soundFamilies();
        const auto& sounds = families[size_t(shownFamily())];
        for (int row = 0; row < int(display ? sounds.size() : families.size()); ++row)
            if (soundBox(display, row).contains(x, y)) {
                surface.focusDisplay(display);
                loadSound(display ? sounds[size_t(row)] : families[size_t(row)].front());
                break;
            }
    } else if (module == lab::DisplayModule::ModuleEdit && display == 0) {
        const auto box = surfaceDisplayBox(0);
        for (int slot = 0; slot < lab::ModuleSlots; ++slot)
            if (Box{box.x + 12 + slot * 89, box.y + 44, 83, 34}.contains(x, y)) {
                moduleSlot = slot;
                showModuleEdit(surface.displays[0].page);
                break;
            }
    } else if (module == lab::DisplayModule::TrackLevels) {
        for (int index = display * 4; index < display * 4 + 4; ++index)
            if (levelStripBox(index).contains(x, y)) {
                if (right)
                    toggleTrackMuteStrip(index);
                else
                    chooseTrack(index);
            }
    }
    return true;
}

// The column of tracks of the PC window ---------------------------------------------
Box trackColumnBox(int index) const {
    return {460, 466 + index * 40, 176, 35};
}
Box trackColumnLoadBox() const {
    return {460, 792, 176, 34};
}
void paintTrackColumn(HDC dc) {
    readTracks(false);
    bool offered = false;
    hardwareButton(dc, {460, 420, 176, 32}, L"PISTES", L"",
                   isTrackModule(surface.displays[size_t(surface.focusedDisplay)].module), true);
    for (int index = 0; index < lab::Tracks; ++index) {
        const auto b = trackColumnBox(index);
        const auto& strip = shownTracks[size_t(index)];
        if (!strip.used) {
            if (!offered) {
                round(dc, b, bg, line);
                text(dc, b, L"+ PISTE", 11, muted, FW_SEMIBOLD, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            }
            offered = true;
            continue;
        }
        const auto color = trackColor(index);
        round(dc, b, index == track ? metalRaised : themeButtons, index == track ? color : line);
        fill(dc, {b.x + 5, b.y + 6, 5, b.h - 12}, strip.mute ? steel : color);
        text(dc, {b.x + 16, b.y + 2, 122, 22}, number(index + 1) + L"  " + wide(strip.name), 12,
             strip.mute ? muted : ink, FW_SEMIBOLD);
        paintBar(dc, {b.x + 16, b.y + 25, 122, 4}, std::sqrt(shownStatusOfTracks[size_t(index)].peak), color);
        const Box mute = trackMuteBox(index);
        round(dc, mute, strip.mute ? carmine : bg, strip.mute ? carmine : line);
        text(dc, mute, L"M", 11, strip.mute ? darkInk : muted, FW_BOLD, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    paintLoad(dc, trackColumnLoadBox());
}
Box trackMuteBox(int index) const {
    const auto b = trackColumnBox(index);
    return {b.x + b.w - 32, b.y + 6, 26, b.h - 12};
}
bool clickTrackColumn(int x, int y, bool right) {
    if (Box{460, 420, 176, 32}.contains(x, y)) {
        showTracks();
        return true;
    }
    readTracks();
    for (int index = 0; index < lab::Tracks; ++index) {
        if (!trackColumnBox(index).contains(x, y))
            continue;
        if (!shownTracks[size_t(index)].used)
            instrumentMenu(true);
        else if (right || trackMuteBox(index).contains(x, y))
            toggleTrackMuteStrip(index);
        else
            chooseTrack(index);
        return true;
    }
    return false;
}
// The ANKS mark, as on MODULAR and MORPHOR.
void paintLogo(HDC dc, int x, int y, int height) {
    const auto draw = [&](std::initializer_list<std::pair<int, int>> shape) {
        std::vector<POINT> points;
        for (const auto& [px, py] : shape)
            points.push_back({LONG(x + (px - 12) * height / 32), LONG(y + (py - 6) * height / 32)});
        HBRUSH brush = CreateSolidBrush(logoRed);
        HPEN pen = CreatePen(PS_SOLID, 1, logoRed);
        const auto oldBrush = SelectObject(dc, brush), oldPen = SelectObject(dc, pen);
        Polygon(dc, points.data(), int(points.size()));
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);
    };
    draw({{12, 38}, {26, 6}, {36, 6}, {23, 38}});
    draw({{32, 38}, {44, 12}, {58, 38}, {49, 38}, {44, 27}, {40, 38}});
}

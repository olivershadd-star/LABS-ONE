// SPDX-License-Identifier: AGPL-3.0-or-later
// La façade dans le programme : dessin, projets, dossiers, et sur Windows une Maschine à la souris.
// Fichier inclus dans la classe App de windows.cpp (fonctions membres uniquement).

// The new face of LABS ONE. The classic pages of 0.11 stay for the VST3 and their tests.
bool facade = true;
static COLORREF rgb(uint32_t colour) {
    return RGB(colour >> 16 & 255, colour >> 8 & 255, colour & 255);
}
// Draws on a device context, at a place and a scale.
class FacadeCanvas final : public lab::Canvas {
public:
    FacadeCanvas(App& owner, HDC context, double left, double top, double size)
        : app(owner), dc(context), x0(left), y0(top), scale(size) {}
    void fill(double x, double y, double w, double h, uint32_t colour) override {
        const int left = place(x0, x), top = place(y0, y);
        const Box box{left, top, std::max(1, place(x0, x + w) - left), std::max(1, place(y0, y + h) - top)};
        app.fill(dc, box, rgb(colour));
    }
    void lines(const std::vector<std::pair<double, double>>& points, uint32_t colour, double width) override {
        std::vector<POINT> shape;
        for (const auto& [x, y] : points)
            shape.push_back({place(x0, x), place(y0, y)});
        if (shape.size() < 2)
            return;
        HPEN pen = CreatePen(PS_SOLID, std::max(1, int(std::lround(width * scale))), rgb(colour));
        const auto old = SelectObject(dc, pen);
        Polyline(dc, shape.data(), int(shape.size()));
        SelectObject(dc, old);
        DeleteObject(pen);
    }
    void text(double x, double y, double w, double h, const std::string& words, double size, uint32_t colour, bool bold,
              Align align) override {
        const int left = place(x0, x), top = place(y0, y);
        app.text(dc, {left, top, place(x0, x + w) - left, place(y0, y + h) - top}, wide(words),
                 std::max(1, int(std::lround(size * scale * 1.12))), rgb(colour), bold ? FW_SEMIBOLD : FW_NORMAL,
                 UINT(align == Left ? DT_LEFT : align == Right ? DT_RIGHT : DT_CENTER) | DT_VCENTER | DT_SINGLELINE);
    }

private:
    int place(double origin, double value) const { return int(std::lround(origin + value * scale)); }
    App& app;
    HDC dc;
    double x0, y0, scale;
};
class FacadeOwner final : public lab::FacadeHost {
public:
    explicit FacadeOwner(App& owner) : app(owner) {}
#ifndef _WIN32
    ~FacadeOwner() override { compat::stopCapture(); }
#endif
    void changed() override { app.markProjectDirty(); }
    void trackChosen(int track) override {
        app.track = track;
        app.selected = 0;
        app.paintSnapshotDirty = true;
        app.readTracks();
    }
    bool fileJob(FileJob job, const std::string& path) override {
        switch (job) {
        case NewProject:
            app.newProject();
            if (!app.projectDirty)
                app.face->reset();
            return true;
        case OpenProject: {
            if (path.empty())
                app.openProject();
            else {
                if (!app.confirmDiscard())
                    return false;
                std::vector<std::string> warnings;
                std::string error;
                app.face->say("Ouverture du projet...", 60.);
                showNow();
                if (!app.openProjectPath(std::filesystem::u8path(path), warnings, error)) {
                    app.face->say(error, 6.);
                    return false;
                }
                if (!warnings.empty())
                    app.face->say(warnings.front(), 6.);
            }
            app.face->reset();
            app.face->say(utf8(app.status), 4.);
            return true;
        }
        case SaveProject: {
            const bool done = app.saveProject(false);
            app.face->say(utf8(app.status), 3.);
            return done;
        }
        case SaveProjectAs: {
            const bool done = app.saveProject(true);
            app.face->say(utf8(app.status), 3.);
            return done;
        }
        case SaveKit: {
            app.status.clear();
            app.saveCurrentKit();
            if (!app.status.empty())
                app.face->say(utf8(app.status), 4.);
            return true;
        }
        case ExportSong: exportSound(true); return true;
        case ExportScene: exportSound(false); return true;
        case ExportTracks: exportTracks(); return true;
        case LeaveProgram:
            if (app.confirmDiscard())
                DestroyWindow(app.window);
            return true;
        case PowerOff:
            if (!app.onDevice)
                app.face->say("Seulement sur la Maschine+.");
            else if (app.confirmDiscard() && confirm("Éteindre la machine ?"))
                app.powerOff();
            return true;
        }
        return false;
    }
    std::vector<lab::HostPlace> projects() override {
        std::vector<std::pair<std::filesystem::file_time_type, lab::HostPlace>> found;
        std::vector<std::filesystem::path> folders{app.base, app.base / L"projets"};
        if (!app.currentProject.empty())
            folders.push_back(app.currentProject.parent_path());
        for (const auto& place : media())
            folders.push_back(std::filesystem::u8path(place.path));
        std::vector<std::string> seen;
        for (const auto& folder : folders) {
            std::error_code problem;
            for (std::filesystem::directory_iterator it(folder, problem), end; !problem && it != end; it.increment(problem)) {
                const auto extension = it->path().extension().u8string();
                const auto path = it->path().u8string();
                if ((extension != ".labsone" && extension != ".kicklab" && extension != ".kickPrj") ||
                    std::find(seen.begin(), seen.end(), path) != seen.end())
                    continue;
                seen.push_back(path);
                std::error_code ignored;
                found.push_back({it->last_write_time(ignored), {it->path().stem().u8string(), path}});
            }
        }
        std::sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
        std::vector<lab::HostPlace> result;
        for (auto& item : found)
            result.push_back(std::move(item.second));
        return result;
    }
    // USB keys and SD cards. A folder "LABS ONE" on them comes first.
    static std::vector<lab::HostPlace> media() {
        std::vector<lab::HostPlace> found;
        const auto add = [&](const std::filesystem::path& root, const std::string& name) {
            std::error_code problem;
            const auto own = root / "LABS ONE";
            if (std::filesystem::is_directory(own, problem))
                found.push_back({name + " · LABS ONE", own.u8string()});
            found.push_back({name, root.u8string()});
        };
#ifdef _WIN32
        const DWORD drives = GetLogicalDrives();
        for (int letter = 0; letter < 26; ++letter) {
            const std::wstring root{wchar_t(L'A' + letter), L':', L'\\'};
            if (drives >> letter & 1 && GetDriveTypeW(root.c_str()) == DRIVE_REMOVABLE)
                add(root, "Clé " + std::string(1, char('A' + letter)));
        }
#else
        std::error_code problem;
        const char* const wanted = std::getenv("LABS_MEDIA");
        const std::filesystem::path root = wanted ? wanted : "/run/media";
        std::vector<std::filesystem::path> folders;
        for (std::filesystem::directory_iterator it(root, problem), end; !problem && it != end; it.increment(problem)) {
            std::error_code one;
            if (it->is_directory(one))
                folders.push_back(it->path());
        }
        std::sort(folders.begin(), folders.end());
        for (const auto& folder : folders) {
            const auto name = folder.filename().u8string();
            add(folder, name.rfind("mmcblk", 0) == 0 ? "Carte SD" : "Clé USB " + name);
        }
#endif
        return found;
    }
    std::vector<lab::HostPlace> places() override {
        auto all = media();
        all.push_back({"Bibliothèque", app.library.u8string()});
        all.push_back({"Enregistrements", takeFolder()});
        all.push_back({"Bounces", bounceFolder()});
        all.push_back({"Kits", app.kitLibrary.u8string()});
        all.push_back({"Kit de départ", (app.base / L"demo-kit").u8string()});
        return all;
    }
    std::string sampleFolder() override { return app.library.u8string(); }
    std::string bounceFolder() const { return folderOf(app.library / L"Bounces"); }
    std::string takeFolder() override { return folderOf(app.library / L"Enregistrements"); }
    std::vector<lab::HostPlace> takes() override {
        std::vector<lab::HostPlace> found;
        std::error_code problem;
        for (std::filesystem::directory_iterator it(std::filesystem::u8path(takeFolder()), problem), end; !problem && it != end; it.increment(problem)) {
            // The takes are named by their date; what the editor writes is not one of them.
            const auto name = it->path().stem().u8string();
            if (it->path().extension() == ".wav" && name.size() >= 13 && name[6] == 'T' && name.find_first_not_of("0123456789-", 13) == std::string::npos)
                found.push_back({name, it->path().u8string()});
        }
        std::sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.name < b.name; });
        return found;
    }
    bool removeTake(const std::string& path) override {
        std::error_code problem;
        return std::filesystem::remove(std::filesystem::u8path(path), problem);
    }
    void showNow() override {
#ifdef _WIN32
        InvalidateRect(app.window, nullptr, FALSE);
        UpdateWindow(app.window);
#else
        if (compat::pages().draw)
            compat::pages().draw();
#endif
    }
    std::string leaveName() override { return app.returnsToMaschine() ? "Revenir à Maschine" : "Quitter LABS ONE"; }
    bool confirm(const std::string& question) override {
        return MessageBoxW(app.window, wide(question).c_str(), L"LABS ONE", MB_YESNO | MB_ICONWARNING) == IDYES;
    }
    bool askName(const std::string& title, std::string& value) override {
        const auto text = app.chooseLibraryName(wide(title).c_str(), wide(value));
        if (text.empty())
            return false;
        value = utf8(text);
        return true;
    }
    std::vector<lab::HostSetting> settings(int tab) override {
        std::vector<lab::HostSetting> lines;
        if (tab == 0) {
            const UINT count = waveOutGetNumDevs();
            std::wstring name = L"Par défaut";
            WAVEOUTCAPSW caps{};
            if (app.audioId != WAVE_MAPPER && waveOutGetDevCapsW(app.audioId, &caps, sizeof caps) == MMSYSERR_NOERROR)
                name = caps.szPname;
            lines.push_back({"Sortie", utf8(name), [this, count](int way) {
                                 const int now = app.audioId == WAVE_MAPPER ? -1 : int(app.audioId);
                                 const int next = std::clamp(now + way, -1, int(count) - 1);
                                 if (next == now)
                                     return;
                                 app.audioId = next < 0 ? WAVE_MAPPER : UINT(next);
                                 app.audio.start(app.audioId);
                             }});
#ifdef _WIN32
            lines.push_back({"Entrée", "Seulement sur la Maschine+", nullptr});
#else
            lines.push_back({"Entrée", compat::captureState(), nullptr});
#endif
            lines.push_back({"État", app.audio.error ? "Indisponible" : app.audio.running ? "En marche" : "Arrêtée", nullptr});
            lines.push_back({"Charge du son", std::to_string(app.audio.renderPermille / 10) + " %", nullptr});
            lines.push_back({"Retards", std::to_string(app.audio.lateBlocks), nullptr});
        } else if (tab == 1) {
            lines.push_back({"Entrée MIDI", app.midiProfileLoaded ? "Profil chargé" : "Aucun profil", nullptr});
            lines.push_back({"Chercher à nouveau", "Tourne", [this](int) {
                                 app.face->say(app.autoConnectMidi() ? "Contrôleur MIDI trouvé." : "Aucun contrôleur MIDI.");
                             }});
        } else {
            lines.push_back({"LABS ONE", utf8(LABS_VERSION), nullptr});
            lines.push_back({"Machines", std::to_string(2 + int(bool(lab::Catalogue::get().find("morphor"))) + int(bool(lab::Catalogue::get().find("swarm")))), nullptr});
            lines.push_back({"Effets", std::to_string(lab::Catalogue::get().effects("KICK").size()), nullptr});
            lines.push_back({"Dossier", app.base.filename().u8string(), nullptr});
        }
        return lines;
    }

private:
    static std::string folderOf(const std::filesystem::path& folder) {
        std::error_code problem;
        std::filesystem::create_directories(folder, problem);
        return folder.u8string();
    }
    // A new name each time: an export never replaces another.
    std::string exportPath(const std::string& name) const {
        const auto folder = std::filesystem::u8path(folderOf(app.base / L"exports"));
        const auto project = app.currentProject.empty() ? std::string("LABS ONE") : app.currentProject.stem().u8string();
        std::error_code problem;
        auto path = folder / std::filesystem::u8path(project + " - " + name + ".wav");
        for (int number = 2; std::filesystem::exists(path, problem); ++number)
            path = folder / std::filesystem::u8path(project + " - " + name + " " + std::to_string(number) + ".wav");
        return path.u8string();
    }
    void exportSound(bool song) {
        std::string error;
        const auto path = exportPath(song ? "Chanson" : "Scène " + std::to_string(app.rack.song().scene + 1));
        app.face->say("Export en cours...", 600.);
        showNow();
        app.audio.stop();
        const bool done = app.rack.exportAudio(path, song, error);
        app.audio.start(app.audioId);
        app.face->say(done ? "Dans « exports » : " + std::filesystem::u8path(path).filename().u8string() : error, 5.);
    }
    void exportTracks() {
        const bool song = app.rack.song().songMode && !app.rack.song().sections.empty();
        const auto tracks = app.rack.settings();
        app.face->say("Export des pistes en cours...", 600.);
        showNow();
        app.audio.stop();
        int count = 0;
        std::string error;
        for (int track = 0; track < lab::Tracks; ++track) {
            if (!tracks[size_t(track)].used || tracks[size_t(track)].frozen)
                continue;
            for (int other = 0; other < lab::Tracks; ++other)
                if (tracks[size_t(other)].used)
                    app.rack.setSolo(other, other == track);
            count += app.rack.exportAudio(exportPath("Piste " + std::string(1, char('A' + track))), song, error);
        }
        for (int track = 0; track < lab::Tracks; ++track)
            if (tracks[size_t(track)].used)
                app.rack.setSolo(track, tracks[size_t(track)].solo);
        app.audio.start(app.audioId);
        app.face->say(error.empty() ? std::to_string(count) + " fichiers WAV dans le dossier « exports »." : error, 5.);
    }
    App& app;
};
std::unique_ptr<FacadeOwner> faceOwner;
std::unique_ptr<lab::Facade> face;
void startFacade() {
    // Beside the data, else beside the program.
    auto machines = base / L"cartouches";
    std::error_code problem;
    if (!std::filesystem::exists(machines / L"liste.txt", problem)) {
#ifdef _WIN32
        wchar_t path[32768];
        const DWORD size = GetModuleFileNameW(nullptr, path, 32768);
        machines = std::filesystem::path(std::wstring(path, size)).parent_path() / L"cartouches";
#else
        machines = std::filesystem::read_symlink("/proc/self/exe", problem).parent_path() / "cartouches";
#endif
    }
    lab::Catalogue::get().open(machines.u8string());
    if (smoke || host)
        facade = false;
    faceOwner = std::make_unique<FacadeOwner>(*this);
    face = std::make_unique<lab::Facade>(rack, *faceOwner);
    rack.setFolders(faceOwner->bounceFolder(), faceOwner->takeFolder());
#ifndef _WIN32
    if (facade)
        compat::startCapture([this](const float* sound, int frames) { rack.feedInput(sound, frames); });
#endif
}
bool facadeShown() const { return facade && face && tab == 0; }
// The controllers and the keyboard, before the classic pages see them. True: done.
bool facadeDispatch(const lab::SurfaceEvent& event) {
    using A = lab::SurfaceAction;
    using T = lab::MidiCommandTarget;
    if (!facadeShown())
        return false;
    const auto press = [&](T target) {
        face->button(target, true);
        face->button(target, false);
    };
    switch (event.action) {
    case A::PadPress:
        face->alreadySounds = padAlreadySounds;
        face->pad(event.index, event.pressed ? (event.value > 0 ? event.value : 110) : 0);
        face->alreadySounds = false;
        return true;
    case A::QLinkTurn: face->knob(std::clamp(event.display, 0, 1) * 4 + event.index % 4, event.value * .01); return true;
    case A::CenterTurn: face->encoder(event.value); return true;
    case A::CenterPush: press(T::Enter); return true;
    case A::CenterUp: press(T::Up); return true;
    case A::CenterDown: press(T::Down); return true;
    case A::CenterLeft: press(T::Left); return true;
    case A::CenterRight: press(T::Right); return true;
    case A::PagePrevious: press(T::ScreenA); return true;
    case A::PageNext: press(T::ScreenB); return true;
    case A::PlayPause: press(T::PlayPause); return true;
    case A::Stop: press(T::Stop); return true;
    case A::Back: press(T::Plugin); return true;
    case A::Shift: face->button(T::Shift, event.pressed); return true;
    default: return true; // the classic pages are not there
    }
}
bool facadeCommand(int target, bool pressed) {
    using T = lab::MidiCommandTarget;
    if (!facade || !face)
        return false;
    if (tab == 1) { // the sample editor: these buttons go back
        for (const auto back : {T::Plugin, T::Sampling, T::Browser, T::Mixer, T::PadMode, T::Keyboard, T::Step, T::Back, T::Channel, T::Ideas})
            if (target == int(back) && pressed) {
                tab = 0;
                paintSnapshotDirty = true;
                face->reset();
                if (back != T::Sampling)
                    face->button(back, true), face->button(back, false);
                return true;
            }
        return false;
    }
    face->button(T(target), pressed);
    return true;
}

// Windows: the machine drawn, for the mouse ------------------------------------------------------------
struct FacadeSpot {
    Box box;
    enum Kind {
        Button,
        Pad,
        Knob,
        Wheel,
        Strip
    } kind;
    int index;
    std::string name, second;
};
std::vector<FacadeSpot> facadeSpots;
int facadeHeld = -1, facadeDragY = 0;
std::vector<int> facadeKept; // buttons held with the right button of the mouse
bool facadeRight = false;
static constexpr double FacadeScale = 1.25;
static constexpr int FacadeLeft = 190, FacadeTop = 44;
void layFacade() {
    if (!facadeSpots.empty())
        return;
    using T = lab::MidiCommandTarget;
    const auto button = [&](int x, int y, int w, int h, T target, const char* name, const char* second = "") {
        facadeSpots.push_back({{x, y, w, h}, FacadeSpot::Button, int(target), name, second});
    };
    const int screenWidth = int(480 * FacadeScale), screenHeight = int(272 * FacadeScale), gap = 20;
    // Left column.
    const std::array<std::array<std::pair<T, std::array<const char*, 2>>, 2>, 6> left = {
        {{{{T::Channel, {"CHANNEL", ""}}, {T::Plugin, {"PLUG-IN", ""}}}},
         {{{T::Ideas, {"IDEAS", ""}}, {T::Mixer, {"MIXER", ""}}}},
         {{{T::Browser, {"BROWSER", "machine"}}, {T::Sampling, {"SAMPLING", ""}}}},
         {{{T::ScreenA, {"‹ PAGE", ""}}, {T::ScreenB, {"PAGE ›", ""}}}},
         {{{T::FileSave, {"FILE", "enregistrer"}}, {T::Settings, {"SETTINGS", ""}}}},
         {{{T::Auto, {"AUTO", ""}}, {T::Macro, {"MACRO", ""}}}}}};
    for (int row = 0; row < 6; ++row)
        for (int column = 0; column < 2; ++column) {
            const auto& [target, names] = left[size_t(row)][size_t(column)];
            button(18 + column * 82, FacadeTop + 26 + row * 56, 78, 50, target, names[0], names[1]);
        }
    // Above the screens the eight buttons, under them the eight knobs.
    for (int screen = 0; screen < 2; ++screen)
        for (int index = 0; index < 4; ++index) {
            const int x = FacadeLeft + screen * (screenWidth + gap) + index * 150;
            button(x + 25, FacadeTop - 26, 100, 20, T(int(T::Soft1) + screen * 4 + index), "");
            facadeSpots.push_back({{x + 41, FacadeTop + screenHeight + 8, 68, 68}, FacadeSpot::Knob, screen * 4 + index, "", ""});
        }
    const int low = FacadeTop + screenHeight + 92;
    // The encoder and its neighbours.
    facadeSpots.push_back({{62, low + 40, 78, 78}, FacadeSpot::Wheel, 0, "", ""});
    button(80, low + 6, 42, 28, T::Up, "HAUT");
    button(80, low + 124, 42, 28, T::Down, "BAS");
    button(14, low + 65, 42, 28, T::Left, "‹");
    button(146, low + 65, 42, 28, T::Right, "›");
    const std::array<std::pair<T, const char*>, 8> roles = {{{T::Volume, "VOLUME"},
                                                            {T::Swing, "SWING"},
                                                            {T::NoteRepeat, "NOTE REPEAT"},
                                                            {T::Tempo, "TEMPO"},
                                                            {T::Pitch, "PITCH"},
                                                            {T::Mod, "MOD"},
                                                            {T::Perform, "PERFORM"},
                                                            {T::Notes, "NOTES"}}};
    for (int index = 0; index < 8; ++index)
        button(204 + index % 2 * 108, low + 6 + index / 2 * 38, 102, 32, roles[size_t(index)].first, roles[size_t(index)].second);
    button(204, low + 158, 210, 30, T::Lock, "LOCK", "retenir");
    facadeSpots.push_back({{432, low + 8, 420, 40}, FacadeSpot::Strip, 0, "", ""});
    for (int index = 0; index < 8; ++index)
        button(432 + index % 4 * 106, low + 60 + index / 4 * 62, 100, 56, T(int(T::GroupA) + index), "");
    const std::array<std::pair<T, std::array<const char*, 2>>, 8> transport = {{{T::Restart, {"RESTART", "boucle"}},
                                                                               {T::Erase, {"ERASE", ""}},
                                                                               {T::Tap, {"TAP", "métro"}},
                                                                               {T::Follow, {"FOLLOW", "grille"}},
                                                                               {T::PlayPause, {"PLAY", ""}},
                                                                               {T::Record, {"REC", "décompte"}},
                                                                               {T::Stop, {"STOP", ""}},
                                                                               {T::Shift, {"SHIFT", ""}}}};
    for (int index = 0; index < 8; ++index)
        button(432 + index % 4 * 106, low + 196 + index / 4 * 62, 100, 56, transport[size_t(index)].first, transport[size_t(index)].second[0],
               transport[size_t(index)].second[1]);
    const std::array<std::pair<T, const char*>, 5> modes = {
        {{T::FixedVelocity, "FIXED VEL"}, {T::PadMode, "PAD MODE"}, {T::Keyboard, "KEYBOARD"}, {T::Chords, "CHORDS"}, {T::Step, "STEP"}}};
    for (int index = 0; index < 5; ++index)
        button(1004 + index * 100, low + 6, 94, 32, modes[size_t(index)].first, modes[size_t(index)].second);
    const std::array<std::pair<T, const char*>, 8> side = {{{T::Scene, "SCENE"},
                                                           {T::Pattern, "PATTERN"},
                                                           {T::Events, "EVENTS"},
                                                           {T::Variation, "VARIATION"},
                                                           {T::Duplicate, "DUPLICATE"},
                                                           {T::Select, "SELECT"},
                                                           {T::Solo, "SOLO"},
                                                           {T::Mute, "MUTE"}}};
    for (int index = 0; index < 8; ++index)
        button(890, low + 50 + index * 46, 104, 40, side[size_t(index)].first, side[size_t(index)].second);
    for (int pad = 0; pad < 16; ++pad)
        facadeSpots.push_back({{1004 + pad % 4 * 146, low + 50 + (3 - pad / 4) * 92, 138, 84}, FacadeSpot::Pad, pad, "", ""});
}
void paintFacade(HDC dc) {
    layFacade();
    fill(dc, {0, 0, DesignWidth, DesignHeight}, RGB(24, 24, 26));
    const int width = int(480 * FacadeScale);
    for (int screen = 0; screen < 2; ++screen) {
        FacadeCanvas canvas(*this, dc, FacadeLeft + screen * (width + 20), FacadeTop, FacadeScale);
        face->paint(canvas, screen);
    }
    const auto lampColour = [](lab::Facade::Lamp lamp) {
        const bool on = lamp.state == lab::Facade::Lamp::Bright || (lamp.state == lab::Facade::Lamp::Flash && GetTickCount64() / 250 % 2);
        return on ? rgb(lamp.colour) : lamp.state == lab::Facade::Lamp::Off ? RGB(32, 32, 35) : dimColor(rgb(lamp.colour), .28);
    };
    const auto bright = [](COLORREF c) { return GetRValue(c) * 3 + GetGValue(c) * 6 + GetBValue(c) > 1300; };
    using T = lab::MidiCommandTarget;
    for (const auto& spot : facadeSpots) {
        const auto& b = spot.box;
        switch (spot.kind) {
        case FacadeSpot::Button: {
            auto colour = lampColour(face->lamp(T(spot.index)));
            const bool soft = spot.index >= int(T::Soft1) && spot.index <= int(T::Soft8);
            if (soft)
                colour = face->softLabel(spot.index - int(T::Soft1)).empty() ? RGB(32, 32, 35) : RGB(110, 110, 114);
            round(dc, b, colour, RGB(70, 70, 74));
            auto name = spot.name;
            auto second = spot.second;
            if (spot.index >= int(T::GroupA) && spot.index <= int(T::GroupH)) {
                const int track = spot.index - int(T::GroupA);
                const auto settings = shownTracks[size_t(track)];
                name = std::string(1, char('A' + track));
                second = settings.used ? settings.frozen ? "figée" : settings.name : "";
            }
            const auto text1 = bright(colour) ? RGB(20, 20, 22) : RGB(225, 225, 225);
            text(dc, second.empty() ? b : Box{b.x, b.y + 2, b.w, b.h / 2}, wide(name), b.w < 90 ? 11 : 12, text1, FW_SEMIBOLD, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
            if (!second.empty())
                text(dc, {b.x + 2, b.y + b.h / 2, b.w - 4, b.h / 2 - 2}, wide(second), 10, text1, FW_NORMAL, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            break;
        }
        case FacadeSpot::Pad: {
            const auto colour = lampColour(face->padLamp(spot.index));
            round(dc, b, colour, RGB(80, 80, 84));
            text(dc, {b.x + 6, b.y + 4, b.w - 12, b.h - 8}, wide(face->padText(spot.index)), 13, bright(colour) ? RGB(20, 20, 22) : RGB(225, 225, 225),
                 FW_SEMIBOLD, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
            break;
        }
        case FacadeSpot::Knob:
        case FacadeSpot::Wheel: {
            HBRUSH brush = CreateSolidBrush(RGB(46, 46, 50));
            HPEN pen = CreatePen(PS_SOLID, 2, RGB(96, 96, 101));
            const auto oldBrush = SelectObject(dc, brush), oldPen = SelectObject(dc, pen);
            Ellipse(dc, b.x, b.y, b.x + b.w, b.y + b.h);
            SelectObject(dc, oldBrush);
            SelectObject(dc, oldPen);
            DeleteObject(brush);
            DeleteObject(pen);
            fill(dc, {b.x + b.w / 2 - 2, b.y + 6, 4, 16}, RGB(225, 225, 225));
            break;
        }
        case FacadeSpot::Strip:
            for (int part = 0; part < 25; ++part)
                fill(dc, {b.x + part * b.w / 25, b.y, b.w / 25 - 2, b.h}, lampColour(face->stripLamp(part / 24.)));
            break;
        }
    }
    text(dc, {18, 690, 396, 190}, wide(face->help()), 15, RGB(169, 168, 166), FW_NORMAL, DT_LEFT | DT_WORDBREAK);
    paintLogo(dc, 18, 14, 34);
    text(dc, {76, 14, 110, 18}, L"LABS ONE", 15, RGB(240, 240, 240), FW_BOLD);
    text(dc, {76, 32, 110, 16}, LABS_VERSION, 11, RGB(150, 150, 154));
}
bool facadeDown(int x, int y, bool right) {
    layFacade();
    for (size_t at = 0; at < facadeSpots.size(); ++at) {
        const auto& spot = facadeSpots[at];
        if (!spot.box.contains(x, y))
            continue;
        facadeHeld = int(at);
        facadeDragY = y;
        facadeRight = right;
        SetCapture(window);
        using T = lab::MidiCommandTarget;
        switch (spot.kind) {
        case FacadeSpot::Button: face->button(T(spot.index), true); break;
        case FacadeSpot::Pad: face->pad(spot.index, 40 + 87 * (y - spot.box.y) / spot.box.h); break;
        case FacadeSpot::Knob: face->touch(spot.index, true); break;
        case FacadeSpot::Strip: face->strip(double(x - spot.box.x) / spot.box.w); break;
        default: break;
        }
        // The right button of the mouse keeps a button held: SHIFT, ERASE, AUTO...
        if (right && spot.kind == FacadeSpot::Button) {
            facadeKept.push_back(spot.index);
            facadeHeld = -1;
            ReleaseCapture();
        }
        return true;
    }
    return false;
}
void facadeMove(int x, int y) {
    if (facadeHeld < 0)
        return;
    const auto& spot = facadeSpots[size_t(facadeHeld)];
    if (spot.kind == FacadeSpot::Knob && y != facadeDragY) {
        face->knob(spot.index, (facadeDragY - y) / 200.);
        facadeDragY = y;
    } else if (spot.kind == FacadeSpot::Wheel && std::abs(y - facadeDragY) >= 12) {
        face->encoder((facadeDragY - y) / 12);
        facadeDragY = y;
    } else if (spot.kind == FacadeSpot::Strip)
        face->strip(std::clamp(double(x - spot.box.x) / spot.box.w, 0., 1.));
}
void facadeUp() {
    if (facadeHeld < 0)
        return;
    const auto spot = facadeSpots[size_t(std::exchange(facadeHeld, -1))];
    using T = lab::MidiCommandTarget;
    switch (spot.kind) {
    case FacadeSpot::Button: face->button(T(spot.index), false); break;
    case FacadeSpot::Pad: face->pad(spot.index, 0); break;
    case FacadeSpot::Knob: face->touch(spot.index, false); break;
    case FacadeSpot::Strip: face->strip(-1.); break;
    default: break;
    }
    for (const int kept : std::exchange(facadeKept, {}))
        face->button(T(kept), false);
    ReleaseCapture();
}
bool facadeWheel(int x, int y, int steps) {
    layFacade();
    for (const auto& spot : facadeSpots)
        if (spot.box.contains(x, y) && spot.kind == FacadeSpot::Knob) {
            face->knob(spot.index, steps * .02);
            return true;
        }
    face->encoder(-steps);
    return true;
}

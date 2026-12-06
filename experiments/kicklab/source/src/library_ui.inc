// SPDX-License-Identifier: AGPL-3.0-or-later
struct LibraryImportResult {
    std::filesystem::path last;
    std::wstring error;
    int display=0,copied=0,failed=0;
};
std::atomic<bool> cancelLibraryImport{false};
std::future<LibraryImportResult> libraryImport;

std::filesystem::path librarySettings;
bool libraryUnavailable=false;

std::filesystem::path readFolderPreference(const std::filesystem::path& preference)const{
    std::ifstream file(preference);
    std::string path;
    if(!(file>>std::quoted(path))||path.empty())return {};
    try{
        const auto candidate=std::filesystem::u8path(path);
        return candidate.is_absolute()?candidate:std::filesystem::path{};
    }catch(const std::filesystem::filesystem_error&){return {};}
}

std::filesystem::path readLibraryPreference()const{return readFolderPreference(librarySettings);}

void loadLibraryPreference(){
    const auto preferred=readLibraryPreference();
    if(preferred.empty())return;
    std::error_code error;
    std::filesystem::directory_iterator scan(preferred,error);
    if(error)libraryUnavailable=true;
    else library=preferred;
}

bool saveFolderPreference(const std::filesystem::path& preference,const std::filesystem::path& folder){
    std::error_code error;
    std::filesystem::create_directories(preference.parent_path(),error);
    if(error)return false;
    auto temporary=preference;
    temporary+=L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
    std::ofstream file(temporary,std::ios::trunc);
    file<<std::quoted(folder.u8string())<<'\n';
    file.close();
    if(file&&MoveFileExW(temporary.c_str(),preference.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        return true;
    std::filesystem::remove(temporary,error);
    return false;
}

bool changeSampleLibrary(const std::filesystem::path& folder){
    if(libraryImport.valid()){status=L"Attends la fin de l’import pour changer de bibliothèque.";return false;}
    if(folder.empty()||!folder.is_absolute())return false;
    std::error_code error;
    std::filesystem::directory_iterator scan(folder,error);
    if(error){status=L"Impossible d’accéder à ce dossier de bibliothèque.";return false;}
    const bool saved=saveFolderPreference(librarySettings,folder==base/L"samples"?std::filesystem::path{}:folder);
    library=folder;
    libraryUnavailable=false;
    engine.stopPreview();
    for(auto& browser:browsers){
        browser.external=false;
        browser.directory=browser.libraryDirectory=library;
        browser.entries.clear();
        browser.selected=browser.scroll=0;
    }
    refreshLibraryViews(surface.focusedDisplay);
    status=L"Bibliothèque · "+library.wstring();
    if(!saved)status+=L" · Choix utilisable maintenant, sauvegarde impossible.";
    return true;
}

void rescanSampleLibrary(int display){
    if(libraryUnavailable&&!libraryImport.valid()){
        const auto preferred=readLibraryPreference();
        std::error_code error;
        if(!preferred.empty()&&std::filesystem::is_directory(preferred,error))
            if(changeSampleLibrary(preferred))return;
    }
    engine.stopPreview();
    refreshLibraryViews(display);
    const auto& browser=browsers[display];
    std::error_code error;
    std::filesystem::directory_iterator scan(browser.directory,error);
    status=error?L"Dossier de samples inaccessible.":L"Bibliothèque rescannée · "+number(int(browser.entries.size()))+L" élément(s) dans ce dossier.";
}

std::vector<std::filesystem::path> chooseLibraryWaves(){
    std::vector<wchar_t> text(65536,0);
    OPENFILENAMEW dialog{};
    dialog.lStructSize=sizeof(dialog);dialog.hwndOwner=window;dialog.lpstrFile=text.data();
    dialog.nMaxFile=DWORD(text.size());dialog.lpstrFilter=L"Audio WAV (*.wav)\0*.wav\0\0";
    dialog.lpstrTitle=L"Importer des WAV dans la bibliothèque";
    dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_PATHMUSTEXIST|OFN_FILEMUSTEXIST|OFN_ALLOWMULTISELECT;
    if(!GetOpenFileNameW(&dialog))return {};
    const std::filesystem::path first(text.data());
    const wchar_t* name=text.data()+std::wcslen(text.data())+1;
    if(!*name)return {first};
    std::vector<std::filesystem::path> paths;
    for(;*name;name+=std::wcslen(name)+1)paths.push_back(first/name);
    return paths;
}

static int CALLBACK libraryFolderInit(HWND hwnd,UINT message,LPARAM,LPARAM data){
    if(message==BFFM_INITIALIZED&&data)SendMessageW(hwnd,BFFM_SETSELECTIONW,TRUE,data);
    return 0;
}
std::filesystem::path chooseLibraryFolder(const wchar_t* label,const std::filesystem::path& initial){
    const bool apartment=SUCCEEDED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED));
    BROWSEINFOW dialog{};
    dialog.hwndOwner=window;dialog.lpszTitle=label;dialog.ulFlags=BIF_RETURNONLYFSDIRS;
    if(apartment)dialog.ulFlags|=BIF_NEWDIALOGSTYLE|BIF_EDITBOX;
    dialog.lpfn=libraryFolderInit;dialog.lParam=reinterpret_cast<LPARAM>(initial.c_str());
    auto* choice=SHBrowseForFolderW(&dialog);
    wchar_t path[MAX_PATH]{};
    const bool found=choice&&SHGetPathFromIDListW(choice,path)!=FALSE;
    CoTaskMemFree(choice);
    if(apartment)CoUninitialize();
    return found?std::filesystem::path(path):std::filesystem::path{};
}

struct NameDialogInput {
    std::wstring name;
    bool fileName;
};
static INT_PTR CALLBACK libraryNameDialog(HWND hwnd,UINT message,WPARAM key,LPARAM data){
    if(message==WM_INITDIALOG){
        SetWindowLongPtrW(hwnd,DWLP_USER,data);
        const auto& input=*reinterpret_cast<NameDialogInput*>(data);
        SetDlgItemTextW(hwnd,100,input.name.c_str());
        SendDlgItemMessageW(hwnd,100,EM_LIMITTEXT,240,0);
        SendDlgItemMessageW(hwnd,100,EM_SETSEL,0,-1);
        SetFocus(GetDlgItem(hwnd,100));
        return FALSE;
    }
    if(message!=WM_COMMAND)return FALSE;
    if(LOWORD(key)==IDCANCEL){EndDialog(hwnd,IDCANCEL);return TRUE;}
    if(LOWORD(key)!=IDOK)return FALSE;
    wchar_t value[241]{};
    GetDlgItemTextW(hwnd,100,value,int(std::size(value)));
    auto& input=*reinterpret_cast<NameDialogInput*>(GetWindowLongPtrW(hwnd,DWLP_USER));
    if(input.fileName?!lab::validLibraryName(std::filesystem::path(value)):
       std::wstring(value).find_first_not_of(L" \t")==std::wstring::npos){
        MessageBoxW(hwnd,input.fileName?L"Saisis un nom de fichier ou de dossier valide.":L"Saisis un nom.",L"LABS ONE",MB_OK|MB_ICONINFORMATION);
        return TRUE;
    }
    input.name=value;
    EndDialog(hwnd,IDOK);
    return TRUE;
}
std::wstring chooseLibraryName(const wchar_t* title,std::wstring name={},bool fileName=true){
    std::vector<WORD> data;
    const auto putDword=[&](DWORD value){data.push_back(WORD(value));data.push_back(WORD(value>>16));};
    const auto putText=[&](const wchar_t* value){while(*value)data.push_back(WORD(*value++));data.push_back(0);};
    putDword(WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER|DS_SETFONT);
    putDword(0);
    data.insert(data.end(),{3,0,0,224,55,0,0});
    putText(title);data.push_back(9);putText(L"Segoe UI");
    const auto control=[&](DWORD style,WORD x,WORD y,WORD w,WORD h,WORD id,WORD cls,const wchar_t* label){
        if(data.size()%2)data.push_back(0);
        putDword(WS_CHILD|WS_VISIBLE|WS_TABSTOP|style);putDword(0);
        data.insert(data.end(),{x,y,w,h,id,0xffff,cls});
        putText(label);data.push_back(0);
    };
    control(WS_BORDER|ES_AUTOHSCROLL,8,7,208,15,100,0x81,L"");
    control(BS_DEFPUSHBUTTON,107,32,52,15,IDOK,0x80,L"OK");
    control(BS_PUSHBUTTON,164,32,52,15,IDCANCEL,0x80,L"Annuler");
    NameDialogInput input{std::move(name),fileName};
    return DialogBoxIndirectParamW(GetModuleHandleW(nullptr),reinterpret_cast<const DLGTEMPLATE*>(data.data()),
           window,libraryNameDialog,reinterpret_cast<LPARAM>(&input))==IDOK?input.name:std::wstring{};
}

void refreshLibraryViews(int display,const std::filesystem::path& highlight={}){
    for(int screen=0;screen<lab::SurfaceDisplays;++screen)
        if(surface.displays[screen].module==lab::DisplayModule::Browser)
            refreshSurfaceBrowser(screen,false,screen==display?highlight:std::filesystem::path{});
    paintSnapshotDirty=true;
    InvalidateRect(window,nullptr,FALSE);
}
void libraryMoved(int display,const std::filesystem::path& from,const std::filesystem::path& to,bool directory,bool highlight){
    if(engine.relocateSampleReferences(from.u8string(),to.u8string(),directory))markProjectDirty();
    if(directory)for(auto& browser:browsers){
        const auto mapped=lab::pathAfterLibraryMove(browser.directory,from,to,true);
        if(!mapped.empty())browser.directory=mapped;
    }
    refreshLibraryViews(display,highlight?to:std::filesystem::path{});
}
void savePadToLibrary(int display=-1){
    display=display<0?surface.focusedDisplay:display;
    if(libraryImport.valid()){status=L"Un import de bibliothèque est en cours.";return;}
    const auto state=engine.snapshot();
    if(state.paths[selected].empty()){status=L"Charge d’abord un WAV dans le pad sélectionné.";return;}
    try{
        const lab::SampleLibrary files(library);
        auto folder=browsers[display].directory;
        if(folder.empty()||!std::filesystem::is_directory(folder))folder=library;
        const auto source=std::filesystem::u8path(state.paths[selected]);
        const auto destination=files.copyWave(source,folder);
        if(engine.relocateSampleReferences(source.u8string(),destination.u8string(),false,selected))markProjectDirty();
        refreshLibraryViews(display,destination);
        status=L"WAV du pad dans la bibliothèque · "+destination.filename().wstring();
    }catch(const std::exception& e){status=L"Copie impossible · "+wide(e.what());}
}
void startLibraryImport(int display,bool sort,bool folder){
    if(libraryImport.valid())return;
    const auto target=browsers[display].directory;
    const auto directory=folder?chooseLibraryFolder(L"Choisis le pack ou la bibliothèque à importer",target):std::filesystem::path{};
    const auto waves=folder?std::vector<std::filesystem::path>{}:chooseLibraryWaves();
    if(directory.empty()&&waves.empty())return;
    cancelLibraryImport=false;
    libraryImport=std::async(std::launch::async,[this,root=library,target,display,sort,directory,waves]{
        LibraryImportResult result;
        result.display=display;
        const lab::SampleLibrary files(root);
        try{
            if(!directory.empty())
                result.last=files.importFolder(directory,target,result.copied,result.failed,&cancelLibraryImport);
            else for(const auto& source:waves){
                if(cancelLibraryImport)break;
                try{
                    const auto destination=sort?files.sortFolder(source,root):target;
                    result.last=files.copyWave(source,destination);
                    ++result.copied;
                }catch(const std::exception& e){++result.failed;if(result.error.empty())result.error=wide(e.what());}
            }
        }catch(const std::exception& e){++result.failed;result.error=wide(e.what());}
        return result;
    });
    status=L"Copie des WAV dans la bibliothèque en cours…";
}
void pollLibraryImport(){
    if(!libraryImport.valid()||libraryImport.wait_for(std::chrono::seconds(0))!=std::future_status::ready)return;
    const auto result=libraryImport.get();
    refreshLibraryViews(result.display,result.last);
    status=number(result.copied)+L" WAV dans la bibliothèque";
    if(result.failed)status+=L" · "+number(result.failed)+L" erreur(s)";
    if(!result.error.empty())status+=L" · "+result.error;
}

void setBrowserSource(int display,bool external,const std::filesystem::path& directory){
    auto& browser=browsers[display];
    (browser.external?browser.externalDirectory:browser.libraryDirectory)=browser.directory;
    browser.external=external;
    browser.directory=directory;
    browser.entries.clear();
    browser.scroll=browser.selected=0;
    engine.stopPreview();
    refreshSurfaceBrowser(display,false);
    status=L"Browser · "+surfaceBrowserPath(browser);
}

void chooseBrowserSource(int display,Box anchor){
    auto& browser=browsers[display];
    HMENU menu=CreatePopupMenu();
    if(!menu)return;
    AppendMenuW(menu,MF_STRING|(browser.external?0:MF_CHECKED),1,L"Bibliothèque active");
    AppendMenuW(menu,MF_STRING|(libraryImport.valid()?MF_GRAYED:0),4,L"Choisir ma bibliothèque…");
    AppendMenuW(menu,MF_STRING,5,L"Rescanner la bibliothèque (F5)");
    AppendMenuW(menu,MF_STRING|(libraryImport.valid()?MF_GRAYED:0),6,L"Revenir au dossier samples de LABS ONE");
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    AppendMenuW(menu,MF_STRING,2,L"Parcourir un dossier temporairement…");
    if(!browser.external)AppendMenuW(menu,MF_STRING,3,L"Gérer la bibliothèque…");
    POINT point{anchor.x*width/DesignWidth,(anchor.y+anchor.h)*height/DesignHeight};
    ClientToScreen(window,&point);
    const int choice=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,point.x,point.y,0,window,nullptr);
    DestroyMenu(menu);
    if(choice==1&&browser.external)setBrowserSource(display,false,browser.libraryDirectory);
    if(choice==2){
        const auto initial=browser.external?browser.directory:browser.externalDirectory;
        const auto folder=chooseLibraryFolder(L"Choisis un dossier de samples sur ce PC",initial);
        if(!folder.empty())setBrowserSource(display,true,folder);
    }
    if(choice==3&&!browser.external)manageLibrary(display,anchor);
    if(choice==4){
        const auto folder=chooseLibraryFolder(L"Choisis ta bibliothèque de samples et de loops",library);
        if(!folder.empty())changeSampleLibrary(folder);
    }
    if(choice==5)rescanSampleLibrary(display);
    if(choice==6){
        const auto folder=base/L"samples";
        std::error_code error;
        std::filesystem::create_directories(folder,error);
        if(error)status=L"Impossible de créer le dossier samples.";
        else changeSampleLibrary(folder);
    }
}

void manageLibrary(int display,Box anchor){
    auto& browser=browsers[display];
    if(browser.external)return;
    const bool selectedEntry=browser.selected>=0&&browser.selected<int(browser.entries.size());
    const auto entry=selectedEntry?browser.entries[browser.selected]:BrowserEntry{};
    const UINT busy=libraryImport.valid()?MF_GRAYED:0;
    const UINT entryFlags=busy|(selectedEntry?0:MF_GRAYED);
    enum { ImportHere=1,ImportSorted,ImportFolder,SavePad,NewFolder,Rename,Move,Trash,Restore,Refresh };
    HMENU menu=CreatePopupMenu();
    if(!menu)return;
    AppendMenuW(menu,MF_STRING|busy,ImportHere,L"Importer des WAV ici…");
    AppendMenuW(menu,MF_STRING|busy,ImportSorted,L"Importer et classer par nom…");
    AppendMenuW(menu,MF_STRING|busy,ImportFolder,L"Importer un dossier et ses sous-dossiers…");
    AppendMenuW(menu,MF_STRING|busy,SavePad,L"Copier le WAV du pad ici");
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    AppendMenuW(menu,MF_STRING|busy,NewFolder,L"Nouveau dossier…");
    AppendMenuW(menu,MF_STRING|entryFlags,Rename,L"Renommer…");
    AppendMenuW(menu,MF_STRING|entryFlags,Move,L"Déplacer vers un dossier de la bibliothèque…");
    AppendMenuW(menu,MF_STRING|entryFlags|(entry.directory?MF_GRAYED:0),Trash,L"Mettre le WAV à la corbeille…");
    AppendMenuW(menu,MF_STRING|busy,Restore,L"Restaurer le dernier WAV retiré");
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    AppendMenuW(menu,MF_STRING,Refresh,L"Rescanner la bibliothèque");
    POINT p{anchor.x*width/DesignWidth,(anchor.y+anchor.h)*height/DesignHeight};
    ClientToScreen(window,&p);
    const int command=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,p.x,p.y,0,window,nullptr);
    DestroyMenu(menu);
    if(!command)return;
    if(command==Refresh){rescanSampleLibrary(display);return;}
    try{
        lab::SampleLibrary files(library);
        if(command==ImportHere||command==ImportSorted||command==ImportFolder)
            startLibraryImport(display,command==ImportSorted,command==ImportFolder);
        else if(command==SavePad)savePadToLibrary(display);
        else if(command==NewFolder){
            const auto name=chooseLibraryName(L"Nouveau dossier");
            if(name.empty())return;
            const auto path=files.createFolder(browser.directory,name);
            refreshLibraryViews(display,path);
            status=L"Dossier créé · "+path.filename().wstring();
        }else if(command==Rename||command==Move){
            auto destination=entry.path;
            if(command==Rename){
                const auto name=chooseLibraryName(L"Renommer",entry.directory?entry.path.filename().wstring():entry.path.stem().wstring());
                if(name.empty())return;
                auto renamed=std::filesystem::path(name);
                if(!entry.directory&&!lab::isLibraryWave(renamed))renamed+=entry.path.extension();
                destination=entry.path.parent_path()/renamed;
            }else{
                const auto folder=chooseLibraryFolder(L"Choisis un dossier sous samples",browser.directory);
                if(folder.empty())return;
                if(!files.contains(folder))throw std::runtime_error("Choisis un dossier sous samples.");
                destination=folder/entry.path.filename();
            }
            if(destination==entry.path)return;
            files.move(entry.path,destination,entry.directory);
            libraryMoved(display,entry.path,destination,entry.directory,true);
            status=L"Bibliothèque · "+destination.filename().wstring();
        }else if(command==Trash){
            const auto question=L"Mettre « "+entry.path.filename().wstring()+L" » à la corbeille de la bibliothèque ?";
            if(MessageBoxW(window,question.c_str(),L"Retirer un WAV",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES)return;
            const auto destination=files.trashWave(entry.path);
            libraryMoved(display,entry.path,destination,false,false);
            status=L"WAV retiré. Gérer permet de le restaurer.";
        }else if(command==Restore){
            const auto restored=files.restoreLastWave();
            if(restored.first.empty()){status=L"La corbeille de la bibliothèque est vide.";return;}
            libraryMoved(display,restored.first,restored.second,false,true);
            status=L"WAV restauré · "+restored.second.filename().wstring();
        }
    }catch(const std::exception& e){status=L"Bibliothèque · "+wide(e.what());}
}

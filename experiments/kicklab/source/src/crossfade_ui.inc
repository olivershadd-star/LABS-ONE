// SPDX-License-Identifier: AGPL-3.0-or-later
bool crossfadeDrag=false,crossfadeLearn=false;
int crossfadeChannel=-1,crossfadeCc=-1;

Box crossfadePanelButton()const{return {244,564,208,37};}
Box crossfadeModeBox(int index)const{return {surfaceX(1)+14+176*index,SurfaceY+43,171,34};}
Box crossfadeBankBox(int side,int bank)const{return {surfaceX(1)+64+59*bank,SurfaceY+90+45*side,55,34};}
Box crossfadeCaptureBox(int side)const{return {surfaceX(1)+14+264*side,SurfaceY+102,256,43};}
Box crossfadeSlider()const{return {surfaceX(1)+29,SurfaceY+211,494,51};}

std::filesystem::path crossfadeMidiPreference()const{
    return librarySettings.parent_path()/(smoke?L"labs-one-smoke-crossfade.txt":L"crossfade-midi.txt");
}

void loadCrossfadeMidi(){
    std::ifstream file(crossfadeMidiPreference());
    int channel=-1,cc=-1;
    if(file>>channel>>cc&&channel>=0&&channel<16&&cc>=0&&cc<128){
        crossfadeChannel=channel;
        crossfadeCc=cc;
    }
}

bool crossfadeMidi(int type,int channel,int cc,int value){
    if(type!=0xb0)return false;
    if(crossfadeLearn){
        crossfadeLearn=false;
        crossfadeChannel=channel;
        crossfadeCc=cc;
        const auto file=crossfadeMidiPreference();
        std::error_code error;
        std::filesystem::create_directories(file.parent_path(),error);
        std::ofstream output(file);
        output<<channel<<' '<<cc<<'\n';
        output.close();
        status=output?L"Crossfader MIDI · CC "+number(cc)+L" · canal "+number(channel+1):
            L"Crossfader MIDI assigné pour cette session.";
        return true;
    }
    if(cc!=crossfadeCc||channel!=crossfadeChannel)return false;
    engine.setCrossfadePosition(value/127.);
    markProjectDirty();
    return true;
}

void showCrossfade(){
    surface.bindDisplay(1,lab::DisplayModule::Crossfade);
    surface.focusDisplay(1);
    status=L"CROSSFADER · blocs ou scènes · clic droit sur le curseur pour apprendre un CC MIDI.";
}

void selectCrossfadeMode(int mode){
    engine.setCrossfadeMode(lab::CrossfadeMode(mode));
    markProjectDirty();
}

void setCrossfadePosition(int x){
    const auto box=crossfadeSlider();
    const double position=std::clamp((x-box.x-10)/double(box.w-20),0.,1.);
    engine.setCrossfadePosition(position);
    markProjectDirty();
}

bool clickCrossfade(int x,int y,bool right){
    for(int mode=0;mode<3;++mode)if(crossfadeModeBox(mode).contains(x,y)){
        selectCrossfadeMode(mode);
        return true;
    }
    if(crossfadeSlider().contains(x,y)){
        if(right){
            crossfadeLearn=!crossfadeLearn;
            status=crossfadeLearn?L"Tourne le potentiomètre MIDI destiné au crossfader.":L"Apprentissage MIDI annulé.";
        }else{
            crossfadeDrag=true;
            SetCapture(window);
            setCrossfadePosition(x);
        }
        return true;
    }
    const auto snapshot=engine.snapshot();
    if(snapshot.crossfade.mode==lab::CrossfadeMode::Scenes){
        for(int side=0;side<2;++side)if(crossfadeCaptureBox(side).contains(x,y)){
            engine.captureMixScene(side);
            markProjectDirty();
            status=L"Scène "+std::wstring(side?L"B":L"A")+L" mémorisée dans le pattern.";
            return true;
        }
    }else if(snapshot.crossfade.mode==lab::CrossfadeMode::Blocks){
        for(int side=0;side<2;++side)for(int bank=0;bank<lab::Groups;++bank)
            if(crossfadeBankBox(side,bank).contains(x,y)){
                if(side==0)selectGroupBlock(bank);
                else{
                    std::string error;
                    if(engine.prepareCrossfadeBlock(bank,error)){
                        markProjectDirty();
                        status=L"Bloc "+std::wstring(1,wchar_t(L'A'+bank))+L" prêt · départ à la prochaine mesure.";
                    }else status=wide(error);
                }
                return true;
            }
    }
    return true;
}

void paintCrossfade(HDC dc,const lab::Snapshot& snapshot){
    using Mode=lab::CrossfadeMode;
    const auto& fade=snapshot.crossfade;
    const auto box=surfaceDisplayBox(1);
    text(dc,{box.x+14,box.y+8,box.w-28,28},L"CROSSFADER",13,accent,FW_SEMIBOLD);
    const std::array<const wchar_t*,3> modes={L"Hors service",L"Blocs A–H",L"Scènes du pattern"};
    for(int index=0;index<3;++index)button(dc,crossfadeModeBox(index),modes[index],int(fade.mode)==index);
    if(fade.mode==Mode::Scenes){
        const auto& scenes=snapshot.sequences[snapshot.sequence].scenes;
        for(int side=0;side<2;++side)
            button(dc,crossfadeCaptureBox(side),side?L"Mémoriser la scène B":L"Mémoriser la scène A",scenes[side].stored);
        text(dc,{box.x+15,box.y+153,box.w-30,30},L"Niveau, panoramique et paramètres des inserts",11,muted);
    }else if(fade.mode==Mode::Blocks){
        const int left=snapshot.sequence<lab::Groups?snapshot.sequence:-1;
        for(int side=0;side<2;++side){
            const auto first=crossfadeBankBox(side,0);
            text(dc,{box.x+8,first.y,55,first.h},side?L"Droite":L"Gauche",9,ink);
            for(int bank=0;bank<lab::Groups;++bank)
                button(dc,crossfadeBankBox(side,bank),std::wstring(1,wchar_t(L'A'+bank)),bank==(side?fade.rightBlock:left));
        }
        const auto message=snapshot.songPlaying?L"Song en cours":fade.rightPlaying?
            L"Droite · mesure "+number(fade.rightBar+1)+L" · pas "+number(fade.rightStep+1):
            fade.rightBlock>=0?L"Droite prête · départ à la prochaine mesure":L"Choisis le bloc de droite";
        text(dc,{box.x+15,box.y+172,box.w-30,27},message,10,muted,FW_SEMIBOLD);
    }
    const auto slider=crossfadeSlider();
    fill(dc,{slider.x+10,slider.y+25,slider.w-20,2},line);
    const int center=slider.x+10+int(std::lround((slider.w-20)*fade.position));
    round(dc,{center-10,slider.y+9,20,33},fade.mode==Mode::Off?muted:accent,line);
    const auto labels=L"Gauche "+number(int(std::lround(100*(1-fade.position))))+
        L" %     ·     Droite "+number(int(std::lround(100*fade.position)))+L" %";
    text(dc,{box.x+14,box.y+265,box.w-28,21},labels,10,ink,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
}

// SPDX-License-Identifier: AGPL-3.0-or-later
int performanceTrack=0;
bool trackMixer=false;

lab::Engine& instrumentEngine(){
    return performanceTrack>0?engine.synthTrack(performanceTrack-1):engine;
}
int instrumentPad()const{return performanceTrack>0?0:selected;}
Box tracksButton()const{return {20,564,208,37};}
Box trackRow(int index)const{return {surfaceX(0)+14,SurfaceY+40+index*49,524,42};}
Box trackBlock(int index)const{return {surfaceX(0)+14+65*index,SurfaceY+244,60,30};}

Box trackLengthButton(int direction)const{return {surfaceX(0)+(direction<0?384:498),SurfaceY+7,34,25};}

void showPerformanceTracks(bool mixer){
    trackMixer=mixer;
    surface.bindDisplay(0,lab::DisplayModule::PerformanceTracks);
    surface.focusDisplay(0);
    if(performanceTrack>0&&!pianoOpen())openPianoRoll();
}

void selectPerformanceTrack(int track){
    performanceTrack=std::clamp(track,0,3);
    pianoSelectedStep=pianoSelectedPitch=-1;
    pianoGrabbed=false;
    if(performanceTrack>0){
        auto& lane=instrumentEngine();
        if(!lane.tonePatch(0)){lane.setTonePatch(0,lab::factoryTonePreset(lab::ToneInstrument::Ms1,0));markProjectDirty();}
        openPianoRoll();
    }else{
        padMode=0;
        showSurfaceHome();
    }
    showPerformanceTracks(trackMixer);
}

void selectPerformanceBlock(int block){
    if(performanceTrack==0){selectGroupBlock(block);return;}
    instrumentEngine().setGroup(block);
    pianoSelectedStep=pianoSelectedPitch=-1;
    pianoGrabbed=false;
    markProjectDirty();
}

void paintPerformanceTracks(HDC dc,const lab::Snapshot& drum){
    const auto box=surfaceDisplayBox(0);
    const auto levels=engine.busLevels();
    const auto& active=performanceTrack>0?*instrumentPaint:drum;
    text(dc,{box.x+14,box.y+5,340,29},trackMixer?L"MIXEUR · 4 VOIES":L"PISTES · 4 VOIES",12,accent,FW_SEMIBOLD);
    if(performanceTrack){
        button(dc,trackLengthButton(-1),L"−");
        button(dc,trackLengthButton(1),L"+");
        text(dc,{box.x+420,box.y+7,76,25},number(active.sequences[active.sequence].bars)+L" mes.",10,ink,
            FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    }
    for(int index=0;index<4;++index){
        const auto row=trackRow(index);
        round(dc,row,index==performanceTrack?metalRaised:rowDark,index==performanceTrack?accent:line);
        text(dc,{row.x+10,row.y,193,row.h},index?number(index+1)+L" · TONE":L"1 · RYTHMIQUE",13,ink,FW_SEMIBOLD);
        const int length=int(200*levels[index]);
        fill(dc,{row.x+218,row.y+19,200,4},line);
        if(length>0)fill(dc,{row.x+218,row.y+19,length,4},gold);
        text(dc,{row.x+439,row.y,73,row.h},number(int(std::lround(100*levels[index])))+L" %",11,ink);
    }
    for(int block=0;block<8;++block)
        button(dc,trackBlock(block),std::wstring(1,wchar_t(L'A'+block))+(active.queuedGroup==block?L" →":L""),active.group==block);
}

bool clickPerformanceTracks(int x,int y){
    if(performanceTrack)for(int delta:{-1,1})if(trackLengthButton(delta).contains(x,y)){
        auto& lane=instrumentEngine();
        const auto snapshot=lane.snapshot();
        lane.setSequenceBars(snapshot.sequences[snapshot.sequence].bars+delta);
        markProjectDirty();
        return true;
    }
    for(int track=0;track<4;++track){
        const auto row=trackRow(track);
        if(!row.contains(x,y))continue;
        if(trackMixer&&x>=row.x+218){
            engine.setBusLevel(track,std::clamp((x-row.x-218)/200.,0.,1.));
            markProjectDirty();
        }else selectPerformanceTrack(track);
        return true;
    }
    for(int block=0;block<8;++block)if(trackBlock(block).contains(x,y)){
        selectPerformanceBlock(block);return true;
    }
    return true;
}

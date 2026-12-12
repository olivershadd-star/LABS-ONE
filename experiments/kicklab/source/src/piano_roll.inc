// SPDX-License-Identifier: AGPL-3.0-or-later

static constexpr int PianoRows=12;
int pianoStep=0,pianoPitch=60,pianoLow=55,pianoSelectedStep=-1,pianoSelectedPitch=-1;
int pianoSelectedSequence=-1,pianoSelectedTrack=-1;
bool pianoDragging=false,pianoGrabbed=false;
int pianoDragStep=0,pianoDragPitch=0;

bool pianoOpen()const{
    return (padMode==1||(performanceTrack&&padMode==2))&&surface.displays[1].module==lab::DisplayModule::PianoRoll;
}

void openPianoRoll(){
    padMode=1;
    sequencerView=false;
    if(!performanceTrack)selectTrack(selected);
    if(!performanceTrack&&!instrumentEngine().tonePatch(selected)){
        instrumentEngine().setTrackProgram(stepTrack,lab::ProgramType::Keygroup);
        instrumentEngine().setMelodicSourcePad(selected);
    }
    instrumentEngine().setPerformanceMode(lab::PerformanceMode::Chromatic);
    surface.bindDisplay(0,performanceTrack?lab::DisplayModule::PerformanceTracks:lab::DisplayModule::Sequencer);
    surface.bindDisplay(1,lab::DisplayModule::PianoRoll);
    surface.focusDisplay(1);
    const auto snapshot=instrumentEngine().snapshot();
    pianoStep=snapshot.viewBar*lab::Steps;
    pianoPitch=performanceTrack?60:std::clamp(padEntryPitch(snapshot,selected),0,127);
    pianoLow=std::clamp(pianoPitch-5,0,128-PianoRows);
    pianoSelectedStep=pianoSelectedPitch=-1;
    pianoGrabbed=false;
    markProjectDirty();
    status=L"Piano roll · clique pour saisir, glisse pour déplacer. Encodeur 4D : navigue, puis appuie pour saisir ou déplacer.";
}

int pianoTrack(const lab::Snapshot& snapshot)const{
    if(performanceTrack)return 0;
    return snapshot.modular[selected]?selected:snapshot.sequences[snapshot.sequence].sourcePad;
}

const lab::StepEvent* pianoEvent(const lab::Snapshot& snapshot,int step,int pitch)const{
    const auto& sequence=snapshot.sequences[snapshot.sequence];
    if(step<0||step>=sequence.bars*lab::Steps)return nullptr;
    if(performanceTrack||!snapshot.modular[selected])return sequence.melodyEvent(step,pitch);
    const auto& event=sequence.drumEvents[selected][step];
    return sequence.drum[selected][step]&&(event.pitch<0?sequence.rootNote:event.pitch)==pitch?&event:nullptr;
}

const lab::StepEvent* selectedPianoEvent(const lab::Snapshot& snapshot)const{
    if(pianoSelectedSequence!=snapshot.sequence||pianoSelectedTrack!=pianoTrack(snapshot))return nullptr;
    return pianoEvent(snapshot,pianoSelectedStep,pianoSelectedPitch);
}

void choosePianoSelection(const lab::Snapshot& snapshot,int step,int pitch){
    pianoSelectedSequence=snapshot.sequence;
    pianoSelectedTrack=pianoTrack(snapshot);
    pianoSelectedStep=step;
    pianoSelectedPitch=pitch;
}

int pianoNoteAt(const lab::Snapshot& snapshot,int step,int pitch)const{
    for(int start=step;start>=0;--start){
        if(const auto* event=pianoEvent(snapshot,start,pitch);event&&start+event->length>step)return start;
    }
    return -1;
}

void setPianoCursor(int step,int pitch,const lab::Snapshot& snapshot){
    pianoStep=std::clamp(step,0,snapshot.sequences[snapshot.sequence].bars*lab::Steps-1);
    pianoPitch=std::clamp(pitch,0,127);
    if(pianoPitch<pianoLow)pianoLow=pianoPitch;
    if(pianoPitch>=pianoLow+PianoRows)pianoLow=pianoPitch-PianoRows+1;
    if(pianoStep/lab::Steps!=snapshot.viewBar){if(performanceTrack)instrumentEngine().setViewBar(pianoStep/lab::Steps);else selectStepBar(pianoStep/lab::Steps);}
}

void movePianoCursor(int time,int pitch){
    const auto snapshot=instrumentEngine().snapshot();
    const int base=std::clamp(pianoStep,snapshot.viewBar*lab::Steps,(snapshot.viewBar+1)*lab::Steps-1);
    setPianoCursor(base+time,pianoPitch+pitch,snapshot);
}

void movePianoNote(int step,int pitch){
    const auto snapshot=instrumentEngine().snapshot();
    if(!selectedPianoEvent(snapshot))return;
    const bool tone=!performanceTrack&&snapshot.modular[selected];
    const int track=pianoTrack(snapshot);
    const bool moved=tone?instrumentEngine().moveToneStep(track,pianoSelectedStep,step,pitch):
        instrumentEngine().moveStepEvent(track,pianoSelectedStep,pitch,step,true,pianoSelectedPitch);
    if(!moved){status=L"Destination occupée.";return;}
    choosePianoSelection(snapshot,step,pitch);
    markProjectDirty();
}

void selectPianoNote(int step,int pitch,bool erase){
    const auto snapshot=instrumentEngine().snapshot();
    const int start=pianoNoteAt(snapshot,step,pitch);
    const bool tone=!performanceTrack&&snapshot.modular[selected];
    const int track=pianoTrack(snapshot);
    if(erase){
        if(start>=0&&instrumentEngine().deleteStepEvent(track,start,!tone,pitch)){
            pianoSelectedStep=pianoSelectedPitch=-1;
            markProjectDirty();
        }
        return;
    }
    if(start>=0){choosePianoSelection(snapshot,start,pitch);return;}
    const auto& sequence=snapshot.sequences[snapshot.sequence];
    if(tone&&sequence.drum[track][step]){
        status=L"Ce pad TONE joue déjà une note à ce pas.";
        return;
    }
    const bool inserted=tone?instrumentEngine().togglePadStep(track,step,pitch):instrumentEngine().insertStepEvent(pitch,step,true);
    if(inserted){
        if(!tone){lab::StepEvent event;event.timed=true;instrumentEngine().setStepEvent(track,step,event,true,pitch);}
        choosePianoSelection(snapshot,step,pitch);
        markProjectDirty();
    }
}

void pressPianoEncoder(){
    const auto snapshot=instrumentEngine().snapshot();
    setPianoCursor(std::clamp(pianoStep,snapshot.viewBar*lab::Steps,(snapshot.viewBar+1)*lab::Steps-1),pianoPitch,snapshot);
    if(pianoGrabbed&&selectedPianoEvent(snapshot)){
        movePianoNote(pianoStep,pianoPitch);
        pianoGrabbed=false;
    }else{
        selectPianoNote(pianoStep,pianoPitch,false);
        pianoGrabbed=pianoNoteAt(instrumentEngine().snapshot(),pianoStep,pianoPitch)>=0;
        if(pianoGrabbed)status=L"Note saisie · déplace le curseur, puis valide avec l’encodeur.";
    }
}

Box pianoGrid()const{return {surfaceX(1)+54,SurfaceY+49,480,PianoRows*16};}
Box pianoKey(int row)const{return {surfaceX(1)+12,pianoGrid().y+row*16,41,16};}

bool clickPianoRoll(int x,int y,bool right){
    const auto grid=pianoGrid();
    if(!grid.contains(x,y)){
        for(int row=0;row<PianoRows;++row)if(pianoKey(row).contains(x,y)){
            pianoPitch=pianoLow+PianoRows-1-row;
            break;
        }
        return true;
    }
    const auto snapshot=instrumentEngine().snapshot();
    const int step=snapshot.viewBar*lab::Steps+(x-grid.x)/30;
    const int pitch=pianoLow+PianoRows-1-(y-grid.y)/16;
    setPianoCursor(step,pitch,snapshot);
    const int origin=pianoNoteAt(snapshot,step,pitch);
    pianoGrabbed=false;
    selectPianoNote(step,pitch,right);
    if(!right&&origin>=0){
        pianoDragging=true;
        pianoDragStep=step;
        pianoDragPitch=pitch;
        SetCapture(window);
    }
    return true;
}

void finishPianoDrag(int x,int y){
    pianoDragging=false;
    const auto grid=pianoGrid();
    if(!grid.contains(x,y))return;
    const auto snapshot=instrumentEngine().snapshot();
    const int step=snapshot.viewBar*lab::Steps+(x-grid.x)/30;
    const int pitch=pianoLow+PianoRows-1-(y-grid.y)/16;
    if(step==pianoDragStep&&pitch==pianoDragPitch)return;
    const int start=std::clamp(pianoSelectedStep+step-pianoDragStep,0,snapshot.sequences[snapshot.sequence].bars*lab::Steps-1);
    movePianoNote(start,pitch);
    setPianoCursor(start,pitch,snapshot);
}

double pianoRatio(const lab::Snapshot& snapshot,int knob)const{
    if(knob==3)return pianoLow/double(128-PianoRows);
    const auto* event=selectedPianoEvent(snapshot);
    if(!event)return 0.;
    const int span=snapshot.sequences[snapshot.sequence].bars*lab::Steps-pianoSelectedStep;
    if(knob==0)return (event->length-1)/double(std::max(1,span-1));
    if(knob==1)return (event->velocity-1)/126.;
    return event->fade/double(event->length);
}

int pianoKnobSteps(const lab::Snapshot& snapshot,int knob)const{
    if(knob==3)return 128-PianoRows;
    if(knob==1)return 126;
    const auto* event=selectedPianoEvent(snapshot);
    if(!event)return 1;
    return knob==2?event->length:std::max(1,snapshot.sequences[snapshot.sequence].bars*lab::Steps-pianoSelectedStep-1);
}

void setPianoRatio(const lab::Snapshot& snapshot,int knob,double ratio){
    ratio=std::clamp(ratio,0.,1.);
    const int value=int(std::lround(ratio*pianoKnobSteps(snapshot,knob)));
    if(knob==3){
        pianoLow=value;
        pianoPitch=std::clamp(pianoPitch,pianoLow,pianoLow+PianoRows-1);
        return;
    }
    const auto* current=selectedPianoEvent(snapshot);
    if(!current)return;
    auto event=*current;
    if(knob==0){
        const int span=snapshot.sequences[snapshot.sequence].bars*lab::Steps-pianoSelectedStep;
        event.length=std::min(span,1+value);
        event.timed=true;
        event.fade=std::min(event.fade,event.length);
    }
    else if(knob==1)event.velocity=1+value;
    else event.fade=value;
    instrumentEngine().setStepEvent(pianoTrack(snapshot),pianoSelectedStep,event,(performanceTrack||!snapshot.modular[selected]),pianoSelectedPitch);
    markProjectDirty();
}

void paintPianoRoll(HDC dc,const lab::Snapshot& snapshot){
    const auto box=surfaceDisplayBox(1);
    const auto grid=pianoGrid();
    const int first=snapshot.viewBar*lab::Steps;
    text(dc,{box.x+14,box.y+8,522,31},(performanceTrack?L"PIANO ROLL · TONE "+number(performanceTrack+1)+L" · "+std::wstring(1,wchar_t(L'A'+snapshot.group)):L"PIANO ROLL · PAD "+padName(pianoTrack(snapshot)))+
        L" · MESURE "+number(snapshot.viewBar+1)+(pianoGrabbed&&selectedPianoEvent(snapshot)?L" · Déplacer":L""),12,accent,FW_SEMIBOLD);
    for(int row=0;row<PianoRows;++row){
        const int pitch=pianoLow+PianoRows-1-row;
        const int chroma=pitch%12;
        const bool black=chroma==1||chroma==3||chroma==6||chroma==8||chroma==10;
        const auto key=pianoKey(row);
        fill(dc,{key.x,key.y,key.w,key.h-1},black?line:ink);
        text(dc,key,noteName(pitch),8,black?ink:bg,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        for(int step=0;step<lab::Steps;++step){
            const Box cell{grid.x+30*step,key.y,29,15};
            const bool play=snapshot.playing&&snapshot.playBar==snapshot.viewBar&&snapshot.step==step;
            fill(dc,cell,play?metalRaised:step/4%2?rowLight:rowDark);
        }
        for(int step=0;step<first+lab::Steps;++step){
            const auto* event=pianoEvent(snapshot,step,pitch);
            if(!event||step+event->length<=first)continue;
            const int start=std::max(step,first),end=std::min(first+lab::Steps,step+event->length);
            const Box note{grid.x+(start-first)*30+1,key.y+1,(end-start)*30-3,13};
            const bool chosen=step==pianoSelectedStep&&pitch==pianoSelectedPitch&&selectedPianoEvent(snapshot);
            round(dc,note,chosen?accent:gold,chosen?ink:bg);
            if(event->fade){
                const int fadeStart=std::max(start,step+event->length-event->fade);
                if(fadeStart<end)fill(dc,{grid.x+(fadeStart-first)*30+2,key.y+10,(end-fadeStart)*30-5,2},bg);
            }
        }
        if(pitch==pianoPitch&&pianoStep>=first&&pianoStep<first+lab::Steps){
            const int x=grid.x+(pianoStep-first)*30;
            fill(dc,{x,key.y,29,1},ink);fill(dc,{x,key.y+14,29,1},ink);
            fill(dc,{x,key.y,1,15},ink);fill(dc,{x+28,key.y,1,15},ink);
        }
    }
    const auto* event=selectedPianoEvent(snapshot);
    const std::array<std::wstring,4> values={
        event?L"Longueur "+number(event->length):L"Longueur",
        event?L"Vélocité "+number(event->velocity):L"Vélocité",
        event?L"Fondu "+number(event->fade):L"Fondu",
        L"Registre "+noteName(pianoLow)
    };
    for(int knob=0;knob<4;++knob)
        text(dc,{box.x+knob*138,grid.y+grid.h+5,138,33},values[knob],10,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
}

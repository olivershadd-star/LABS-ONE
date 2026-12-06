// SPDX-License-Identifier: AGPL-3.0-or-later
int arpPreset=0,arpStep=0;
bool arpHold=false;
lab::MelodyNotes arpLastChord=lab::NoMelodyNotes;
int arpLastPad=-1;
const std::array<const wchar_t*,8> arpPresets={
    L"Montant",L"Descendant",L"Aller-retour",L"Retour-aller",
    L"Ordre joué",L"Aléatoire",L"Octaves syncopées",L"Triolet accentué"
};

void openArpeggiator(){
    if(!melodicPadMode())openPianoRoll();
    if(!engine.snapshot().arpeggiator){
        engine.setNoteRepeat(true,true);
        arpHold=false;
    }
    for(int display=0;display<2;++display)surface.bindDisplay(display,lab::DisplayModule::Arpeggiator);
    surface.focusDisplay(0);
    status=L"ARP · maintiens des notes ou un accord, puis règle les pas sur l’écran B.";
}

void useArpPreset(int index){
    arpPreset=(index+int(arpPresets.size()))%int(arpPresets.size());
    lab::ArpSettings arp;
    if(arpPreset<6)arp.order=lab::ArpOrder(arpPreset);
    if(arpPreset==6){
        arp.octaves=2;
        arp.steps[2].enabled=false;
        arp.steps[5].enabled=false;
        arp.steps[3].velocity=120;
        arp.steps[7].transpose=-12;
    }else if(arpPreset==7){
        arp.rate=4;
        arp.length=6;
        arp.steps[0].velocity=125;
        arp.steps[3].velocity=125;
        for(int i:{1,2,4,5})arp.steps[i].velocity=72;
    }
    engine.setArpeggio(arp);
    arpStep=0;
    markProjectDirty();
}

int arpKnobLimit(int index)const{
    const std::array<int,8> limits={5,int(lab::ArpDivisions.size())-1,3,95,25,15,48,surface.shift?100:126};
    return limits[index];
}
int arpKnobValue(const lab::ArpSettings& arp,int index)const{
    const auto& step=arp.steps[arpStep];
    const std::array<int,8> values={int(arp.order),arp.rate,arp.octaves-1,arp.gate-5,arp.swing-50,arp.length-1,
        step.transpose+24,surface.shift?step.chance:step.velocity-1};
    return values[index];
}
void setArpKnob(int index,int value){
    const auto snapshot=engine.snapshot();
    auto arp=snapshot.sequences[snapshot.sequence].arp;
    value=std::clamp(value,0,arpKnobLimit(index));
    auto& step=arp.steps[arpStep];
    switch(index){
    case 0:arp.order=lab::ArpOrder(value);break;
    case 1:arp.rate=value;break;
    case 2:arp.octaves=value+1;break;
    case 3:arp.gate=value+5;break;
    case 4:arp.swing=value+50;break;
    case 5:arp.length=value+1;break;
    case 6:step.transpose=value-24;break;
    case 7:if(surface.shift)step.chance=value;else step.velocity=value+1;break;
    }
    engine.setArpeggio(arp);
    markProjectDirty();
}

Box arpPresetBox(int index)const{return {surfaceX(0)+14+(index%2)*265,SurfaceY+43+(index/2)*45,259,40};}
Box arpStepBox(int index)const{return {surfaceX(1)+14+(index%8)*65,SurfaceY+49+(index/8)*79,60,67};}

void toggleArpStep(int index){
    const auto snapshot=engine.snapshot();
    auto arp=snapshot.sequences[snapshot.sequence].arp;
    arp.steps[index].enabled=!arp.steps[index].enabled;
    engine.setArpeggio(arp);
    markProjectDirty();
}

void arpSoftButton(int index){
    const auto snapshot=engine.snapshot();
    switch(index){
    case 0:engine.setNoteRepeat(!snapshot.arpeggiator,true);arpHold=false;break;
    case 1:
        if(!snapshot.arpeggiator)engine.setNoteRepeat(true,true);
        arpHold=!arpHold;engine.latchArpeggio(arpHold);break;
    case 2:useArpPreset(arpPreset-1);break;
    case 3:useArpPreset(arpPreset+1);break;
    case 4:arpStep=(arpStep+15)%16;break;
    case 5:arpStep=(arpStep+1)%16;break;
    case 6:
        if(arpLastPad<0){status=L"Joue d’abord des notes ou un accord avec ARP actif.";break;}
        if(engine.writeArpeggio(arpLastPad,arpLastChord,snapshot.viewBar*lab::Steps)){
            markProjectDirty();
            status=L"Arpège inscrit dans le pattern à partir de la mesure choisie.";
        }else status=L"INSCRIRE · vérifie la division (1/4, 1/8, 1/16), la piste et les pas libres.";
        break;
    case 7:toggleArpStep(arpStep);break;
    }
}

void paintArpeggiator(HDC dc,int display,const lab::Snapshot& snapshot){
    const auto box=surfaceDisplayBox(display);
    const auto& arp=snapshot.sequences[snapshot.sequence].arp;
    text(dc,{box.x+14,box.y+8,box.w-28,28},display?L"ARP · MOTIF PROGRAMMABLE":L"ARPÉGIATEUR · PRESETS",12,accent,FW_SEMIBOLD);
    if(display==0){
        for(int i=0;i<int(arpPresets.size());++i)button(dc,arpPresetBox(i),arpPresets[i],i==arpPreset);
    }else{
        for(int i=0;i<16;++i){
            const auto cell=arpStepBox(i);
            const auto& step=arp.steps[i];
            round(dc,cell,i==arpStep?accent:step.enabled&&i<arp.length?themeButtons:panel,line);
            const auto color=i==arpStep?bg:step.enabled&&i<arp.length?ink:muted;
            text(dc,{cell.x,cell.y+4,cell.w,21},number(i+1),11,color,FW_BOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            const std::wstring detail=step.enabled?std::to_wstring(step.transpose)+L" st":L"Silence";
            text(dc,{cell.x,cell.y+26,cell.w,18},detail,8,color,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            text(dc,{cell.x,cell.y+44,cell.w,17},number(step.chance)+L" %",8,color,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }
    }
    const std::array<std::wstring,8> labels={arpPresets[int(arp.order)],L"1/"+number(lab::ArpDivisions[arp.rate]),L"Octaves "+number(arp.octaves),
        L"Gate "+number(arp.gate)+L"%",L"Swing "+number(arp.swing)+L"%",L"Longueur "+number(arp.length),
        L"Transpose "+std::to_wstring(arp.steps[arpStep].transpose),surface.shift?L"Chance "+number(arp.steps[arpStep].chance):L"Vélocité "+number(arp.steps[arpStep].velocity)};
    for(int knob=0;knob<4;++knob)
        text(dc,{box.x+138*knob,box.y+243,138,33},labels[display*4+knob],10,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
}

// SPDX-License-Identifier: AGPL-3.0-or-later
// App member functions for the common KICK mouse/keyboard/MIDI surface.
const std::array<std::wstring,16> surfaceMenuLabels={
    L"Browser",L"Track Mixer",L"Track Mutes",L"Sequences",
    L"List Edit",L"Pad Mixer",L"Pad Mutes",L"Songs",
    L"Color Editor",L"Sampler",L"Sample Editor",L"Pad Edit",
    L"Pad Notes",L"Looper",L"Tone",L"MIDI Control"
};
const std::array<std::wstring,lab::MidiCommandCount> midiCommandLabels={
    L"Play / Pause",L"Stop",L"Shift",L"Enter",
    L"Haut",L"Bas",L"Gauche",L"Droite",
    L"Écran A",L"Écran B",L"Rotation 4D",L"Retour / Escape",
    L"Soft 1",L"Soft 2",L"Soft 3",L"Soft 4",L"Soft 5",L"Soft 6",L"Soft 7",L"Soft 8",
    L"Groupe A",L"Groupe B",L"Groupe C",L"Groupe D",L"Groupe E",L"Groupe F",L"Groupe G",L"Groupe H",
    L"Pad Mode",L"Keyboard",L"Chords",L"Step",
    L"Restart",L"Erase",L"Tap",L"Follow",L"Record",
    L"Fixed Velocity",L"Scene",L"Pattern",L"Events",L"Variation",L"Duplicate",L"Select",L"Solo",L"Mute",
    L"Volume",L"Swing",L"Tempo",L"Note Repeat",L"Lock",L"Pitch",L"Mod",L"Perform",L"Notes",
    L"Channel / MIDI",L"Plug-in / Instance",L"Ideas / Song",L"Mixer",L"Browser",L"Sampling",L"File / Save",L"Settings",L"Auto",L"Macro / Set",
    L"Soft 9",L"Soft 10",L"Soft 11",L"Soft 12",L"Soft 13",L"Soft 14",L"Soft 15",L"Soft 16"
};

// The two KICK page displays use all the horizontal room up to the identity
// column. Four context knobs remain physically attached to each page.
static constexpr int SurfaceFirstX=278,SurfaceGap=566,SurfaceY=38,SurfaceDisplayWidth=552,SurfaceContentWidth=524;
int surfaceX(int display)const{return SurfaceFirstX+display*SurfaceGap;}
Box surfaceModuleBox(int display)const{return {surfaceX(display)-6,SurfaceY-12,SurfaceDisplayWidth+12,374};}
Box surfaceDisplayBox(int display)const{return {surfaceX(display),SurfaceY,SurfaceDisplayWidth,294};}
Box surfaceDisplayItemBox(int display,int local)const{return {surfaceX(display)+14+(local%2)*268,SurfaceY+46+(local/2)*56,256,46};}
Box surfaceKnobBox(int display,int knob)const{return {surfaceX(display)+25+knob*138,SurfaceY+300,88,54};}
Box surfaceSoftButtonBox(int display,int buttonIndex)const{return {surfaceX(display)+buttonIndex*138,4,128,27};}
Box surfaceInsertSlotBox(int display,int slot)const{return {surfaceX(display)+14+slot*134,SurfaceY+47,124,34};}
Box surfaceInsertEffectBox(int display)const{return {surfaceX(display)+14,SurfaceY+94,326,36};}
Box surfaceInsertBypassBox(int display)const{return {surfaceX(display)+350,SurfaceY+94,188,36};}
Box surfacePagePreviousBox(int display)const{return {surfaceX(display)+SurfaceDisplayWidth-88,SurfaceY+8,28,24};}
Box surfacePageNextBox(int display)const{return {surfaceX(display)+SurfaceDisplayWidth-54,SurfaceY+8,28,24};}
Box surfaceProgramAuditionBox(int display)const{return {surfaceX(display)+14,SurfaceY+46,SurfaceContentWidth,34};}
Box surfaceMidiDeviceBox(int display)const{return {surfaceX(display)+14,SurfaceY+46,342,34};}
Box surfaceMidiPreviousBox(int display)const{return {surfaceX(display)+406,SurfaceY+46,58,34};}
Box surfaceMidiNextBox(int display)const{return {surfaceX(display)+472,SurfaceY+46,66,34};}
Box surfaceMidiBindingBox(int display,int row)const{return {surfaceX(display)+14,SurfaceY+146+row*34,SurfaceContentWidth,28};}
Box surfaceBrowserSourceBox(int display)const{return {surfaceX(display)+390,SurfaceY+7,148,27};}
Box surfaceBrowserPreviousBox(int display)const{return {surfaceX(display)+14,SurfaceY+46,42,34};}
Box surfaceBrowserCategoryBox(int display)const{return {surfaceX(display)+62,SurfaceY+46,422,34};}
Box surfaceBrowserNextBox(int display)const{return {surfaceX(display)+496,SurfaceY+46,42,34};}
Box surfaceBrowserFileBox(int display,int row)const{return {surfaceX(display)+14,SurfaceY+90+row*31,SurfaceContentWidth,27};}
Box surfaceBrowserModeBox(int display)const{return {surfaceX(display)+14,SurfaceY+252,105,30};}
Box surfaceBrowserAuditionBox(int display)const{return {surfaceX(display)+127,SurfaceY+252,105,30};}
Box surfaceBrowserLoadBox(int display)const{return {surfaceX(display)+240,SurfaceY+252,134,30};}
Box surfaceBrowserManageBox(int display)const{return {surfaceX(display)+382,SurfaceY+252,156,30};}
Box surfaceSongActionBox(int display,int action)const{return {surfaceX(display)+14+action*132,SurfaceY+46,124,32};}
Box surfaceSongRowBox(int display,int row)const{return {surfaceX(display)+14,SurfaceY+94+row*43,SurfaceContentWidth,36};}
Box surfaceMixerTrackBox(int display,int row)const{return {surfaceX(display)+14,SurfaceY+54+row*52,SurfaceContentWidth,44};}
Box surfaceTrackMuteBox(int display,int local)const{return {surfaceX(display)+14+(local%2)*268,SurfaceY+48+(local/2)*56,256,46};}
Box surfaceColorBox(int color)const{return {surfaceX(0)+14+(color%6)*87,SurfaceY+60+(color/6)*62,79,52};}
Box surfaceColorPadBox(int pad)const{return {surfaceX(1)+14+(pad%4)*130,SurfaceY+58+(pad/4)*52,122,44};}
Box surfaceEditPadBox(int pad)const{return {surfaceX(0)+14+(pad%4)*130,SurfaceY+58+(pad/4)*52,122,44};}

Box shortcutBox(int index)const{return {20+(index%2)*120,38+(index/2)*48,112,38};}
Box utilityButtonBox(int column)const{return {20+(2-column)*80,326,72,38};}
Box modeBox(int mode)const{return {778+mode*116,420,108,32};}
Box sideCommandBox(int command)const{return {650,466+command*41,112,34};}
Box futureCommandBox(int command)const{return {1246+(command%2)*76,466+(command/2)*41,70,34};}
Box smallControlBox(int column,int row)const{return {20+column*80,378+row*44,72,36};}
Box performanceButtonBox(int column)const{return {20+column*108,522,100,39};}
Box transportBox(int index)const{return {20+(index%4)*108,768+(index/4)*44,100,36};}
Box brandPanelBox()const{return {1412,8,176,884};}
Box brandHomeBox()const{return {1418,16,164,108};}
Box brandControlBox()const{return {1418,138,164,494};}
Box brandMacroBox(int macro)const{return {1427+(macro%2)*76,351+(macro/2)*67,66,58};}
Box brandPushBox(int buttonIndex)const{return {1427+(buttonIndex%2)*76,154+(buttonIndex/2)*47,66,38};}
Box brandMasterBox()const{return {1418,650,164,234};}
Box sequencerPanelBox()const{return {778,466,456,368};}
Box sequencerPreviousBarBox()const{return {938,476,26,28};}
Box sequencerNextBarBox()const{return {1038,476,26,28};}
Box sequencerBarLabelBox()const{return {968,476,66,28};}
Box sequencerLengthBox(int bars)const{return {1072+(bars-1)*38,476,34,28};}
Box sequencerRowLabelBox(int row)const{return {788,516+row*19,72,17};}
Box sequencerCellBox(int row,int step)const{return {864+step*22,517+row*19,18,14};}

int surfaceDragDisplay=-1,surfaceDragKnob=-1,surfaceDragStartY=0,surfaceDragLastStep=0;

void showSurfaceMenu(int display){
    display=std::clamp(display,0,1);
    surface.bindDisplay(display,lab::DisplayModule::Menu);
    const int other=1-display;
    if(surface.displays[other].module==lab::DisplayModule::Inserts)
        surface.setDisplayPage(other,0);
    surface.focusDisplay(display);
}

void showSurfaceHome(){
    for(int display=0;display<lab::SurfaceDisplays;++display)surface.bindDisplay(display,lab::DisplayModule::Menu);
    surface.focusDisplay(0);status=L"Menu — les deux écrans sont revenus à l'accueil.";
}

int mixerTrackFor(int display,int control)const{
    return std::clamp(mixerBank*8+display*4+control,0,lab::Pads-1);
}

void selectTrack(int track){
    stepTrack=std::clamp(track,0,lab::Pads-1);selected=stepTrack;surface.selectPad(selected);engine.selectTrack(stepTrack);
    for(auto& binding:surface.displays)if(binding.module==lab::DisplayModule::Events)binding.pad=stepTrack;
}

void selectGroupBlock(int group){
    group=std::clamp(group,0,lab::Groups-1);const auto before=engine.snapshot();std::wstring prefix;
    if(duplicateSourceSequence>=0){engine.copySequence(duplicateSourceSequence,group);markProjectDirty();prefix=L"Pattern "+number(duplicateSourceSequence+1)+L" copié vers "+std::wstring(1,wchar_t(L'A'+group))+L". ";duplicateSourceSequence=-1;}
    engine.setGroup(group);markProjectDirty();const auto after=engine.snapshot();padGroup=after.group;programSelected=after.sequences[group].program;selectPad(0);stepTrack=sequencerBar=0;
    if(before.playing&&after.group!=group)status=prefix+L"Bloc "+std::wstring(1,wchar_t(L'A'+group))+L" en attente — changement à la fin du pattern courant.";
    else status=prefix+L"Pattern "+std::wstring(1,wchar_t(L'A'+group))+L" actif — Program : "+wide(after.programs[after.program].name)+L".";
}

void showSurfaceMixer(int bank=-1){
    if(bank>=0)mixerBank=std::clamp(bank,0,1);
    for(int display=0;display<lab::SurfaceDisplays;++display)surface.bindDisplay(display,lab::DisplayModule::Mixer,0,0,mixerBank);
    surface.focusDisplay(stepTrack%8/4);status=L"Track Mixer — page "+number(mixerBank+1)+L" : pistes "+number(mixerBank*8+1)+L" à "+number(mixerBank*8+8)+L".";
}

void toggleTrackMute(int track){auto snapshot=engine.snapshot();const auto& t=snapshot.sequences[snapshot.sequence].tracks[std::clamp(track,0,lab::Pads-1)];engine.setTrackMute(track,!t.mute);markProjectDirty();}
void toggleTrackSolo(int track){auto snapshot=engine.snapshot();const auto& t=snapshot.sequences[snapshot.sequence].tracks[std::clamp(track,0,lab::Pads-1)];engine.setTrackSolo(track,!t.solo);markProjectDirty();}
void toggleTrackArm(int track){auto snapshot=engine.snapshot();const auto& t=snapshot.sequences[snapshot.sequence].tracks[std::clamp(track,0,lab::Pads-1)];engine.setTrackArmed(track,!t.armed);markProjectDirty();}

void showSurfaceTrackMute(){
    for(int display=0;display<lab::SurfaceDisplays;++display)surface.bindDisplay(display,lab::DisplayModule::TrackMute,0,0,display);
    surface.focusDisplay(stepTrack/8);status=L"Track Mute — pads/clic : mute · Shift + pad : solo · encodeur : sélectionner · Enter : mute.";
}

int padMixerPadFor(int display,int control)const{return std::clamp(padMixerBank*8+display*4+control,0,lab::Pads-1);}

void showSurfacePadMixer(int bank=-1){
    if(bank>=0)padMixerBank=std::clamp(bank,0,1);
    for(int display=0;display<lab::SurfaceDisplays;++display)surface.bindDisplay(display,lab::DisplayModule::PadMixer,0,0,padMixerBank);
    surface.focusDisplay((selected%8)/4);status=L"Pad Mixer — Program actif, page "+number(padMixerBank+1)+L" : P1–P4 règlent Level ou Pan ; clic droit mute le pad.";
}

void showSurfacePadMute(){
    for(int display=0;display<lab::SurfaceDisplays;++display)surface.bindDisplay(display,lab::DisplayModule::PadMute,0,0,display);
    surface.focusDisplay(selected/8);status=L"Pad Mutes — pads/clic : mute du son dans le Program actif ; les pads d'un même Choke Group suivent ensemble.";
}

void toggleProgramPadMute(int pad){engine.togglePadMute(std::clamp(pad,0,lab::Pads-1));markProjectDirty();}

void arrangeSurfaceInsertPages(int pad,int slot,int preferredDisplay){
    pad=std::clamp(pad,0,lab::Pads-1);slot=std::clamp(slot,0,lab::InsertSlots-1);preferredDisplay=std::clamp(preferredDisplay,0,lab::SurfaceDisplays-1);
    const auto snapshot=engine.snapshot();const int count=lab::insertParameterCount(snapshot.edits[pad].inserts[slot].effect);
    if(count>4){surface.displays[0]={lab::DisplayModule::Inserts,pad,slot,0,false};surface.displays[1]={lab::DisplayModule::Inserts,pad,slot,1,false};}
    else {auto& binding=surface.displays[preferredDisplay];binding={lab::DisplayModule::Inserts,pad,slot,0,false};const int other=1-preferredDisplay;if(surface.displays[other].module==lab::DisplayModule::Inserts&&surface.displays[other].pad==pad&&surface.displays[other].slot==slot)showSurfaceMenu(other);}
    surface.focusDisplay(preferredDisplay);
}

void showSurfaceInserts(int display){
    display=std::clamp(display,0,1);arrangeSurfaceInsertPages(selected,std::clamp(selectedInsert,0,lab::InsertSlots-1),display);
    const auto snapshot=engine.snapshot();const int count=lab::insertParameterCount(snapshot.edits[selected].inserts[selectedInsert].effect);
    status=count>4?L"FX — paramètres 1–4 sur l'écran A et 5–8 sur l'écran B.":L"Écran "+std::wstring(display?L"B":L"A")+L" — paramètres réels du slot d'effet sélectionné.";
}

void showSurfaceKeygroups(){
    const auto snapshot=engine.snapshot();
    if(!snapshot.programs[snapshot.program].keyZones)return;
    if(snapshot.sequences[snapshot.sequence].mode==lab::PerformanceMode::Drum){
        engine.setPerformanceMode(lab::PerformanceMode::Chromatic);
        markProjectDirty();
    }
    padMode=1;sequencerView=false;
    surface.bindDisplayToSelectedPad(0,lab::DisplayModule::Keygroups);
    surface.bindDisplayToSelectedPad(1,lab::DisplayModule::Sample);
    surface.displays[1].page=4;
    surface.focusDisplay(0);
    status=L"Keygroup — A choisit la zone et ses notes. B règle ses couches. KEYBOARD joue l’instrument.";
}

void selectKeyZone(int zone){
    surface.selectPad(std::clamp(zone,0,lab::Pads-1));
    selected=surface.selectedPad;
}

double keyZoneRatio(const lab::Snapshot& snapshot,int knob)const{
    const auto& zone=snapshot.keyZones[selected];
    if(knob==0)return selected/double(lab::Pads-1);
    return (knob==1?zone.root:knob==2?zone.low:zone.high)/127.;
}

void setKeyZoneRatio(int knob,double ratio){
    const auto snapshot=engine.snapshot();
    if(!snapshot.programs[snapshot.program].keyZones)return;
    ratio=std::clamp(ratio,0.,1.);
    if(knob==0){selectKeyZone(int(std::lround(ratio*(lab::Pads-1))));return;}
    auto zone=snapshot.keyZones[selected];
    const int note=int(std::lround(ratio*127));
    if(knob==1)zone.root=note;
    else if(knob==2)zone.low=std::min(note,zone.high);
    else zone.high=std::max(note,zone.low);
    if(engine.setKeyZone(selected,zone))markProjectDirty();
}

void loadSurfaceLayer(int pad,int layer){
    const auto source=choose(false,false,library);
    if(source.empty())return;
    std::string error;
    if(engine.loadLayer(pad,layer,utf8(source),error)){
        markProjectDirty();
        status=L"Couche "+number(layer+1)+L" chargée : "+std::filesystem::path(source).filename().wstring();
    }else status=L"Couche non chargée : "+wide(error);
}

void showSurfaceProgram(int display){
    const auto snapshot=engine.snapshot();
    if(snapshot.programs[snapshot.program].keyZones){showSurfaceKeygroups();return;}
    display=std::clamp(display,0,1);surface.bindDisplayToSelectedPad(display,lab::DisplayModule::Sample);surface.focusDisplay(display);
    status=L"Pad Edit — pitch, lecture et enveloppe d'amplitude du pad "+padName(selected)+L".";
}

void showSurfaceTempo(int display){
    display=std::clamp(display,0,1);surface.bindDisplay(display,lab::DisplayModule::Tempo);surface.focusDisplay(display);
    status=L"Tempo — P1 règle 40–240 BPM · P2 règle par dixième · touches −/＋ sous l'écran.";
}

int toneControl = 0;
int toneChoice = 0;
bool editStepPitch = false,stepDetails=false;
std::array<std::optional<int>,lab::Pads> lastTonePitch;
const std::array<std::wstring,3> toneChoices={L"Modular",L"MS1",L"Retirer l’instrument"};
int ms1Bank=0;
const std::array<const wchar_t*,lab::Ms1PageCount> ms1PageNames={
    L"OSC",L"SOURCES",L"FILTRES",L"ENV",L"LFO",L"ROUTES",L"EFFETS",L"SORTIE"
};
const std::array<const wchar_t*,lab::Ms1ControlsPerPage> ms1Labels[lab::Ms1PageCount]={
    {L"Position A",L"Octave A",L"Demi-tons A",L"Cents A",L"Niveau A",L"Phase A",L"Warp A",L"Dose Warp A",
     L"Position B",L"Octave B",L"Demi-tons B",L"Cents B",L"Niveau B",L"Phase B",L"Warp B",L"Dose Warp B"},
    {L"Balance A/B",L"Sub niveau",L"Sub octave",L"Bruit niveau",L"Bruit couleur",L"Bruit durée",L"Corps niveau",L"Corps matériau",
     L"Corps durée",L"Corps amorti",L"Inharmonicité",L"Corps entrée OSC",L"FM B → A",L"Ring",L"AM",L"Env. → hauteur"},
    {L"Type F1",L"Coupure F1",L"Résonance F1",L"Drive F1",L"Env. F1",L"Clavier F1",L"Vélocité F1",L"Mix F1",
     L"Type F2",L"Coupure F2",L"Résonance F2",L"Drive F2",L"Env. F2",L"Clavier F2",L"Vélocité F2",L"Mix F2"},
    {L"Volume attaque",L"Volume déclin",L"Volume maintien",L"Volume relâche",
     L"Filtre attaque",L"Filtre déclin",L"Filtre maintien",L"Filtre relâche",
     L"Mod attaque",L"Mod déclin",L"Mod maintien",L"Mod relâche",
     L"Hauteur attaque",L"Hauteur déclin",L"Hauteur maintien",L"Hauteur relâche"},
    {L"LFO 1 forme",L"LFO 1 vitesse",L"LFO 1 phase",L"LFO 1 niveau",
     L"LFO 2 forme",L"LFO 2 vitesse",L"LFO 2 phase",L"LFO 2 niveau",
     L"LFO 3 forme",L"LFO 3 vitesse",L"LFO 3 phase",L"LFO 3 niveau",
     L"LFO 4 forme",L"LFO 4 vitesse",L"LFO 4 phase",L"LFO 4 niveau"},
    {L"Source 1",L"Destination 1",L"Dose 1",L"Courbe 1",L"Source 2",L"Destination 2",L"Dose 2",L"Courbe 2",
     L"Source 3",L"Destination 3",L"Dose 3",L"Courbe 3",L"Source 4",L"Destination 4",L"Dose 4",L"Courbe 4"},
    {L"Chorus vitesse",L"Chorus profondeur",L"Chorus délai",L"Chorus retour",L"Chorus mix",
     L"Délai temps",L"Délai retour",L"Délai mix",L"Délai mode",L"Délai amorti",
     L"Phaser vitesse",L"Phaser profondeur",L"Phaser mix",L"Réverb. taille",L"Réverb. amorti",L"Réverb. mix"},
    {L"Volume",L"Pan",L"Largeur",L"Vélocité volume",L"Gain voix",L"Drive",L"Distorsion mix",L"Distorsion type",
     L"Unison accord",L"Unison mix",L"Unison largeur",L"Comp. seuil",L"Comp. ratio",L"Comp. attaque",L"Comp. relâche",L"Comp. mix"}
};

int ms1Control(int display,int bank,int knob)const{return display*8+bank*4+knob;}

int ms1Choices(int page,int control)const{
    const int local=control%8;
    if(page==lab::Ms1Osc)return local==1||local==6?4:local==2?24:0;
    if(page==lab::Ms1Sources)return control==2?1:control==7?6:0;
    if(page==lab::Ms1Filters)return local==0?5:0;
    if(page==lab::Ms1Lfo)return control%4==0?3:0;
    if(page==lab::Ms1Routes){
        const int mod=control%4;
        return mod==0?10:mod==1?7:mod==3?2:0;
    }
    if(page==lab::Ms1Effects)return control==8?1:0;
    return page==lab::Ms1Output&&control==7?3:0;
}

std::wstring ms1Value(int page,int control,double value)const{
    const int local=control%8;
    const int choice=int(std::lround(value*ms1Choices(page,control)));
    if(page==lab::Ms1Osc){
        if(local==1)return std::to_wstring(choice-2)+L" oct";
        if(local==2)return std::to_wstring(choice-12)+L" st";
        if(local==3)return decimal(200.*value-100.,0)+L" ct";
        if(local==5)return decimal(360.*value,0)+L"°";
        if(local==6)return std::array<const wchar_t*,5>{L"Off",L"Bend",L"Sync",L"Miroir",L"Wobble"}[choice];
    }
    if(page==lab::Ms1Sources){
        if(control==2)return choice?L"−2 oct":L"−1 oct";
        if(control==7)return std::array<const wchar_t*,7>{L"Corde",L"Barre",L"Marimba",L"Cloche",L"Tube",L"Plaque",L"Bol"}[choice];
        if(control==15)return decimal(48.*(value-.5),0)+L" st";
    }
    if(page==lab::Ms1Filters){
        if(local==0)return std::array<const wchar_t*,6>{L"Échelle",L"Diode",L"Sale LP",L"Sale BP",L"Sale HP",L"Cascade"}[choice];
        if(local==1)return decimal(35.*std::pow(500.,value),0)+L" Hz";
        if(local==2)return decimal(.5+9.5*value,2);
    }
    if(page==lab::Ms1Lfo){
        if(control%4==0)return std::array<const wchar_t*,4>{L"Sinus",L"Triangle",L"Scie",L"Carré"}[choice];
        if(control%4==1)return decimal(.05*std::pow(400.,value),2)+L" Hz";
    }
    if(page==lab::Ms1Routes){
        const int mod=control%4;
        if(mod==0)return std::array<const wchar_t*,11>{L"Off",L"LFO 1",L"LFO 2",L"LFO 3",L"LFO 4",
            L"Env. volume",L"Env. filtre",L"Env. mod",L"Env. hauteur",L"Vélocité",L"Clavier"}[choice];
        if(mod==1)return std::array<const wchar_t*,8>{L"Position A",L"Position B",L"Coupure F1",L"Coupure F2",L"Volume",L"Pan",L"Hauteur",L"FM"}[choice];
        if(mod==2)return decimal(200.*value-100.,0)+L" %";
        return std::array<const wchar_t*,3>{L"Linéaire",L"Exponentielle",L"Douce"}[choice];
    }
    if(page==lab::Ms1Effects){
        if(control==8)return choice?L"Ping-pong":L"Stéréo";
        if(control==5)return decimal(1000.*value,0)+L" ms";
    }
    if(page==lab::Ms1Output){
        if(control==7)return std::array<const wchar_t*,4>{L"Soft",L"Hard",L"Fold",L"Crush"}[choice];
        if(control==11)return decimal(-40.+40.*value,0)+L" dB";
        if(control==12)return decimal(1.+19.*value,1)+L":1";
    }
    return decimal(100.*value,0)+L" %";
}

Box ms1BankBox(int display,int bank)const{
    const auto box=surfaceDisplayBox(display);
    const int width=(box.w-36)/2;
    return {box.x+14+bank*(width+8),box.y+44,width,27};
}

Box ms1ControlBox(int display,int bank,int knob)const{
    auto box=ms1BankBox(display,bank);
    box.y+=34+knob*48;
    box.h=43;
    return box;
}

bool surfaceIsMs1(int display){
    const auto& binding=surface.displays[display];
    if(binding.module!=lab::DisplayModule::Tone)return false;
    const auto patch=instrumentEngine().tonePatch(binding.pad);
    return patch&&patch->instrument==lab::ToneInstrument::Ms1;
}

bool hasToneRows(const lab::Snapshot& snapshot)const{
    if(std::any_of(snapshot.modular.begin(),snapshot.modular.end(),[](bool tone){return tone;}))return true;
    const auto& sequence=snapshot.sequences[snapshot.sequence];
    for(const auto& row:sequence.drumEvents)
        if(std::any_of(row.begin(),row.end(),[](const auto& event){return event.pitch>=0;}))return true;
    return false;
}

bool usePadRows(const lab::Snapshot& snapshot)const{
    return snapshot.sequences[snapshot.sequence].mode==lab::PerformanceMode::Drum||hasToneRows(snapshot);
}

int padEntryPitch(const lab::Snapshot& snapshot,int pad)const{
    return snapshot.modular[pad]?lastTonePitch[pad].value_or(snapshot.sequences[snapshot.sequence].rootNote):-1;
}

Box toneChoiceBox(int row)const{
    const auto box=surfaceDisplayBox(0);
    return {box.x+14,box.y+55+row*61,box.w-28,50};
}

int tonePresetChoice=0;
int toneModuleChoice=-1;
std::vector<std::filesystem::path> modularPresetFiles;
std::filesystem::path modularPresetFolder;
lab::DisplayBinding modularSourceReturn;
int modularSourceProgram=-1;

std::filesystem::path modularPresetPreference()const{
    return librarySettings.parent_path()/(smoke?L"labs-one-smoke-modular-presets.txt":L"modular-presets.txt");
}

bool isModularPreset(const std::filesystem::path& file)const{
    auto extension=file.extension().wstring();
    for(auto& c:extension)c=wchar_t(std::towlower(c));
    return extension==L".anksres"||extension==L".ankschain";
}

void scanModularPresets(const std::filesystem::path& highlight={}){
    const auto preferred=readFolderPreference(modularPresetPreference());
    modularPresetFolder=preferred.empty()?base/L"presets"/L"Modular":preferred;
    modularPresetFiles.clear();
    std::error_code error;
    if(preferred.empty())std::filesystem::create_directories(modularPresetFolder,error);
    for(std::filesystem::recursive_directory_iterator item(modularPresetFolder,
            std::filesystem::directory_options::skip_permission_denied,error),end;
        !error&&item!=end;item.increment(error)){
        if(item->is_regular_file(error)&&isModularPreset(item->path()))modularPresetFiles.push_back(item->path());
    }
    std::sort(modularPresetFiles.begin(),modularPresetFiles.end());
    const auto found=std::find(modularPresetFiles.begin(),modularPresetFiles.end(),highlight);
    if(found!=modularPresetFiles.end())
        tonePresetChoice=int(canKeepTonePatch())+1+int(lab::tonePresetNames(lab::ToneInstrument::Modular).size())+
            int(found-modularPresetFiles.begin());
    else tonePresetChoice=0;
}

bool isModularSourceBrowser(int display)const{
    const auto& binding=surface.displays[display];
    return display==1&&binding.module==lab::DisplayModule::Browser&&binding.page==1;
}

void showModularSourceBrowser(){
    modularSourceReturn=surface.displays[1];
    const int pad=surface.displays[0].pad;
    modularSourceProgram=instrumentEngine().snapshot().program;
    showSurfaceBrowser(1);
    surface.bindDisplay(1,lab::DisplayModule::Browser,pad,0,1);
    status=L"Source Modular · choisis un WAV, puis INJECTER. SOURCE et Gérer donnent accès à ta bibliothèque.";
}

void injectModularSource(const std::filesystem::path& file){
    const int pad=surface.displays[1].pad;
    const auto snapshot=instrumentEngine().snapshot();
    if(snapshot.program!=modularSourceProgram){
        status=L"Le programme a changé. Rouvre la bibliothèque depuis le pad voulu.";
        return;
    }
    auto patch=instrumentEngine().tonePatch(pad);
    if(!patch||patch->instrument!=lab::ToneInstrument::Modular){
        patch=lab::TonePatch{};
        patch->modular.root=snapshot.sequences[snapshot.sequence].rootNote;
    }
    std::string error;
    auto source=lab::loadModularAudio(file.u8string(),error);
    if(!source){status=wide(error);return;}
    patch->source=std::move(source);
    patch->modular.legacyFm=false;
    // The generator-only source suppresses sample playback in the rack.
    if(patch->waveform==5)patch->waveform=1;
    engine.stopPreview();
    if(!instrumentEngine().setTonePatch(pad,patch))return;
    if(modularSourceReturn.module==lab::DisplayModule::Tone)
        surface.displays[1]=modularSourceReturn;
    else for(int display=0;display<2;++display)
        surface.bindDisplay(display,lab::DisplayModule::Tone,pad,0);
    if(!performanceTrack)selectPad(pad);
    surface.focusDisplay(0);
    lastTonePitch[pad].reset();
    markProjectDirty();
    status=L"Source audio Modular · "+file.filename().wstring();
}

static constexpr int ToneListRows=5;

lab::ToneInstrument toneInstrumentChoice()const{
    return toneChoice==1?lab::ToneInstrument::Ms1:lab::ToneInstrument::Modular;
}
bool canKeepTonePatch(){
    const auto patch=instrumentEngine().tonePatch(surface.displays[0].pad);
    return patch&&patch->instrument==toneInstrumentChoice();
}
int tonePresetCount(){
    if(toneChoice==2)return 0;
    return int(lab::tonePresetNames(toneInstrumentChoice()).size())+int(canKeepTonePatch())+
           (toneChoice==0?1+int(modularPresetFiles.size()):0);
}
std::wstring tonePresetName(int index){
    if(canKeepTonePatch()){
        if(index==0)return L"Patch actuel du pad";
        --index;
    }
    if(toneChoice==0){if(index==0)return L"Rack vide";--index;}
    const auto& names=lab::tonePresetNames(toneInstrumentChoice());
    if(index<int(names.size()))return wide(names[index]);
    return modularPresetFiles[index-int(names.size())].stem().wstring();
}
void selectToneInstrument(int index){
    index=std::clamp(index,0,int(toneChoices.size())-1);
    if(index!=toneChoice){toneChoice=index;tonePresetChoice=0;}
}
int toneListFirst(int cursor,int count)const{return std::clamp(cursor-2,0,std::max(0,count-ToneListRows));}
Box toneListBox(int display,int row)const{
    const auto box=surfaceDisplayBox(display);
    return {box.x+14,box.y+55+row*36,box.w-28,32};
}
void moveToneChoice(int display,int delta){
    if(display==0)selectToneInstrument(toneChoice+delta);
    else if(tonePresetCount()>0)tonePresetChoice=std::clamp(tonePresetChoice+delta,0,tonePresetCount()-1);
}

void browseModularPreset(){
    std::array<wchar_t,32768> selectedFile{};
    auto initial=modularPresetFolder.wstring();
    OPENFILENAMEW dialog{};
    dialog.lStructSize=sizeof(dialog);
    dialog.hwndOwner=window;
    dialog.lpstrFile=selectedFile.data();
    dialog.nMaxFile=DWORD(selectedFile.size());
    dialog.lpstrInitialDir=initial.c_str();
    dialog.lpstrFilter=L"Presets Modular (*.anksres;*.ankschain)\0*.anksres;*.ankschain\0\0";
    dialog.Flags=OFN_EXPLORER|OFN_NOCHANGEDIR|OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST;
    if(!GetOpenFileNameW(&dialog))return;
    std::filesystem::path path(selectedFile.data());
    if(!isModularPreset(path)){status=L"Choisis un fichier .anksres ou .ankschain.";return;}
    if(std::find(modularPresetFiles.begin(),modularPresetFiles.end(),path)==modularPresetFiles.end()){
        const auto destination=modularPresetFolder/path.filename();
        std::error_code error;
        if(!std::filesystem::copy_file(path,destination,std::filesystem::copy_options::none,error)){
            status=L"Impossible de copier le preset. Vérifie le dossier et les fichiers du même nom.";
            return;
        }
        path=destination;
    }
    scanModularPresets(path);
    status=L"Preset dans la bibliothèque · "+path.filename().wstring();
}

void manageModularPresets(){
    HMENU menu=CreatePopupMenu();
    AppendMenuW(menu,MF_STRING,1,L"Choisir le dossier de presets…");
    AppendMenuW(menu,MF_STRING,2,L"Rescanner les presets (F5)");
    AppendMenuW(menu,MF_STRING,3,L"Ouvrir le dossier des presets");
    AppendMenuW(menu,MF_STRING,4,L"Importer un preset dans la bibliothèque…");
    const int index=tonePresetChoice-int(canKeepTonePatch())-1-
        int(lab::tonePresetNames(lab::ToneInstrument::Modular).size());
    const auto selectedFile=index>=0&&index<int(modularPresetFiles.size())?modularPresetFiles[index]:std::filesystem::path{};
    AppendMenuW(menu,MF_STRING|(selectedFile.empty()?MF_GRAYED:0),5,L"Renommer le preset sélectionné…");
    POINT point{};
    GetCursorPos(&point);
    const int command=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,point.x,point.y,0,window,nullptr);
    DestroyMenu(menu);
    if(command==1){
        const auto folder=chooseLibraryFolder(L"Choisis ton dossier de presets Modular",modularPresetFolder);
        if(folder.empty())return;
        if(!saveFolderPreference(modularPresetPreference(),folder)){status=L"Impossible de mémoriser le dossier de presets.";return;}
        scanModularPresets();
    }else if(command==2)scanModularPresets(selectedFile);
    else if(command==3)ShellExecuteW(window,L"open",modularPresetFolder.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
    else if(command==4)browseModularPreset();
    else if(command==5&&!selectedFile.empty()){
        const auto name=chooseLibraryName(L"Renommer le preset Modular",selectedFile.stem().wstring());
        if(name.empty())return;
        auto destination=selectedFile.parent_path()/(name+selectedFile.extension().wstring());
        if(destination==selectedFile)return;
        if(!MoveFileW(selectedFile.c_str(),destination.c_str())){
            status=L"Renommage impossible. Vérifie le nom et les droits sur le dossier.";
            return;
        }
        modularPresetFiles[index]=std::move(destination);
    }
    if(command==1||command==2)
        status=L"Presets Modular · "+number(int(modularPresetFiles.size()))+L" fichier(s) · "+modularPresetFolder.wstring();
}

Box modularModuleBox(int index)const{
    const auto box=surfaceDisplayBox(1);
    return {box.x+14+(index/7)*176,box.y+44+(index%7)*27,171,24};
}

Box toneActionBox(int display,int action)const{
    const auto box=surfaceDisplayBox(display);
    return {box.x+14+action*((box.w-28)/3),box.y+247,(box.w-34)/3,31};
}

void showSurfaceTone(){
    sequencerView=false;
    const auto patch=instrumentEngine().tonePatch(instrumentPad());
    toneChoice=patch&&patch->instrument==lab::ToneInstrument::Ms1?1:0;
    tonePresetChoice=0;
    toneModuleChoice=-1;
    for(int display=0;display<2;++display)
        surface.bindDisplay(display,lab::DisplayModule::TonePicker,instrumentPad(),0);
    scanModularPresets();
    surface.focusDisplay(0);
    toneControl=0;
    ms1Bank=0;
}

void selectToneSlot(int slot,bool move=false){
    slot=std::clamp(slot,0,7);
    auto& binding=surface.displays[surface.focusedDisplay];
    if(surfaceIsMs1(surface.focusedDisplay)){
        if(move){ms1Bank=1-ms1Bank;return;}
        if(binding.slot!=slot)ms1Bank=0;
    }else if(move){
        auto patch=instrumentEngine().tonePatch(binding.pad);
        if(patch&&patch->instrument==lab::ToneInstrument::Modular&&slot!=binding.slot){
            lab::moveToneSlot(*patch,binding.slot,slot);
            if(instrumentEngine().setTonePatch(binding.pad,patch))markProjectDirty();
        }
    }
    if(binding.slot!=slot)for(auto& screen:surface.displays)screen.page=0;
    toneModuleChoice=-1;
    for(auto& screen:surface.displays)if(screen.module==lab::DisplayModule::Tone)screen.slot=slot;
}

void chooseSurfaceTone(){
    const int pad=surface.displays[0].pad;
    if(toneChoice==2){
        if(instrumentEngine().tonePatch(pad)&&instrumentEngine().setTonePatch(pad,{}))markProjectDirty();
        padMode=performanceTrack?1:0;
        status=L"Source du pad "+padName(pad)+L" : sample.";
        return;
    }
    const auto device=toneInstrumentChoice();
    const bool keep=canKeepTonePatch();
    if(!(keep&&tonePresetChoice==0)){
        const int chosen=tonePresetChoice-int(keep)-int(device==lab::ToneInstrument::Modular);
        const auto& presets=lab::tonePresetNames(device);
        lab::TonePatch patch;
        if(chosen<0)patch=lab::TonePatch{};
        else if(chosen<int(presets.size()))patch=lab::factoryTonePreset(device,chosen);
        else {
            const int index=chosen-int(presets.size());
            if(index<0||index>=int(modularPresetFiles.size()))return;
            const auto& path=modularPresetFiles[index];
            if(keep)patch=*instrumentEngine().tonePatch(pad);
            std::string error;
            if(!lab::importModularPreset(path.u8string(),patch,error)){
                status=wide(error);
                return;
            }
        }
        if(!instrumentEngine().setTonePatch(pad,patch))return;
        markProjectDirty();
    }
    if(!performanceTrack)selectPad(pad);
    for(int display=0;display<2;++display)
        surface.bindDisplay(display,lab::DisplayModule::Tone,pad,0);
    surface.focusDisplay(0);
}

void applyToneModule(){
    const auto& binding=surface.displays[0];
    auto patch=instrumentEngine().tonePatch(binding.pad);
    if(!patch||toneModuleChoice<0)return;
    auto& slot=patch->slots[lab::toneSlotIdentity(*patch,binding.slot)];
    if(slot.type!=toneModuleChoice){
        slot=lab::defaultModularSlot(toneModuleChoice);
        for(auto& screen:surface.displays)screen.page=0;
        if(instrumentEngine().setTonePatch(binding.pad,patch))markProjectDirty();
    }
    toneModuleChoice=-1;
}

void chooseModularSource(lab::TonePatch patch,int pad){
    HMENU menu=CreatePopupMenu();
    AppendMenuW(menu,MF_STRING,1,L"Bibliothèque de samples…");
    AppendMenuW(menu,MF_STRING,2,L"Importer un WAV depuis ce PC…");
    AppendMenuW(menu,MF_STRING|(patch.modular.loop?MF_CHECKED:0)|(patch.source?0:MF_GRAYED),3,L"Boucler la source audio");
    AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
    const std::array<const wchar_t*,6> waves={L"Impact",L"Sinus",L"Triangle",L"Scie",L"Carré",L"Générateurs seuls"};
    for(int wave=0;wave<int(waves.size());++wave)
        AppendMenuW(menu,MF_STRING|(!patch.source&&!patch.modular.legacyFm&&patch.waveform==wave?MF_CHECKED:0),10+wave,waves[wave]);
    POINT point{};
    GetCursorPos(&point);
    const int command=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,point.x,point.y,0,window,nullptr);
    DestroyMenu(menu);
    if(command==1){showModularSourceBrowser();return;}
    if(command==2){
        const auto path=choose(false,false,library);
        if(path.empty())return;
        showModularSourceBrowser();
        injectModularSource(path);
        return;
    }
    if(command==3)patch.modular.loop=!patch.modular.loop;
    else if(command>=10&&command<16){
        patch.source.reset();patch.modular.legacyFm=false;patch.waveform=command-10;
    }else return;
    if(instrumentEngine().setTonePatch(pad,patch))markProjectDirty();
}

void toneAction(int display,int action){
    const auto& binding=surface.displays[display];
    auto patch=instrumentEngine().tonePatch(binding.pad);
    if(!patch||patch->instrument==lab::ToneInstrument::Ms1)return;
    auto& slot=patch->slots[lab::toneSlotIdentity(*patch,binding.slot)];
    if(display==0){
        if(action==0){showSurfaceTone();return;}
        if(action==1){
            chooseModularSource(*patch,binding.pad);
            return;
        }
        if(action==2){
            const int page=(binding.page+1)%lab::modularControlPages(slot.type);
            for(auto& screen:surface.displays)screen.page=page;
            return;
        }
    }else{
        if(action==0){toneModuleChoice=slot.type;surface.focusDisplay(1);return;}
        if(action==1&&slot.type)slot.bypass=!slot.bypass;
        if(action==2){selectToneSlot((binding.slot+1)%8,true);return;}
    }
    if(instrumentEngine().setTonePatch(binding.pad,patch))markProjectDirty();
}

void showSurfacePadPerform(int display){
    display=std::clamp(display,0,1);padMode=1;auto snapshot=engine.snapshot();const auto& sequence=snapshot.sequences[snapshot.sequence];const bool changed=sequence.sourcePad!=selected||sequence.mode==lab::PerformanceMode::Drum;engine.setMelodicSourcePad(selected);if(sequence.mode==lab::PerformanceMode::Drum)engine.setPerformanceMode(lab::PerformanceMode::Chromatic);surface.bindDisplay(display,lab::DisplayModule::PadPerform,selected);surface.focusDisplay(display);if(changed)markProjectDirty();status=L"Pad Notes — les 16 pads jouent le sample source à des hauteurs différentes.";
}

void showSurfaceChords(int display){
    if(performanceTrack){openPianoRoll();padMode=2;return;}
    const auto snapshot=engine.snapshot();
    if(snapshot.sequences[snapshot.sequence].mode==lab::PerformanceMode::Drum){
        engine.setMelodicSourcePad(selected);
        engine.setPerformanceMode(lab::PerformanceMode::Major);
        markProjectDirty();
    }
    if(padMode!=2&&!snapshot.arpeggiator)engine.setNoteRepeat(false);
    padMode=2;
    sequencerView=false;
    surface.bindDisplay(display,lab::DisplayModule::Chords);
    surface.focusDisplay(display);
    status=L"Chords — joue les pads. REC enregistre les accords avec NOTE REPEAT coupé.";
}

bool freeChordBank(const lab::SequenceData& sequence)const{return sequence.chords.bank==lab::ChordBank::Free;}

double chordRatio(const lab::SequenceData& sequence,int knob)const{
    const auto& settings=sequence.chords;
    if(knob==0)return int(settings.bank)/2.;
    const bool free=freeChordBank(sequence);
    if(knob==1)return free?sequence.rootNote/101.:(std::clamp(settings.tonic,12,84)-12)/72.;
    if(knob==2)return (free?sequence.mode==lab::PerformanceMode::Minor:settings.minor)?1.:0.;
    return !free&&settings.sevenths?1.:0.;
}

void setChordRatio(int knob,double ratio){
    const auto snapshot=engine.snapshot();
    const auto& sequence=snapshot.sequences[snapshot.sequence];
    auto settings=sequence.chords;
    ratio=std::clamp(ratio,0.,1.);
    if(knob==0){
        const auto bank=lab::ChordBank(int(std::lround(ratio*2)));
        if(bank==settings.bank)return;
        if(settings.isDefault()){
            settings.tonic=std::clamp(sequence.rootNote,12,84);
            settings.minor=sequence.mode==lab::PerformanceMode::Minor;
        }
        settings.bank=bank;
    }else if(freeChordBank(sequence)){
        if(knob==1)engine.setRootNote(int(std::lround(ratio*101)));
        else if(knob==2)engine.setPerformanceMode(ratio>=.5?lab::PerformanceMode::Minor:lab::PerformanceMode::Major);
        else return;
    }else if(knob==1)settings.tonic=12+int(std::lround(ratio*72));
    else if(knob==2)settings.minor=ratio>=.5;
    else settings.sevenths=ratio>=.5;
    engine.setChordSettings(settings);
    markProjectDirty();
}

std::wstring chordName(const lab::MelodyNotes& notes)const{
    if(notes[0]<0)return L"—";
    std::wstring name=pitchName(notes[0]);
    if(notes[2]<0)return name;
    const int third=notes[1]-notes[0],fifth=notes[2]-notes[0];
    if(fifth==6)return name+(notes[3]>=0?L"m7♭5":L"dim");
    if(third==3)name+=L"m";
    if(notes[3]>=0)name+=notes[3]-notes[0]==11?L"maj7":L"7";
    return name;
}

std::wstring chordPitches(const lab::MelodyNotes& notes)const{
    std::wstring label;
    for(int note:notes)if(note>=0){
        if(!label.empty())label+=L" ";
        label+=noteName(note);
    }
    return label;
}

void enterStepMode(){
    if(performanceTrack){openPianoRoll();return;}
    const auto snapshot=engine.snapshot();const auto& sequence=snapshot.sequences[snapshot.sequence];const bool fromKeyboard=melodicPadMode()&&sequence.mode!=lab::PerformanceMode::Drum;
    if(!fromKeyboard&&padMode!=3&&!snapshot.modular[selected]){engine.setPerformanceMode(lab::PerformanceMode::Drum);stepTrack=selected;}
    padMode=3;editStepPitch=stepDetails=false;for(int display=0;display<2;++display)surface.bindDisplay(display,lab::DisplayModule::Sequencer,0,0,display);const auto current=engine.snapshot();const auto mode=current.sequences[current.sequence].mode;
    if(current.sequences[current.sequence].mode!=sequence.mode)markProjectDirty();
    if(current.modular[stepTrack]){
        status=L"STEP · pad "+padName(stepTrack)+L" · saisie "+noteName(padEntryPitch(current,stepTrack));
        return;
    }
    status=mode==lab::PerformanceMode::Drum?L"Step — les 16 pads éditent la piste du pad "+padName(stepTrack)+L".":L"Step mélodique — les 16 pads éditent la note "+noteName(lab::sequencerNote(snapshot.sequences[snapshot.sequence],stepTrack))+L".";
}

void selectStepBar(int bar){
    const auto snapshot=engine.snapshot();const int maximum=std::max(0,snapshot.sequences[snapshot.sequence].bars-1);bar=std::clamp(bar,0,maximum);engine.setViewBar(bar);sequencerBar=bar;status=L"Step — mesure d'édition "+number(bar+1)+L" / "+number(maximum+1)+(stepFollow?L" · FOLLOW actif.":L" · transport indépendant.");
}

void selectStepTrack(int track){
    track=std::clamp(track,0,lab::Pads-1);
    selectTrack(track);
    const auto snapshot=engine.snapshot();
    if(pianoOpen()){
        pianoSelectedStep=pianoSelectedPitch=-1;
        pianoGrabbed=false;
        if(!snapshot.modular[track]&&snapshot.sequences[snapshot.sequence].sourcePad!=track){
            engine.setMelodicSourcePad(track);
            markProjectDirty();
        }
    }else if(usePadRows(snapshot))selectPad(track);
    status=L"Piste "+number(track+1)+L" · mesure "+number(snapshot.viewBar+1)+L".";
}

#include "piano_roll.inc"
#include "tracks_ui.inc"
#include "arpeggiator_ui.inc"
#include "crossfade_ui.inc"

void copyCurrentBar(){const auto snapshot=engine.snapshot();copiedBarSequence=snapshot.sequence;copiedBar=snapshot.viewBar;status=L"Mesure "+number(copiedBar+1)+L" du pattern "+number(copiedBarSequence+1)+L" copiée (16 pistes + Events).";}
void pasteCurrentBar(){const auto snapshot=engine.snapshot();if(copiedBarSequence<0||!engine.copyBar(copiedBarSequence,copiedBar,snapshot.sequence,snapshot.viewBar)){status=L"Aucune mesure valide à coller.";return;}markProjectDirty();status=L"Mesure collée vers "+number(snapshot.viewBar+1)+L" · notes et Events conservés.";}
void duplicateCurrentBar(){const auto snapshot=engine.snapshot();const int destination=snapshot.viewBar+1;if(destination>=lab::MaxBars){status=L"La mesure 4 ne peut pas être dupliquée plus loin.";return;}if(engine.copyBar(snapshot.sequence,snapshot.viewBar,snapshot.sequence,destination)){engine.setSequenceBars(std::max(snapshot.sequences[snapshot.sequence].bars,destination+1));selectStepBar(destination);markProjectDirty();status=L"Mesure dupliquée vers "+number(destination+1)+L".";}}
void clearCurrentBar(){const auto snapshot=engine.snapshot();if(engine.clearBar(snapshot.sequence,snapshot.viewBar)){markProjectDirty();status=L"Mesure "+number(snapshot.viewBar+1)+L" effacée sur les 16 pistes.";}}

void showSurfaceNextSequence(int display){
    display=std::clamp(display,0,1);surface.bindDisplay(display,lab::DisplayModule::NextSequence);surface.focusDisplay(display);status=L"Next Sequence — les pads 1 à 16 sélectionnent ou mettent en attente une séquence.";
}

void showSurfacePrograms(int display=0){
    const auto snapshot=engine.snapshot();programSelected=std::clamp(snapshot.sequences[snapshot.sequence].program,0,lab::Programs-1);
    for(int screen=0;screen<lab::SurfaceDisplays;++screen)surface.bindDisplay(screen,lab::DisplayModule::Programs,0,0,screen);
    surface.focusDisplay(programSelected/8);
    status=L"Program Manager — un Program contient les 16 samples et leurs réglages ; le Pattern ne contient plus que les événements.";
}

void assignSelectedProgram(){
    const auto snapshot=engine.snapshot();if(programSelected<0||programSelected>=lab::Programs||!snapshot.programs[programSelected].used){status=L"Program vide — crée ou duplique d'abord un Program.";return;}
    if(engine.assignProgramToSequence(snapshot.sequence,programSelected)){markProjectDirty();status=L"Pattern "+number(snapshot.sequence+1)+L" relié à "+wide(snapshot.programs[programSelected].name)+L".";}
}

void createSurfaceProgram(bool duplicate,lab::ProgramType type=lab::ProgramType::Drum){
    const auto snapshot=engine.snapshot();
    int created=duplicate?engine.duplicateProgram(programSelected):engine.createProgram(
        type==lab::ProgramType::Drum?"Drum Program "+std::to_string(programSelected+1):"",type);
    if(created<0){status=duplicate?L"Duplication impossible : aucun slot libre ou sample source introuvable.":L"Les 16 slots de Programs sont occupés.";return;}
    programSelected=created;engine.assignProgramToSequence(snapshot.sequence,created);markProjectDirty();surface.focusDisplay(created/8);
    const auto updated=engine.snapshot();
    if(!duplicate&&type==lab::ProgramType::Keygroup&&updated.program==created){
        engine.setRootNote(60);
        selectKeyZone(0);
        showSurfaceKeygroups();
        return;
    }
    status=(duplicate?L"Program dupliqué et assigné : ":L"Nouveau Program assigné : ")+wide(updated.programs[created].name)+L".";
    if(updated.program!=created)status+=L" Activation à la fin de la boucle.";
}

void deleteSurfaceProgram(){
    const auto snapshot=engine.snapshot();if(engine.deleteProgram(programSelected)){markProjectDirty();status=L"Program supprimé.";for(int i=0;i<lab::Programs;++i)if(engine.snapshot().programs[i].used){programSelected=i;break;}}
    else status=L"Suppression refusée : ce Program est actif ou encore référencé par un Pattern.";
}

void showSurfaceSong(int display){
    display=std::clamp(display,0,1);surface.bindDisplay(display,lab::DisplayModule::Song);surface.focusDisplay(display);auto snapshot=engine.snapshot();songSelected=std::clamp(songSelected,0,std::max(0,snapshot.songLength-1));status=L"Song Editor — choisis une séquence avec les pads, règle Repeat puis ajoute-la.";
}

void openPerformancePage(lab::DisplayModule module){
    const int display=surface.focusedDisplay;
    surface.bindDisplay(display,module);
    if(module==lab::DisplayModule::Swing)status=L"SWING · P1 règle la mesure du décalage. 50 % est droit.";
}

bool validMacroTarget(const lab::Snapshot& snapshot,const MacroTarget& target)const{
    return target.pad>=0&&target.slot>=0&&target.parameter>=0&&
        target.parameter<lab::insertParameterCount(snapshot.edits[target.pad].inserts[target.slot].effect);
}

void showMacros(int display){
    surface.bindDisplay(display,lab::DisplayModule::Macros,0,0,selectedMacro/4);
    surface.focusDisplay(display);
    status=L"MACROS · choisis M1–M8, puis LIER FX ou MIDI LEARN.";
}

void startMacroLearn(int macro){
    midiLearnTarget=midiLearnPad=midiLearnCommand=lpdLearnPad=-1;
    lpdLearnKnob=macro;
    status=L"MIDI LEARN M"+number(macro+1)+L" · tourne le potentiomètre du LPD8.";
}

void assignMacro(int macro){
    const auto snapshot=engine.snapshot();
    MacroTarget target{lastEffectPad,lastEffectSlot,lastEffectParameter};
    if(!validMacroTarget(snapshot,target)){
        status=L"Ouvre PERFORM / FX et tourne le paramètre à assigner, puis reviens dans MACROS.";
        return;
    }
    target.value=snapshot.edits[target.pad].inserts[target.slot].parameters[target.parameter];
    macroTargets[macro]=target;
    saveLpdProfile();
    status=L"M"+number(macro+1)+L" liée au dernier paramètre FX modifié.";
}

void moveMacroDrag(int y){
    const int delta=(macroDragY-y)/3;
    if(!delta)return;
    macroDragY-=delta*3;
    setMacroValue(macroDrag,macroTargets[macroDrag].value+delta*.01);
}

void showSampler(){
    surface.bindDisplay(surface.focusedDisplay,lab::DisplayModule::Sampler);
    status=L"SAMPLER · choisis une entrée audio, enregistre puis sauve la prise ou charge-la sur le pad actif.";
}

std::wstring inputDeviceName()const{
    WAVEINCAPSW caps{};
    return inputId!=WAVE_MAPPER&&waveInGetDevCapsW(inputId,&caps,sizeof(caps))==MMSYSERR_NOERROR
        ?caps.szPname:L"Entrée Windows par défaut";
}

void runSamplerAction(int action){
    if(action==0){
        if(waveInput.recording()){status=L"Arrête la prise avant de changer d'entrée.";return;}
        HMENU menu=CreatePopupMenu();
        if(!menu)return;
        AppendMenuW(menu,MF_STRING,1,L"Entrée Windows par défaut");
        for(UINT index=0;index<waveInGetNumDevs();++index){
            WAVEINCAPSW caps{};
            if(waveInGetDevCapsW(index,&caps,sizeof(caps))==MMSYSERR_NOERROR)
                AppendMenuW(menu,MF_STRING,index+2,caps.szPname);
        }
        POINT point;GetCursorPos(&point);
        const int choice=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY,point.x,point.y,0,window,nullptr);
        DestroyMenu(menu);
        if(choice)inputId=choice==1?WAVE_MAPPER:UINT(choice-2);
        return;
    }
    if(action==1){
        if(waveInput.recording()){
            waveInput.stop(window);
            status=L"Prise terminée. Sauve le WAV ou charge-le sur un pad.";
            return;
        }
        if(waveInput.frames()>0&&MessageBoxW(window,L"Remplacer la prise en mémoire ?",L"Sampler",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES)return;
        const auto result=waveInput.start(window,inputId);
        if(result==MMSYSERR_NOERROR)status=L"Enregistrement audio en cours.";
        else{
            wchar_t message[256]{};
            waveInGetErrorTextW(result,message,UINT(std::size(message)));
            status=L"Entrée audio indisponible : "+std::wstring(message);
        }
        return;
    }
    if(waveInput.recording()){status=L"Arrête la prise avant de la sauvegarder.";return;}
    std::string error;
    const auto file=engine.saveInputCapture(waveInput.data(),waveInput.channelCount(),(library/L"Enregistrements").u8string(),error);
    if(file.empty()){status=wide(error);return;}
    if(action==3){
        if(!engine.load(selected,file,error,true)){status=wide(error);return;}
        markProjectDirty();
        status=L"Prise chargée sur le pad "+padName(selected)+L".";
    }else status=L"WAV enregistré dans samples / Enregistrements.";
}

void showLooper(){
    const int display=surface.focusedDisplay;
    surface.bindDisplay(display,lab::DisplayModule::Looper);
    status=L"LOOPER · P1 choisit 1–4 mesures. REC capture la sortie de LABS ONE au prochain début de mesure.";
}

void runLooperAction(int action){
    using Capture=lab::LoopCaptureState;
    const auto info=engine.loopCaptureInfo();
    if(action==0||action==1){
        if(info.state==Capture::Ready&&action==0&&
           MessageBoxW(window,L"Remplacer la prise en mémoire ?",L"Looper",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES)return;
        if(info.state==Capture::Armed||info.state==Capture::Recording){
            engine.cancelLoopCapture();status=L"Capture annulée.";return;
        }
        if(!audio.running){status=L"Active la sortie audio avant d'enregistrer le Looper.";return;}
        std::string error;
        if(!engine.armLoopCapture(looperBars,action==1,error)){status=wide(error);return;}
        if(!engine.snapshot().playing)engine.setPlaying(true);
        status=L"Capture armée pour le prochain début de mesure.";
    }else if(action==2){
        looperReverse=!looperReverse;
    }else{
        std::string error;
        const auto file=engine.saveLoopCapture((library/L"Enregistrements").u8string(),looperReverse,error);
        if(file.empty()){status=wide(error);return;}
        status=L"Boucle WAV enregistrée dans samples / Enregistrements.";
    }
}

void showVariation(){
    const auto snapshot=engine.snapshot();
    variationSource=snapshot.sequence;
    variationDestination=(variationSource+1)%lab::Sequences;
    variationFills=1;
    openPerformancePage(lab::DisplayModule::Variation);
    status=L"VARIATION · P1 choisit la destination, P2 la piste, P3 le nombre d'ajouts. GÉNÉRER préserve la source.";
}

void generateVariation(){
    if(variationDestination==variationSource){
        status=L"VARIATION · choisis une destination différente de la source.";
        return;
    }
    const auto snapshot=engine.snapshot();
    if(snapshot.sequences[variationSource].mode!=lab::PerformanceMode::Drum){
        status=L"VARIATION · sélectionne un pattern en mode Drum.";
        return;
    }
    const auto message=L"Remplacer le pattern "+number(variationDestination+1)+L" par une variation du pattern "+number(variationSource+1)+L" ?";
    if(MessageBoxW(window,message.c_str(),L"Créer une variation",MB_YESNO|MB_DEFBUTTON2|MB_ICONQUESTION)!=IDYES)return;
    if(!engine.createDrumVariation(variationSource,variationDestination,stepTrack,variationFills,GetTickCount())){
        status=L"VARIATION · destination en cours de lecture ou aucun contretemps libre sur la piste.";
        return;
    }
    markProjectDirty();
    status=L"Variation enregistrée dans le pattern "+number(variationDestination+1)+L" · sélectionne-le pour écouter.";
}

Box surfaceStepCell(int display,int step)const{
    return {surfaceX(display)+14+(step%8)*65,SurfaceY+53+(step/8)*78,59,70};
}

lab::DisplayBinding stepEventBinding()const{
    return {lab::DisplayModule::Sequencer,stepTrack,eventStep,0,false};
}

bool isSurfacePerformancePage(lab::DisplayModule module)const{
    return module==lab::DisplayModule::Macros||module==lab::DisplayModule::NoteRepeat||
           module==lab::DisplayModule::FixedVelocity||module==lab::DisplayModule::Swing||
           module==lab::DisplayModule::Variation||module==lab::DisplayModule::Looper||module==lab::DisplayModule::Sampler;
}

void showSurfaceEvents(int display){
    display=std::clamp(display,0,1);padMode=3;surface.bindDisplay(display,lab::DisplayModule::Events,stepTrack,eventStep);surface.focusDisplay(display);status=L"Événements — choisis un step avec les pads, puis règle Velocity, Probability, Ratchet et Length avec P1–P4.";
}

int surfaceEventPitch(const lab::Snapshot& snapshot,const lab::DisplayBinding& binding,int absolute)const{
    const auto& sequence=snapshot.sequences[snapshot.sequence];
    const int selected=lab::sequencerNote(sequence,std::clamp(binding.pad,0,lab::Pads-1));
    return binding.module==lab::DisplayModule::Sequencer||sequence.melodyEvent(absolute,selected)?selected:sequence.melody[absolute];
}

lab::StepEvent surfaceStepEvent(const lab::Snapshot& snapshot,const lab::DisplayBinding& binding)const{
    const auto& sequence=snapshot.sequences[snapshot.sequence];
    const int absolute=snapshot.viewBar*lab::Steps+std::clamp(binding.slot,0,lab::Steps-1);
    if(usePadRows(snapshot))return sequence.drumEvents[std::clamp(binding.pad,0,lab::Pads-1)][absolute];
    const auto* event=sequence.melodyEvent(absolute,surfaceEventPitch(snapshot,binding,absolute));
    return event?*event:lab::StepEvent{};
}

double surfaceEventRatio(const lab::StepEvent& event,int knob)const{
    if(knob==0)return (event.velocity-1)/126.;if(knob==1)return event.probability/100.;if(knob==2)return (event.ratchet-1)/7.;return (event.length-1)/15.;
}

Box stepDetailsBox()const{return {surfaceX(1)+14,SurfaceY+224,128,26};}
Box stepGrooveBox()const{return {surfaceX(1)+410,SurfaceY+224,128,26};}

double stepBasicRatio(const lab::Snapshot& snapshot,int knob)const{
    const auto& sequence=snapshot.sequences[snapshot.sequence];
    if(knob==0)return eventStep/15.;
    if(knob==1)return surfaceEventRatio(surfaceStepEvent(snapshot,stepEventBinding()),0);
    if(knob==2)return sequence.tracks[usePadRows(snapshot)?stepTrack:sequence.sourcePad].level;
    return (sequence.swing-50)/25.;
}

void setStepBasicRatio(int knob,double ratio){
    ratio=std::clamp(ratio,0.,1.);
    const auto snapshot=engine.snapshot();
    const auto& sequence=snapshot.sequences[snapshot.sequence];
    if(knob==0){eventStep=int(std::lround(ratio*15));return;}
    if(knob==1){setSurfaceEventRatio(1,0,ratio);return;}
    if(knob==2)engine.setTrackLevel(usePadRows(snapshot)?stepTrack:sequence.sourcePad,ratio);
    else engine.setSequenceSwing(50+int(std::lround(ratio*25)));
    markProjectDirty();
}

void cycleStepGroove(){
    const auto snapshot=engine.snapshot();
    const int swing=snapshot.sequences[snapshot.sequence].swing;
    const std::array<int,4> presets={50,55,60,67};
    const auto next=std::upper_bound(presets.begin(),presets.end(),swing);
    engine.setSequenceSwing(next==presets.end()?presets.front():*next);
    markProjectDirty();
}

void setSurfaceEventRatio(int display,int knob,double ratio){
    auto binding=surface.displays[display];
    const bool direct=binding.module==lab::DisplayModule::Sequencer&&display==1;
    if(direct)binding=stepEventBinding();
    else if(binding.module!=lab::DisplayModule::Events)return;
    const auto snapshot=engine.snapshot();
    const auto& sequence=snapshot.sequences[snapshot.sequence];
    const int absolute=snapshot.viewBar*lab::Steps+binding.slot;
    const int track=std::clamp(binding.pad,0,lab::Pads-1);
    const bool melodic=!usePadRows(snapshot);
    const int note=melodic?surfaceEventPitch(snapshot,binding,absolute):-1;
    if(direct&&!(melodic?sequence.melodyEvent(absolute,note)!=nullptr:sequence.drum[track][absolute])){
        status=L"STEP · sélectionne un pas actif pour modifier ses paramètres.";
        return;
    }
    auto event=surfaceStepEvent(snapshot,binding);
    ratio=std::clamp(ratio,0.,1.);
    if(editStepPitch&&knob==0&&!melodic){
        if(engine.setPadStepPitch(track,absolute,int(std::lround(ratio*127))))markProjectDirty();
        return;
    }
    if(knob==0)event.velocity=1+int(std::lround(ratio*126));
    else if(knob==1)event.probability=int(std::lround(ratio*100));
    else if(knob==2)event.ratchet=1+int(std::lround(ratio*7));
    else event.length=1+int(std::lround(ratio*15));
    engine.setStepEvent(track,absolute,event,melodic,note);
    markProjectDirty();
}

struct ListEditItem {bool melodic=false;int track=0,step=0,note=-1;lab::StepEvent event{};};

std::wstring listEditTimeText(int step)const{return number(step/lab::Steps+1)+L":"+number((step%lab::Steps)/4+1)+L":"+number(step%4+1);}

std::vector<ListEditItem> listEditItems(const lab::Snapshot& snapshot)const{
    std::vector<ListEditItem> items;const auto& sequence=snapshot.sequences[snapshot.sequence];const int total=sequence.bars*lab::Steps;
    for(int step=0;step<total;++step){
        for(int track=0;track<lab::Pads;++track)if(sequence.drum[track][step])items.push_back({false,track,step,-1,sequence.drumEvents[track][step]});
        sequence.forMelodyNotes(step,[&](int note,const lab::StepEvent& event){
            items.push_back({true,sequence.sourcePad,step,note,event});
        });
    }
    return items;
}

bool currentListEditItem(const lab::Snapshot& snapshot,ListEditItem& item)const{
    const auto items=listEditItems(snapshot);if(items.empty())return false;item=items[std::clamp(listEditRow,0,int(items.size())-1)];return true;
}

void selectListEditEvent(bool melodic,int track,int step,int note=-1){
    const auto items=listEditItems(engine.snapshot());for(int index=0;index<int(items.size());++index)if(items[index].melodic==melodic&&items[index].track==track&&items[index].step==step&&(!melodic||note<0||items[index].note==note)){listEditRow=index;return;}listEditRow=std::clamp(listEditRow,0,std::max(0,int(items.size())-1));
}

void moveListEditSelection(int delta){const auto items=listEditItems(engine.snapshot());if(items.empty())listEditRow=0;else listEditRow=std::clamp(listEditRow+(delta>0?1:-1),0,int(items.size())-1);}

void showSurfaceListEdit(){
    for(int display=0;display<lab::SurfaceDisplays;++display)surface.bindDisplay(display,lab::DisplayModule::ListEdit,0,0,display);
    const auto items=listEditItems(engine.snapshot());listEditRow=std::clamp(listEditRow,0,std::max(0,int(items.size())-1));surface.focusDisplay(0);status=L"List Edit — tous les événements du pattern ; écran A : Time/Pad-Note, écran B : Length/Velocity/Probability/Ratchet.";
}

void selectListEditTrack(int track){
    const auto items=listEditItems(engine.snapshot());for(int index=0;index<int(items.size());++index)if(!items[index].melodic&&items[index].track==track){listEditRow=index;selectTrack(track);status=L"List Edit — premier événement de la piste "+number(track+1)+L" sélectionné.";return;}status=L"List Edit — aucun événement sur la piste "+number(track+1)+L".";
}

void insertListEditEvent(){
    const auto snapshot=engine.snapshot();const auto& sequence=snapshot.sequences[snapshot.sequence];ListEditItem current;const bool has=currentListEditItem(snapshot,current);const bool melodic=has?current.melodic:sequence.mode!=lab::PerformanceMode::Drum;const int trackOrNote=has?(melodic?current.note:current.track):(melodic?lab::sequencerNote(sequence,stepTrack):stepTrack);const int total=sequence.bars*lab::Steps,start=has?(current.step+1)%total:snapshot.viewBar*lab::Steps+eventStep;
    for(int offset=0;offset<total;++offset){const int step=(start+offset)%total;if(engine.insertStepEvent(trackOrNote,step,melodic)){markProjectDirty();selectListEditEvent(melodic,melodic?sequence.sourcePad:trackOrNote,step,melodic?trackOrNote:-1);status=L"List Edit — événement inséré au step "+number(step+1)+L".";return;}}
    status=L"List Edit — aucun emplacement libre pour cet événement.";
}

void deleteListEditEvent(){
    const auto snapshot=engine.snapshot();ListEditItem item;if(!currentListEditItem(snapshot,item)){status=L"List Edit — aucun événement à supprimer.";return;}if(engine.deleteStepEvent(item.track,item.step,item.melodic,item.note)){markProjectDirty();const auto remaining=listEditItems(engine.snapshot());listEditRow=std::clamp(listEditRow,0,std::max(0,int(remaining.size())-1));status=L"List Edit — événement supprimé.";}
}

double listEditRatio(const lab::Snapshot& snapshot,int display,int knob)const{
    ListEditItem item;if(!currentListEditItem(snapshot,item))return 0.;const auto& sequence=snapshot.sequences[snapshot.sequence];if(display==0){if(knob==0)return item.step/double(std::max(1,sequence.bars*lab::Steps-1));if(knob==1)return (item.melodic?item.note:item.track)/double(item.melodic?127:lab::Pads-1);if(knob==2){const auto count=listEditItems(snapshot).size();return count>1?listEditRow/double(count-1):0.;}return 0.;}if(knob==0)return (item.event.length-1)/15.;if(knob==1)return (item.event.velocity-1)/126.;if(knob==2)return item.event.probability/100.;return (item.event.ratchet-1)/7.;
}

void setListEditRatio(int display,int knob,double ratio){
    auto snapshot=engine.snapshot();ListEditItem item;if(!currentListEditItem(snapshot,item))return;ratio=std::clamp(ratio,0.,1.);const auto& sequence=snapshot.sequences[snapshot.sequence];
    if(display==0){if(knob==2){const auto count=listEditItems(snapshot).size();listEditRow=count?std::clamp(int(std::lround(ratio*(count-1))),0,int(count)-1):0;return;}if(knob>1)return;const int destinationStep=knob==0?std::clamp(int(std::lround(ratio*(sequence.bars*lab::Steps-1))),0,sequence.bars*lab::Steps-1):item.step;const int destination=knob==1?std::clamp(int(std::lround(ratio*(item.melodic?127:lab::Pads-1))),0,item.melodic?127:lab::Pads-1):(item.melodic?item.note:item.track);if(engine.moveStepEvent(item.track,item.step,destination,destinationStep,item.melodic,item.note)){markProjectDirty();selectListEditEvent(item.melodic,item.melodic?item.track:destination,destinationStep,item.melodic?destination:-1);}else status=L"List Edit — destination déjà occupée.";return;}
    auto event=item.event;if(knob==0)event.length=1+int(std::lround(ratio*15));else if(knob==1)event.velocity=1+int(std::lround(ratio*126));else if(knob==2)event.probability=int(std::lround(ratio*100));else event.ratchet=1+int(std::lround(ratio*7));engine.setStepEvent(item.track,item.step,event,item.melodic,item.note);markProjectDirty();
}

void showSurfaceColorEditor(){
    const auto snapshot=engine.snapshot();colorSelection=snapshot.edits[std::clamp(selected,0,lab::Pads-1)].color;
    for(int display=0;display<lab::SurfaceDisplays;++display)surface.bindDisplay(display,lab::DisplayModule::ColorEditor,0,0,display);
    surface.focusDisplay(0);status=L"Couleurs des pads — choisis une couleur puis un pad ; les modes Empty, Pad Off et Pad On appartiennent au Program actif.";
}

void applySurfaceColor(int pad){
    pad=std::clamp(pad,0,lab::Pads-1);selectPad(pad);engine.setProgramPadColor(pad,colorSelection,colorAllPads);markProjectDirty();status=colorAllPads?L"Color Editor — couleur appliquée aux seize pads.":L"Color Editor — couleur appliquée au pad "+padName(pad)+L".";
}

void showSurfaceEditOperations(){
    const auto snapshot=engine.snapshot();editSourcePad=std::clamp(selected,0,lab::Pads-1);editDestinationPad=editSourcePad<lab::Pads-1?editSourcePad+1:0;editPadRole=0;
    eraseSequence=snapshot.sequence;eraseTrack=std::clamp(stepTrack,0,lab::Pads-1);eraseStartStep=snapshot.viewBar*lab::Steps;eraseEndStep=std::min(snapshot.sequences[eraseSequence].bars*lab::Steps-1,eraseStartStep+lab::Steps-1);
    for(int display=0;display<lab::SurfaceDisplays;++display)surface.bindDisplay(display,lab::DisplayModule::EditOperations,0,0,display);
    surface.focusDisplay(0);status=L"Édition — écran A : Copy/Delete Pad · écran B : Erase Notes par séquence, piste et plage.";
}

void selectEditOperationPad(int pad){
    pad=std::clamp(pad,0,lab::Pads-1);if(editPadRole==0)editSourcePad=pad;else editDestinationPad=pad;selectPad(pad);
    status=L"Édition pad — "+std::wstring(editPadRole?L"destination ":L"source ")+padName(pad)+L" sélectionnée.";
}

double editOperationRatio(const lab::Snapshot& snapshot,int display,int knob)const{
    if(display==0){if(knob==0)return editSourcePad/double(lab::Pads-1);if(knob==1)return editDestinationPad/double(lab::Pads-1);if(knob==2)return editPadRole?1.:0.;return 0.;}
    const int sequence=std::clamp(eraseSequence,0,lab::Sequences-1),total=std::max(1,snapshot.sequences[sequence].bars*lab::Steps);
    if(knob==0)return sequence/double(lab::Sequences-1);if(knob==1)return eraseTrack/double(lab::Pads-1);if(knob==2)return eraseStartStep/double(std::max(1,total-1));return eraseEndStep/double(std::max(1,total-1));
}

void setEditOperationRatio(int display,int knob,double ratio){
    ratio=std::clamp(ratio,0.,1.);const auto snapshot=engine.snapshot();
    if(display==0){if(knob==0)editSourcePad=std::clamp(int(std::lround(ratio*(lab::Pads-1))),0,lab::Pads-1);else if(knob==1)editDestinationPad=std::clamp(int(std::lround(ratio*(lab::Pads-1))),0,lab::Pads-1);else if(knob==2)editPadRole=ratio>=.5?1:0;selectPad(editPadRole?editDestinationPad:editSourcePad);return;}
    if(knob==0)eraseSequence=std::clamp(int(std::lround(ratio*(lab::Sequences-1))),0,lab::Sequences-1);else if(knob==1)eraseTrack=std::clamp(int(std::lround(ratio*(lab::Pads-1))),0,lab::Pads-1);
    const int total=std::max(1,snapshot.sequences[eraseSequence].bars*lab::Steps);eraseStartStep=std::clamp(eraseStartStep,0,total-1);eraseEndStep=std::clamp(eraseEndStep,eraseStartStep,total-1);
    if(knob==2){eraseStartStep=std::clamp(int(std::lround(ratio*(total-1))),0,total-1);eraseEndStep=std::max(eraseEndStep,eraseStartStep);}else if(knob==3)eraseEndStep=std::clamp(int(std::lround(ratio*(total-1))),eraseStartStep,total-1);
}

void copyEditPad(){
    if(editSourcePad==editDestinationPad){status=L"Copy Pad — la source et la destination sont identiques.";return;}const auto snapshot=engine.snapshot();
    if(snapshot.modular[editDestinationPad]||!snapshot.paths[editDestinationPad].empty()){const auto question=L"Le pad "+padName(editDestinationPad)+L" contient déjà un son.\n\nLe remplacer par une copie complète du pad "+padName(editSourcePad)+L" ?";if(MessageBoxW(window,question.c_str(),L"Copier le pad",MB_YESNO|MB_ICONWARNING)!=IDYES)return;}
    std::string error;if(!engine.copyProgramPad(editSourcePad,editDestinationPad,error)){MessageBoxW(window,wide(error).c_str(),L"Copier le pad",MB_OK|MB_ICONINFORMATION);return;}markProjectDirty();selectPad(editDestinationPad);status=L"Copy Pad — "+padName(editSourcePad)+L" copié vers "+padName(editDestinationPad)+L" (samples, couches, Pad Edit et FX).";
}

void deleteEditPad(){
    const int pad=editPadRole?editDestinationPad:editSourcePad;const auto question=L"Supprimer le contenu et les réglages du pad "+padName(pad)+L" ?\n\nLes steps du pattern ne seront pas modifiés.";if(MessageBoxW(window,question.c_str(),L"Effacer le pad",MB_YESNO|MB_ICONWARNING)!=IDYES)return;
    if(engine.deleteProgramPad(pad)){markProjectDirty();status=L"Delete Pad — pad "+padName(pad)+L" vidé ; les patterns sont conservés.";}else status=L"Delete Pad — le pad "+padName(pad)+L" est déjà vide.";selectPad(pad);
}

void eraseEditNotes(){
    const auto snapshot=engine.snapshot();const auto& sequence=snapshot.sequences[eraseSequence];const bool melodic=sequence.mode!=lab::PerformanceMode::Drum;std::wstring scope=L"Séquence "+number(eraseSequence+1)+L" · "+(melodic?L"notes mélodiques":L"piste "+number(eraseTrack+1))+L"\nPlage "+listEditTimeText(eraseStartStep)+L" à "+listEditTimeText(eraseEndStep)+L"\n\nEffacer ces notes ?";
    if(MessageBoxW(window,scope.c_str(),L"Effacer les notes",MB_YESNO|MB_ICONWARNING)!=IDYES)return;const int erased=engine.eraseNotes(eraseSequence,eraseTrack,eraseStartStep,eraseEndStep);if(erased)markProjectDirty();status=L"Erase Notes — "+number(erased)+L" événement(s) effacé(s), sons et réglages de pads conservés.";
}

double surfaceColorRatio(const lab::Snapshot& snapshot,int display,int knob)const{
    const auto& info=snapshot.programs[snapshot.program];
    if(display==0){if(knob==0)return colorSelection/double(lab::PadColors-1);if(knob==1)return colorAllPads?1.:0.;if(knob==2)return int(info.emptyPadColor);return int(info.padOffColor);}
    if(knob==0)return int(info.padOnColor)/2.;if(knob==1)return selected/double(lab::Pads-1);if(knob==2)return snapshot.edits[selected].color/double(lab::PadColors-1);return 0.;
}

void setSurfaceColorRatio(int display,int knob,double ratio){
    ratio=std::clamp(ratio,0.,1.);auto snapshot=engine.snapshot();auto info=snapshot.programs[snapshot.program];
    if(display==0){
        if(knob==0){colorSelection=std::clamp(int(std::lround(ratio*(lab::PadColors-1))),0,lab::PadColors-1);return;}
        if(knob==1){colorAllPads=ratio>=.5;return;}
        if(knob==2)info.emptyPadColor=ratio>=.5?lab::EmptyPadColorMode::Dim:lab::EmptyPadColorMode::Off;
        else info.padOffColor=ratio>=.5?lab::PadOffColorMode::Dim:lab::PadOffColorMode::Off;
    }else{
        if(knob==0)info.padOnColor=lab::PadOnColorMode(std::clamp(int(std::lround(ratio*2)),0,2));
        else if(knob==1){selectPad(std::clamp(int(std::lround(ratio*(lab::Pads-1))),0,lab::Pads-1));return;}
        else if(knob==2){colorSelection=std::clamp(int(std::lround(ratio*(lab::PadColors-1))),0,lab::PadColors-1);applySurfaceColor(selected);return;}
        else return;
    }
    engine.setProgramColorModes(info.emptyPadColor,info.padOffColor,info.padOnColor);markProjectDirty();
}

double surfaceProgramRatio(const lab::PadEdit& edit,int page,int knob)const{
    if(page==0){if(knob==0)return edit.gain/2.;if(knob==1)return (edit.semitones+24.)/48.;if(knob==2)return edit.start;if(knob==3)return edit.end;}
    if(page==1){if(knob==0)return edit.attack;if(knob==1)return edit.decay;if(knob==2)return edit.sustain;if(knob==3)return edit.release;}
    if(page==2){if(knob==0)return edit.loopSync?1.:0.;if(knob==1)return (edit.sourceBpm-40.)/200.;}
    if(page==3){if(knob==0)return int(edit.samplePlay)/2.;if(knob==1)return int(edit.layerPlay)/2.;if(knob==2)return (edit.chokeGroup+1)/16.;if(knob==3)return edit.color/double(lab::PadColors-1);}
    return 0;
}

void setSurfaceProgramRatio(int display,int knob,double ratio){
    if(display<0||display>=lab::SurfaceDisplays||knob<0||knob>=lab::SurfaceQLinks)return;auto& binding=surface.displays[display];if(binding.module!=lab::DisplayModule::Sample)return;
    auto snapshot=engine.snapshot();const int pad=std::clamp(binding.pad,0,lab::Pads-1);auto edit=snapshot.edits[pad];ratio=std::clamp(ratio,0.,1.);
    if(binding.page==0){if(knob==0)edit.gain=ratio*2.;else if(knob==1)edit.semitones=std::round(ratio*48.)-24.;else if(knob==2)edit.start=std::min(ratio,edit.end-.001);else if(knob==3)edit.end=std::max(ratio,edit.start+.001);}
    else if(binding.page==1){if(knob==0)edit.attack=ratio;else if(knob==1)edit.decay=ratio;else if(knob==2)edit.sustain=ratio;else if(knob==3)edit.release=ratio;}
    else if(binding.page==2){if(knob==0)edit.loopSync=ratio>=.5;else if(knob==1)edit.sourceBpm=40.+std::round(ratio*200.);}
    else if(binding.page==3){if(knob==0)edit.samplePlay=lab::SamplePlayType(std::clamp(int(std::lround(ratio*2)),0,2));else if(knob==1)edit.layerPlay=lab::LayerPlayType(std::clamp(int(std::lround(ratio*2)),0,2));else if(knob==2)edit.chokeGroup=std::clamp(int(std::lround(ratio*16))-1,-1,15);else edit.color=std::clamp(int(std::lround(ratio*(lab::PadColors-1))),0,lab::PadColors-1);}
    else if(binding.page==4){const int layer=std::clamp(binding.slot,0,lab::PadLayers-1);const auto& item=snapshot.layers[pad][layer];if(knob==0)binding.slot=std::clamp(int(std::lround(ratio*(lab::PadLayers-1))),0,lab::PadLayers-1);else if(knob==1)engine.setLayerVelocityRange(pad,layer,1+int(std::lround(ratio*126)),item.velocityEnd);else if(knob==2)engine.setLayerVelocityRange(pad,layer,item.velocityStart,1+int(std::lround(ratio*126)));else engine.setLayerReverse(pad,layer,ratio>=.5);markProjectDirty();return;}
    engine.setEdit(pad,edit);markProjectDirty();
}

std::wstring surfaceProgramParameterName(int page,int knob)const{
    static const std::array<std::wstring,20> names={L"Volume",L"Pitch",L"Début",L"Fin",L"Attack",L"Decay",L"Sustain",L"Release",L"Loop Sync",L"BPM source",L"—",L"—",L"Lecture",L"Sélection couche",L"Choke groupe",L"Couleur pad",L"Couche",L"Vélocité min",L"Vélocité max",L"Reverse"};return names[std::clamp(page*4+knob,0,19)];
}

std::wstring surfaceProgramParameterValue(const lab::PadEdit& edit,int page,int knob,const lab::PadLayerInfo* layer=nullptr,int layerIndex=0)const{
    if(page==0){if(knob==0)return decimal(edit.gain*100,0)+L" %";if(knob==1)return (edit.semitones>=0?L"+":L"")+decimal(edit.semitones,0)+L" st";if(knob==2)return decimal(edit.start*100,1)+L" %";return decimal(edit.end*100,1)+L" %";}
    if(page==1){if(knob==0)return decimal(edit.attack*edit.attack*2000,0)+L" ms";if(knob==1)return decimal(edit.decay*edit.decay*2000,0)+L" ms";if(knob==2)return decimal(edit.sustain*100,0)+L" %";return decimal(edit.release*edit.release*4000,0)+L" ms";}
    if(page==2){if(knob==0)return edit.loopSync?L"ACTIF":L"ONE-SHOT";if(knob==1)return decimal(edit.sourceBpm,0)+L" BPM";return L"Non assigné";}
    if(page==3){if(knob==0)return std::array<std::wstring,3>{L"ONE SHOT",L"NOTE OFF",L"NOTE ON"}[int(edit.samplePlay)];if(knob==1)return std::array<std::wstring,3>{L"CYCLE",L"VÉLOCITÉ",L"ALÉATOIRE"}[int(edit.layerPlay)];if(knob==2)return edit.chokeGroup<0?L"AUCUN":number(edit.chokeGroup+1);return number(edit.color+1);}
    if(page==4&&layer){if(knob==0)return L"L"+number(layerIndex+1)+L" · "+wide(layer->name);if(knob==1)return number(layer->velocityStart);if(knob==2)return number(layer->velocityEnd);return layer->reverse?L"ACTIF":L"NORMAL";}
    return L"Non assigné";
}

void showSurfaceMidiControl(int display){
    display=std::clamp(display,0,1);surface.bindDisplay(display,lab::DisplayModule::MidiControl);surface.focusDisplay(display);
    status=L"MIDI Control — 16 knobs, 8×16 pads et commandes Maschine+ apprenables.";
}

std::wstring surfaceBrowserModeName(int mode)const{
    return mode==1?L"AUD AUTO":mode==2?L"AUD MAN":L"AUD OFF";
}

void auditionSurfaceBrowser(int display){
    display=std::clamp(display,0,lab::SurfaceDisplays-1);auto& browser=browsers[display];
    if(browser.selected<0||browser.selected>=int(browser.entries.size())||browser.entries[browser.selected].directory){engine.stopPreview();return;}
    std::string error;
    if(engine.preview(browser.entries[browser.selected].path.u8string(),error))status=L"Préécoute one-shot : "+browser.entries[browser.selected].path.filename().wstring();
    else status=L"Préécoute impossible : "+wide(error);
}

std::wstring surfaceBrowserPath(const BrowserState& browser)const{
    if(browser.external)return browser.directory.wstring();
    std::error_code error;auto relative=std::filesystem::relative(browser.directory,library,error);
    const auto name=library.filename().empty()?library.wstring():library.filename().wstring();
    if(error||relative.empty()||relative==L".")return name;
    return name+L" / "+relative.wstring();
}

void refreshSurfaceBrowser(int display,bool audition=false,const std::filesystem::path& highlight={}){
    display=std::clamp(display,0,lab::SurfaceDisplays-1);auto& browser=browsers[display];
    const auto previous=!highlight.empty()?highlight:browser.selected>=0&&browser.selected<int(browser.entries.size())?
        browser.entries[browser.selected].path:std::filesystem::path{};
    browser.entries.clear();std::error_code error;
    if(browser.directory.empty()||!std::filesystem::is_directory(browser.directory,error)||
       (!browser.external&&!lab::SampleLibrary(library).contains(browser.directory))){
        browser.external=false;
        browser.directory=library;
        error.clear();
    }
    for(std::filesystem::directory_iterator it(browser.directory,error),end;!error&&it!=end;it.increment(error)){
        if(lab::isLibraryInternal(it->path().filename()))continue;
        const auto type=it->symlink_status(error);
        if(error)break;
        const bool directory=std::filesystem::is_directory(type);
        if(!directory&&!(std::filesystem::is_regular_file(type)&&lab::isLibraryWave(it->path())))continue;
        browser.entries.push_back({it->path(),directory});
    }
    std::sort(browser.entries.begin(),browser.entries.end(),[](const auto& a,const auto& b){if(a.directory!=b.directory)return a.directory>b.directory;auto an=a.path.filename().wstring(),bn=b.path.filename().wstring();std::transform(an.begin(),an.end(),an.begin(),[](wchar_t c){return wchar_t(std::towlower(c));});std::transform(bn.begin(),bn.end(),bn.begin(),[](wchar_t c){return wchar_t(std::towlower(c));});return an<bn;});
    if(browser.entries.empty()){browser.selected=browser.scroll=0;engine.stopPreview();}
    else{
        const auto match=std::find_if(browser.entries.begin(),browser.entries.end(),[&](const auto& entry){return entry.path==previous;});
        if(match!=browser.entries.end())browser.selected=int(match-browser.entries.begin());
        browser.selected=std::clamp(browser.selected,0,int(browser.entries.size())-1);browser.scroll=std::clamp(browser.scroll,0,std::max(0,int(browser.entries.size())-5));if(browser.selected<browser.scroll)browser.scroll=browser.selected;if(browser.selected>=browser.scroll+5)browser.scroll=browser.selected-4;if(audition&&browser.auditionMode==1)auditionSurfaceBrowser(display);}
}

void moveSurfaceBrowserSelection(int display,int delta,bool wrap=false){
    auto& browser=browsers[std::clamp(display,0,lab::SurfaceDisplays-1)];if(browser.entries.empty()||!delta)return;
    const int previous=browser.selected;
    const int count=int(browser.entries.size());
    if(wrap)browser.selected=(browser.selected+delta%count+count)%count;
    else browser.selected=std::clamp(browser.selected+(delta>0?1:-1),0,count-1);
    if(browser.selected<browser.scroll)browser.scroll=browser.selected;if(browser.selected>=browser.scroll+5)browser.scroll=browser.selected-4;
    if(browser.selected!=previous&&browser.auditionMode==1)auditionSurfaceBrowser(display);
}

void moveSurfaceBrowserCategory(int display,int delta){
    display=std::clamp(display,0,lab::SurfaceDisplays-1);auto& browser=browsers[display];if(!delta)return;
    std::filesystem::path highlight;
    if(delta<0){
        if(!browser.external&&browser.directory==library)return;
        auto parent=browser.directory.parent_path();
        if(parent.empty()||parent==browser.directory)return;
        if(!browser.external&&!lab::SampleLibrary(library).contains(parent))return;
        highlight=browser.directory;
        browser.directory=std::move(parent);
    }else{
        if(browser.selected<0||browser.selected>=int(browser.entries.size())||!browser.entries[browser.selected].directory)return;
        browser.directory=browser.entries[browser.selected].path;
    }
    browser.selected=browser.scroll=0;engine.stopPreview();refreshSurfaceBrowser(display,true,highlight);status=L"Bibliothèque — "+surfaceBrowserPath(browser)+L".";
}

void loadSurfaceBrowserSelection(int display){
    display=std::clamp(display,0,lab::SurfaceDisplays-1);auto& browser=browsers[display];if(browser.entries.empty()){status=L"Bibliothèque — ce dossier est vide.";return;}
    if(browser.selected<0||browser.selected>=int(browser.entries.size()))return;if(browser.entries[browser.selected].directory){moveSurfaceBrowserCategory(display,1);return;}
    if(isModularSourceBrowser(display)){
        injectModularSource(browser.entries[browser.selected].path);
        return;
    }
    // The selected pad is the single load destination. A display may have
    // previously hosted Sequencer/Programs, whose bindings intentionally do
    // not follow pad selection; never reuse that stale display-local pad here.
    const int pad=std::clamp(selected,0,lab::Pads-1);surface.displays[display].pad=pad;std::string error;engine.stopPreview();const auto file=browser.entries[browser.selected].path;
    if(engine.load(pad,file.u8string(),error,true)){
        if(surface.displays[0].module==lab::DisplayModule::Keygroups){
            selectKeyZone(pad);
            status=L"Zone "+number(pad+1)+L" · "+file.filename().wstring();
        }else{
            selectPad(pad);
            status=L"Sample chargé sur le pad "+padName(pad)+L" sans modifier ses réglages : "+file.filename().wstring();
        }
        markProjectDirty();
    }
    else status=L"Chargement impossible : "+wide(error);
}

void showSurfaceBrowser(int display){
    display=std::clamp(display,0,lab::SurfaceDisplays-1);surface.bindDisplayToSelectedPad(display,lab::DisplayModule::Browser);auto& binding=surface.displays[display];binding.page=0;surface.focusDisplay(display);if(browsers[display].directory.empty())browsers[display].directory=library;refreshSurfaceBrowser(display,true);
    status=L"Bibliothèque — haut/bas : parcourir · droite/Enter : ouvrir ou charger · gauche : dossier parent.";
}

void closeSurfaceModule(){
    const int display=surface.focusedDisplay;
    const auto module=surface.displays[display].module;
    if(module==lab::DisplayModule::Tone&&toneModuleChoice>=0){toneModuleChoice=-1;return;}
    if(module==lab::DisplayModule::Tone||module==lab::DisplayModule::TonePicker){showSurfaceHome();return;}

    if(surface.displays[display].module==lab::DisplayModule::Browser){
        engine.stopPreview();
        if(isModularSourceBrowser(display)){surface.displays[display]=modularSourceReturn;return;}
        if(display==1&&surface.displays[0].module==lab::DisplayModule::Keygroups){
            const auto snapshot=engine.snapshot();
            if(snapshot.programs[snapshot.program].keyZones){showSurfaceKeygroups();return;}
        }
    }
    if(surface.displays[display].module!=lab::DisplayModule::Menu){showSurfaceMenu(display);status=L"Retour au menu de l'écran "+std::wstring(display?L"B.":L"A.");}
    else status=L"Retour — aucun écran enfant ouvert.";
}

void writeTrackAutomationPoint(int track){
    if(!automationWrite)return;auto snapshot=engine.snapshot();track=std::clamp(track,0,lab::Pads-1);
    const int step=snapshot.playing?snapshot.playBar*lab::Steps+std::max(0,snapshot.step):snapshot.viewBar*lab::Steps+std::clamp(eventStep,0,lab::Steps-1);
    const auto& value=snapshot.sequences[snapshot.sequence].tracks[track];const auto parameter=mixerParameter==0?lab::TrackAutomationParameter::Level:lab::TrackAutomationParameter::Pan;
    engine.setTrackAutomationPoint(track,step,parameter,mixerParameter==0?value.level:(value.pan+1.)*.5);markProjectDirty();
    status=L"AUTO WRITE · pattern "+number(snapshot.sequence+1)+L" · piste "+number(track+1)+L" · "+listEditTimeText(step)+L" · "+(mixerParameter==0?L"LEVEL":L"PAN");
}

void writeEffectAutomationPoint(int pad,int slot,int parameter,double ratio){
    lastEffectPad=pad;lastEffectSlot=slot;lastEffectParameter=parameter;for(auto& macro:macroTargets)if(macro.pad==pad&&macro.slot==slot&&macro.parameter==parameter)macro.value=ratio;if(!automationWrite)return;const auto snapshot=engine.snapshot();
    const int step=snapshot.playing?snapshot.playBar*lab::Steps+std::max(0,snapshot.step):snapshot.viewBar*lab::Steps+std::clamp(eventStep,0,lab::Steps-1);
    engine.setEffectAutomationPoint(pad,slot,parameter,step,ratio);markProjectDirty();status=L"AUTO FX · pattern "+number(snapshot.sequence+1)+L" · pad "+number(pad+1)+L" · slot "+number(slot+1)+L" · "+wide(lab::insertParameterName(snapshot.edits[pad].inserts[slot].effect,parameter));
}

void handleAutomationCommand(bool clear){
    const auto module=surface.displays[surface.focusedDisplay].module;if(clear&&module==lab::DisplayModule::Macros){
        const auto& macro=macroTargets[selectedMacro];
        if(validMacroTarget(engine.snapshot(),macro)){
            engine.clearEffectAutomation(macro.pad,macro.slot,macro.parameter);
            markProjectDirty();
            status=L"Automation de M"+number(selectedMacro+1)+L" effacée du pattern actif.";
        }
        return;
    }
    if(clear&&module==lab::DisplayModule::Inserts&&lastEffectPad>=0){engine.clearEffectAutomation(lastEffectPad,lastEffectSlot,lastEffectParameter);markProjectDirty();status=L"Automation du dernier paramètre FX touché effacée.";return;}
    if(clear){engine.clearTrackAutomation(stepTrack,mixerParameter==0?lab::TrackAutomationParameter::Level:lab::TrackAutomationParameter::Pan);markProjectDirty();status=L"Automation "+std::wstring(mixerParameter==0?L"LEVEL":L"PAN")+L" effacée pour la piste "+number(stepTrack+1)+L".";return;}
    automationWrite=!automationWrite;status=automationWrite?L"AUTO WRITE actif — LEVEL, PAN, paramètres FX et macros sont enregistrés par step.":L"AUTO WRITE arrêté — les automations restent lues.";
}

void setSurfaceQLink(int display,int knob,double ratio){
    if(display<0||display>=lab::SurfaceDisplays||knob<0||knob>=lab::SurfaceQLinks)return;
    auto& binding=surface.displays[display];ratio=std::clamp(ratio,0.,1.);if(binding.module==lab::DisplayModule::Sample){setSurfaceProgramRatio(display,knob,ratio);return;}
    if(binding.module==lab::DisplayModule::Sequencer&&display==1&&!stepDetails){
        setStepBasicRatio(knob,ratio);return;
    }
    if(binding.module==lab::DisplayModule::PerformanceTracks){engine.setBusLevel(knob,ratio);markProjectDirty();return;}
    if(binding.module==lab::DisplayModule::Crossfade&&knob==0){engine.setCrossfadePosition(ratio);markProjectDirty();return;}
    if(binding.module==lab::DisplayModule::Arpeggiator){const int index=display*4+knob;setArpKnob(index,int(std::lround(ratio*arpKnobLimit(index))));return;}
    if(binding.module==lab::DisplayModule::PianoRoll){
        setPianoRatio(instrumentEngine().snapshot(),knob,ratio);return;
    }
    if(binding.module==lab::DisplayModule::TonePicker){
        if(display==0)selectToneInstrument(int(std::lround(2*ratio)));
        else if(tonePresetCount()>0)tonePresetChoice=int(std::lround((tonePresetCount()-1)*ratio));
        return;
    }
    if(binding.module==lab::DisplayModule::Tone&&toneModuleChoice>=0){
        toneModuleChoice=int(std::lround((lab::ModularModuleCount-1)*ratio));
        return;
    }
    if(binding.module==lab::DisplayModule::Tone){
        auto patch=instrumentEngine().tonePatch(binding.pad);
        if(patch){
            if(patch->instrument==lab::ToneInstrument::Ms1){
                const int control=ms1Control(display,ms1Bank,knob);
                const int choices=ms1Choices(binding.slot,control);
                patch->ms1[binding.slot][control]=choices?std::round(ratio*choices)/choices:ratio;
                if(instrumentEngine().setTonePatch(binding.pad,patch))markProjectDirty();
                return;
            }
            auto& slot=patch->slots[lab::toneSlotIdentity(*patch,binding.slot)];
            const int control=display*4+knob;
            if(*lab::modularControlLabel(slot,binding.page,control)){
                lab::setModularControl(slot,binding.page,control,ratio);
                if(instrumentEngine().setTonePatch(binding.pad,patch))markProjectDirty();
            }
        }
        return;
    }
    if(binding.module==lab::DisplayModule::Keygroups){setKeyZoneRatio(knob,ratio);return;}
    if(binding.module==lab::DisplayModule::Events||(binding.module==lab::DisplayModule::Sequencer&&display==1)){
        setSurfaceEventRatio(display,knob,ratio);return;
    }
    if(binding.module==lab::DisplayModule::Macros){
        selectedMacro=binding.page*4+knob;setMacroValue(selectedMacro,ratio);return;
    }
    if(binding.module==lab::DisplayModule::Looper){if(knob==0)looperBars=1+int(std::lround(ratio*3));return;}
    if(binding.module==lab::DisplayModule::Swing){if(knob==0){engine.setSequenceSwing(50+int(std::lround(ratio*25)));markProjectDirty();}return;}
    if(binding.module==lab::DisplayModule::FixedVelocity){if(knob==0)fixedVelocity=int(std::lround(ratio*127));return;}
    if(binding.module==lab::DisplayModule::NoteRepeat){if(knob==0)engine.setRepeatDivision(4<<int(std::lround(ratio*3)));return;}
    if(binding.module==lab::DisplayModule::Variation){
        if(knob==0)variationDestination=int(std::lround(ratio*(lab::Sequences-1)));
        else if(knob==1)selectStepTrack(int(std::lround(ratio*(lab::Pads-1))));
        else if(knob==2)variationFills=1+int(std::lround(ratio*3));
        return;
    }
    if(binding.module==lab::DisplayModule::ListEdit){setListEditRatio(display,knob,ratio);return;}
    if(binding.module==lab::DisplayModule::ColorEditor){setSurfaceColorRatio(display,knob,ratio);return;}
    if(binding.module==lab::DisplayModule::EditOperations){setEditOperationRatio(display,knob,ratio);return;}
    if(binding.module==lab::DisplayModule::Tempo){if(knob==0)engine.setTempo(40.+ratio*200.);else if(knob==1)engine.setTempo(std::round((40.+ratio*200.)*10.)/10.);if(knob<2)markProjectDirty();return;}
    if(binding.module==lab::DisplayModule::Sequencer){auto snapshot=engine.snapshot();if(display==0&&knob==0)selectStepTrack(int(std::lround(ratio*15)));else if(display==0&&knob==1)selectStepBar(int(std::lround(ratio*(snapshot.sequences[snapshot.sequence].bars-1))));else if(display==0&&knob==2){engine.setSequenceBars(1+int(std::lround(ratio*3)));selectStepBar(std::min(snapshot.viewBar,int(std::lround(ratio*3))));markProjectDirty();}else if(display==0&&knob==3){recordQuantize=ratio<.333?4:ratio<.666?8:16;}return;}
    if(binding.module==lab::DisplayModule::Mixer){const int track=mixerTrackFor(display,knob);if(mixerParameter==0)engine.setTrackLevel(track,ratio);else engine.setTrackPan(track,ratio*2.-1.);markProjectDirty();writeTrackAutomationPoint(track);return;}
    if(binding.module==lab::DisplayModule::PadMixer){const int pad=padMixerPadFor(display,knob);if(padMixerParameter==0)engine.setPadLevel(pad,ratio*2.);else engine.setPadPan(pad,ratio*2.-1.);markProjectDirty();return;}
    if(binding.module==lab::DisplayModule::Chords){setChordRatio(knob,ratio);return;}
    if(binding.module==lab::DisplayModule::PadPerform){auto snapshot=engine.snapshot();if(knob==0)engine.setPerformanceMode(lab::PerformanceMode(std::clamp(int(std::lround(ratio*3)),0,3)));else if(knob==1)engine.setMelodicSourcePad(std::clamp(int(std::lround(ratio*15)),0,15));else if(knob==2)engine.setRootNote(24+std::clamp(int(std::lround(ratio*60)),0,60));else engine.setViewBar(std::clamp(int(std::lround(ratio*(snapshot.sequences[snapshot.sequence].bars-1))),0,snapshot.sequences[snapshot.sequence].bars-1));if(knob<3)markProjectDirty();return;}
    if(binding.module==lab::DisplayModule::NextSequence){auto snapshot=engine.snapshot();if(knob==0)engine.selectSequence(std::clamp(int(std::lround(ratio*15)),0,15));else if(knob==1)engine.setSequenceBars(1+std::clamp(int(std::lround(ratio*3)),0,3));else if(knob==2)engine.setViewBar(std::clamp(int(std::lround(ratio*(snapshot.sequences[snapshot.sequence].bars-1))),0,snapshot.sequences[snapshot.sequence].bars-1));else engine.setPerformanceMode(lab::PerformanceMode(std::clamp(int(std::lround(ratio*3)),0,3)));if(knob!=2)markProjectDirty();return;}
    if(binding.module==lab::DisplayModule::Song){auto snapshot=engine.snapshot();if(knob==0)songChoice=std::clamp(int(std::lround(ratio*15)),0,15);else if(knob==1)songRepeats=1+std::clamp(int(std::lround(ratio*127)),0,127);else if(knob==2)songSelected=std::clamp(int(std::lround(ratio*std::max(0,snapshot.songLength-1))),0,std::max(0,snapshot.songLength-1));return;}
    if(binding.module!=lab::DisplayModule::Inserts)return;
    auto s=engine.snapshot();const int pad=std::clamp(binding.pad,0,lab::Pads-1),slot=std::clamp(binding.slot,0,lab::InsertSlots-1);
    const int parameter=binding.parameterForKnob(knob);const auto effect=s.edits[pad].inserts[slot].effect;
    if(parameter>=0&&parameter<lab::insertParameterCount(effect)){engine.setInsertParameter(pad,slot,parameter,ratio);markProjectDirty();writeEffectAutomationPoint(pad,slot,parameter,ratio);}
}

void turnSurfaceQLink(int display,int knob,int delta){
    if(display<0||display>=lab::SurfaceDisplays||knob<0||knob>=lab::SurfaceQLinks||!delta)return;
    auto& binding=surface.displays[display];
    if(binding.module==lab::DisplayModule::Sequencer&&display==1&&!stepDetails){
        const auto snapshot=engine.snapshot();
        const std::array<double,4> increments={1./15.,1./126.,.01,1./25.};
        setStepBasicRatio(knob,stepBasicRatio(snapshot,knob)+delta*increments[knob]);
        return;
    }
    if(binding.module==lab::DisplayModule::PerformanceTracks){engine.setBusLevel(knob,engine.busLevels()[knob]+delta*.01);markProjectDirty();return;}
    if(binding.module==lab::DisplayModule::Crossfade&&knob==0){
        engine.setCrossfadePosition(engine.snapshot().crossfade.position+delta*.015);markProjectDirty();return;
    }
    if(binding.module==lab::DisplayModule::Arpeggiator){
        const auto snapshot=engine.snapshot();
        const int index=display*4+knob;
        setArpKnob(index,arpKnobValue(snapshot.sequences[snapshot.sequence].arp,index)+delta);return;
    }
    if(binding.module==lab::DisplayModule::PianoRoll){
        const auto snapshot=instrumentEngine().snapshot();
        setPianoRatio(snapshot,knob,pianoRatio(snapshot,knob)+double(delta)/pianoKnobSteps(snapshot,knob));
        return;
    }
    if(binding.module==lab::DisplayModule::TonePicker){moveToneChoice(display,delta);return;}
    if(binding.module==lab::DisplayModule::Tone&&toneModuleChoice>=0){
        toneModuleChoice=std::clamp(toneModuleChoice+delta,0,lab::ModularModuleCount-1);
        return;
    }
    if(binding.module==lab::DisplayModule::Tone){
        const auto patch=instrumentEngine().tonePatch(binding.pad);
        if(patch){
            if(patch->instrument==lab::ToneInstrument::Ms1){
                const int control=ms1Control(display,ms1Bank,knob);
                const int choices=ms1Choices(binding.slot,control);
                const double step=choices?1./choices:.01;
                setSurfaceQLink(display,knob,patch->ms1[binding.slot][control]+delta*step);
                return;
            }
            const auto& slot=patch->slots[lab::toneSlotIdentity(*patch,binding.slot)];
            const int control=display*4+knob;
            const auto step=lab::modularControlStep(slot,binding.page,control);
            setSurfaceQLink(display,knob,lab::modularControlRatio(slot,binding.page,control)+delta*step);
        }
        return;
    }
    if(binding.module==lab::DisplayModule::Keygroups){
        const auto snapshot=engine.snapshot();
        const double step=knob==0?1./(lab::Pads-1):1./127.;
        setKeyZoneRatio(knob,keyZoneRatio(snapshot,knob)+delta*step);
        return;
    }
    if(binding.module==lab::DisplayModule::Events||(binding.module==lab::DisplayModule::Sequencer&&display==1)){
        const auto snapshot=engine.snapshot();
        const auto event=surfaceStepEvent(snapshot,binding.module==lab::DisplayModule::Events?binding:stepEventBinding());
        if(editStepPitch&&knob==0&&usePadRows(snapshot)){
            const int pitch=event.pitch>=0?event.pitch:snapshot.sequences[snapshot.sequence].rootNote;
            setSurfaceEventRatio(display,knob,(pitch+delta)/127.);
            return;
        }
        const double step=knob==0?1./126.:knob==1?.01:knob==2?1./7.:1./15.;
        setSurfaceEventRatio(display,knob,surfaceEventRatio(event,knob)+delta*step);
        return;
    }
    if(binding.module==lab::DisplayModule::Macros){
        selectedMacro=binding.page*4+knob;setMacroValue(selectedMacro,macroTargets[selectedMacro].value+delta*.01);return;
    }
    if(binding.module==lab::DisplayModule::Looper){if(knob==0)looperBars=std::clamp(looperBars+delta,1,4);return;}
    if(binding.module==lab::DisplayModule::Swing){
        if(knob==0){const auto snapshot=engine.snapshot();engine.setSequenceSwing(snapshot.sequences[snapshot.sequence].swing+delta);markProjectDirty();}return;
    }
    if(binding.module==lab::DisplayModule::FixedVelocity){if(knob==0)fixedVelocity=std::clamp(fixedVelocity+delta,0,127);return;}
    if(binding.module==lab::DisplayModule::NoteRepeat){
        if(knob==0)engine.setRepeatDivision(delta>0?engine.snapshot().repeatDivision*2:std::max(4,engine.snapshot().repeatDivision/2));return;
    }
    if(binding.module==lab::DisplayModule::Variation){
        if(knob==0)variationDestination=std::clamp(variationDestination+delta,0,lab::Sequences-1);
        else if(knob==1)selectStepTrack(stepTrack+delta);
        else if(knob==2)variationFills=std::clamp(variationFills+delta,1,4);
        return;
    }
    if(binding.module==lab::DisplayModule::ListEdit){auto snapshot=engine.snapshot();ListEditItem item;if(!currentListEditItem(snapshot,item))return;double step=0.;if(display==0){if(knob==0)step=1./std::max(1,snapshot.sequences[snapshot.sequence].bars*lab::Steps-1);else if(knob==1)step=1./(item.melodic?127.:double(lab::Pads-1));else if(knob==2)step=1./std::max(1,int(listEditItems(snapshot).size())-1);}else step=knob==0?1./15.:knob==1?1./126.:knob==2?.01:1./7.;if(step>0)setListEditRatio(display,knob,listEditRatio(snapshot,display,knob)+delta*step);return;}
    if(binding.module==lab::DisplayModule::ColorEditor){auto snapshot=engine.snapshot();double step=1.;if(display==0&&knob==0)step=1./(lab::PadColors-1);else if(display==1&&knob==0)step=.5;else if(display==1&&knob==1)step=1./(lab::Pads-1);else if(display==1&&knob==2)step=1./(lab::PadColors-1);setSurfaceColorRatio(display,knob,surfaceColorRatio(snapshot,display,knob)+delta*step);return;}
    if(binding.module==lab::DisplayModule::EditOperations){const auto snapshot=engine.snapshot();double step=1.;if(display==0&&(knob==0||knob==1))step=1./(lab::Pads-1);else if(display==1&&knob==0)step=1./(lab::Sequences-1);else if(display==1&&knob==1)step=1./(lab::Pads-1);else if(display==1){const int total=std::max(1,snapshot.sequences[eraseSequence].bars*lab::Steps);step=1./std::max(1,total-1);}setEditOperationRatio(display,knob,editOperationRatio(snapshot,display,knob)+delta*step);return;}
    if(binding.module==lab::DisplayModule::Mixer){auto snapshot=engine.snapshot();const int track=mixerTrackFor(display,knob);const auto& data=snapshot.sequences[snapshot.sequence].tracks[track];if(mixerParameter==0)engine.setTrackLevel(track,data.level+delta*.01);else engine.setTrackPan(track,data.pan+delta*.02);markProjectDirty();writeTrackAutomationPoint(track);return;}
    if(binding.module==lab::DisplayModule::PadMixer){auto snapshot=engine.snapshot();const int pad=padMixerPadFor(display,knob);const auto& edit=snapshot.edits[pad];if(padMixerParameter==0)engine.setPadLevel(pad,edit.gain+delta*.02);else engine.setPadPan(pad,edit.pan+delta*.02);markProjectDirty();return;}
    if(binding.module==lab::DisplayModule::Sample){auto snapshot=engine.snapshot();const int pad=std::clamp(binding.pad,0,lab::Pads-1);const auto& edit=snapshot.edits[pad];double ratio=surfaceProgramRatio(edit,binding.page,knob),step=.01;if(binding.page==0&&knob==1)step=1./48.;else if(binding.page==2&&knob==1)step=1./200.;else if((binding.page==2&&knob==0)||binding.page==3)step=knob<2?.5:knob==2?1./16.:1./17.;else if(binding.page==4){const auto& item=snapshot.layers[pad][std::clamp(binding.slot,0,lab::PadLayers-1)];ratio=knob==0?binding.slot/double(lab::PadLayers-1):knob==1?(item.velocityStart-1)/126.:knob==2?(item.velocityEnd-1)/126.:item.reverse?1.:0.;step=knob==0?1./3.:knob==3?1.:1./126.;}setSurfaceProgramRatio(display,knob,ratio+delta*step);return;}
    if(binding.module==lab::DisplayModule::Tempo){auto snapshot=engine.snapshot();engine.setTempo(snapshot.tempo+delta*(knob==1?.1:1.));markProjectDirty();return;}
    if(binding.module==lab::DisplayModule::Sequencer){auto snapshot=engine.snapshot();if(display==0&&knob==0)selectStepTrack(stepTrack+(delta>0?1:-1));else if(display==0&&knob==1)selectStepBar(snapshot.viewBar+(delta>0?1:-1));else if(display==0&&knob==2){engine.setSequenceBars(snapshot.sequences[snapshot.sequence].bars+(delta>0?1:-1));markProjectDirty();}else if(display==0&&knob==3)cycleRecordQuantize();return;}
    if(binding.module==lab::DisplayModule::Chords){
        const auto snapshot=engine.snapshot();
        const auto& sequence=snapshot.sequences[snapshot.sequence];
        const double step=knob==0?.5:knob==1?1./(freeChordBank(sequence)?101.:72.):1.;
        setChordRatio(knob,chordRatio(sequence,knob)+delta*step);
        return;
    }
    if(binding.module==lab::DisplayModule::PadPerform){auto snapshot=engine.snapshot();const auto& sequence=snapshot.sequences[snapshot.sequence];if(knob==0)engine.setPerformanceMode(lab::PerformanceMode(std::clamp(int(sequence.mode)+(delta>0?1:-1),0,3)));else if(knob==1)engine.setMelodicSourcePad(std::clamp(sequence.sourcePad+(delta>0?1:-1),0,15));else if(knob==2)engine.setRootNote(sequence.rootNote+(delta>0?1:-1));else engine.setViewBar(snapshot.viewBar+(delta>0?1:-1));if(knob<3)markProjectDirty();return;}
    if(binding.module==lab::DisplayModule::NextSequence){auto snapshot=engine.snapshot();const auto& sequence=snapshot.sequences[snapshot.sequence];if(knob==0)engine.selectSequence(snapshot.sequence+(delta>0?1:-1));else if(knob==1)engine.setSequenceBars(sequence.bars+(delta>0?1:-1));else if(knob==2)engine.setViewBar(snapshot.viewBar+(delta>0?1:-1));else engine.setPerformanceMode(lab::PerformanceMode(std::clamp(int(sequence.mode)+(delta>0?1:-1),0,3)));if(knob!=2)markProjectDirty();return;}
    if(binding.module==lab::DisplayModule::Song){auto snapshot=engine.snapshot();if(knob==0)songChoice=std::clamp(songChoice+(delta>0?1:-1),0,15);else if(knob==1)songRepeats=std::clamp(songRepeats+(delta>0?1:-1),1,128);else if(knob==2)songSelected=std::clamp(songSelected+(delta>0?1:-1),0,std::max(0,snapshot.songLength-1));return;}
    if(binding.module!=lab::DisplayModule::Inserts)return;
    auto s=engine.snapshot();
    const int pad=std::clamp(binding.pad,0,lab::Pads-1),slot=std::clamp(binding.slot,0,lab::InsertSlots-1);
    const auto& insert=s.edits[pad].inserts[slot];
    const int parameter=binding.parameterForKnob(knob);
    if(parameter<0||parameter>=lab::insertParameterCount(insert.effect))return;
    setSurfaceQLink(display,knob,insert.parameters[parameter]+delta*.01);
}

std::wstring midiModeName(lab::MidiCcMode mode)const{
    if(mode==lab::MidiCcMode::Relative1)return L"REL 1/127";
    if(mode==lab::MidiCcMode::Relative65)return L"REL 63/65";
    if(mode==lab::MidiCcMode::AbsoluteWrap)return L"ABS cyclique";
    return L"ABS";
}

void chooseEncoderMode(lab::MidiCcMode& mode,int& last,const std::wstring& label){
    HMENU menu=CreatePopupMenu();
    const std::array<lab::MidiCcMode,4> modes={lab::MidiCcMode::Relative1,lab::MidiCcMode::Relative65,
        lab::MidiCcMode::AbsoluteWrap,lab::MidiCcMode::Absolute};
    for(size_t index=0;index<modes.size();++index)
        AppendMenuW(menu,MF_STRING|(modes[index]==mode?MF_CHECKED:0),index+1,midiModeName(modes[index]).c_str());
    POINT point{};
    GetCursorPos(&point);
    const int choice=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,point.x,point.y,0,window,nullptr);
    DestroyMenu(menu);
    if(choice<=0||choice>int(modes.size()))return;
    mode=modes[choice-1];
    last=-1;
    const bool saved=saveMidiProfile();
    status=label+L" · "+midiModeName(mode)+(saved?L" · profil sauvegardé.":L" · sauvegarde impossible.");
}

std::wstring midiInputName()const{
    int count=0;std::wstring surfaceName;for(const auto& port:midiPorts)if(port.handle){++count;if(port.role==MidiRole::Surface)surfaceName=port.name;}if(!count)return L"Choisir des entrées MIDI";if(count==1&&!surfaceName.empty())return surfaceName;return number(count)+L" entrées · "+(surfaceName.empty()?L"sans surface":surfaceName);
}

int midiControlPages()const{return 8+(lab::MidiCommandCount+3)/4;}

std::wstring midiLastMessage()const{
    if(!midiMessageCount)return L"Aucun message MIDI reçu";
    const int midiStatus=midiLastPacked&255,type=midiStatus&0xf0,channel=midiStatus&15,data1=(midiLastPacked>>8)&127,data2=(midiLastPacked>>16)&127;
    std::wstring kind=type==0x90?L"NOTE ON":type==0x80?L"NOTE OFF":type==0xb0?L"CC":L"MIDI";
    return kind+L"  canal "+number(channel+1)+L"  donnée "+number(data1)+L"  valeur "+number(data2)+L"  ·  #"+number(int(midiMessageCount));
}

std::wstring midiCommandBindingText(const lab::MidiCommandBinding& binding)const{
    if(binding.kind==lab::MidiMessageKind::None)return L"Non assigné";
    const std::wstring behaviour=binding.buttonMode==lab::MidiButtonMode::Toggle?L"TOGGLE":binding.buttonMode==lab::MidiButtonMode::Gate?L"GATE":L"MOMENTARY";
    return std::wstring(binding.kind==lab::MidiMessageKind::Note?L"Note ":L"CC ")+number(binding.number)+L" · ch "+number(binding.channel+1)+L" · "+behaviour;
}

std::wstring midiPadBindingText(const lab::MidiPadBinding& binding)const{
    if(binding.note<0)return L"Non assigné";
    return L"Note "+number(binding.note)+L" · canal "+number(binding.channel+1);
}

void surfacePointer(int y){
    if(surfaceDragDisplay<0)return;
    const int step=(surfaceDragStartY-y)/4;
    if(step!=surfaceDragLastStep){
        dispatch({lab::SurfaceAction::QLinkTurn,surfaceDragKnob,step-surfaceDragLastStep,surfaceDragDisplay});
        surfaceDragLastStep=step;
    }
}

void selectSurfaceMenu(int item){
    item=std::clamp(item,0,15);
    const int display=item/8;
    surface.menuSelections[display]=item%8;
    surface.focusDisplay(display);
}

void moveSurfaceMenu(int dx,int dy){
    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::Arpeggiator){
        if(surface.focusedDisplay==0)arpPreset=std::clamp(arpPreset+dx+2*dy,0,int(arpPresets.size())-1);
        else arpStep=std::clamp(arpStep+dx+8*dy,0,15);
        return;
    }
    if(pianoOpen()&&surface.focusedDisplay==1){movePianoCursor(dx*(surface.shift?lab::Steps:1),-dy);return;}
    const auto module=surface.displays[surface.focusedDisplay].module;
    if(module==lab::DisplayModule::TonePicker){
        if(dx)surface.focusDisplay(dx>0?1:0);
        if(dy)moveToneChoice(surface.focusedDisplay,dy);
        return;
    }
    if(module==lab::DisplayModule::Tone&&toneModuleChoice>=0){
        toneModuleChoice=std::clamp(toneModuleChoice+dx+dy,0,lab::ModularModuleCount-1);
        return;
    }
    if(module==lab::DisplayModule::Tone){
        if(dx)toneControl=std::clamp(toneControl+dx,0,3);
        if(dy)turnSurfaceQLink(surface.focusedDisplay,toneControl,-dy);
        return;
    }
    if(module==lab::DisplayModule::Keygroups){selectKeyZone(selected+dx+dy*2);return;}
    if(module==lab::DisplayModule::Programs){const int first=surface.focusedDisplay*8;int local=std::clamp(programSelected-first,0,7);int row=local/2,col=local%2;col=std::clamp(col+dx,0,1);row=std::clamp(row+dy,0,3);programSelected=first+row*2+col;return;}
    if(module==lab::DisplayModule::Browser){if(dx)moveSurfaceBrowserCategory(surface.focusedDisplay,dx);if(dy)moveSurfaceBrowserSelection(surface.focusedDisplay,dy);return;}
    if(module==lab::DisplayModule::TrackMute){const int first=surface.focusedDisplay*8;int local=std::clamp(stepTrack-first,0,7);int row=local/2,col=local%2;col=std::clamp(col+dx,0,1);row=std::clamp(row+dy,0,3);selectTrack(first+row*2+col);return;}
    if(module==lab::DisplayModule::Mixer){if(dx){mixerBank=std::clamp(mixerBank+(dx>0?1:-1),0,1);showSurfaceMixer();}if(dy){mixerParameter=std::clamp(mixerParameter+(dy>0?1:-1),0,1);}return;}
    if(module==lab::DisplayModule::PadMixer){if(dx){padMixerBank=std::clamp(padMixerBank+(dx>0?1:-1),0,1);showSurfacePadMixer();}if(dy){padMixerParameter=std::clamp(padMixerParameter+(dy>0?1:-1),0,1);}return;}
    if(module==lab::DisplayModule::PadMute){selectPad(std::clamp(selected+dx+dy*4,0,lab::Pads-1));surface.focusDisplay(selected/8);return;}
    if(module==lab::DisplayModule::NextSequence){if(dx)turnSurfaceQLink(surface.focusedDisplay,0,dx);if(dy)turnSurfaceQLink(surface.focusedDisplay,2,dy);return;}
    if(module==lab::DisplayModule::Chords){if(dx)turnSurfaceQLink(surface.focusedDisplay,0,dx);if(dy)turnSurfaceQLink(surface.focusedDisplay,1,-dy);return;}
    if(module==lab::DisplayModule::PadPerform){if(dx)turnSurfaceQLink(surface.focusedDisplay,0,dx);if(dy)turnSurfaceQLink(surface.focusedDisplay,2,-dy);return;}
    if(module==lab::DisplayModule::Song){if(dx)turnSurfaceQLink(surface.focusedDisplay,1,dx);if(dy)turnSurfaceQLink(surface.focusedDisplay,2,dy);return;}
    if(module==lab::DisplayModule::Events){auto& binding=surface.displays[surface.focusedDisplay];if(dx){eventStep=std::clamp(eventStep+(dx>0?1:-1),0,lab::Steps-1);binding.slot=eventStep;}if(dy){selectTrack(stepTrack+(dy>0?1:-1));binding.pad=stepTrack;}return;}
    if(module==lab::DisplayModule::Sequencer&&surface.focusedDisplay==1){eventStep=std::clamp(eventStep+dx+8*dy,0,lab::Steps-1);return;}
    if(module==lab::DisplayModule::Macros){turnSurfaceMenu(dx+dy);return;}
    if(isSurfacePerformancePage(module)){turnSurfaceQLink(surface.focusedDisplay,0,dx+dy);return;}
    if(module==lab::DisplayModule::ListEdit){if(dx||dy)moveListEditSelection(dx?dx:dy);return;}
    if(module==lab::DisplayModule::ColorEditor){if(dx)turnSurfaceQLink(0,0,dx);if(dy)turnSurfaceQLink(1,1,dy);return;}
    if(module==lab::DisplayModule::EditOperations){if(surface.focusedDisplay==0){if(dx)turnSurfaceQLink(0,editPadRole,dx);if(dy)setEditOperationRatio(0,2,dy>0?1.:0.);}else {if(dx)turnSurfaceQLink(1,2,dx);if(dy)turnSurfaceQLink(1,1,dy);}return;}
    if(module==lab::DisplayModule::MidiControl&&dx){auto& binding=surface.displays[surface.focusedDisplay];binding.page=std::clamp(binding.page+(dx>0?1:-1),0,midiControlPages()-1);return;}
    if(module==lab::DisplayModule::Sample&&dx){auto& binding=surface.displays[surface.focusedDisplay];binding.page=std::clamp(binding.page+(dx>0?1:-1),0,4);return;}
    if(module==lab::DisplayModule::Tempo){if(dx)turnSurfaceQLink(surface.focusedDisplay,0,dx);if(dy)turnSurfaceQLink(surface.focusedDisplay,1,-dy);return;}
    if(module==lab::DisplayModule::Inserts){auto& binding=surface.displays[surface.focusedDisplay];if(dy){const int slot=(binding.slot+(dy>0?1:-1)+lab::InsertSlots)%lab::InsertSlots;const int pad=binding.pad;selectedInsert=slot;arrangeSurfaceInsertPages(pad,slot,surface.focusedDisplay);status=L"FX — slot "+number(slot+1)+L" sélectionné.";}if(dx){auto& current=surface.displays[surface.focusedDisplay];auto snapshot=engine.snapshot();const auto effect=snapshot.edits[current.pad].inserts[current.slot].effect;const int pages=std::max(1,(lab::insertParameterCount(effect)+3)/4);current.page=std::clamp(current.page+(dx>0?1:-1),0,pages-1);}return;}
    if(module!=lab::DisplayModule::Menu)return;
    const int first=surface.focusedDisplay*8;
    int local=surface.menuSelections[surface.focusedDisplay];
    int row=local/2,col=local%2;
    col=std::clamp(col+dx,0,1);row=std::clamp(row+dy,0,3);
    selectSurfaceMenu(first+row*2+col);
}

void turnSurfaceMenu(int delta){
    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::Arpeggiator){
        if(surface.focusedDisplay==0)arpPreset=std::clamp(arpPreset+delta,0,int(arpPresets.size())-1);
        else arpStep=std::clamp(arpStep+delta,0,15);
        return;
    }
    if(pianoOpen()&&surface.focusedDisplay==1){movePianoCursor(delta*(surface.shift?lab::Steps:1),0);return;}
    if(!delta)return;const auto module=surface.displays[surface.focusedDisplay].module;
    if(module==lab::DisplayModule::TonePicker){moveToneChoice(surface.focusedDisplay,delta);return;}
    if(module==lab::DisplayModule::Tone&&toneModuleChoice>=0){
        toneModuleChoice=std::clamp(toneModuleChoice+delta,0,lab::ModularModuleCount-1);
        return;
    }
    if(module==lab::DisplayModule::Tone){
        selectToneSlot(surface.displays[surface.focusedDisplay].slot+delta,surface.shift);
        return;
    }
    if(module==lab::DisplayModule::Keygroups){selectKeyZone(selected+delta);return;}
    if(module==lab::DisplayModule::Programs){const int first=surface.focusedDisplay*8;programSelected=std::clamp(programSelected+(delta>0?1:-1),first,first+7);return;}
    if(module==lab::DisplayModule::Browser){moveSurfaceBrowserSelection(surface.focusedDisplay,delta,true);return;}
    if(module==lab::DisplayModule::TrackMute){const int first=surface.focusedDisplay*8;selectTrack(std::clamp(stepTrack+(delta>0?1:-1),first,first+7));return;}
    if(module==lab::DisplayModule::Mixer){mixerBank=std::clamp(mixerBank+(delta>0?1:-1),0,1);showSurfaceMixer();return;}
    if(module==lab::DisplayModule::PadMixer){padMixerBank=std::clamp(padMixerBank+(delta>0?1:-1),0,1);showSurfacePadMixer();return;}
    if(module==lab::DisplayModule::PadMute){selectPad(std::clamp(selected+(delta>0?1:-1),0,lab::Pads-1));surface.focusDisplay(selected/8);return;}
    if(module==lab::DisplayModule::NextSequence){turnSurfaceQLink(surface.focusedDisplay,0,delta);return;}
    if(module==lab::DisplayModule::Chords){turnSurfaceQLink(surface.focusedDisplay,0,delta);return;}
    if(module==lab::DisplayModule::PadPerform){turnSurfaceQLink(surface.focusedDisplay,2,delta);return;}
    if(module==lab::DisplayModule::Song){turnSurfaceQLink(surface.focusedDisplay,2,delta);return;}
    if(module==lab::DisplayModule::Events){auto& binding=surface.displays[surface.focusedDisplay];eventStep=std::clamp(eventStep+(delta>0?1:-1),0,lab::Steps-1);binding.slot=eventStep;return;}
    if(module==lab::DisplayModule::Sequencer&&surface.focusedDisplay==1){eventStep=std::clamp(eventStep+delta,0,lab::Steps-1);return;}
    if(module==lab::DisplayModule::Macros){
        selectedMacro=std::clamp(selectedMacro+delta,0,7);
        surface.displays[surface.focusedDisplay].page=selectedMacro/4;
        return;
    }
    if(isSurfacePerformancePage(module)){turnSurfaceQLink(surface.focusedDisplay,0,delta);return;}
    if(module==lab::DisplayModule::ListEdit){moveListEditSelection(delta);return;}
    if(module==lab::DisplayModule::ColorEditor){turnSurfaceQLink(0,0,delta);return;}
    if(module==lab::DisplayModule::EditOperations){turnSurfaceQLink(surface.focusedDisplay,surface.focusedDisplay?2:editPadRole,delta);return;}
    if(module==lab::DisplayModule::Tempo){turnSurfaceQLink(surface.focusedDisplay,0,delta);return;}
    if(module==lab::DisplayModule::Inserts){const auto binding=surface.displays[surface.focusedDisplay];const int slot=(binding.slot+(delta>0?1:-1)+lab::InsertSlots)%lab::InsertSlots;selectedInsert=slot;arrangeSurfaceInsertPages(binding.pad,slot,surface.focusedDisplay);status=L"FX — rotation : slot "+number(slot+1)+L" sélectionné.";return;}
    if(module!=lab::DisplayModule::Menu)return;
    int item=surface.focusedDisplay*8+surface.menuSelections[surface.focusedDisplay];
    selectSurfaceMenu(std::clamp(item+(delta>0?1:-1),0,15));
}

void activateSurfaceMenu(){
    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::Arpeggiator){
        if(surface.focusedDisplay==0)useArpPreset(arpPreset);
        else toggleArpStep(arpStep);
        return;
    }
    if(pianoOpen()&&surface.focusedDisplay==1){pressPianoEncoder();return;}
    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::TonePicker){chooseSurfaceTone();return;}

    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::Tone){
        if(toneModuleChoice>=0){applyToneModule();return;}
        if(surfaceIsMs1(surface.focusedDisplay)){ms1Bank=1-ms1Bank;return;}
        if(instrumentEngine().tonePatch(surface.displays[surface.focusedDisplay].pad))toneAction(1,surface.shift?1:0);
        else showSurfaceTone();
        return;
    }
    if(surface.displays[1].module==lab::DisplayModule::Sequencer&&surface.focusedDisplay==1){
        dispatch({lab::SurfaceAction::StepToggle,stepTrack,eventStep});return;
    }
    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::Keygroups){
        const auto snapshot=engine.snapshot();
        if(snapshot.programs[snapshot.program].keyZones)engine.trigger(selected);
        return;
    }
    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::Programs){assignSelectedProgram();return;}
    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::Browser){loadSurfaceBrowserSelection(surface.focusedDisplay);return;}
    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::TrackMute){toggleTrackMute(stepTrack);return;}
    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::Mixer){selectTrack(mixerTrackFor(surface.focusedDisplay,0));return;}
    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::PadMixer){selectPad(padMixerPadFor(surface.focusedDisplay,0));return;}
    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::PadMute){toggleProgramPadMute(selected);return;}
    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::Song){engine.addSongStep(songChoice,songRepeats);markProjectDirty();auto snapshot=engine.snapshot();songSelected=std::max(0,snapshot.songLength-1);return;}
    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::Events){dispatch({lab::SurfaceAction::StepToggle,stepTrack,eventStep});return;}
    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::ListEdit){ListEditItem item;if(currentListEditItem(engine.snapshot(),item))status=L"List Edit — "+listEditTimeText(item.step)+L" · "+(item.melodic?L"Note "+noteName(item.note):L"Pad "+padName(item.track));return;}
    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::ColorEditor){applySurfaceColor(selected);return;}
    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::EditOperations){if(surface.focusedDisplay==0)copyEditPad();else eraseEditNotes();return;}
    if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::Inserts){auto& binding=surface.displays[surface.focusedDisplay];selectedInsert=binding.slot;insertMenu();binding.page=0;return;}
    if(surface.displays[surface.focusedDisplay].module!=lab::DisplayModule::Menu)return;
    const int item=surface.focusedDisplay*8+surface.menuSelections[surface.focusedDisplay];
    if(item==0){showSurfaceBrowser(surface.focusedDisplay);return;}
    if(item==1){showSurfaceMixer(0);return;}
    if(item==2){showSurfaceTrackMute();return;}
    if(item==3){showSurfaceNextSequence(surface.focusedDisplay);return;}
    if(item==4){showSurfaceListEdit();return;}
    if(item==5){showSurfacePadMixer(0);return;}
    if(item==6){showSurfacePadMute();return;}
    if(item==7){showSurfaceSong(surface.focusedDisplay);return;}
    if(item==8){showSurfaceColorEditor();return;}
    if(item==11){showSurfaceProgram(surface.focusedDisplay);return;}
    if(item==12){showSurfacePadPerform(surface.focusedDisplay);return;}
    if(item==13){showLooper();return;}
    if(item==14){showSurfaceTone();return;}
    if(item==15){showSurfaceMidiControl(surface.focusedDisplay);return;}
    if(item==9){showSampler();return;}
    if(item==10){openSampleEditor();return;}
    status=surfaceMenuLabels[item]+L" sélectionné — module original pas encore relié à cette base Windows.";
}

bool surfaceWheel(int x,int y,int delta){
    if(tab!=0)return false;
    if(sequencerView&&sequencerPanelBox().contains(x,y)){const auto snapshot=engine.snapshot();const int bars=snapshot.sequences[snapshot.sequence].bars;sequencerBar=std::clamp(snapshot.viewBar+(delta<0?1:-1),0,bars-1);engine.setViewBar(sequencerBar);return true;}
    for(int display=0;display<2;++display)for(int knob=0;knob<4;++knob)if(surfaceKnobBox(display,knob).contains(x,y)){
        surface.focusDisplay(display);dispatch({lab::SurfaceAction::QLinkTurn,knob,delta>0?1:-1,display});return true;
    }
    for(int macro=0;macro<8;++macro)if(brandMacroBox(macro).contains(x,y)){setMacroValue(macro,macroTargets[macro].value+(delta>0?.01:-.01));return true;}
    for(int display=0;display<2;++display)if(surfaceDisplayBox(display).contains(x,y)){
        surface.focusDisplay(display);
        if(pianoOpen()&&display==1){movePianoCursor(0,delta>0?1:-1);return true;}
        if(surfaceIsMs1(display)){
            for(int bank=0;bank<2;++bank)for(int knob=0;knob<4;++knob)
                if(ms1ControlBox(display,bank,knob).contains(x,y)){
                    ms1Bank=bank;toneControl=knob;
                    turnSurfaceQLink(display,knob,delta>0?1:-1);
                    return true;
                }
        }
        if(surface.displays[display].module==lab::DisplayModule::Tone&&toneModuleChoice>=0)
            toneModuleChoice=std::clamp(toneModuleChoice-delta,0,lab::ModularModuleCount-1);
        else if(surface.displays[display].module==lab::DisplayModule::TonePicker)moveToneChoice(display,-delta);
        else if(surface.displays[display].module==lab::DisplayModule::Menu)turnSurfaceMenu(delta);
        else if(surface.displays[display].module==lab::DisplayModule::Browser)moveSurfaceBrowserSelection(display,-delta);
        else if(surface.displays[display].module==lab::DisplayModule::Chords)turnSurfaceMenu(-delta);
        else if(surface.displays[display].module==lab::DisplayModule::ListEdit)moveListEditSelection(-delta);
        else if(surface.displays[display].module==lab::DisplayModule::ColorEditor)turnSurfaceQLink(0,0,-delta);
        else if(surface.displays[display].module==lab::DisplayModule::EditOperations)turnSurfaceQLink(display,display?2:editPadRole,-delta);
        else if(surface.displays[display].module==lab::DisplayModule::Keygroups)turnSurfaceMenu(-delta);
        else if(surface.displays[display].module==lab::DisplayModule::Programs)turnSurfaceMenu(delta);
        else if(surface.displays[display].module==lab::DisplayModule::PadMixer){padMixerBank=std::clamp(padMixerBank+(delta<0?1:-1),0,1);showSurfacePadMixer();}
        else if(surface.displays[display].module==lab::DisplayModule::PadMute){selectPad(std::clamp(selected+(delta<0?1:-1),0,lab::Pads-1));surface.focusDisplay(selected/8);}
        return true;
    }
    return false;
}

bool surfaceClick(int x,int y,bool right){
    for(int display=0;display<2;++display){
        for(int knob=0;knob<4;++knob)if(surfaceKnobBox(display,knob).contains(x,y)){
            surface.focusDisplay(display);
            const auto module=surface.displays[display].module;
            if(!right&&(module==lab::DisplayModule::TonePicker||module==lab::DisplayModule::Tone||module==lab::DisplayModule::Chords||module==lab::DisplayModule::Keygroups||module==lab::DisplayModule::Inserts||module==lab::DisplayModule::Sample||module==lab::DisplayModule::PadPerform||module==lab::DisplayModule::NextSequence||module==lab::DisplayModule::Song||module==lab::DisplayModule::Mixer||module==lab::DisplayModule::PadMixer||module==lab::DisplayModule::Tempo||module==lab::DisplayModule::EditOperations||module==lab::DisplayModule::Events||module==lab::DisplayModule::Sequencer||module==lab::DisplayModule::PianoRoll||module==lab::DisplayModule::Arpeggiator||module==lab::DisplayModule::Crossfade||module==lab::DisplayModule::PerformanceTracks||isSurfacePerformancePage(module))){
                surfaceDragDisplay=display;surfaceDragKnob=knob;surfaceDragStartY=y;surfaceDragLastStep=0;SetCapture(window);
            }
            return true;
        }
        if(!surfaceDisplayBox(display).contains(x,y))continue;
        surface.focusDisplay(display);
        auto& binding=surface.displays[display];
        if(binding.module==lab::DisplayModule::TonePicker){
            if(display==0){
                for(int row=0;row<int(toneChoices.size());++row)
                    if(toneChoiceBox(row).contains(x,y)){selectToneInstrument(row);return true;}
            }else{
                if(toneActionBox(1,2).contains(x,y)){chooseSurfaceTone();return true;}
                if(toneChoice==0&&toneActionBox(1,0).contains(x,y)){manageModularPresets();return true;}
                if(toneChoice==0&&toneActionBox(1,1).contains(x,y)){showModularSourceBrowser();return true;}
                const int count=tonePresetCount(),first=toneListFirst(tonePresetChoice,count);
                for(int row=0;row<ToneListRows&&first+row<count;++row)
                    if(toneListBox(1,row).contains(x,y)){tonePresetChoice=first+row;return true;}
            }
            return true;
        }
        if(binding.module==lab::DisplayModule::Tone&&toneModuleChoice>=0){
            if(display==1){
                if(toneActionBox(1,0).contains(x,y)){toneModuleChoice=-1;return true;}
                if(toneActionBox(1,2).contains(x,y)){applyToneModule();return true;}
                for(int index=0;index<lab::ModularModuleCount;++index)
                    if(modularModuleBox(index).contains(x,y)){toneModuleChoice=index;return true;}
            }
            return true;
        }
        if(surfaceIsMs1(display)){
            for(int bank=0;bank<2;++bank){
                if(ms1BankBox(display,bank).contains(x,y)){ms1Bank=bank;return true;}
                for(int knob=0;knob<4;++knob){
                    if(!ms1ControlBox(display,bank,knob).contains(x,y))continue;
                    ms1Bank=bank;
                    toneControl=knob;
                    if(!right){
                        surfaceDragDisplay=display;surfaceDragKnob=knob;
                        surfaceDragStartY=y;surfaceDragLastStep=0;SetCapture(window);
                    }
                    return true;
                }
            }
            return true;
        }
        if(binding.module==lab::DisplayModule::Tone){
            for(int action=0;action<3;++action)
                if(toneActionBox(display,action).contains(x,y)){toneAction(display,action);return true;}
            return true;
        }
        if(binding.module==lab::DisplayModule::PerformanceTracks)return clickPerformanceTracks(x,y);
        if(binding.module==lab::DisplayModule::Crossfade)return clickCrossfade(x,y,right);
        if(binding.module==lab::DisplayModule::Arpeggiator){
            if(display==0){for(int i=0;i<int(arpPresets.size());++i)if(arpPresetBox(i).contains(x,y)){useArpPreset(i);break;}}
            else for(int i=0;i<16;++i)if(arpStepBox(i).contains(x,y)){arpStep=i;if(right)toggleArpStep(i);break;}
            return true;
        }
        if(binding.module==lab::DisplayModule::PianoRoll&&pianoOpen())return clickPianoRoll(x,y,right);
        if(binding.module==lab::DisplayModule::Sequencer&&display==1){
            if(stepDetailsBox().contains(x,y)){stepDetails=!stepDetails;editStepPitch=false;return true;}
            if(stepGrooveBox().contains(x,y)){cycleStepGroove();return true;}
            for(int step=0;step<lab::Steps;++step)if(surfaceStepCell(display,step).contains(x,y)){
                eventStep=step;
                const auto snapshot=engine.snapshot();
                const auto& sequence=snapshot.sequences[snapshot.sequence];
                const int absolute=snapshot.viewBar*lab::Steps+step;
                const bool occupied=usePadRows(snapshot)?sequence.drum[stepTrack][absolute]:
                    sequence.melodyEvent(absolute,lab::sequencerNote(sequence,stepTrack))!=nullptr;
                if(right==occupied)dispatch({lab::SurfaceAction::StepToggle,stepTrack,step});
                return true;
            }
            return true;
        }
        if(binding.module==lab::DisplayModule::Macros){
            for(int row=0;row<4;++row)if(surfaceMixerTrackBox(display,row).contains(x,y)){
                selectedMacro=binding.page*4+row;
                return true;
            }
            return true;
        }
        if(isSurfacePerformancePage(binding.module))return true;
        if(binding.module==lab::DisplayModule::Keygroups){
            const auto snapshot=engine.snapshot();
            if(!snapshot.programs[snapshot.program].keyZones)return true;
            if(surfacePagePreviousBox(display).contains(x,y)){selectKeyZone(selected%8);return true;}
            if(surfacePageNextBox(display).contains(x,y)){selectKeyZone(8+selected%8);return true;}
            const int first=selected/8*8;
            for(int local=0;local<8;++local)if(surfaceDisplayItemBox(display,local).contains(x,y)){
                selectKeyZone(first+local);
                if(right)engine.trigger(selected);
                break;
            }
            return true;
        }
        if(binding.module==lab::DisplayModule::Programs){for(int local=0;local<8;++local)if(surfaceDisplayItemBox(display,local).contains(x,y)){programSelected=display*8+local;if(right)assignSelectedProgram();return true;}return true;}
        if(binding.module==lab::DisplayModule::TrackMute){
            for(int local=0;local<8;++local)if(surfaceTrackMuteBox(display,local).contains(x,y)){const int track=display*8+local;selectTrack(track);if(right||surface.shift)toggleTrackSolo(track);else toggleTrackMute(track);return true;}
            return true;
        }
        if(binding.module==lab::DisplayModule::Mixer){
            for(int row=0;row<4;++row)if(surfaceMixerTrackBox(display,row).contains(x,y)){const int track=mixerTrackFor(display,row);selectTrack(track);if(right)toggleTrackMute(track);return true;}
            return true;
        }
        if(binding.module==lab::DisplayModule::PadMixer){
            for(int row=0;row<4;++row)if(surfaceMixerTrackBox(display,row).contains(x,y)){const int pad=padMixerPadFor(display,row);selectPad(pad);if(right)toggleProgramPadMute(pad);return true;}
            return true;
        }
        if(binding.module==lab::DisplayModule::PadMute){
            for(int local=0;local<8;++local)if(surfaceTrackMuteBox(display,local).contains(x,y)){const int pad=display*8+local;selectPad(pad);toggleProgramPadMute(pad);return true;}
            return true;
        }
        if(binding.module==lab::DisplayModule::ListEdit){
            if(display==0){const auto items=listEditItems(engine.snapshot());const int first=std::clamp(listEditRow-2,0,std::max(0,int(items.size())-5));for(int row=0;row<5;++row)if(surfaceBrowserFileBox(display,row).contains(x,y)&&first+row<int(items.size())){listEditRow=first+row;return true;}}
            return true;
        }
        if(binding.module==lab::DisplayModule::ColorEditor){
            if(display==0)for(int color=0;color<lab::PadColors;++color)if(surfaceColorBox(color).contains(x,y)){colorSelection=color;return true;}
            if(display==1)for(int pad=0;pad<lab::Pads;++pad)if(surfaceColorPadBox(pad).contains(x,y)){applySurfaceColor(pad);return true;}
            return true;
        }
        if(binding.module==lab::DisplayModule::EditOperations){
            if(display==0)for(int pad=0;pad<lab::Pads;++pad)if(surfaceEditPadBox(pad).contains(x,y)){selectEditOperationPad(pad);return true;}
            return true;
        }
        if(binding.module==lab::DisplayModule::Browser){
            auto& browser=browsers[display];
            if(surfaceBrowserSourceBox(display).contains(x,y)||surfaceBrowserCategoryBox(display).contains(x,y)){
                chooseBrowserSource(display,surfaceBrowserSourceBox(display));return true;
            }
            if(surfaceBrowserPreviousBox(display).contains(x,y)){moveSurfaceBrowserCategory(display,-1);return true;}
            if(surfaceBrowserNextBox(display).contains(x,y)){moveSurfaceBrowserCategory(display,1);return true;}
            for(int row=0;row<5;++row)if(surfaceBrowserFileBox(display,row).contains(x,y)){const int index=browser.scroll+row;if(index<int(browser.entries.size())){browser.selected=index;if(!right&&browser.auditionMode==1)auditionSurfaceBrowser(display);}if(right){if(browser.external)chooseBrowserSource(display,surfaceBrowserFileBox(display,row));else manageLibrary(display,surfaceBrowserFileBox(display,row));}return true;}
            if(surfaceBrowserModeBox(display).contains(x,y)){browser.auditionMode=(browser.auditionMode+1)%3;if(browser.auditionMode==0)engine.stopPreview();else if(browser.auditionMode==1)auditionSurfaceBrowser(display);status=L"Bibliothèque — mode de préécoute "+surfaceBrowserModeName(browser.auditionMode)+L".";return true;}
            if(surfaceBrowserAuditionBox(display).contains(x,y)){if(browser.auditionMode!=0)auditionSurfaceBrowser(display);return true;}
            if(surfaceBrowserLoadBox(display).contains(x,y)){loadSurfaceBrowserSelection(display);return true;}
            if(surfaceBrowserManageBox(display).contains(x,y)){if(browser.external)chooseBrowserSource(display,surfaceBrowserManageBox(display));else manageLibrary(display,surfaceBrowserManageBox(display));return true;}
            return true;
        }
        if(binding.module==lab::DisplayModule::Inserts){
            auto current=engine.snapshot();const int pages=std::max(1,(lab::insertParameterCount(current.edits[binding.pad].inserts[binding.slot].effect)+3)/4);
            if(surfacePagePreviousBox(display).contains(x,y)){binding.page=std::max(0,binding.page-1);return true;}
            if(surfacePageNextBox(display).contains(x,y)){binding.page=std::min(pages-1,binding.page+1);return true;}
            for(int slot=0;slot<lab::InsertSlots;++slot)if(surfaceInsertSlotBox(display,slot).contains(x,y)){
                selectedInsert=slot;arrangeSurfaceInsertPages(binding.pad,slot,display);return true;
            }
            if(surfaceInsertEffectBox(display).contains(x,y)){selectedInsert=binding.slot;insertMenu();binding.page=0;return true;}
            if(surfaceInsertBypassBox(display).contains(x,y)){
                auto s=engine.snapshot();const auto& insert=s.edits[binding.pad].inserts[binding.slot];
                if(insert.effect!=lab::InsertEffect::None){engine.setInsertBypass(binding.pad,binding.slot,!insert.bypass);markProjectDirty();}
                return true;
            }
            return true;
        }
        if(binding.module==lab::DisplayModule::Sample){
            if(surfacePagePreviousBox(display).contains(x,y)){binding.page=std::max(0,binding.page-1);return true;}
            if(surfacePageNextBox(display).contains(x,y)){binding.page=std::min(4,binding.page+1);return true;}
            if(surfaceProgramAuditionBox(display).contains(x,y)){
                if(right&&binding.page==4)loadSurfaceLayer(binding.pad,std::clamp(binding.slot,0,lab::PadLayers-1));
                else engine.trigger(binding.pad);
                return true;
            }
            return true;
        }
        if(binding.module==lab::DisplayModule::Song){
            auto snapshot=engine.snapshot();
            if(surfaceSongActionBox(display,0).contains(x,y)){engine.addSongStep(songChoice,songRepeats);markProjectDirty();snapshot=engine.snapshot();songSelected=std::max(0,snapshot.songLength-1);status=L"Song : séquence "+number(songChoice+1)+L" ajoutée ×"+number(songRepeats)+L".";return true;}
            if(surfaceSongActionBox(display,1).contains(x,y)){engine.deleteSongStep(songSelected);markProjectDirty();snapshot=engine.snapshot();songSelected=std::clamp(songSelected,0,std::max(0,snapshot.songLength-1));return true;}
            if(surfaceSongActionBox(display,2).contains(x,y)){if(snapshot.songPlaying||snapshot.playing)engine.stop();else engine.playSong();return true;}
            if(surfaceSongActionBox(display,3).contains(x,y)){engine.clearSong();markProjectDirty();songSelected=0;return true;}
            const int first=std::clamp(songSelected-1,0,std::max(0,snapshot.songLength-4));for(int row=0;row<4;++row)if(surfaceSongRowBox(display,row).contains(x,y)){const int index=first+row;if(index<snapshot.songLength){songSelected=index;songChoice=snapshot.song[index].sequence;songRepeats=snapshot.song[index].repeats;}return true;}
            return true;
        }
        if(binding.module==lab::DisplayModule::Chords||binding.module==lab::DisplayModule::PadPerform||binding.module==lab::DisplayModule::NextSequence)return true;
        if(binding.module==lab::DisplayModule::MidiControl){
            if(surfaceMidiDeviceBox(display).contains(x,y)){midiMenu();return true;}
            if(surfaceMidiPreviousBox(display).contains(x,y)){binding.page=std::max(0,binding.page-1);return true;}
            if(surfaceMidiNextBox(display).contains(x,y)){binding.page=std::min(midiControlPages()-1,binding.page+1);return true;}
            for(int row=0;row<4;++row)if(surfaceMidiBindingBox(display,row).contains(x,y)){
                if(binding.page<4){const int target=binding.page*4+row;auto& learned=midiQlinks[target];
                    if(right)chooseEncoderMode(learned.mode,learned.lastValue,L"P"+number(target+1));
                    else {midiLearnCommand=midiLearnPad=-1;midiLearnTarget=target;status=L"MIDI Learn armé pour P"+number(target+1)+L" — tourne maintenant le contrôle physique.";}
                }else if(binding.page<8){const int target=padGroup*lab::SurfacePads+(binding.page-4)*4+row;auto& learned=midiPads[target];
                    const std::wstring padLabel=std::wstring(1,wchar_t(L'A'+target/lab::SurfacePads))+number(target%lab::SurfacePads+1);
                    if(right){learned={};const bool saved=saveMidiProfile();status=L"Pad "+padLabel+(saved?L" : affectation effacée.":L" : effacement non sauvegardé.");}
                    else {midiLearnTarget=midiLearnCommand=-1;midiLearnPad=target;status=L"MIDI Learn armé pour PAD "+padLabel+L" — frappe maintenant le pad physique.";}
                }else {const int target=(binding.page-8)*4+row;if(target>=lab::MidiCommandCount)return true;auto& learned=midiCommands[target];
                    if(right&&target==int(lab::MidiCommandTarget::Turn))chooseEncoderMode(learned.mode,learned.lastValue,L"Rotation 4D");
                    else if(right){learned={};const bool saved=saveMidiProfile();status=midiCommandLabels[target]+(saved?L" : affectation effacée.":L" : effacement non sauvegardé.");}
                    else {midiLearnTarget=midiLearnPad=-1;midiLearnCommand=target;status=L"MIDI Learn armé pour "+midiCommandLabels[target]+L" — actionne le contrôle physique.";}
                }
                return true;
            }
            return true;
        }
        for(int local=0;local<8;++local)if(surfaceDisplayItemBox(display,local).contains(x,y)){
            selectSurfaceMenu(display*8+local);activateSurfaceMenu();return true;
        }
        return true;
    }
    return false;
}

bool surfaceBrowserDoubleClick(int x,int y){
    for(int display=0;display<lab::SurfaceDisplays;++display){
        auto& binding=surface.displays[display];
        if(binding.module!=lab::DisplayModule::Browser||!surfaceDisplayBox(display).contains(x,y))continue;
        auto& browser=browsers[display];surface.focusDisplay(display);
        for(int row=0;row<5;++row)if(surfaceBrowserFileBox(display,row).contains(x,y)){
            const int index=browser.scroll+row;if(index<0||index>=int(browser.entries.size()))return true;
            browser.selected=index;
            if(browser.entries[index].directory)moveSurfaceBrowserCategory(display,1);
            else loadSurfaceBrowserSelection(display);
            return true;
        }
        return true;
    }
    return false;
}

bool sequencerGridClick(int x,int y,bool right){
    if(!sequencerView||!sequencerPanelBox().contains(x,y))return false;
    auto snapshot=engine.snapshot();const auto& sequence=snapshot.sequences[snapshot.sequence];sequencerBar=std::clamp(sequencerBar,0,sequence.bars-1);
    if(sequencerPreviousBarBox().contains(x,y)){sequencerBar=std::max(0,sequencerBar-1);engine.setViewBar(sequencerBar);return true;}
    if(sequencerNextBarBox().contains(x,y)){sequencerBar=std::min(sequence.bars-1,sequencerBar+1);engine.setViewBar(sequencerBar);return true;}
    for(int bars=1;bars<=lab::MaxBars;++bars)if(sequencerLengthBox(bars).contains(x,y)){engine.setSequenceBars(bars);sequencerBar=std::min(sequencerBar,bars-1);markProjectDirty();status=L"Séquence "+number(snapshot.sequence+1)+L" : "+number(bars)+L" mesure(s).";return true;}
    const bool melodic=!usePadRows(snapshot);
    for(int row=0;row<lab::Pads;++row){
        const int pad=melodic?lab::Pads-1-row:row;
        if(sequencerRowLabelBox(row).contains(x,y)){selectTrack(pad);if(!melodic)selectPad(pad);status=melodic?L"Ligne mélodique "+noteName(lab::sequencerNote(sequence,pad))+L" sélectionnée.":L"Piste "+number(pad+1)+L" sélectionnée.";return true;}
        for(int step=0;step<lab::Steps;++step)if(sequencerCellBox(row,step).contains(x,y)){
            const int absolute=sequencerBar*lab::Steps+step;
            if(melodic){
                const int note=lab::sequencerNote(sequence,pad);
                if(sequence.melodyEvent(absolute,note))engine.deleteStepEvent(sequence.sourcePad,absolute,true,note);
                else if(!engine.insertStepEvent(note,absolute,true)){status=L"Ce pas contient déjà huit notes.";return true;}
                stepTrack=pad;
            }
            else {
                selectPad(pad);
                eventStep=step;
                if(right||!hasToneRows(snapshot)||!sequence.drum[pad][absolute]){
                    if(engine.togglePadStep(pad,absolute,padEntryPitch(snapshot,pad)))markProjectDirty();
                }
                if(hasToneRows(snapshot)){surface.bindDisplay(1,lab::DisplayModule::Sequencer);surface.focusDisplay(1);}
                status=L"Pad "+padName(pad)+L" · pas "+number(step+1);
                return true;
            }
            markProjectDirty();status=L"Pattern "+number(snapshot.sequence+1)+L" · mesure "+number(sequencerBar+1)+L" · step "+number(step+1)+(right?L" (clic droit)":L"");return true;
        }
    }
    return true;
}

void showSequencerView(){
    sequencerView=true;editStepPitch=false;const auto snapshot=engine.snapshot();
    const auto& sequence=snapshot.sequences[snapshot.sequence];
    sequencerBar=std::clamp(snapshot.viewBar,0,std::max(0,sequence.bars-1));engine.setViewBar(sequencerBar);
    status=L"Vue Séquenceur — pattern "+number(snapshot.sequence+1)+L", mesure "+number(sequencerBar+1)+L".";
}

enum class FutureContext { Pad,Step,Pattern,Mixer };
FutureContext futureContext()const{
    if(padMode==3)return FutureContext::Step;
    for(const auto& binding:surface.displays)if(binding.module==lab::DisplayModule::NextSequence)return FutureContext::Pattern;
    for(const auto& binding:surface.displays)if(binding.module==lab::DisplayModule::Mixer||binding.module==lab::DisplayModule::PadMixer)return FutureContext::Mixer;
    return FutureContext::Pad;
}
std::wstring futureCommandLabel(int index)const{
    static const std::array<std::wstring,18> step={L"BAR 1",L"BAR 2",L"BAR 3",L"BAR 4",L"BAR <",L"BAR >",L"FOLLOW",L"SEQ VIEW",L"COPY BAR",L"PASTE BAR",L"DUP NEXT",L"CLEAR BAR",L"TRACK −",L"TRACK +",L"EVENTS",L"GRID",L"PLAY",L"MENU"};
    static const std::array<std::wstring,18> pad={L"COPY PAD",L"PASTE PAD",L"CLEAR PAD",L"RESET PAD",L"COPY KIT",L"PASTE KIT",L"LOAD KIT",L"SAVE KIT",L"BROWSER",L"PROGRAMS",L"PAD EDIT",L"LAYERS",L"FX",L"PAD MIX",L"AUDITION",L"MUTE PAD",L"PADS",L"MENU"};
    static const std::array<std::wstring,18> pattern={L"COPY PAT",L"PASTE PAT",L"DUP PAT",L"CLEAR PAT",L"PREV PAT",L"NEXT PAT",L"QUEUE",L"SELECT NOW",L"LENGTH 1",L"LENGTH 2",L"LENGTH 3",L"LENGTH 4",L"PROGRAM",L"COPY KIT",L"NEW PAT",L"SONG",L"STEP",L"MENU"};
    static const std::array<std::wstring,18> mixer={L"LEVEL",L"PAN",L"BANK 1",L"BANK 2",L"TRACK −",L"TRACK +",L"UNITY",L"PAN C",L"MUTE",L"SOLO",L"TRACK MIX",L"PAD MIX",L"RESET PK",L"MASTER 0 dB",L"PAD EDIT",L"FX",L"PADS",L"MENU"};
    index=std::clamp(index,0,17);switch(futureContext()){case FutureContext::Step:return step[index];case FutureContext::Pattern:return pattern[index];case FutureContext::Mixer:return mixer[index];default:return pad[index];}
}
void editPatternClipboard(bool copy,const lab::Snapshot& snapshot){
    if(copy){
        copiedPattern=snapshot.sequence;
        status=L"Pattern "+number(copiedPattern+1)+L" copié sans son kit.";
    }else if(copiedPattern<0){
        status=L"Aucun pattern à coller.";
    }else{
        engine.copySequence(copiedPattern,snapshot.sequence);
        markProjectDirty();
        status=L"Pattern collé. Le kit de destination est conservé.";
    }
}

void editPadOrKit(int command,const lab::Snapshot& snapshot){
    switch(command){
    case CopyPad:
        copiedPad=selected;
        copiedPadProgram=snapshot.program;
        status=L"Pad "+padName(selected)+L" copié avec ses couches et réglages.";
        break;
    case PastePad:{
        if(copiedPad<0){status=L"Aucun pad copié.";break;}
        if(copiedPadProgram!=snapshot.program){status=L"Sélectionne un pad du programme d’origine pour coller.";break;}
        std::string error;
        if(!engine.copyProgramPad(copiedPad,selected,error)){status=wide(error);break;}
        markProjectDirty();
        status=L"Pad collé vers "+padName(selected)+L".";
        break;
    }
    case CopyKit:
        copiedKitProgram=snapshot.program;
        status=L"Kit / Program "+number(copiedKitProgram+1)+L" copié.";
        break;
    case PasteKit:{
        if(copiedKitProgram<0){status=L"Aucun kit copié.";break;}
        const int program=engine.duplicateProgram(copiedKitProgram,"Kit Copy");
        if(program<0){status=L"Aucun slot Program libre pour coller le kit.";break;}
        if(engine.assignProgramToSequence(snapshot.sequence,program)){
            programSelected=program;
            markProjectDirty();
            status=L"Kit collé dans un nouveau programme assigné au pattern.";
        }
        break;
    }
    }
}

void activateFutureCommand(int index){
    index=std::clamp(index,0,17);const auto context=futureContext();auto snapshot=engine.snapshot();
    if(context==FutureContext::Step){
        if(index<4)selectStepBar(index);else if(index==4)selectStepBar(snapshot.viewBar-1);else if(index==5)selectStepBar(snapshot.viewBar+1);else if(index==6){stepFollow=!stepFollow;if(stepFollow)selectStepBar(snapshot.playBar);status=stepFollow?L"FOLLOW actif.":L"FOLLOW coupé : édition fixe.";}else if(index==7)showSequencerView();else if(index==8)copyCurrentBar();else if(index==9)pasteCurrentBar();else if(index==10)duplicateCurrentBar();else if(index==11)clearCurrentBar();else if(index==12)selectStepTrack(stepTrack-1);else if(index==13)selectStepTrack(stepTrack+1);else if(index==14)showSurfaceEvents(surface.focusedDisplay);else if(index==15)cycleRecordQuantize();else if(index==16)dispatch({lab::SurfaceAction::PlayPause});else showSurfaceHome();return;
    }
    if(context==FutureContext::Pattern){
        if(index<2)editPatternClipboard(index==0,snapshot);else if(index==2){copiedPattern=snapshot.sequence;duplicateSourceSequence=snapshot.sequence;status=L"Duplicate armé — choisis A–H.";}else if(index==3)clearCurrentPattern();else if(index==4){const int target=std::max(0,snapshot.sequence-1);if(snapshot.playing)engine.queueSequence(target);else engine.selectSequence(target);}else if(index==5){const int target=std::min(lab::Sequences-1,snapshot.sequence+1);if(snapshot.playing)engine.queueSequence(target);else engine.selectSequence(target);}else if(index==6){engine.queueSequence((snapshot.sequence+1)%lab::Sequences);}else if(index==7){if(snapshot.queuedSequence>=0)engine.selectSequence(snapshot.queuedSequence);else status=L"Aucun pattern en attente à sélectionner.";}
        else if(index>=8&&index<=11){engine.setSequenceBars(index-7);markProjectDirty();}else if(index==12)showSurfacePrograms(surface.focusedDisplay);else if(index==13){copiedKitProgram=snapshot.program;status=L"Kit / Program "+number(copiedKitProgram+1)+L" copié.";}else if(index==14){engine.clearPattern();markProjectDirty();status=L"Nouveau pattern vide ; kit conservé.";}else if(index==15)showSurfaceSong(surface.focusedDisplay);else if(index==16)enterStepMode();else showSurfaceHome();return;
    }
    if(context==FutureContext::Mixer){
        if(index==0)mixerParameter=0;else if(index==1)mixerParameter=1;else if(index==2)showSurfaceMixer(0);else if(index==3)showSurfaceMixer(1);else if(index==4)selectStepTrack(stepTrack-1);else if(index==5)selectStepTrack(stepTrack+1);else if(index==6){engine.setTrackLevel(stepTrack,1);markProjectDirty();}else if(index==7){engine.setTrackPan(stepTrack,0);markProjectDirty();}else if(index==8)toggleTrackMute(stepTrack);else if(index==9)toggleTrackSolo(stepTrack);else if(index==10)showSurfaceMixer(mixerBank);else if(index==11)showSurfacePadMixer(padMixerBank);else if(index==12){engine.resetMeters();status=L"Crêtes réinitialisées.";}else if(index==13){engine.setVolume(1);markProjectDirty();}else if(index==14)showSurfaceProgram(surface.focusedDisplay);else if(index==15)showSurfaceInserts(surface.focusedDisplay);else if(index==16){sequencerView=false;}else showSurfaceHome();return;
    }
    if(index<2)editPadOrKit(index==0?CopyPad:PastePad,snapshot);
    else if(index==4||index==5)editPadOrKit(index==4?CopyKit:PasteKit,snapshot);
    else if(index==2){engine.deleteProgramPad(selected);markProjectDirty();status=L"Pad "+padName(selected)+L" vidé.";}else if(index==3){auto edit=snapshot.edits[selected];const int color=edit.color;edit=lab::PadEdit{};edit.color=color;engine.setEdit(selected,edit);markProjectDirty();status=L"Réglages du pad remis à l'unité ; sample conservé.";}
    else if(index==6)loadKit();else if(index==7)saveCurrentKit();else if(index==8)showSurfaceBrowser(surface.focusedDisplay);else if(index==9)showSurfacePrograms(surface.focusedDisplay);else if(index==10)showSurfaceProgram(surface.focusedDisplay);else if(index==11){showSurfaceProgram(surface.focusedDisplay);surface.displays[surface.focusedDisplay].page=4;}else if(index==12)showSurfaceInserts(surface.focusedDisplay);else if(index==13)showSurfacePadMixer(0);else if(index==14)play(selected);else if(index==15)toggleProgramPadMute(selected);else if(index==16){sequencerView=false;}else showSurfaceHome();
}

bool maschineClick(int x,int y,bool right){
    for(int display=0;display<2;++display)for(int soft=0;soft<4;++soft)if(surfaceSoftButtonBox(display,soft).contains(x,y)){
        activateSurfaceSoft(display,soft,mixerBank);return true;
    }
    for(int index=0;index<12;++index)if(index!=0&&index!=8&&index!=9&&shortcutBox(index).contains(x,y)){
        switch(index){
        case 1: showSurfacePrograms(surface.focusedDisplay);break;
        case 2: showSurfaceSong(surface.focusedDisplay);break;
        case 3: if(surface.shift)showSurfacePadMixer(0);else if(right)showSurfaceMixer(0);else showPerformanceTracks(true);break;
        case 4: showSurfaceBrowser(surface.focusedDisplay);break;
        case 5: openSampleEditor();break;
        case 6: dispatch({lab::SurfaceAction::PagePrevious});break;
        case 7: dispatch({lab::SurfaceAction::PageNext});break;
        case 10: handleAutomationCommand(right||surface.shift);break;
        case 11: showMacros(surface.focusedDisplay);break;
        }
        return true;
    }
    for(int column=0;column<3;++column)if(utilityButtonBox(column).contains(x,y)){
        if(column==0)showSurfaceHome();
        else if(column==1){sequencerView=false;status=L"Vue Pads — matrice de pads active.";}
        else showSequencerView();
        return true;
    }
    for(int mode=0;mode<4;++mode)if(modeBox(mode).contains(x,y)){
        if(mode==2){showSurfaceChords(surface.focusedDisplay);return true;}
        if(mode==3){if(performanceTrack)openPianoRoll();else enterStepMode();return true;}
        if(mode==1){openPianoRoll();return true;}
        performanceTrack=0;
        padMode=mode;
        if(mode==0){engine.setTrackProgram(stepTrack,lab::ProgramType::Drum);engine.setPerformanceMode(lab::PerformanceMode::Drum);markProjectDirty();}
        status=L"Pad Mode — les 16 pads jouent les samples du groupe.";
        if(surface.displays[1].module==lab::DisplayModule::PianoRoll)showSurfaceHome();
        return true;
    }
    for(int command=0;command<9;++command)if(sideCommandBox(command).contains(x,y)){
        if(command==0)openFixedVelocity();
        else if(command==1)showSurfaceSong(surface.focusedDisplay);
        else if(command==4)showVariation();
        else if(command==2){showSurfaceNextSequence(surface.focusedDisplay);status=L"Pattern / Clip — sélection des séquences.";}
        else if(command==3){if(right||surface.shift)showSurfaceListEdit();else showSurfaceEvents(surface.focusedDisplay);}
        else if(command==5){if(right||surface.shift)showSurfaceEditOperations();else {duplicateSourceSequence=engine.snapshot().sequence;status=L"Duplicate armé — clique maintenant sur A–H pour choisir le bloc de destination.";}}
        else if(command==6){selectLatch=!selectLatch;if(selectLatch)status=L"Select actif — choisis maintenant la piste avec un pad.";else status=L"Select relâché — piste "+number(stepTrack+1)+L".";}
        else if(command==7){soloLatch=!soloLatch;muteLatch=selectLatch=false;status=soloLatch?L"Solo actif — frappe un pad pour isoler sa piste.":L"Mode Solo relâché.";}
        else if(command==8){if(right||surface.shift)showSurfacePadMute();else {muteLatch=!muteLatch;soloLatch=selectLatch=false;status=muteLatch?L"Mute actif — frappe un pad pour couper sa piste.":L"Mode Mute relâché.";}}
        else status=std::array<std::wstring,9>{L"Fixed Velocity / 16 Vel",L"Scene / Section",L"Pattern / Clip",L"Events",L"Variation",L"Duplicate / Double",L"Select",L"Solo",L"Mute / Choke"}[command]+L" — commande visible, portage à venir.";
        return true;
    }
    for(int command=0;command<18;++command)if(futureCommandBox(command).contains(x,y)){activateFutureCommand(command);return true;}
    for(int row=0;row<2;++row)for(int column=0;column<3;++column)if(smallControlBox(column,row).contains(x,y)){
        switch(row*3+column){
        case 0:{auto snapshot=engine.snapshot();engine.setVolume(std::clamp(snapshot.volume+(right?-.05:.05),0.,1.));markProjectDirty();break;}
        case 1:if(surface.shift||right)openArpeggiator();else openNoteRepeat();break;
        case 2:openArpeggiator();break;
        case 3:status=L"LOCK · mémorisation de scène Maschine+ non portée dans LABS ONE.";break;
        case 4:openPerformancePage(lab::DisplayModule::Swing);break;
        case 5:showSurfaceTempo(surface.focusedDisplay);break;
        }
        return true;
    }
    if(tracksButton().contains(x,y)){if(right)showPerformanceTracks(true);else showPerformanceTracks(false);return true;}
    if(crossfadePanelButton().contains(x,y)){showCrossfade();return true;}
    for(int column=0;column<4;++column)if(performanceButtonBox(column).contains(x,y)){
        if(column==0)showSurfaceProgram(surface.focusedDisplay);else if(column==2)showSurfaceInserts(surface.focusedDisplay);else if(column==3){padMode=1;showSurfacePadPerform(surface.focusedDisplay);}
        else showSurfaceTone();
        return true;
    }
    for(int index=0;index<8;++index)if(transportBox(index).contains(x,y)){
        if(index==4)dispatch({lab::SurfaceAction::PlayPause});
        else if(index==0)restartPattern();
        else if(index==2)tapTempo();
        else if(index==1)showSurfaceEditOperations();
        else if(index==3)cycleRecordQuantize();
        else if(index==5)toggleRecord();
        else if(index==6)dispatch({lab::SurfaceAction::Stop});
        else if(index==7){surface.shift=!surface.shift;status=surface.shift?L"SHIFT actif.":L"SHIFT relâché.";}
        else status=L"Commande transport visible ; fonction pas encore portée.";
        return true;
    }
    if(sequencerGridClick(x,y,right))return true;
    for(int p=0;p<16&&!sequencerView;++p)if(padBox(p).contains(x,y)){
        if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::EditOperations){selectEditOperationPad(p);return true;}
        if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::ColorEditor){applySurfaceColor(p);return true;}
        if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::ListEdit){selectListEditTrack(p);return true;}
        if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::PadMute){selectPad(p);toggleProgramPadMute(p);return true;}
        if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::PadMixer){selectPad(p);if(right)toggleProgramPadMute(p);return true;}
        if(surface.displays[surface.focusedDisplay].module==lab::DisplayModule::TrackMute){selectTrack(p);if(surface.shift)toggleTrackSolo(p);else toggleTrackMute(p);return true;}
        if(soloLatch){selectTrack(p);toggleTrackSolo(p);status=L"Solo piste "+number(p+1)+L" basculé.";return true;}
        if(muteLatch){selectTrack(p);toggleTrackMute(p);status=L"Mute piste "+number(p+1)+L" basculé.";return true;}
        if(padMode==3&&(selectLatch||surface.shift)){stepTrack=p;selectPad(p);if(selectLatch)selectLatch=false;status=L"Step — piste "+number(stepTrack+1)+L" sélectionnée.";return true;}
        if(padMode==3){dispatch({lab::SurfaceAction::StepToggle,stepTrack,p});return true;}
        if(right&&padMode==0){selectPad(p);sampleMenu();return true;}
        if(!right){
            dispatch({lab::SurfaceAction::PadPress,p},&mouseMelody);
            if(mouseMelody)SetCapture(window);
        }else{
            LiveKeys tap;
            dispatch({lab::SurfaceAction::PadPress,p},&tap);
            endLiveMelody(tap);
        }
        return true;
    }
    for(int macro=0;macro<8;++macro)if(brandMacroBox(macro).contains(x,y)){
        selectedMacro=macro;
        if(right){
            if(surface.shift)startMacroLearn(macro);
            else assignMacro(macro);
        }else if(validMacroTarget(engine.snapshot(),macroTargets[macro])){
            macroDrag=macro;macroDragY=y;SetCapture(window);
        }else showMacros(surface.focusedDisplay);
        return true;
    }
    for(int buttonIndex=0;buttonIndex<8;++buttonIndex)if(brandPushBox(buttonIndex).contains(x,y)){if(right){lpdLearnPad=buttonIndex;status=L"LPD8 Learn — frappe le pad physique destiné au bloc "+std::wstring(1,wchar_t(L'A'+buttonIndex))+L".";}else selectPerformanceBlock(buttonIndex);return true;}
    if(brandMasterBox().contains(x,y)){
        const auto box=brandMasterBox();auto snapshot=engine.snapshot();engine.setVolume(std::clamp((x-(box.x+12))/double(box.w-24),0.,1.));markProjectDirty();
        return true;
    }
    return false;
}

void paintSurfaceKnob(HDC dc,int display,int knob,const lab::Snapshot& snapshot){
    const auto knobBox=surfaceKnobBox(display,knob);const int cx=knobBox.x+knobBox.w/2,cy=knobBox.y+22;
    double ratio=.5;bool assigned=false;
    const auto& binding=surface.displays[display];
    if(binding.module==lab::DisplayModule::Tone){
        const auto patch=instrumentEngine().tonePatch(binding.pad);
        if(patch){
            if(patch->instrument==lab::ToneInstrument::Ms1){
                ratio=patch->ms1[binding.slot][ms1Control(display,ms1Bank,knob)];
                assigned=true;
            }else{
            const auto& slot=patch->slots[lab::toneSlotIdentity(*patch,binding.slot)];
            const int parameter=display*4+knob;
            ratio=lab::modularControlRatio(slot,binding.page,parameter);
            assigned=*lab::modularControlLabel(slot,binding.page,parameter)!=0;
            }
        }
    }
    else if(binding.module==lab::DisplayModule::Sequencer&&display==1&&!stepDetails){ratio=stepBasicRatio(snapshot,knob);assigned=true;}
    else if(binding.module==lab::DisplayModule::PerformanceTracks){ratio=engine.busLevels()[knob];assigned=true;}
    else if(binding.module==lab::DisplayModule::Crossfade&&knob==0){ratio=snapshot.crossfade.position;assigned=true;}
    else if(binding.module==lab::DisplayModule::Arpeggiator){const int index=display*4+knob;ratio=double(arpKnobValue(snapshot.sequences[snapshot.sequence].arp,index))/arpKnobLimit(index);assigned=true;}
    else if(binding.module==lab::DisplayModule::PianoRoll){ratio=pianoRatio(performanceTrack?*instrumentPaint:snapshot,knob);assigned=true;}
    else if(binding.module==lab::DisplayModule::Mixer){const auto& track=snapshot.sequences[snapshot.sequence].tracks[mixerTrackFor(display,knob)];ratio=mixerParameter==0?track.level:(track.pan+1.)*.5;assigned=true;}
    else if(binding.module==lab::DisplayModule::PadMixer){const auto& edit=snapshot.edits[padMixerPadFor(display,knob)];ratio=padMixerParameter==0?edit.gain*.5:(edit.pan+1.)*.5;assigned=true;}
    else if(binding.module==lab::DisplayModule::Sample){const int pad=std::clamp(binding.pad,0,lab::Pads-1);if(binding.page==4){const auto& item=snapshot.layers[pad][std::clamp(binding.slot,0,lab::PadLayers-1)];ratio=knob==0?binding.slot/double(lab::PadLayers-1):knob==1?(item.velocityStart-1)/126.:knob==2?(item.velocityEnd-1)/126.:item.reverse?1.:0.;}else ratio=surfaceProgramRatio(snapshot.edits[pad],binding.page,knob);assigned=binding.page!=2||knob<2;}
    else if(binding.module==lab::DisplayModule::Keygroups){ratio=keyZoneRatio(snapshot,knob);assigned=snapshot.programs[snapshot.program].keyZones;}
    else if(binding.module==lab::DisplayModule::Events||(binding.module==lab::DisplayModule::Sequencer&&display==1)){
        const auto event=surfaceStepEvent(snapshot,binding.module==lab::DisplayModule::Events?binding:stepEventBinding());
        ratio=editStepPitch&&knob==0&&usePadRows(snapshot)?(event.pitch>=0?event.pitch:snapshot.sequences[snapshot.sequence].rootNote)/127.:surfaceEventRatio(event,knob);assigned=true;
    }
    else if(binding.module==lab::DisplayModule::Macros){const auto& target=macroTargets[binding.page*4+knob];ratio=target.value;assigned=validMacroTarget(snapshot,target);}
    else if(binding.module==lab::DisplayModule::Looper){ratio=(looperBars-1)/3.;assigned=knob==0;}
    else if(binding.module==lab::DisplayModule::Swing){ratio=(snapshot.sequences[snapshot.sequence].swing-50)/25.;assigned=knob==0;}
    else if(binding.module==lab::DisplayModule::FixedVelocity){ratio=fixedVelocity/127.;assigned=knob==0;}
    else if(binding.module==lab::DisplayModule::NoteRepeat){ratio=std::log2(snapshot.repeatDivision/4.)/3.;assigned=knob==0;}
    else if(binding.module==lab::DisplayModule::Variation){
        ratio=knob==0?variationDestination/double(lab::Sequences-1):knob==1?stepTrack/double(lab::Pads-1):(variationFills-1)/3.;assigned=knob<3;
    }
    else if(binding.module==lab::DisplayModule::ListEdit){ratio=listEditRatio(snapshot,display,knob);assigned=display==1||knob<3;}
    else if(binding.module==lab::DisplayModule::ColorEditor){ratio=surfaceColorRatio(snapshot,display,knob);assigned=display==0||knob<3;}
    else if(binding.module==lab::DisplayModule::EditOperations){ratio=editOperationRatio(snapshot,display,knob);assigned=display==1||knob<3;}
    else if(binding.module==lab::DisplayModule::Tempo){ratio=(snapshot.tempo-40.)/200.;assigned=knob<2;}
    else if(binding.module==lab::DisplayModule::Sequencer){const auto& sequence=snapshot.sequences[snapshot.sequence];if(display==0&&knob==0)ratio=stepTrack/15.;else if(display==0&&knob==1)ratio=sequence.bars>1?double(snapshot.viewBar)/(sequence.bars-1):0.;else if(display==0&&knob==2)ratio=(sequence.bars-1)/3.;else if(display==0&&knob==3)ratio=recordQuantize==4?0.:recordQuantize==8?.5:1.;else ratio=0.;assigned=display==0;}
    else if(binding.module==lab::DisplayModule::Chords){
        const auto& sequence=snapshot.sequences[snapshot.sequence];
        ratio=chordRatio(sequence,knob);assigned=knob<3||!freeChordBank(sequence);
    }
    else if(binding.module==lab::DisplayModule::PadPerform){const auto& sequence=snapshot.sequences[snapshot.sequence];if(knob==0)ratio=int(sequence.mode)/3.;else if(knob==1)ratio=sequence.sourcePad/15.;else if(knob==2)ratio=(sequence.rootNote-24)/60.;else ratio=sequence.bars>1?double(snapshot.viewBar)/(sequence.bars-1):0;assigned=true;}
    else if(binding.module==lab::DisplayModule::NextSequence){const auto& sequence=snapshot.sequences[snapshot.sequence];if(knob==0)ratio=snapshot.sequence/15.;else if(knob==1)ratio=(sequence.bars-1)/3.;else if(knob==2)ratio=sequence.bars>1?double(snapshot.viewBar)/(sequence.bars-1):0;else ratio=int(sequence.mode)/3.;assigned=true;}
    else if(binding.module==lab::DisplayModule::Song){if(knob==0)ratio=songChoice/15.;else if(knob==1)ratio=(songRepeats-1)/127.;else if(knob==2)ratio=snapshot.songLength>1?double(songSelected)/(snapshot.songLength-1):0;else ratio=0;assigned=knob<3;}
    else if(binding.module==lab::DisplayModule::Inserts){
        const auto& insert=snapshot.edits[binding.pad].inserts[binding.slot];
        const int parameter=binding.parameterForKnob(knob);
        if(parameter>=0&&parameter<lab::insertParameterCount(insert.effect)){ratio=insert.parameters[parameter];assigned=true;}
    }
    HBRUSH shadow=CreateSolidBrush(bg);HPEN shadowEdge=CreatePen(PS_SOLID,1,bg);auto oldB=SelectObject(dc,shadow),oldP=SelectObject(dc,shadowEdge);Ellipse(dc,cx-17,cy-15,cx+19,cy+21);SelectObject(dc,oldB);SelectObject(dc,oldP);DeleteObject(shadow);DeleteObject(shadowEdge);
    HBRUSH brush=CreateSolidBrush(themeButtons);HPEN edge=CreatePen(PS_SOLID,2,assigned?steel:line);
    oldB=SelectObject(dc,brush);oldP=SelectObject(dc,edge);Ellipse(dc,cx-17,cy-19,cx+17,cy+15);SelectObject(dc,oldB);SelectObject(dc,oldP);DeleteObject(brush);DeleteObject(edge);
    constexpr double pi=3.14159265358979323846;const double angle=(135.+270.*ratio)*pi/180.;
    HPEN mark=CreatePen(PS_SOLID,3,assigned?accent:muted);oldP=SelectObject(dc,mark);MoveToEx(dc,cx,cy-2,nullptr);LineTo(dc,cx+int(std::cos(angle)*10),cy-2+int(std::sin(angle)*10));SelectObject(dc,oldP);DeleteObject(mark);
    text(dc,{knobBox.x,knobBox.y+41,knobBox.w,13},L"P"+number(display*4+knob+1),8,assigned?accent:muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
}

void paintSurfaceDisplay(HDC dc,int display,const lab::Snapshot& snapshot){
    auto module=surfaceModuleBox(display),box=surfaceDisplayBox(display);bool focused=surface.focusedDisplay==display;
    round(dc,module,panel,focused?accent:line);
    round(dc,box,screen,focused?accent:line);
    const auto& binding=surface.displays[display];
    if(binding.module==lab::DisplayModule::TonePicker){
        const auto heading=display?L"PRESETS  ·  "+toneChoices[toneChoice]:(performanceTrack?L"TONE · PISTE "+number(performanceTrack+1):L"TONE  ·  PAD "+padName(binding.pad));
        text(dc,{box.x+14,box.y+9,box.w-28,24},heading,12,focused?accent:muted,FW_SEMIBOLD);
        if(display==0){
            for(int row=0;row<int(toneChoices.size());++row)
                button(dc,toneChoiceBox(row),toneChoices[row],row==toneChoice);
        }else{
            const int count=tonePresetCount();
            const int first=toneListFirst(tonePresetChoice,count);
            for(int row=0;row<ToneListRows&&first+row<count;++row)
                button(dc,toneListBox(1,row),tonePresetName(first+row),first+row==tonePresetChoice);
            if(toneChoice==0){
                button(dc,toneActionBox(1,0),L"Presets / dossier…");
                button(dc,toneActionBox(1,1),L"Source audio…");
            }
            button(dc,toneActionBox(1,2),toneChoice==2?L"RETIRER":L"OPEN");
        }
        return;
    }
    if(binding.module==lab::DisplayModule::Tone&&toneModuleChoice>=0){
        const auto title=L"MODULAR  ·  SLOT "+number(binding.slot+1)+L"  ·  19 MODULES";
        text(dc,{box.x+14,box.y+9,box.w-28,24},title,12,focused?accent:muted,FW_SEMIBOLD);
        if(display==1){
            for(int index=0;index<lab::ModularModuleCount;++index){
                const auto cell=modularModuleBox(index);
                const bool chosen=index==toneModuleChoice;
                round(dc,cell,chosen?accent:themeButtons,line);
                text(dc,{cell.x+6,cell.y,cell.w-12,cell.h},wide(lab::modularModuleName(index)),11,chosen?bg:ink,FW_SEMIBOLD);
            }
            button(dc,toneActionBox(1,0),L"Annuler");
            button(dc,toneActionBox(1,2),L"CHOISIR");
        }
        return;
    }
    if(binding.module==lab::DisplayModule::Tone){
        const auto patch=instrumentEngine().tonePatch(binding.pad);
        if(patch&&patch->instrument==lab::ToneInstrument::Ms1){
            const int page=binding.slot;
            auto title=L"MS1  ·  "+std::wstring(ms1PageNames[page])+L"  ·  PAD "+padName(binding.pad);
            if(page==lab::Ms1Osc)title+=display?L"  ·  OSC B":L"  ·  OSC A";
            text(dc,{box.x+14,box.y+9,box.w-28,24},title,12,focused?accent:muted,FW_SEMIBOLD);
            for(int bank=0;bank<2;++bank){
                const bool active=bank==ms1Bank;
                button(dc,ms1BankBox(display,bank),bank?L"BANQUE 2":L"BANQUE 1",active);
                for(int knob=0;knob<4;++knob){
                    const auto cell=ms1ControlBox(display,bank,knob);
                    const int control=ms1Control(display,bank,knob);
                    const auto value=patch->ms1[page][control];
                    const bool cursor=active&&focused&&knob==toneControl;
                    round(dc,cell,rowLight,cursor?accent:line);
                    text(dc,{cell.x+8,cell.y+2,29,20},L"P"+number(display*4+knob+1),8,active?accent:muted,FW_SEMIBOLD);
                    text(dc,{cell.x+37,cell.y+2,cell.w-44,20},ms1Labels[page][control],10,ink,FW_SEMIBOLD);
                    text(dc,{cell.x+8,cell.y+21,cell.w-16,16},ms1Value(page,control,value),9,active?ink:muted);
                    fill(dc,{cell.x+8,cell.y+39,std::max(1,int((cell.w-16)*value)),2},active?accent:muted);
                }
            }
            return;
        }
        const auto heading=L"TONE  ·  PAD "+padName(binding.pad)+L"  ·  "+(patch?L"MODULAR":L"SAMPLE");
        text(dc,{box.x+14,box.y+9,box.w-28,24},heading,12,focused?accent:muted,FW_SEMIBOLD);
        if(!patch){
            if(display==0)button(dc,toneActionBox(0,0),L"Modular");
            return;
        }
        const auto& slot=patch->slots[lab::toneSlotIdentity(*patch,binding.slot)];
        text(dc,{box.x+14,box.y+40,box.w-28,24},L"Slot "+number(binding.slot+1)+L" · "+wide(lab::modularModuleName(slot.type))+(slot.bypass?L" · Bypass":L""),11,ink);
        for(int knob=0;knob<4;++knob){
            const int parameter=display*4+knob;
            const auto* label=lab::modularControlLabel(slot,binding.page,parameter);
            if(!*label)continue;
            const int y=box.y+71+knob*41;
            const bool current=focused&&toneControl==knob;
            fill(dc,{box.x+14,y,box.w-28,35},rowLight);
            text(dc,{box.x+24,y,44,35},L"P"+number(parameter+1),10,current?ink:accent,FW_SEMIBOLD);
            text(dc,{box.x+68,y,210,35},wide(label),11,ink);
            const auto value=wide(lab::modularControlValue(slot,binding.page,parameter));
            text(dc,{box.x+290,y,box.w-316,35},value,11,ink,FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
        }
        static const std::array<const wchar_t*,6> waves={L"Impact",L"Sinus",L"Triangle",L"Dent de scie",L"Carré",L"Sans source"};
        if(display==0){
            button(dc,toneActionBox(0,0),L"Choix TONE");
            button(dc,toneActionBox(0,1),patch->source?L"Source · Audio":L"Source · "+std::wstring(patch->modular.legacyFm?L"FM historique":waves[patch->waveform]));
            button(dc,toneActionBox(0,2),L"Paramètres "+number(binding.page+1)+L"/"+number(lab::modularControlPages(slot.type)));
        }else{
            button(dc,toneActionBox(1,0),L"Type");
            button(dc,toneActionBox(1,1),slot.bypass?L"Activer":L"Bypass");
            button(dc,toneActionBox(1,2),L"Déplacer →");
        }
        return;
    }
    if(isSurfacePerformancePage(binding.module)){
        if(binding.module==lab::DisplayModule::Macros){
            text(dc,{box.x+14,box.y+9,500,24},L"MACROS · "+std::wstring(automationWrite?L"AUTO WRITE":L"ASSIGNATIONS"),12,accent,FW_SEMIBOLD);
            for(int row=0;row<4;++row){
                const int macro=binding.page*4+row;
                const auto& target=macroTargets[macro];
                const auto b=surfaceMixerTrackBox(display,row);
                const bool valid=validMacroTarget(snapshot,target), chosen=selectedMacro==macro;
                round(dc,b,chosen?goldShade:panel,chosen?accent:line);
                const auto targetText=valid?L"Pad "+number(target.pad+1)+L" · FX "+number(target.slot+1)+L" · "+
                    wide(lab::insertParameterName(snapshot.edits[target.pad].inserts[target.slot].effect,target.parameter)):L"Aucune cible FX";
                const auto& midi=lpdKnobs[macro];
                const auto midiText=lpdLearnKnob==macro?L"MIDI LEARN en attente":midi.cc>=0?L"CC "+number(midi.cc)+L" · canal "+number(midi.channel+1):L"MIDI non assigné";
                text(dc,{b.x+10,b.y+2,b.w-22,20},L"M"+number(macro+1)+L" · "+targetText+L" · "+number(int(std::lround(target.value*100)))+L" %",10,ink,FW_SEMIBOLD,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
                text(dc,{b.x+10,b.y+23,b.w-22,17},midiText,9,muted);
            }
            text(dc,{box.x+14,box.y+263,510,22},L"Sélectionne une ligne. LIER FX reprend le dernier paramètre modifié.",9,muted);
        }else{
            std::wstring title,first,second,third;
            if(binding.module==lab::DisplayModule::NoteRepeat){
                title=L"NOTE REPEAT / ARP";
                first=snapshot.noteRepeat?(snapshot.arpeggiator?L"ARP ACTIF":L"REPEAT ACTIF"):L"DÉSACTIVÉ";
                second=L"DIVISION 1/"+number(snapshot.repeatDivision);
                third=L"Choisis une division, puis maintiens un pad ou une touche.";
            }else if(binding.module==lab::DisplayModule::FixedVelocity){
                title=L"FIXED VELOCITY";
                first=fixedVelocity?L"VÉLOCITÉ FIXE · "+number(fixedVelocity):L"VÉLOCITÉ MIDI ACTIVE";
                second=L"P1 règle la valeur de 1 à 127. 0 rétablit la vélocité du jeu.";
                third=L"Les événements déjà enregistrés restent à leur valeur.";
            }else if(binding.module==lab::DisplayModule::Sampler){
                title=L"SAMPLER · ENTRÉE AUDIO";
                first=waveInput.recording()?L"ENREGISTREMENT":waveInput.frames()>0?L"PRISE DISPONIBLE":L"PRÊT";
                first+=L" · "+number(waveInput.frames()/lab::Rate)+L" s";
                second=inputDeviceName();
                third=L"REC / STOP capture jusqu’à 60 secondes. SAUVER WAV et CHARGER PAD écrivent dans samples / Enregistrements.";
            }else if(binding.module==lab::DisplayModule::Looper){
                const auto capture=engine.loopCaptureInfo();
                title=L"LOOPER · SORTIE MASTER";
                const std::array<const wchar_t*,4> states={L"PRÊT",L"ATTENTE DU DÉBUT DE MESURE",L"ENREGISTREMENT",L"PRISE DISPONIBLE"};
                first=states[int(capture.state)];
                if(capture.total)first+=L" · "+number(100*capture.frames/capture.total)+L" %";
                second=L"P1 · "+number(looperBars)+L" mesure(s)     REVERSE "+std::wstring(looperReverse?L"ON":L"OFF");
                third=L"REC prend le mix. OVERDUB ajoute une prise. SAUVER crée le WAV dans samples / Enregistrements.";
            }else if(binding.module==lab::DisplayModule::Swing){
                title=L"SWING · PATTERN "+number(snapshot.sequence+1);
                first=number(snapshot.sequences[snapshot.sequence].swing)+L" %";
                second=L"P1 · 50 % droit, jusqu’à 75 %";
                third=L"Décale une double croche sur deux et conserve la longueur de la boucle.";
            }else{
                title=L"VARIATION RYTHMIQUE";
                first=L"Source "+number(variationSource+1)+L" → Destination "+number(variationDestination+1);
                second=L"P2 · PISTE "+number(stepTrack+1)+L"    P3 · "+number(variationFills)+L" AJOUT(S) PAR MESURE";
                third=L"P1 choisit la destination. GÉNÉRER ajoute des coups légers sur des contretemps libres.";
            }
            text(dc,{box.x+14,box.y+9,520,24},title,12,accent,FW_SEMIBOLD);
            text(dc,{box.x+14,box.y+66,520,40},first,18,ink,FW_BOLD);
            text(dc,{box.x+14,box.y+117,520,37},second,11,ink);
            text(dc,{box.x+14,box.y+173,520,53},third,10,muted,FW_NORMAL,DT_LEFT|DT_WORDBREAK);
        }
        return;
    }
    if(binding.module==lab::DisplayModule::PerformanceTracks){paintPerformanceTracks(dc,snapshot);return;}
    if(binding.module==lab::DisplayModule::Crossfade){paintCrossfade(dc,snapshot);return;}
    if(binding.module==lab::DisplayModule::Arpeggiator){paintArpeggiator(dc,display,snapshot);return;}
    if(binding.module==lab::DisplayModule::PianoRoll){paintPianoRoll(dc,performanceTrack?*instrumentPaint:snapshot);return;}
    if(binding.module==lab::DisplayModule::Sequencer){
        const auto& sequence=snapshot.sequences[snapshot.sequence];const bool melodic=!usePadRows(snapshot);const std::wstring pattern=snapshot.sequence<8?std::wstring(1,wchar_t(L'A'+snapshot.sequence)):number(snapshot.sequence+1);
        text(dc,{box.x+14,box.y+9,330,24},L"ÉCRAN "+std::wstring(display?L"B":L"A")+L"  ·  STEP  ·  PATTERN "+pattern,12,focused?accent:muted,FW_SEMIBOLD);text(dc,{box.x+350,box.y+9,176,24},snapshot.playing?L"PLAY "+number(snapshot.playBar+1)+L" / "+number(sequence.bars):L"STOP",9,snapshot.playing?gold:muted,FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        if(display==0){
            const std::array<std::wstring,4> names={L"Piste",L"Mesure édition",L"Longueur pattern",L"Grille REC"};
            const std::array<std::wstring,4> values={pianoOpen()?L"Pad "+padName(pianoTrack(snapshot)):melodic?noteName(lab::sequencerNote(sequence,stepTrack)):number(stepTrack+1)+L" · "+wide(snapshot.names[stepTrack])+(snapshot.modular[stepTrack]?L" · "+noteName(padEntryPitch(snapshot,stepTrack)):L""),number(snapshot.viewBar+1)+L" / "+number(sequence.bars)+(stepFollow?L" · FOLLOW":L" · FIXE"),number(sequence.bars)+L" mesure(s)",recordQuantizeName()};
            for(int row=0;row<4;++row){const int y=box.y+48+row*55;fill(dc,{box.x+14,y,box.w-28,46},row%2?rowLight:rowDark);text(dc,{box.x+24,y,42,46},L"P"+number(row+1),10,accent,FW_SEMIBOLD);text(dc,{box.x+68,y,160,46},names[row],10,muted);text(dc,{box.x+226,y,200,46},values[row],11,ink,FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
        }else{
            const int first=snapshot.viewBar*lab::Steps;
            const int note=melodic?lab::sequencerNote(sequence,stepTrack):-1;
            for(int step=0;step<lab::Steps;++step){
                const auto cell=surfaceStepCell(display,step);
                const int absolute=first+step;
                const auto* event=melodic?sequence.melodyEvent(absolute,note):sequence.drum[stepTrack][absolute]?&sequence.drumEvents[stepTrack][absolute]:nullptr;
                const bool play=snapshot.playing&&snapshot.playBar==snapshot.viewBar&&snapshot.step==step;
                round(dc,cell,event?gold:play?metalRaised:panel,step==eventStep?accent:play?ink:line);
                text(dc,{cell.x,cell.y+5,cell.w,22},number(step+1),11,event?bg:ink,FW_BOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
                text(dc,{cell.x,cell.y+37,cell.w,20},event?(event->pitch>=0?noteName(event->pitch):L"VEL "+number(event->velocity)):L"—",8,event?bg:muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            }
            const auto event=surfaceStepEvent(snapshot,stepEventBinding());
            button(dc,stepDetailsBox(),stepDetails?L"Retour aux pas":L"Événements",stepDetails);
            button(dc,stepGrooveBox(),L"Groove "+number(sequence.swing)+L"%");
            if(stepDetails){
                const auto details=L"P5 "+(editStepPitch&&!melodic?noteName(event.pitch>=0?event.pitch:sequence.rootNote):L"Vel "+number(event.velocity))+
                    L" · P6 Prob "+number(event.probability)+L"% · P7 Rat ×"+number(event.ratchet)+L" · P8 Durée "+number(event.length);
                text(dc,{box.x+14,box.y+253,box.w-28,27},details,10,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            }else{
                const auto level=sequence.tracks[melodic?sequence.sourcePad:stepTrack].level;
                const std::array<std::wstring,4> labels={L"Pas "+number(eventStep+1),L"Vélocité "+number(event.velocity),
                    L"Volume "+number(int(std::lround(level*100)))+L"%",L"Swing "+number(sequence.swing)+L"%"};
                for(int knob=0;knob<4;++knob)
                    text(dc,{box.x+knob*138,box.y+253,138,27},labels[knob],10,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            }
        }
        return;
    }
    if(binding.module==lab::DisplayModule::Keygroups){
        const auto& program=snapshot.programs[snapshot.program];
        const int first=selected/8*8;
        text(dc,{box.x+14,box.y+9,188,24},L"PROGRAM EDIT  ·  KEYGROUP",12,focused?accent:muted,FW_SEMIBOLD);
        if(!program.keyZones){
            text(dc,{box.x+14,box.y+46,box.w-28,32},L"Ouvre un Program Keygroup.",11,muted);
            return;
        }
        const auto title=wide(program.name)+L"  ·  "+number(first+1)+L"–"+number(first+8);
        text(dc,{box.x+204,box.y+9,box.w-306,24},title,9,muted,FW_NORMAL,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        button(dc,surfacePagePreviousBox(display),L"<");
        button(dc,surfacePageNextBox(display),L">");
        fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        for(int local=0;local<8;++local){
            const int index=first+local;
            const auto& zone=snapshot.keyZones[index];
            const auto& layers=snapshot.layers[index];
            const auto sample=std::find_if(layers.begin(),layers.end(),[](const auto& layer){return layer.loaded;});
            const auto b=surfaceDisplayItemBox(display,local);
            const bool current=index==selected;
            if(current)round(dc,b,accent,accent);
            else fill(dc,b,local%2?rowLight:rowDark);
            text(dc,{b.x+9,b.y+3,b.w-18,18},number(index+1)+L"  "+(sample==layers.end()?L"Vide":wide(sample->name)),
                 10,current?bg:ink,FW_SEMIBOLD,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
            const auto notes=L"RACINE "+noteName(zone.root)+L"   ·   "+noteName(zone.low)+L" à "+noteName(zone.high);
            text(dc,{b.x+9,b.y+22,b.w-18,17},notes,9,current?bg:muted);
        }
        text(dc,{box.x+14,box.y+270,box.w-28,16},L"P1 ZONE     P2 RACINE     P3 NOTE BASSE     P4 NOTE HAUTE",9,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        return;
    }
    if(binding.module==lab::DisplayModule::Programs){
        text(dc,{box.x+14,box.y+9,310,24},L"ÉCRAN "+std::wstring(display?L"B":L"A")+L"  ·  PROGRAM MANAGER",12,focused?accent:muted,FW_SEMIBOLD);
        text(dc,{box.x+316,box.y+9,124,24},L"PATTERN "+number(snapshot.sequence+1),9,muted,FW_NORMAL,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        const int assigned=snapshot.sequences[snapshot.sequence].program;
        for(int local=0;local<8;++local){const int index=display*8+local;const auto& info=snapshot.programs[index];const auto b=surfaceDisplayItemBox(display,local);const bool selectedProgram=index==programSelected,linked=index==assigned;
            if(selectedProgram)round(dc,b,accent,accent);else fill(dc,b,local%2?rowLight:rowDark);
            text(dc,{b.x+9,b.y+3,b.w-18,18},number(index+1)+L"  "+(info.used?wide(info.name):L"— SLOT VIDE —"),9,selectedProgram?bg:(info.used?ink:muted),selectedProgram?FW_SEMIBOLD:FW_NORMAL);
            text(dc,{b.x+9,b.y+23,b.w-18,16},linked?L"ASSIGNÉ AU PATTERN":(info.used?(info.type==lab::ProgramType::Drum?L"DRUM PROGRAM":L"KEYGROUP"):L"NOUVEAU DISPONIBLE"),8,selectedProgram?bg:(linked?accent:muted),linked?FW_SEMIBOLD:FW_NORMAL);
        }
        text(dc,{box.x+14,box.y+270,box.w-28,16},L"ENCODEUR : CHOISIR · ENTER/CLIC DROIT : ASSIGNER",8,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);return;
    }
    if(binding.module==lab::DisplayModule::TrackMute){
        text(dc,{box.x+14,box.y+9,300,24},L"ÉCRAN "+std::wstring(display?L"B":L"A")+L"  ·  TRACK MUTES",12,focused?accent:muted,FW_SEMIBOLD);
        text(dc,{box.x+316,box.y+9,124,24},L"PISTES "+number(display*8+1)+L"–"+number(display*8+8),9,muted,FW_NORMAL,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        for(int local=0;local<8;++local){const int track=display*8+local;const auto& data=snapshot.sequences[snapshot.sequence].tracks[track];const auto b=surfaceTrackMuteBox(display,local);const bool selectedTrack=track==stepTrack;round(dc,b,data.mute?carmineShade:(selectedTrack?goldShade:rowLight),data.solo?gold:(selectedTrack?accent:line));text(dc,{b.x+9,b.y+4,b.w-18,18},number(track+1)+L"  "+wide(snapshot.names[track]),10,data.mute?carmine:ink,FW_SEMIBOLD);const std::wstring state=(data.mute?std::wstring(L"MUTE  "):std::wstring(L"ACTIF  "))+(data.solo?L"SOLO":L"");text(dc,{b.x+9,b.y+23,b.w-18,17},state,8,data.solo?gold:muted,FW_SEMIBOLD);}
        text(dc,{box.x+14,box.y+272,box.w-28,14},L"CLIC / ENTER : MUTE  ·  SHIFT + PAD : SOLO",8,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);return;
    }
    if(binding.module==lab::DisplayModule::Mixer){
        text(dc,{box.x+14,box.y+9,290,24},L"ÉCRAN "+std::wstring(display?L"B":L"A")+L"  ·  TRACK MIXER",12,focused?accent:muted,FW_SEMIBOLD);
        text(dc,{box.x+292,box.y+9,148,24},(automationWrite?L"AUTO WRITE · ":L"")+number(mixerBank*8+1)+L"–"+number(mixerBank*8+8),9,automationWrite?carmine:muted,automationWrite?FW_SEMIBOLD:FW_NORMAL,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        for(int row=0;row<4;++row){
            const int trackIndex=mixerTrackFor(display,row);const auto& track=snapshot.sequences[snapshot.sequence].tracks[trackIndex];auto b=surfaceMixerTrackBox(display,row);const bool selectedTrack=trackIndex==stepTrack;fill(dc,b,selectedTrack?goldShade:(row%2?rowLight:rowDark));
            const std::wstring type=snapshot.modular[trackIndex]?L"T":track.program==lab::ProgramType::Drum?L"D":L"K";text(dc,{b.x+10,b.y+2,190,20},number(trackIndex+1)+L" ["+type+L"] "+wide(snapshot.names[trackIndex]),9,selectedTrack?accent:ink,FW_SEMIBOLD,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
            int automationPoints=0;const auto& lane=mixerParameter==0?snapshot.sequences[snapshot.sequence].trackAutomation[trackIndex].level:snapshot.sequences[snapshot.sequence].trackAutomation[trackIndex].pan;for(int step=0;step<snapshot.sequences[snapshot.sequence].bars*lab::Steps;++step)if(lane[step]!=lab::AutomationUnset)++automationPoints;
            std::wstring flags=(track.armed?std::wstring(L"REC "):std::wstring())+(track.solo?L"SOLO ":L"")+(track.mute?L"MUTE":L"");if(flags.empty())flags=automationPoints?L"AUTO "+number(automationPoints):L"PAD "+number(int(std::round(snapshot.edits[trackIndex].gain*100)))+L"%";text(dc,{b.x+204,b.y+2,74,20},flags,8,automationPoints?carmine:(snapshot.edits[trackIndex].gain>1.0001?gold:(track.mute?carmine:(track.solo?gold:muted))),FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
            const std::wstring value=mixerParameter==0?L"LEVEL "+number(int(std::round(track.level*100)))+L" %":(std::abs(track.pan)<.01?L"PAN C":track.pan<0?L"PAN L "+number(int(std::round(-track.pan*100))):L"PAN R "+number(int(std::round(track.pan*100))));text(dc,{b.x+278,b.y+2,108,20},value,9,accent,FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
            const double peak=snapshot.trackPeaks[trackIndex],peakDb=peak>0?20.*std::log10(peak):-60.;text(dc,{b.x+390,b.y+2,124,20},peak>0?L"PK "+decimal(peakDb,1)+L" dB":L"PK −∞",8,peak>1.00001?carmine:(peakDb> -6?gold:muted),FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
            const Box meter{b.x+10,b.y+29,b.w-20,10};round(dc,meter,screen,line);const int lit=int((meter.w-4)*std::clamp((peakDb+48.)/54.,0.,1.));if(lit>0)fill(dc,{meter.x+2,meter.y+2,lit,meter.h-4},peak>1.00001?carmine:(peakDb> -6?gold:accent));const int zero=meter.x+2+int((meter.w-4)*(48./54.));fill(dc,{zero,meter.y-1,1,meter.h+2},RGB(235,235,235));
        }
        text(dc,{box.x+14,box.y+268,box.w-28,16},automationWrite?L"AUTO WRITE : mouvements enregistrés au step du transport":(mixerParameter==0?L"KNOBS : LEVEL 0–100 % par pas de 1 % · bas : PAN":L"KNOBS : PAN · haut : LEVEL · gauche/droite : banques"),9,automationWrite?carmine:muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);return;
    }
    if(binding.module==lab::DisplayModule::PadMixer){
        text(dc,{box.x+14,box.y+9,290,24},L"ÉCRAN "+std::wstring(display?L"B":L"A")+L"  ·  PAD MIXER",12,focused?accent:muted,FW_SEMIBOLD);
        text(dc,{box.x+310,box.y+9,130,24},L"PADS "+number(padMixerBank*8+1)+L"–"+number(padMixerBank*8+8),9,muted,FW_NORMAL,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        for(int row=0;row<4;++row){const int pad=padMixerPadFor(display,row);const auto& edit=snapshot.edits[pad];auto b=surfaceMixerTrackBox(display,row);const bool selectedPad=pad==selected;fill(dc,b,edit.mute?carmineShade:(selectedPad?goldShade:(row%2?rowLight:rowDark)));text(dc,{b.x+10,b.y,b.w-210,b.h},padName(pad)+L"  "+wide(snapshot.names[pad]),10,selectedPad?accent:(edit.mute?carmine:ink),FW_SEMIBOLD,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);text(dc,{b.x+b.w-202,b.y,90,b.h},edit.mute?L"MUTE":L"ACTIF",8,edit.mute?carmine:muted,FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);const std::wstring value=padMixerParameter==0?number(int(std::round(edit.gain*100)))+L" %":(std::abs(edit.pan)<.01?L"C":edit.pan<0?L"L "+number(int(std::round(-edit.pan*100))):L"R "+number(int(std::round(edit.pan*100))));text(dc,{b.x+b.w-102,b.y,92,b.h},value,10,accent,FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        text(dc,{box.x+14,box.y+268,box.w-28,16},padMixerParameter==0?L"KNOBS : LEVEL · bas : PAN · clic droit : MUTE":L"KNOBS : PAN · haut : LEVEL · gauche/droite : banques",9,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);return;
    }
    if(binding.module==lab::DisplayModule::PadMute){
        text(dc,{box.x+14,box.y+9,300,24},L"ÉCRAN "+std::wstring(display?L"B":L"A")+L"  ·  PAD MUTES",12,focused?accent:muted,FW_SEMIBOLD);
        text(dc,{box.x+316,box.y+9,124,24},L"PROGRAM "+number(snapshot.program+1),9,muted,FW_NORMAL,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        for(int local=0;local<8;++local){const int pad=display*8+local;const auto& edit=snapshot.edits[pad];const auto b=surfaceTrackMuteBox(display,local);const bool selectedPad=pad==selected;round(dc,b,edit.mute?carmineShade:(selectedPad?goldShade:rowLight),selectedPad?accent:line);text(dc,{b.x+9,b.y+4,b.w-18,18},padName(pad)+L"  "+wide(snapshot.names[pad]),10,edit.mute?carmine:ink,FW_SEMIBOLD,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);const std::wstring group=edit.chokeGroup<0?L"AUCUN GROUPE":L"CHOKE "+number(edit.chokeGroup+1);text(dc,{b.x+9,b.y+23,b.w-18,17},(edit.mute?L"MUTE · ":L"ACTIF · ")+group,8,edit.mute?carmine:muted,FW_SEMIBOLD);}
        text(dc,{box.x+14,box.y+272,box.w-28,14},L"CLIC / PAD / ENTER : MUTE PROGRAM",8,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);return;
    }
    if(binding.module==lab::DisplayModule::Browser){
        const auto& browser=browsers[display];
        text(dc,{box.x+14,box.y+9,290,24},L"ÉCRAN "+std::wstring(display?L"B":L"A")+(isModularSourceBrowser(display)?L"  ·  SOURCE MODULAR  ·  PAD ":L"  ·  BROWSER  ·  PAD ")+padName(binding.pad),12,focused?accent:muted,FW_SEMIBOLD);
        button(dc,surfaceBrowserSourceBox(display),browser.external?L"SOURCE · PC":L"SOURCE · BIBLIO");
        fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        button(dc,surfaceBrowserPreviousBox(display),L"<");button(dc,surfaceBrowserCategoryBox(display),surfaceBrowserPath(browser),true);button(dc,surfaceBrowserNextBox(display),L">");
        for(int row=0;row<5;++row){auto b=surfaceBrowserFileBox(display,row);const int index=browser.scroll+row;const bool selectedFile=index==browser.selected&&index<int(browser.entries.size());
            if(selectedFile)round(dc,b,accent,accent);else fill(dc,b,row%2?rowLight:rowDark);
            const bool directory=index<int(browser.entries.size())&&browser.entries[index].directory;const std::wstring name=index<int(browser.entries.size())?(directory?L"[DOSSIER]  ":L"")+browser.entries[index].path.filename().wstring():(row==0&&browser.entries.empty()?L"Dossier vide":L"");
            text(dc,{b.x+10,b.y,b.w-20,b.h},name,10,selectedFile?bg:(browser.entries.empty()?muted:ink),selectedFile?FW_SEMIBOLD:FW_NORMAL);
        }
        const bool directory=browser.selected>=0&&browser.selected<int(browser.entries.size())&&browser.entries[browser.selected].directory;button(dc,surfaceBrowserModeBox(display),surfaceBrowserModeName(browser.auditionMode),browser.auditionMode>0);button(dc,surfaceBrowserAuditionBox(display),L"Écouter",browser.auditionMode>0&&!directory);button(dc,surfaceBrowserLoadBox(display),directory?L"Ouvrir":isModularSourceBrowser(display)?L"Injecter":L"Charger",!browser.entries.empty());button(dc,surfaceBrowserManageBox(display),libraryImport.valid()?L"Import en cours":browser.external?L"Source":L"Gérer");
        return;
    }
    if(binding.module==lab::DisplayModule::Chords){
        const auto& sequence=snapshot.sequences[snapshot.sequence];
        const auto& settings=sequence.chords;
        const bool free=freeChordBank(sequence);
        const bool minor=free?sequence.mode==lab::PerformanceMode::Minor:settings.minor;
        static const std::array<const wchar_t*,3> banks={L"Triades libres",L"Degrés de la gamme",L"Progressions"};
        text(dc,{box.x+14,box.y+9,360,24},L"PAD PERFORM  ·  CHORDS",12,focused?accent:muted,FW_SEMIBOLD);
        fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        const std::array<const wchar_t*,4> labels={L"Banque",L"Tonique",L"Gamme",L"Voix"};
        const std::array<std::wstring,4> values={banks[int(settings.bank)],noteName(free?sequence.rootNote:settings.tonic),
                                                minor?L"Mineure naturelle":L"Majeure",!free&&settings.sevenths?L"Septième":L"Triade"};
        for(int knob=0;knob<4;++knob){
            const int y=box.y+48+knob*50;
            fill(dc,{box.x+14,y,box.w-28,42},knob%2?rowLight:rowDark);
            text(dc,{box.x+24,y,42,42},L"P"+number(display*4+knob+1),10,accent,FW_SEMIBOLD);
            text(dc,{box.x+68,y,175,42},labels[knob],10,muted);
            text(dc,{box.x+252,y,262,42},values[knob],11,ink,FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
        }
        if(settings.bank==lab::ChordBank::Progressions){
            text(dc,{box.x+14,box.y+247,box.w-28,17},L"PADS 1–4  I–V–VI–IV      5–8  VI–IV–I–V",9,muted);
            text(dc,{box.x+14,box.y+265,box.w-28,17},L"PADS 9–12  II–V–I–VI      13–16  I–VI–II–V",9,muted);
        }
        return;
    }
    if(binding.module==lab::DisplayModule::PadPerform){
        const auto& sequence=snapshot.sequences[snapshot.sequence];text(dc,{box.x+14,box.y+9,360,24},L"ÉCRAN "+std::wstring(display?L"B":L"A")+L"  ·  PAD NOTES / KEYGROUP",12,focused?accent:muted,FW_SEMIBOLD);fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        const std::array<std::wstring,4> labels={L"Type",L"Sample source",L"Note racine",L"Mesure affichée"};const std::array<std::wstring,4> values={performanceModeName(sequence.mode),L"Pad "+padName(sequence.sourcePad)+L" · "+wide(snapshot.names[sequence.sourcePad]),noteName(sequence.rootNote),number(snapshot.viewBar+1)+L" / "+number(sequence.bars)};
        for(int knob=0;knob<4;++knob){const int y=box.y+48+knob*55;fill(dc,{box.x+14,y,box.w-28,46},knob%2?rowLight:rowDark);text(dc,{box.x+24,y,42,46},L"P"+number(display*4+knob+1),10,accent,FW_SEMIBOLD);text(dc,{box.x+68,y,144,46},labels[knob],10,muted);text(dc,{box.x+210,y,216,46},values[knob],11,ink,FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}return;
    }
    if(binding.module==lab::DisplayModule::NextSequence){
        const auto& sequence=snapshot.sequences[snapshot.sequence];text(dc,{box.x+14,box.y+9,360,24},L"ÉCRAN "+std::wstring(display?L"B":L"A")+L"  ·  NEXT SEQUENCE",12,focused?accent:muted,FW_SEMIBOLD);fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        const std::array<std::wstring,4> labels={L"Séquence",L"Longueur",L"Mesure édition",L"Vue séquenceur"};const std::array<std::wstring,4> values={number(snapshot.sequence+1)+L" · "+wide(sequence.name),number(sequence.bars)+L" mesure(s)",number(snapshot.viewBar+1)+L" / "+number(sequence.bars),performanceModeName(sequence.mode)};
        for(int knob=0;knob<4;++knob){const int y=box.y+48+knob*55;fill(dc,{box.x+14,y,box.w-28,46},knob%2?rowLight:rowDark);text(dc,{box.x+24,y,42,46},L"P"+number(display*4+knob+1),10,accent,FW_SEMIBOLD);text(dc,{box.x+68,y,144,46},labels[knob],10,muted);text(dc,{box.x+210,y,216,46},values[knob],11,ink,FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}text(dc,{box.x+14,box.y+268,box.w-28,18},snapshot.queuedSequence>=0?L"En attente : Sequence "+number(snapshot.queuedSequence+1):L"Pads 1–16 : sélectionner / mettre en attente",9,snapshot.queuedSequence>=0?gold:muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);return;
    }
    if(binding.module==lab::DisplayModule::Song){
        text(dc,{box.x+14,box.y+9,360,24},L"ÉCRAN "+std::wstring(display?L"B":L"A")+L"  ·  SONG EDITOR",12,focused?accent:muted,FW_SEMIBOLD);text(dc,{box.x+330,box.y+9,96,24},number(snapshot.songLength)+L" étapes",9,muted,FW_NORMAL,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);fill(dc,{box.x+14,box.y+39,box.w-28,1},line);button(dc,surfaceSongActionBox(display,0),L"Ajouter");button(dc,surfaceSongActionBox(display,1),L"Supprimer");button(dc,surfaceSongActionBox(display,2),snapshot.songPlaying?L"Stop":L"Lire",snapshot.songPlaying);button(dc,surfaceSongActionBox(display,3),L"Effacer");
        const int first=std::clamp(songSelected-1,0,std::max(0,snapshot.songLength-4));for(int row=0;row<4;++row){const int index=first+row;auto b=surfaceSongRowBox(display,row);const bool selectedRow=index==songSelected&&index<snapshot.songLength,playing=index==snapshot.songPosition&&snapshot.songPlaying;if(selectedRow)round(dc,b,accent,accent);else fill(dc,b,row%2?rowLight:rowDark);std::wstring value=index<snapshot.songLength?number(index+1)+L"   SEQ "+number(snapshot.song[index].sequence+1)+L"   × "+number(snapshot.song[index].repeats):(row==0&&snapshot.songLength==0?L"Song vide — choisis un pad puis Ajouter":L"");text(dc,{b.x+10,b.y,b.w-20,b.h},value,10,selectedRow?bg:(playing?accent:muted),selectedRow?FW_SEMIBOLD:FW_NORMAL);}
        text(dc,{box.x+14,box.y+270,box.w-28,16},L"P1 Seq "+number(songChoice+1)+L" · P2 Repeat ×"+number(songRepeats)+L" · P3 Étape "+number(snapshot.songLength?songSelected+1:0),9,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);return;
    }
    if(binding.module==lab::DisplayModule::Tempo){
        text(dc,{box.x+14,box.y+9,360,24},L"ÉCRAN "+std::wstring(display?L"B":L"A")+L"  ·  TEMPO",12,focused?accent:muted,FW_SEMIBOLD);fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        text(dc,{box.x+20,box.y+60,box.w-40,92},decimal(snapshot.tempo,1)+L" BPM",42,accent,FW_BOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        text(dc,{box.x+24,box.y+168,box.w-48,30},L"P1 : ±1 BPM     P2 : ±0,1 BPM",13,ink,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        text(dc,{box.x+24,box.y+210,box.w-48,44},L"Soft : −10   −1   +1   +10",11,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);return;
    }
    if(binding.module==lab::DisplayModule::MidiControl){
        text(dc,{box.x+14,box.y+9,270,24},L"ÉCRAN "+std::wstring(display?L"B":L"A")+L"  ·  MIDI CONTROL",12,focused?accent:muted,FW_SEMIBOLD);
        text(dc,{box.x+326,box.y+9,114,24},L"PAGE "+number(binding.page+1)+L" / "+number(midiControlPages()),9,muted,FW_NORMAL,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
        fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        bool anyMidi=false;for(const auto& port:midiPorts)anyMidi=anyMidi||port.handle;button(dc,surfaceMidiDeviceBox(display),midiInputName(),anyMidi);button(dc,surfaceMidiPreviousBox(display),L"<");button(dc,surfaceMidiNextBox(display),L">");
        text(dc,{box.x+14,box.y+90,box.w-28,22},midiLastMessage(),9,midiMessageCount?accent:muted,FW_NORMAL,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        const bool anyLearn=midiLearnTarget>=0||midiLearnPad>=0||midiLearnCommand>=0;std::wstring learnText=midiLearnTarget>=0?L"EN ATTENTE : bouge le contrôle K"+number(midiLearnTarget+1):midiLearnPad>=0?L"EN ATTENTE : frappe le PAD "+std::wstring(1,wchar_t(L'A'+midiLearnPad/lab::SurfacePads))+number(midiLearnPad%lab::SurfacePads+1):midiLearnCommand>=0?L"EN ATTENTE : actionne "+midiCommandLabels[midiLearnCommand]:(midiProfileLoaded?L"Profil Maschine+ chargé · clic : Learn · droit : option":L"Profil Maschine+ vide · clic : Learn · droit : option");
        text(dc,{box.x+14,box.y+114,box.w-28,22},learnText,9,anyLearn?gold:muted,FW_SEMIBOLD);
        for(int row=0;row<4;++row){auto b=surfaceMidiBindingBox(display,row);
            if(binding.page<4){const int target=binding.page*4+row;const auto& learned=midiQlinks[target];const bool learning=midiLearnTarget==target;
                if(learning)round(dc,b,goldShade,gold);else fill(dc,b,row%2?rowLight:rowDark);
                text(dc,{b.x+10,b.y,52,b.h},L"K"+number(target+1),10,learning?gold:accent,FW_SEMIBOLD);
                text(dc,{b.x+62,b.y,190,b.h},learned.cc<0?L"Non assigné":L"CC "+number(learned.cc)+L" · canal "+number(learned.channel+1),10,learned.cc<0?muted:ink);
                text(dc,{b.x+262,b.y,122,b.h},midiModeName(learned.mode),9,muted,FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
            }else if(binding.page<8){const int target=padGroup*lab::SurfacePads+(binding.page-4)*4+row;const auto& learned=midiPads[target];const bool learning=midiLearnPad==target;
                if(learning)round(dc,b,goldShade,gold);else fill(dc,b,row%2?rowLight:rowDark);
                text(dc,{b.x+10,b.y,74,b.h},L"PAD "+std::wstring(1,wchar_t(L'A'+padGroup))+number(target%lab::SurfacePads+1),10,learning?gold:accent,FW_SEMIBOLD);
                text(dc,{b.x+86,b.y,298,b.h},learning?L"EN ATTENTE — frappe le pad":midiPadBindingText(learned),10,learning?gold:(learned.note<0?muted:ink));
            }else {const int target=(binding.page-8)*4+row;if(target>=lab::MidiCommandCount)continue;const auto& learned=midiCommands[target];const bool learning=midiLearnCommand==target;
                if(learning)round(dc,b,goldShade,gold);else fill(dc,b,row%2?rowLight:rowDark);
                text(dc,{b.x+10,b.y,104,b.h},midiCommandLabels[target],10,learning?gold:accent,FW_SEMIBOLD);
                text(dc,{b.x+116,b.y,174,b.h},midiCommandBindingText(learned),10,learned.kind==lab::MidiMessageKind::None?muted:ink);
                text(dc,{b.x+296,b.y,88,b.h},target==int(lab::MidiCommandTarget::Turn)?midiModeName(learned.mode):(learned.kind==lab::MidiMessageKind::Note?L"NOTE":learned.kind==lab::MidiMessageKind::ControlChange?L"CC":L""),9,muted,FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
            }
        }
        return;
    }
    if(binding.module==lab::DisplayModule::Inserts){
        const int pad=std::clamp(binding.pad,0,lab::Pads-1),slot=std::clamp(binding.slot,0,lab::InsertSlots-1);
        const auto& edit=snapshot.edits[pad];const auto& insert=edit.inserts[slot];const int count=lab::insertParameterCount(insert.effect);
        const int pages=std::max(1,(count+lab::SurfaceQLinks-1)/lab::SurfaceQLinks);
        text(dc,{box.x+14,box.y+9,300,24},L"ÉCRAN "+std::wstring(display?L"B":L"A")+L"  ·  INSERTS  ·  PAD "+padName(pad),12,focused?accent:muted,FW_SEMIBOLD);
        text(dc,{box.x+318,box.y+9,48,24},number(binding.page+1)+L"/"+number(pages),9,muted,FW_NORMAL,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);button(dc,surfacePagePreviousBox(display),L"<");button(dc,surfacePageNextBox(display),L">");
        fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        for(int s=0;s<lab::InsertSlots;++s)button(dc,surfaceInsertSlotBox(display,s),number(s+1)+L"  "+insertName(edit.inserts[s].effect),s==slot);
        button(dc,surfaceInsertEffectBox(display),insert.effect==lab::InsertEffect::None?L"Choisir un effet":L"Effet : "+insertName(insert.effect));
        button(dc,surfaceInsertBypassBox(display),insert.bypass?L"Slot bypass":L"Slot actif",insert.effect!=lab::InsertEffect::None&&!insert.bypass);
        for(int knob=0;knob<lab::SurfaceQLinks;++knob){
            const int parameter=binding.parameterForKnob(knob),y=box.y+142+knob*34;
            const bool valid=parameter>=0&&parameter<count;
            fill(dc,{box.x+14,y,box.w-28,28},knob%2?rowLight:rowDark);
            text(dc,{box.x+24,y,42,28},L"P"+number(display*lab::SurfaceQLinks+knob+1),10,valid?accent:muted,FW_SEMIBOLD);
            text(dc,{box.x+68,y,220,28},valid?wide(lab::insertParameterName(insert.effect,parameter)):L"—",10,valid?ink:muted);
            int points=0;if(valid)for(const auto& lane:snapshot.sequences[snapshot.sequence].effectAutomation)if(lane.pad==pad&&lane.slot==slot&&lane.parameter==parameter)for(int value:lane.values)points+=value!=lab::AutomationUnset;text(dc,{box.x+300,y,126,28},valid?insertValue(insert.effect,parameter,insert.parameters[parameter])+(points?L" · A"+number(points):L""):L"Non assigné",10,points?carmine:(valid?accent:muted),FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
        }
        text(dc,{box.x+14,box.y+270,box.w-28,16},automationWrite?L"AUTO WRITE FX · paramètres et macros enregistrés au step":L"HAUT/BAS : SLOT · GAUCHE/DROITE : PAGE · ENTER : EFFET",8,automationWrite?carmine:muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        return;
    }
    if(binding.module==lab::DisplayModule::Sample){
        const int pad=std::clamp(binding.pad,0,lab::Pads-1);const auto& edit=snapshot.edits[pad];
        text(dc,{box.x+14,box.y+9,300,24},L"ÉCRAN "+std::wstring(display?L"B":L"A")+L"  ·  PROGRAM EDIT  ·  PAD "+padName(pad),12,focused?accent:muted,FW_SEMIBOLD);
        text(dc,{box.x+318,box.y+9,48,24},number(binding.page+1)+L"/5",9,muted,FW_NORMAL,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);button(dc,surfacePagePreviousBox(display),L"<");button(dc,surfacePageNextBox(display),L">");fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        const int layerIndex=std::clamp(binding.slot,0,lab::PadLayers-1);const auto& layer=snapshot.layers[pad][layerIndex];button(dc,surfaceProgramAuditionBox(display),binding.page==4?L"Écouter · clic droit charge L"+number(layerIndex+1)+L" · "+wide(layer.name):L"Écouter  ·  "+wide(snapshot.names[pad]));
        for(int knob=0;knob<4;++knob){const int y=box.y+94+knob*45;fill(dc,{box.x+14,y,box.w-28,38},knob%2?rowLight:rowDark);text(dc,{box.x+24,y,42,38},L"P"+number(display*4+knob+1),10,accent,FW_SEMIBOLD);text(dc,{box.x+68,y,220,38},surfaceProgramParameterName(binding.page,knob),11,ink);text(dc,{box.x+300,y,126,38},surfaceProgramParameterValue(edit,binding.page,knob,binding.page==4?&layer:nullptr,layerIndex),10,accent,FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}
        return;
    }
    if(binding.module==lab::DisplayModule::ColorEditor){
        const auto& info=snapshot.programs[snapshot.program];
        if(display==0){
            text(dc,{box.x+14,box.y+9,292,24},L"ÉCRAN A  ·  COLOR EDITOR",12,focused?accent:muted,FW_SEMIBOLD);text(dc,{box.x+304,box.y+9,136,24},L"PROGRAM "+number(snapshot.program+1),9,muted,FW_NORMAL,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
            for(int color=0;color<lab::PadColors;++color){const auto b=surfaceColorBox(color);round(dc,b,programPadColor(color),color==colorSelection?ink:programPadColor(color));text(dc,b,number(color+1),10,color<12||color>=15?recess:rowDark,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);}
            const std::wstring empty=info.emptyPadColor==lab::EmptyPadColorMode::Dim?L"DIM":L"OFF",off=info.padOffColor==lab::PadOffColorMode::Dim?L"DIM":L"OFF";text(dc,{box.x+14,box.y+252,box.w-28,30},L"P1 COLOR  ·  P2 "+std::wstring(colorAllPads?L"ALL PADS":L"SINGLE PAD")+L"  ·  P3 EMPTY "+empty+L"  ·  P4 OFF "+off,8,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);return;
        }
        text(dc,{box.x+14,box.y+9,292,24},L"ÉCRAN B  ·  ASSIGNED PADS",12,focused?accent:muted,FW_SEMIBOLD);text(dc,{box.x+304,box.y+9,136,24},L"PAD "+padName(selected),9,muted,FW_NORMAL,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        for(int pad=0;pad<lab::Pads;++pad){const auto b=surfaceColorPadBox(pad);const auto color=programPadColor(snapshot.edits[pad].color);round(dc,b,color,pad==selected?ink:color);text(dc,{b.x+6,b.y+3,b.w-12,18},padName(pad)+L"  C"+number(snapshot.edits[pad].color+1),9,recess,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);text(dc,{b.x+6,b.y+22,b.w-12,16},!snapshot.modular[pad]&&snapshot.paths[pad].empty()?L"EMPTY":wide(snapshot.names[pad]),7,metal,FW_NORMAL,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
        const std::wstring on=info.padOnColor==lab::PadOnColorMode::Off?L"OFF":info.padOnColor==lab::PadOnColorMode::Velocity?L"VELOCITY":L"FULL";text(dc,{box.x+14,box.y+270,box.w-28,16},L"P5 PAD ON "+on+L"  ·  P6 PAD  ·  P7 COLOR",8,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);return;
    }
    if(binding.module==lab::DisplayModule::EditOperations){
        if(display==0){text(dc,{box.x+14,box.y+9,292,24},L"ÉCRAN A  ·  COPY / DELETE PAD",12,focused?accent:muted,FW_SEMIBOLD);text(dc,{box.x+304,box.y+9,136,24},L"PROGRAM "+number(snapshot.program+1),9,muted,FW_NORMAL,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
            for(int pad=0;pad<lab::Pads;++pad){const auto b=surfaceEditPadBox(pad);const bool source=pad==editSourcePad,destination=pad==editDestinationPad,active=pad==(editPadRole?editDestinationPad:editSourcePad);auto fillColor=active?accent:(source?metalRaised:destination?goldShade:rowLight);round(dc,b,fillColor,active?ink:(source?accent:destination?gold:line));text(dc,{b.x+5,b.y+2,b.w-10,18},padName(pad)+(source?L"  SRC":L"")+(destination?L"  DST":L""),8,active?bg:ink,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);text(dc,{b.x+5,b.y+21,b.w-10,17},!snapshot.modular[pad]&&snapshot.paths[pad].empty()?L"EMPTY":wide(snapshot.names[pad]),7,active?bg:muted,FW_NORMAL,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
            text(dc,{box.x+14,box.y+270,box.w-28,16},L"P1 SOURCE "+padName(editSourcePad)+L" · P2 DEST "+padName(editDestinationPad)+L" · P3 "+(editPadRole?L"DEST":L"SOURCE"),8,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);return;}
        const auto& sequence=snapshot.sequences[eraseSequence];const bool melodic=sequence.mode!=lab::PerformanceMode::Drum;const std::array<std::wstring,4> names={L"Séquence",L"Piste",L"Début",L"Fin"};const std::array<std::wstring,4> values={number(eraseSequence+1)+L" · "+wide(sequence.name),melodic?L"MÉLODIQUE":L"TRACK "+number(eraseTrack+1)+L" · "+padName(eraseTrack),listEditTimeText(eraseStartStep),listEditTimeText(eraseEndStep)};
        text(dc,{box.x+14,box.y+9,292,24},L"ÉCRAN B  ·  ERASE NOTES",12,focused?accent:muted,FW_SEMIBOLD);text(dc,{box.x+304,box.y+9,136,24},performanceModeName(sequence.mode),9,muted,FW_NORMAL,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);fill(dc,{box.x+14,box.y+39,box.w-28,1},line);for(int knob=0;knob<4;++knob){const int y=box.y+52+knob*51;fill(dc,{box.x+14,y,box.w-28,43},knob%2?rowLight:rowDark);text(dc,{box.x+24,y,42,43},L"P"+number(5+knob),10,accent,FW_SEMIBOLD);text(dc,{box.x+68,y,180,43},names[knob],11,ink);text(dc,{box.x+248,y,178,43},values[knob],10,accent,FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}text(dc,{box.x+14,box.y+265,box.w-28,18},L"ENTER / ERASE : confirmer l'effacement de cette plage",8,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);return;
    }
    if(binding.module==lab::DisplayModule::ListEdit){
        const auto items=listEditItems(snapshot);const bool has=!items.empty();const int selectedRow=has?std::clamp(listEditRow,0,int(items.size())-1):0;
        if(display==0){
            text(dc,{box.x+14,box.y+9,292,24},L"ÉCRAN A  ·  LIST EDIT",12,focused?accent:muted,FW_SEMIBOLD);text(dc,{box.x+308,box.y+9,132,24},number(int(items.size()))+L" EVENT(S)",9,muted,FW_NORMAL,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
            const int first=std::clamp(selectedRow-2,0,std::max(0,int(items.size())-5));for(int row=0;row<5;++row){const int index=first+row;const auto b=surfaceBrowserFileBox(display,row);const bool chosen=has&&index==selectedRow;if(chosen)round(dc,b,accent,accent);else fill(dc,b,row%2?rowLight:rowDark);std::wstring line;if(index<int(items.size())){const auto& item=items[index];line=number(index+1)+L"  "+listEditTimeText(item.step)+L"  "+(item.melodic?L"NOTE "+noteName(item.note):L"PAD "+padName(item.track))+L"  LEN "+number(item.event.length)+L"  VEL "+number(item.event.velocity);}else if(row==0&&!has)line=L"Pattern vide — INSERT ajoute un événement";text(dc,{b.x+10,b.y,b.w-20,b.h},line,9,chosen?bg:(has?ink:muted),chosen?FW_SEMIBOLD:FW_NORMAL,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);}
            if(has){const auto& item=items[selectedRow];text(dc,{box.x+14,box.y+252,box.w-28,30},L"P1 TIME "+listEditTimeText(item.step)+L" · P2 "+(item.melodic?L"NOTE "+noteName(item.note):L"PAD "+padName(item.track))+L" · P3 EVENT "+number(selectedRow+1),9,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);}return;
        }
        text(dc,{box.x+14,box.y+9,292,24},L"ÉCRAN B  ·  EVENT DATA",12,focused?accent:muted,FW_SEMIBOLD);text(dc,{box.x+308,box.y+9,132,24},has?number(selectedRow+1)+L" / "+number(int(items.size())):L"AUCUN",9,muted,FW_NORMAL,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        if(!has){text(dc,{box.x+20,box.y+80,box.w-40,100},L"Aucun événement dans ce pattern",18,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_WORDBREAK);return;}
        const auto& item=items[selectedRow];const std::array<std::wstring,4> names={L"Length",L"Velocity",L"Probability",L"Ratchet"};const std::array<std::wstring,4> values={number(item.event.length)+L" step"+(item.event.length>1?L"s":L""),number(item.event.velocity),number(item.event.probability)+L" %",L"×"+number(item.event.ratchet)};for(int knob=0;knob<4;++knob){const int y=box.y+52+knob*51;fill(dc,{box.x+14,y,box.w-28,43},knob%2?rowLight:rowDark);text(dc,{box.x+24,y,42,43},L"P"+number(5+knob),10,accent,FW_SEMIBOLD);text(dc,{box.x+68,y,220,43},names[knob],11,ink);text(dc,{box.x+300,y,126,43},values[knob],11,accent,FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}text(dc,{box.x+14,box.y+265,box.w-28,18},item.melodic?L"NOTE · "+noteName(item.note):L"DRUM · PAD "+padName(item.track),9,muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);return;
    }
    if(binding.module==lab::DisplayModule::Events){
        const auto& sequence=snapshot.sequences[snapshot.sequence];const bool melodic=sequence.mode!=lab::PerformanceMode::Drum;const int step=std::clamp(binding.slot,0,lab::Steps-1),absolute=snapshot.viewBar*lab::Steps+step;const auto event=surfaceStepEvent(snapshot,binding);const bool present=melodic?sequence.melody[absolute]>=0:sequence.drum[std::clamp(binding.pad,0,lab::Pads-1)][absolute];
        text(dc,{box.x+14,box.y+9,300,24},L"ÉCRAN "+std::wstring(display?L"B":L"A")+L"  ·  EVENTS  ·  STEP "+number(step+1),12,focused?accent:muted,FW_SEMIBOLD);fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
        std::wstring eventTitle=present?L"EVENT ACTIF · ":L"EVENT VIDE · ";eventTitle+=melodic?L"NOTE "+noteName(surfaceEventPitch(snapshot,binding,absolute)):L"TRACK "+padName(binding.pad);button(dc,surfaceProgramAuditionBox(display),eventTitle,present);
        const std::array<std::wstring,4> names={L"Velocity",L"Probability",L"Ratchet",L"Length"};const std::array<std::wstring,4> values={number(event.velocity),number(event.probability)+L" %",L"×"+number(event.ratchet),number(event.length)+L" step"+(event.length>1?L"s":L"")};
        for(int knob=0;knob<4;++knob){const int y=box.y+94+knob*45;fill(dc,{box.x+14,y,box.w-28,38},knob%2?rowLight:rowDark);text(dc,{box.x+24,y,42,38},L"P"+number(display*4+knob+1),10,accent,FW_SEMIBOLD);text(dc,{box.x+68,y,220,38},names[knob],11,ink);text(dc,{box.x+300,y,126,38},values[knob],10,accent,FW_SEMIBOLD,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);}return;
    }
    text(dc,{box.x+14,box.y+9,250,24},L"ÉCRAN "+std::wstring(display?L"B":L"A")+L"  ·  MENU",12,focused?accent:muted,FW_SEMIBOLD);
    text(dc,{box.x+316,box.y+9,124,24},L"PAGE "+number(display+1)+L" / 2",9,muted,FW_NORMAL,DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
    fill(dc,{box.x+14,box.y+39,box.w-28,1},line);
    for(int local=0;local<8;++local){
        int item=display*8+local;auto b=surfaceDisplayItemBox(display,local);bool selected=local==surface.menuSelections[display];
        if(selected)round(dc,b,accent,accent);else fill(dc,b,local%2?rowLight:rowDark);
        text(dc,{b.x+10,b.y,b.w-20,b.h},number(item+1)+L"  "+surfaceMenuLabels[item],11,selected?bg:ink,selected?FW_SEMIBOLD:FW_NORMAL);
    }
}

std::wstring surfaceSoftLabel(int display,int soft,const lab::Snapshot& snapshot){
    const auto module=surface.displays[display].module;
    if(module==lab::DisplayModule::TonePicker)return display==1&&soft==3?L"OPEN":L"";
    if(module==lab::DisplayModule::Tone){
        const auto patch=instrumentEngine().tonePatch(surface.displays[display].pad);
        if(!patch)return L"";
        const int page=display*4+soft;
        return patch->instrument==lab::ToneInstrument::Ms1?ms1PageNames[page]:L"SLOT "+number(page+1);
    }
    if(module==lab::DisplayModule::TrackMute){const int track=display*8+soft;const auto& data=snapshot.sequences[snapshot.sequence].tracks[track];return (data.mute?L"M ":data.solo?L"S ":L"")+number(track+1);}
    if(module==lab::DisplayModule::Mixer){const int track=mixerTrackFor(display,soft);const auto& data=snapshot.sequences[snapshot.sequence].tracks[track];return (data.mute?L"M ":data.solo?L"S ":data.armed?L"R ":L"")+number(track+1);}
    if(module==lab::DisplayModule::PadMixer){const int pad=padMixerPadFor(display,soft);return (snapshot.edits[pad].mute?L"M ":L"")+padName(pad);}
    if(module==lab::DisplayModule::PadMute){const int pad=display*8+soft;return (snapshot.edits[pad].mute?L"M ":L"")+padName(pad);}
    if(module==lab::DisplayModule::Browser)return std::array<std::wstring,4>{L"RETOUR",L"ÉCOUTER",isModularSourceBrowser(display)?L"INJECTER":L"CHARGER",L"SOURCE"}[soft];
    if(module==lab::DisplayModule::Keygroups)return std::array<std::wstring,4>{L"CHARGER WAV",L"BROWSER",L"ÉCOUTER",L"PROGRAMS"}[soft];
    if(module==lab::DisplayModule::Programs)return display==0?std::array<std::wstring,4>{L"ASSIGNER",L"NOUVEAU",L"DUPLIQUER",L"SUPPRIMER"}[soft]:std::array<std::wstring,4>{L"CHARGER KIT",L"SAUVER KIT",L"PAD EDIT",L"NOUV. KEYGROUP"}[soft];
    if(module==lab::DisplayModule::Inserts)return L"SLOT "+number(soft+1);
    if(module==lab::DisplayModule::Sample&&display==1&&surface.displays[0].module==lab::DisplayModule::Keygroups&&surface.displays[1].page==4&&soft==3)return L"WAV COUCHE";
    if(module==lab::DisplayModule::Sample)return std::array<std::wstring,4>{L"SAMPLE",L"ADSR",L"DRUM",L"LAYERS"}[soft];
    if(module==lab::DisplayModule::Events)return std::array<std::wstring,4>{L"VELOCITY",L"PROBABILITY",L"RATCHET",L"LENGTH"}[soft];
    if(module==lab::DisplayModule::Chords)return std::array<std::wstring,4>{L"LIBRE",L"DEGRÉS",L"PROGRESSIONS",L"LIST EDIT"}[soft];
    if(module==lab::DisplayModule::PadPerform)return std::array<std::wstring,4>{L"CHORDS",L"SÉQ",L"LIST EDIT",L"MENU"}[soft];
    if(module==lab::DisplayModule::ListEdit)return display==0?std::array<std::wstring,4>{L"PRÉC.",L"SUIV.",L"INSÉRER",L"SUPPRIMER"}[soft]:std::array<std::wstring,4>{L"LENGTH",L"VELOCITY",L"PROB.",L"RATCHET"}[soft];
    if(module==lab::DisplayModule::ColorEditor)return display==0?std::array<std::wstring,4>{L"COLOR",colorAllPads?L"ALL PADS":L"SINGLE",L"EMPTY",L"PAD OFF"}[soft]:std::array<std::wstring,4>{L"PAD ON",L"NEXT PAD",L"APPLY",L"DEFAULT"}[soft];
    if(module==lab::DisplayModule::EditOperations)return display==0?std::array<std::wstring,4>{L"SOURCE",L"DEST.",L"COPY",L"DELETE"}[soft]:std::array<std::wstring,4>{L"CURRENT",L"FULL TRACK",L"BAR",L"ERASE"}[soft];
    if(module==lab::DisplayModule::Sampler)return std::array<std::wstring,4>{L"ENTRÉE",L"REC / STOP",L"SAUVER WAV",L"CHARGER PAD"}[soft];
    if(module==lab::DisplayModule::Looper)return std::array<std::wstring,4>{L"REC / ANNULER",L"OVERDUB",L"REVERSE",L"SAUVER WAV"}[soft];
    if(module==lab::DisplayModule::Macros)return std::array<std::wstring,4>{L"M1–4 / M5–8",L"LIER FX",L"MIDI LEARN",L"DÉLIER FX"}[soft];
    if(module==lab::DisplayModule::PerformanceTracks)return std::array<std::wstring,4>{L"RYTHMIQUE",L"TONE 2",L"TONE 3",L"TONE 4"}[soft];
    if(module==lab::DisplayModule::Crossfade)return std::array<std::wstring,4>{L"OFF",L"BLOCS",L"SCÈNES",L"MIDI LEARN"}[soft];
    if(module==lab::DisplayModule::Arpeggiator){
        const std::array<std::wstring,8> labels={snapshot.arpeggiator?L"ARP ON":L"ARP OFF",arpHold?L"HOLD ON":L"HOLD",L"PRESET −",L"PRESET +",L"PAS −",L"PAS +",L"INSCRIRE",L"ACTIF / PAUSE"};
        return labels[display*4+soft];
    }
    if(module==lab::DisplayModule::NoteRepeat)return std::array<std::wstring,4>{L"1/4",L"1/8",L"1/16",L"1/32"}[soft];
    if(module==lab::DisplayModule::FixedVelocity)return std::array<std::wstring,4>{L"OFF",L"64",L"96",L"127"}[soft];
    if(module==lab::DisplayModule::Swing)return std::array<std::wstring,4>{L"50 %",L"55 %",L"60 %",L"67 %"}[soft];
    if(module==lab::DisplayModule::Variation)return std::array<std::wstring,4>{L"RETOUR",L"",L"",L"GÉNÉRER"}[soft];
    if(module==lab::DisplayModule::Tempo)return std::array<std::wstring,4>{L"−10",L"−1",L"+1",L"+10"}[soft];
    if(module==lab::DisplayModule::PianoRoll)return std::array<std::wstring,4>{L"REGISTRE −",L"REGISTRE +",L"MESURE −",L"MESURE +"}[soft];
    if(module==lab::DisplayModule::Sequencer&&display==1&&usePadRows(snapshot))return std::array<std::wstring,4>{L"TRACK −",L"TRACK +",editStepPitch?L"VÉLOCITÉ":L"HAUTEUR",stepFollow?L"FOLLOW ON":L"FOLLOW OFF"}[soft];
    if(module==lab::DisplayModule::Sequencer)return display==0?std::array<std::wstring,4>{L"BAR 1",L"BAR 2",L"BAR 3",L"BAR 4"}[soft]:std::array<std::wstring,4>{L"TRACK −",L"TRACK +",L"EVENTS",stepFollow?L"FOLLOW ON":L"FOLLOW OFF"}[soft];
    if(module==lab::DisplayModule::MidiControl)return std::array<std::wstring,4>{L"SAVE MIDI",L"DOSSIER",L"< PAGE",L"PAGE >"}[soft];
    if(module==lab::DisplayModule::Menu){static const std::array<int,8> items={0,1,2,3,4,11,12,15};return surfaceMenuLabels[items[display*4+soft]];}
    return L"SOFT "+number(mixerBank*8+display*4+soft+1);
}

void activateSurfaceSoft(int display,int soft,int bank=-1){
    display=std::clamp(display,0,1);soft=std::clamp(soft,0,3);surface.focusDisplay(display);auto module=surface.displays[display].module;if(bank>=0){if(module==lab::DisplayModule::PadMixer)padMixerBank=std::clamp(bank,0,1);else mixerBank=std::clamp(bank,0,1);}
    if(module==lab::DisplayModule::TonePicker){if(display==1&&soft==3)chooseSurfaceTone();return;}
    if(module==lab::DisplayModule::Tone){selectToneSlot(display*4+soft,surface.shift);return;}
    if(module==lab::DisplayModule::Mixer){showSurfaceMixer();const int track=mixerTrackFor(display,soft);selectTrack(track);if(surface.shift)toggleTrackArm(track);status=L"Track "+number(track+1)+(surface.shift?L" : armement basculé.":L" sélectionnée dans le Mixer.");return;}
    if(module==lab::DisplayModule::PadMixer){showSurfacePadMixer();const int pad=padMixerPadFor(display,soft);selectPad(pad);if(surface.shift)toggleProgramPadMute(pad);status=L"Pad "+padName(pad)+(surface.shift?L" : mute basculé.":L" sélectionné dans le Pad Mixer.");return;}
    if(module==lab::DisplayModule::PadMute){const int pad=display*8+soft;selectPad(pad);toggleProgramPadMute(pad);return;}
    if(module==lab::DisplayModule::TrackMute){const int track=display*8+soft;selectTrack(track);if(surface.shift)toggleTrackSolo(track);else toggleTrackMute(track);return;}
    if(module==lab::DisplayModule::Browser){if(soft==0)moveSurfaceBrowserCategory(display,-1);else if(soft==1)auditionSurfaceBrowser(display);else if(soft==2)loadSurfaceBrowserSelection(display);else chooseBrowserSource(display,surfaceSoftButtonBox(display,soft));return;}
    if(module==lab::DisplayModule::Keygroups){
        if(soft==3){showSurfacePrograms();return;}
        const auto snapshot=engine.snapshot();
        if(!snapshot.programs[snapshot.program].keyZones){status=L"Ouvre un Program Keygroup.";return;}
        if(soft==0)loadSurfaceLayer(selected,0);
        else if(soft==1)showSurfaceBrowser(1);
        else engine.trigger(selected);
        return;
    }
    if(module==lab::DisplayModule::Programs){if(display==0){if(soft==0)assignSelectedProgram();else if(soft==1)createSurfaceProgram(false);else if(soft==2)createSurfaceProgram(true);else deleteSurfaceProgram();}else {if(soft<2){const auto snapshot=engine.snapshot();if(programSelected>=0&&programSelected<lab::Programs&&snapshot.programs[programSelected].used){assignSelectedProgram();if(soft==0)loadKit();else saveCurrentKit();}else status=L"Slot vide — crée d'abord un Program.";}else if(soft==2)showSurfaceProgram(display);else createSurfaceProgram(false,lab::ProgramType::Keygroup);}return;}
    if(module==lab::DisplayModule::Inserts){selectedInsert=soft;arrangeSurfaceInsertPages(surface.displays[display].pad,soft,display);return;}
    if(module==lab::DisplayModule::Sample){
        auto& binding=surface.displays[display];
        if(display==1&&surface.displays[0].module==lab::DisplayModule::Keygroups&&binding.page==4&&soft==3)
            loadSurfaceLayer(binding.pad,std::clamp(binding.slot,0,lab::PadLayers-1));
        else binding.page=soft<2?soft:soft==2?3:4;
        return;
    }
    if(module==lab::DisplayModule::Chords){if(soft<3)setChordRatio(0,soft/2.);else showSurfaceListEdit();return;}
    if(module==lab::DisplayModule::PadPerform){
        if(soft==0)showSurfaceChords(display);
        else if(soft==1)showSequencerView();
        else if(soft==2)showSurfaceListEdit();
        else showSurfaceMenu(display);
        return;
    }
    if(module==lab::DisplayModule::ListEdit){if(display==0){if(soft==0)moveListEditSelection(-1);else if(soft==1)moveListEditSelection(1);else if(soft==2)insertListEditEvent();else deleteListEditEvent();}return;}
    if(module==lab::DisplayModule::ColorEditor){auto snapshot=engine.snapshot();if(display==0){if(soft==0)turnSurfaceQLink(0,0,1);else if(soft==1){colorAllPads=!colorAllPads;}else if(soft==2)setSurfaceColorRatio(0,2,snapshot.programs[snapshot.program].emptyPadColor==lab::EmptyPadColorMode::Dim?0.:1.);else setSurfaceColorRatio(0,3,snapshot.programs[snapshot.program].padOffColor==lab::PadOffColorMode::Dim?0.:1.);}else {if(soft==0)turnSurfaceQLink(1,0,1);else if(soft==1){selectPad((selected+1)%lab::Pads);}else if(soft==2)applySurfaceColor(selected);else {engine.resetProgramPadColors();colorSelection=3;markProjectDirty();status=L"Color Editor — couleur KICK par défaut appliquée aux seize pads.";}}return;}
    if(module==lab::DisplayModule::EditOperations){if(display==0){if(soft==0){editPadRole=0;selectPad(editSourcePad);}else if(soft==1){editPadRole=1;selectPad(editDestinationPad);}else if(soft==2)copyEditPad();else deleteEditPad();}else {auto snapshot=engine.snapshot();if(soft==0){eraseSequence=snapshot.sequence;eraseTrack=stepTrack;const int total=snapshot.sequences[eraseSequence].bars*lab::Steps;eraseStartStep=std::clamp(eraseStartStep,0,total-1);eraseEndStep=std::clamp(eraseEndStep,eraseStartStep,total-1);}else if(soft==1){eraseStartStep=0;eraseEndStep=snapshot.sequences[eraseSequence].bars*lab::Steps-1;}else if(soft==2){eraseSequence=snapshot.sequence;eraseStartStep=snapshot.viewBar*lab::Steps;eraseEndStep=std::min(snapshot.sequences[eraseSequence].bars*lab::Steps-1,eraseStartStep+lab::Steps-1);}else eraseEditNotes();}return;}
    if(module==lab::DisplayModule::Sampler){runSamplerAction(soft);return;}
    if(module==lab::DisplayModule::Looper){runLooperAction(soft);return;}
    if(module==lab::DisplayModule::Macros){
        auto& page=surface.displays[display].page;
        if(soft==0){page=1-page;selectedMacro=page*4;}
        else{
            if(selectedMacro/4!=page)selectedMacro=page*4;
            if(soft==1)assignMacro(selectedMacro);
            else if(soft==2)startMacroLearn(selectedMacro);
            else {macroTargets[selectedMacro]={};saveLpdProfile();status=L"Cible FX de la macro retirée.";}
        }
        return;
    }
    if(module==lab::DisplayModule::PerformanceTracks){selectPerformanceTrack(soft);return;}
    if(module==lab::DisplayModule::Crossfade){
        if(soft<3)selectCrossfadeMode(soft);else{crossfadeLearn=true;status=L"Tourne le potentiomètre MIDI destiné au crossfader.";}
        return;
    }
    if(module==lab::DisplayModule::Arpeggiator){arpSoftButton(display*4+soft);return;}
    if(module==lab::DisplayModule::NoteRepeat){engine.setRepeatDivision(4<<soft);return;}
    if(module==lab::DisplayModule::FixedVelocity){fixedVelocity=std::array<int,4>{0,64,96,127}[soft];return;}
    if(module==lab::DisplayModule::Swing){engine.setSequenceSwing(std::array<int,4>{50,55,60,67}[soft]);markProjectDirty();return;}
    if(module==lab::DisplayModule::Variation){if(soft==0)closeSurfaceModule();else if(soft==3)generateVariation();return;}
    if(module==lab::DisplayModule::Tempo){static const int changes[4]={-10,-1,1,10};engine.setTempo(engine.snapshot().tempo+changes[soft]);markProjectDirty();return;}
    if(module==lab::DisplayModule::PianoRoll){movePianoCursor(soft<2?0:(soft==2?-lab::Steps:lab::Steps),soft==0?-12:soft==1?12:0);return;}
    if(module==lab::DisplayModule::Sequencer){if(display==0)selectStepBar(soft);else if(soft==0)selectStepTrack(stepTrack-1);else if(soft==1)selectStepTrack(stepTrack+1);else if(soft==2){if(usePadRows(engine.snapshot())){editStepPitch=!editStepPitch;stepDetails=true;}else showSurfaceEvents(display);}else {stepFollow=!stepFollow;if(stepFollow){const auto snapshot=engine.snapshot();selectStepBar(snapshot.playBar);}status=stepFollow?L"Step FOLLOW actif — la page suit maintenant le transport.":L"Step FOLLOW coupé — la mesure d'édition reste fixe.";}return;}
    if(module==lab::DisplayModule::MidiControl){auto& binding=surface.displays[display];if(soft==0){const bool saved=saveMidiProfile();status=saved?L"Profil MIDI sauvegardé : "+portableMidiProfile.wstring():L"Impossible de sauvegarder le profil MIDI.";}else if(soft==1)ShellExecuteW(window,L"open",portableMidiProfile.parent_path().c_str(),nullptr,nullptr,SW_SHOWNORMAL);else if(soft==2)binding.page=std::max(0,binding.page-1);else binding.page=std::min(midiControlPages()-1,binding.page+1);return;}
    if(module==lab::DisplayModule::Menu){static const std::array<int,8> items={0,1,2,3,4,11,12,15};selectSurfaceMenu(items[display*4+soft]);activateSurfaceMenu();return;}
    status=L"Soft contextuel "+number(mixerBank*8+display*4+soft+1)+L" reçu.";
}

void paintSurface(HDC dc,const lab::Snapshot& snapshot){
    for(int display=0;display<2;++display)for(int soft=0;soft<4;++soft)
        button(dc,surfaceSoftButtonBox(display,soft),surfaceSoftLabel(display,soft,snapshot),
               surfaceIsMs1(display)&&surface.displays[display].slot==display*4+soft);
    paintSurfaceDisplay(dc,0,snapshot);paintSurfaceDisplay(dc,1,snapshot);
    for(int display=0;display<2;++display)for(int knob=0;knob<4;++knob)paintSurfaceKnob(dc,display,knob,snapshot);
}

void hardwareButton(HDC dc,Box box,const std::wstring& primary,const std::wstring& shifted=L"",
                    bool on=false,bool available=true,COLORREF indicator=accent){
    const COLORREF face=on?(indicator==carmine?carmineShade:metalRaised):available?themeButtons:recess;
    round(dc,box,face,on?steel:line);
    if(on)fill(dc,{box.x+box.w/2-9,box.y+box.h-5,18,2},indicator);
    text(dc,{box.x+6,box.y+2,box.w-12,shifted.empty()?box.h-8:17},primary,10,
        available?onPadColor(face):muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    if(!shifted.empty())text(dc,{box.x+6,box.y+18,box.w-12,box.h-22},shifted,8,
        onPadColor(face)==darkInk?darkInk:muted,FW_NORMAL,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
}

void paintSequencerGrid(HDC dc,const lab::Snapshot& snapshot){
    const auto panelBox=sequencerPanelBox();const auto& sequence=snapshot.sequences[snapshot.sequence];sequencerBar=std::clamp(sequencerBar,0,sequence.bars-1);const bool melodic=!usePadRows(snapshot);
    round(dc,panelBox,panel,line);
    const std::wstring pattern=snapshot.sequence<8?std::wstring(1,wchar_t(L'A'+snapshot.sequence)):number(snapshot.sequence+1);
    std::wstring title=L"SEQ "+pattern+L" · "+(melodic?L"KEYBOARD":L"PADS");if(recordArmed)title+=L" · REC "+recordQuantizeName();
    text(dc,{788,476,144,28},title,9,recordArmed?carmine:ink,FW_SEMIBOLD,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    button(dc,sequencerPreviousBarBox(),L"<");text(dc,sequencerBarLabelBox(),L"BAR "+number(sequencerBar+1)+L"/"+number(sequence.bars),9,ink,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);button(dc,sequencerNextBarBox(),L">");
    for(int bars=1;bars<=lab::MaxBars;++bars)button(dc,sequencerLengthBox(bars),number(bars),sequence.bars==bars);
    const bool playVisible=snapshot.playing&&snapshot.playBar==sequencerBar;
    for(int row=0;row<lab::Pads;++row){
        const int pad=melodic?lab::Pads-1-row:row,note=melodic?lab::sequencerNote(sequence,pad):-1;const auto labelBox=sequencerRowLabelBox(row);const bool selectedRow=pad==stepTrack;
        if(selectedRow)round(dc,{labelBox.x-3,labelBox.y-1,438,labelBox.h+2},metal,steel);
        const auto color=melodic?accent:programPadColor(snapshot.edits[pad].color);text(dc,labelBox,melodic?noteName(note):number(pad+1)+L" "+wide(snapshot.names[pad]),8,color,FW_SEMIBOLD,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        for(int step=0;step<lab::Steps;++step){const int absolute=sequencerBar*lab::Steps+step;const bool active=melodic?sequence.melodyEvent(absolute,note)!=nullptr:sequence.drum[pad][absolute];const auto cell=sequencerCellBox(row,step);COLORREF face=active?color:((step/4)%2?metal:rowLight);if(playVisible&&snapshot.step==step&&!active)face=steel;round(dc,cell,face,playVisible&&snapshot.step==step?ink:(active?color:line));if(!melodic&&active){
            const auto& event=sequence.drumEvents[pad][absolute];
            if(event.pitch>=0)text(dc,cell,noteName(event.pitch),6,bg,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
        }}
    }
}

void paintMaschineControls(HDC dc,const lab::Snapshot& snapshot){
    static const std::array<std::pair<const wchar_t*,const wchar_t*>,12> shortcuts={{
        {L"MIDI CONTROL",L""},{L"PROGRAM",L"Manager"},{L"SONG EDITOR",L""},{L"MIXER",L""},
        {L"BROWSER",L"Plug-in"},{L"SAMPLING",L""},{L"<",L"Page"},{L">",L"Page"},
        {L"FILE",L"Save"},{L"SETTINGS",L""},{L"AUTO",L"Write"},{L"MACROS",L"Assignations"}
    }};
    for(int i=0;i<12;++i){if(i==0||i==8||i==9)continue;const bool available=true;const auto module=surface.displays[0].module;const bool on=i==10?automationWrite:i==3&&(module==lab::DisplayModule::Mixer||module==lab::DisplayModule::PadMixer||(module==lab::DisplayModule::PerformanceTracks&&trackMixer));hardwareButton(dc,shortcutBox(i),shortcuts[i].first,shortcuts[i].second,on,available);}

    hardwareButton(dc,utilityButtonBox(0),L"MENU",L"A + B",false,true);
    hardwareButton(dc,utilityButtonBox(1),L"PADS",L"",!sequencerView,true);
    hardwareButton(dc,utilityButtonBox(2),L"SÉQ",L"16 × 16",sequencerView,true);

    static const std::array<const wchar_t*,6> performanceControls={L"VOLUME",L"REPEAT",L"ARP",L"LOCK",L"SWING",L"TEMPO"};
    for(int i=0;i<6;++i)hardwareButton(dc,smallControlBox(i%3,i/3),performanceControls[i],
        i==5?number(int(snapshot.tempo))+L" BPM":L"",i==1?snapshot.noteRepeat&&!snapshot.arpeggiator:i==2?snapshot.arpeggiator:false,i!=3);
    static const std::array<std::pair<const wchar_t*,const wchar_t*>,4> performance={{
        {L"PITCH",L"Pad Editor / Tuning"},{L"TONE",L""},{L"PERFORM",L"FX"},{L"NOTES",L""}
    }};
    for(int i=0;i<4;++i)hardwareButton(dc,performanceButtonBox(i),performance[i].first,performance[i].second);

    hardwareButton(dc,tracksButton(),L"PISTES",L"Rythmique + 3 Tone",performanceTrack>0);
    hardwareButton(dc,crossfadePanelButton(),L"CROSSFADER",L"Blocs / Scènes",
        snapshot.crossfade.mode!=lab::CrossfadeMode::Off);

    static const std::array<std::pair<const wchar_t*,const wchar_t*>,9> commands={{
        {L"FIXED VEL",L"Vélocité"},{L"SCENE",L"Song"},{L"PATTERN",L"Clip"},
        {L"EVENTS",L""},{L"VARIATION",L""},{L"DUPLICATE",L"Double"},
        {L"SELECT",L""},{L"SOLO",L""},{L"MUTE",L"Choke"}
    }};
    for(int i=0;i<9;++i){const bool available=true;const auto focused=surface.displays[surface.focusedDisplay].module;const bool active=i==0?fixedVelocity>0:i==4?focused==lab::DisplayModule::Variation:i==3?(focused==lab::DisplayModule::Events||focused==lab::DisplayModule::ListEdit):i==5?(duplicateSourceSequence>=0||focused==lab::DisplayModule::EditOperations):i==6?selectLatch:i==7?soloLatch:i==8?muteLatch:false;hardwareButton(dc,sideCommandBox(i),commands[i].first,commands[i].second,active,available);}

    // The former nine empty placeholders are now two columns of contextual
    // editing shortcuts. Their labels change with STEP, PAD/KIT, PATTERN or
    // MIXER, keeping the surface compact instead of showing every command.
    for(int i=0;i<18;++i){const auto label=futureCommandLabel(i);const bool on=futureContext()==FutureContext::Step&&((i<4&&snapshot.viewBar==i)||(i==6&&stepFollow));hardwareButton(dc,futureCommandBox(i),label,L"",on,true);}

    static const std::array<const wchar_t*,4> modes={L"PAD MODE",L"KEYBOARD",L"CHORDS",L"STEP"};
    for(int mode=0;mode<4;++mode)hardwareButton(dc,modeBox(mode),modes[mode],L"",mode==padMode,true);

    const auto& sequence=snapshot.sequences[snapshot.sequence];const bool notes=padMode==1||padMode==2;const bool steps=padMode==3;const bool melodicSteps=steps&&sequence.mode!=lab::PerformanceMode::Drum;const auto focusedModule=surface.displays[surface.focusedDisplay].module;const bool editingEvents=focusedModule==lab::DisplayModule::Events;const bool editingColors=focusedModule==lab::DisplayModule::ColorEditor;const bool editingPads=focusedModule==lab::DisplayModule::EditOperations;const bool editingPadMix=focusedModule==lab::DisplayModule::PadMixer||focusedModule==lab::DisplayModule::PadMute;
    const int stepPitch=melodicSteps?lab::sequencerNote(sequence,stepTrack):-1;
    const bool playVisible=snapshot.playing&&snapshot.playBar==snapshot.viewBar;ULONGLONG now=GetTickCount64();
    if(sequencerView)paintSequencerGrid(dc,snapshot);else for(int p=0;p<16;++p){
        const auto box=padBox(p);const bool active=editingPadMix?snapshot.edits[p].mute:steps?(melodicSteps?sequence.melodyEvent(snapshot.viewBar*lab::Steps+p,stepPitch)!=nullptr:snapshot.pattern[stepTrack][p]):notes?false:snapshot.active[p];
        const bool hot=now<flashed[p]||active||(steps&&playVisible&&snapshot.step==p)||
            (editingEvents&&p==eventStep)||(editingPadMix&&p==selected)||
            (editingPads&&(p==editSourcePad||p==editDestinationPad));
        const auto& colorMode=snapshot.programs[snapshot.program];
        const bool loaded=snapshot.modular[p]||!snapshot.paths[p].empty();
        const bool lit=hot&&colorMode.padOnColor!=lab::PadOnColorMode::Off;
        const bool selectedPad=(padMode==0||editingColors)&&p==selected;
        const COLORREF color=editingPadMix&&snapshot.edits[p].mute?carmine:
            editingPads&&p==editDestinationPad?carmine:steps?gold:programPadColor(snapshot.edits[p].color);
        const auto face=editingColors?color:lit?metalRaised:loaded?themePads:recess;
        round(dc,box,face,selectedPad?accent:lit?steel:line);
        if(!editingColors){
            const bool dimmed=loaded?colorMode.padOffColor==lab::PadOffColorMode::Dim:
                colorMode.emptyPadColor==lab::EmptyPadColorMode::Dim;
            if(lit||selectedPad||dimmed){
                const auto light=selectedPad?accent:lit?color:dimColor(color,.55);
                fill(dc,{box.x+box.w/2-10,box.y+box.h-8,20,2},light);
            }
        }
        const bool chordPad=padMode==2&&sequence.mode!=lab::PerformanceMode::Drum;
        const auto chord=chordPad?lab::chordForPad(sequence,p):lab::NoMelodyNotes;
        std::wstring title=editingPadMix?wide(snapshot.names[p]):steps?L"STEP "+number(p+1):chordPad?chordName(chord):notes?noteName(instrumentEngine().performanceNote(p)):wide(snapshot.names[p]);
        std::wstring sub=editingPads?(p==editSourcePad?L"SOURCE":p==editDestinationPad?L"DESTINATION":L"PAD "+padName(p)):editingPadMix?(snapshot.edits[p].mute?L"PAD MUTE":L"PAD ACTIF"):steps?(melodicSteps?noteName(stepPitch):L"TRACK "+padName(stepTrack)):chordPad?chordPitches(chord):notes?(performanceTrack?L"TONE "+number(performanceTrack+1):L"PAD "+padName(sequence.sourcePad)):L"PAD "+padName(p);
        text(dc,{box.x+8,box.y+7,box.w-16,25},title,12,onPadColor(face),FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        text(dc,{box.x+8,box.y+52,box.w-16,18},sub,9,onPadColor(face)==darkInk?darkInk:muted,FW_NORMAL,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
    }

    hardwareButton(dc,transportBox(0),L"RESTART",L"Début",false,true);
    hardwareButton(dc,transportBox(1),L"ERASE",L"Replace",focusedModule==lab::DisplayModule::EditOperations,true);
    hardwareButton(dc,transportBox(2),L"TAP",L"Tempo",false,true);
    hardwareButton(dc,transportBox(3),L"FOLLOW",L"Grid "+recordQuantizeName(),false,true);
    hardwareButton(dc,transportBox(4),snapshot.playing?L"PAUSE":L"PLAY",L"",snapshot.playing);
    hardwareButton(dc,transportBox(5),L"REC",recordArmed?(snapshot.playing?L"Recording ":L"Armed ")+recordQuantizeName():L"Count-in",recordArmed,true,carmine);
    hardwareButton(dc,transportBox(6),L"STOP");
    hardwareButton(dc,transportBox(7),L"SHIFT",L"",surface.shift);

    paintBrandPanel(dc,snapshot);
}

void paintMasterMeter(HDC dc,double value,double mixPeak,double preLimiterPeak,double outputPeak,double reductionDb){
    const auto master=brandMasterBox();value=std::clamp(value,0.,1.);mixPeak=std::max(0.,mixPeak);preLimiterPeak=std::max(0.,preLimiterPeak);outputPeak=std::max(0.,outputPeak);
    const auto db=[](double peak){return peak>0?20.*std::log10(peak):-60.;};const double mixDb=db(mixPeak),preDb=db(preLimiterPeak),outDb=db(outputPeak),masterDb=value>0?20.*std::log10(value):-60.;
    text(dc,{master.x+8,master.y+65,master.w-16,18},value>0?L"MASTER "+number(int(std::round(value*100)))+L" %  ·  "+decimal(masterDb,1)+L" dB":L"MASTER 0 %  ·  −∞",9,ink,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    const Box fader{master.x+12,master.y+95,master.w-24,10};round(dc,fader,recess,line);const int marker=fader.x+2+int((fader.w-4)*value);fill(dc,{marker-1,fader.y-2,3,fader.h+4},accent);
    text(dc,{master.x+8,master.y+136,master.w-16,16},L"MIX "+(mixDb<=-59.9?std::wstring(L"−∞"):decimal(mixDb,1)+L" dB"),8,mixDb>.001?carmine:(mixDb> -6?gold:muted),FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    text(dc,{master.x+8,master.y+153,master.w-16,16},L"PRE "+(preDb<=-59.9?std::wstring(L"−∞"):decimal(preDb,1)+L" dB")+L"  OUT "+(outDb<=-59.9?std::wstring(L"−∞"):decimal(outDb,1)+L" dB"),7,preDb>.001?carmine:(preDb> -6?gold:muted),FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    text(dc,{master.x+8,master.y+170,master.w-16,15},reductionDb>.05?L"LIMIT GR "+decimal(reductionDb,1)+L" dB":L"LIMIT GR 0.0 dB",8,reductionDb>3?carmine:(reductionDb>.05?gold:muted),FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    const Box meter{master.x+12,master.y+194,master.w-24,16};round(dc,meter,recess,line);const int lit=int((meter.w-4)*std::clamp((preDb+48.)/54.,0.,1.));if(lit>0)fill(dc,{meter.x+2,meter.y+3,lit,meter.h-6},preDb>.001?carmine:(preDb> -6?gold:accent));const int zero=meter.x+2+int((meter.w-4)*(48./54.));fill(dc,{zero,meter.y-2,1,meter.h+4},ink);
}

void paintBrandPanel(HDC dc,const lab::Snapshot& snapshot){
    const auto identity=brandHomeBox(),controls=brandControlBox(),master=brandMasterBox();
    round(dc,identity,panel,line);
    text(dc,{identity.x+8,identity.y+12,identity.w-16,72},L"LABS ONE",26,ink,FW_BOLD,
        DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    fill(dc,{identity.x+(identity.w-28)/2,identity.y+82,28,2},accent);
    round(dc,controls,panel,line);
    for(int macro=0;macro<8;++macro){const auto box=brandMacroBox(macro);const int cx=box.x+box.w/2,cy=box.y+23;const auto& target=macroTargets[macro];HBRUSH brush=CreateSolidBrush(themeButtons);HPEN edge=CreatePen(PS_SOLID,2,target.pad>=0?accent:line);auto oldB=SelectObject(dc,brush),oldP=SelectObject(dc,edge);Ellipse(dc,cx-15,cy-15,cx+15,cy+15);SelectObject(dc,oldB);SelectObject(dc,oldP);DeleteObject(brush);DeleteObject(edge);const double angle=(-135.+270.*std::clamp(target.value,0.,1.))*3.141592653589793/180.;HPEN marker=CreatePen(PS_SOLID,2,target.pad>=0?accent:muted);oldP=SelectObject(dc,marker);MoveToEx(dc,cx,cy,nullptr);LineTo(dc,cx+int(std::cos(angle)*11),cy+int(std::sin(angle)*11));SelectObject(dc,oldP);DeleteObject(marker);text(dc,{box.x,box.y+40,box.w,14},L"M"+number(macro+1),8,target.pad>=0?ink:muted,FW_SEMIBOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);}
    for(int bank=0;bank<8;++bank){
        const auto box=brandPushBox(bank);
        const bool active=bank==snapshot.group,queued=bank==snapshot.queuedGroup;
        round(dc,box,active?metalRaised:themeButtons,(active||queued)?accent:line);
        text(dc,box,std::wstring(1,wchar_t(L'A'+bank)),10,active?ink:muted,FW_BOLD,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    }

    round(dc,master,panel,line);
    text(dc,{master.x+8,master.y+18,master.w-16,24},L"MASTER",13,ink,FW_BOLD,
        DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    paintMasterMeter(dc,snapshot.volume,snapshot.mixPeak,snapshot.preLimiterPeak,snapshot.peak,snapshot.limiterReductionDb);
}

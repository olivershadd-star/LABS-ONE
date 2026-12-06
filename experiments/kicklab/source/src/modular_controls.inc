namespace {
static_assert(ModularFieldCount==anks::rackFields.size());
static_assert(ModularModuleCount==int(anks::ModuleType::SurgeCombulator)+1);
const std::array<const char*,ModularModuleCount> moduleNames={
    "Vide","Double corps","Filtre / EQ","Saturation","Granulaire","Délai","Chorus",
    "Décalage de fréquence","Freeze spectral","Semi-modulaire","Ring mod","Bitcrusher",
    "Phaser","Peigne","FM","Wavetable","Surge Waveshaper","Surge TreeMonster","Surge Rotary","Surge Combulator"
};
using FieldIds=std::vector<int>;
int rackFieldIndex(std::string_view id){
    const auto& fields=anks::rackFields;
    const auto match=std::find_if(fields.begin(),fields.end(),[&](const auto& field){return id==field.id;});
    return match==fields.end()?-1:int(match-fields.begin());
}

const FieldIds& moduleFields(int type){
    struct Controls { const char* primary; std::initializer_list<int> groups; };
    static const std::array<Controls,ModularModuleCount> layouts{{
        {"",{}},
        {"b1_decay b1_brightness b1_position b1_detune b1_level balance",{10,11,1}},
        {"cutoff q filter_mode lfo_rate lfo_depth lfo_shape",{2,12}},
        {"drive tone disto_mode disto_bias disto_asym input_hp",{3,30}},
        {"grain_size density position scatter pitch grain_softness",{4}},
        {"time feedback delay_spread delay_sat tone input_hp",{5}},
        {"rate depth chorus_delay chorus_width chorus_balance chorus_feedback",{6}},
        {"shift_hz fine_hz motion_rate motion_depth color shift_feedback",{7}},
        {"freeze_hold freeze_attack freeze_release freeze_hp color",{8}},
        {"sm_cutoff sm_resonance sm_drive sm_attack sm_release sm_patch1_amount",{9}},
        {"fx_frequency fine_hz ring_shape ring_offset motion_rate motion_depth",{110}},
        {"fx_bits fx_hold crush_jitter crush_dither crush_drive color",{111}},
        {"fx_frequency rate depth fx_feedback phaser_spread phaser_stereo",{}},
        {"fx_frequency fine_hz fx_feedback color motion_rate motion_depth",{}},
        {"gen_ratio gen_index gen_feedback gen_tune gen_decay gen_sustain",{114}},
        {"wt_position gen_tune gen_index wt_rate wt_depth wt_color",{115}},
        {"sg_shape sg_drive sg_bias sg_asym sg_low sg_high",{116}},
        {"sg_threshold sg_speed sg_pitch sg_ring sg_low sg_high",{117}},
        {"sg_rate sg_rotor sg_doppler sg_tremolo sg_drive sg_width",{118}},
        {"sg_frequency sg_offset2 sg_offset3 sg_feedback sg_noise sg_spread",{119}}
    }};
    static const auto pages=[]{
        std::array<FieldIds,ModularModuleCount> all;
        for(int type=1;type<ModularModuleCount;++type){
            auto& target=all[type];
            std::istringstream input(layouts[type].primary);
            std::string id;
            while(input>>id)target.push_back(rackFieldIndex(id));
            target.resize(6,-1);
            target.push_back(1);
            target.push_back(2);
            for(size_t i=3;i<anks::rackFields.size();++i){
                const auto& field=anks::rackFields[i];
                if(std::find(layouts[type].groups.begin(),layouts[type].groups.end(),field.group)==layouts[type].groups.end())continue;
                if(i==4||std::find(target.begin(),target.end(),int(i))!=target.end())continue;
                target.push_back(int(i));
            }
        }
        return all;
    }();
    return pages[type>=0&&type<ModularModuleCount?type:0];
}

int moduleField(const ToneSlot& slot,int page,int control){
    const auto& ids=moduleFields(slot.type);
    const int index=page*8+control;
    return index>=0&&index<int(ids.size())?ids[index]:-1;
}

void materializeFields(ToneSlot& slot){
    if(!slot.fields.empty())return;
    for(const auto& field:anks::rackFields)slot.fields.push_back(field.initial);
    const auto& v=slot.values;
    if(slot.type==2){
        slot.fields[20]=float(30.*std::pow(600.,v[0]));
        slot.fields[21]=float(.5+v[1]*11.5);
        slot.fields[19]=float(std::round(v[2]*4.));
        slot.fields[22]=float(.02*std::pow(1000.,v[3]));
        slot.fields[23]=float(v[4]*5.);
        slot.fields[24]=float(std::round(v[5]));
    }else if(slot.type==3){
        slot.fields[39]=float(v[0]*36.);
        slot.fields[40]=float(30.*std::pow(600.,v[1]));
        slot.fields[50]=float(std::round(v[2]*2.));
    }else if(slot.type==5){
        slot.fields[46]=float(.01+v[0]*1.99);
        slot.fields[47]=float(v[1]*.95);
        slot.fields[91]=float(v[2]);
        slot.fields[92]=float(1.+v[3]*7.);
    }
    const auto& fields=anks::rackFields;
    slot.fields[1]=float(v[6]);
    slot.fields[2]=float(v[7]*36.-24.);
    for(size_t i=0;i<fields.size();++i)slot.fields[i]=std::clamp(slot.fields[i],fields[i].min,fields[i].max);
}
}
const char* modularModuleName(int type){return moduleNames[type>=0&&type<ModularModuleCount?type:0];}

ToneSlot defaultModularSlot(int type){
    ToneSlot slot;
    slot.type=type;
    if(type)for(const auto& field:anks::rackFields)slot.fields.push_back(field.initial);
    return slot;
}
bool validModularSlot(const ToneSlot& slot){
    if(slot.type<0||slot.type>=ModularModuleCount)return false;
    if(slot.fields.empty())return std::all_of(slot.values.begin(),slot.values.end(),[](double value){
        return std::isfinite(value)&&value>=0.&&value<=1.;
    });
    if(slot.fields.size()!=anks::rackFields.size())return false;
    for(size_t i=0;i<slot.fields.size();++i){
        const auto value=slot.fields[i];
        if(!std::isfinite(value)||value<anks::rackFields[i].min||value>anks::rackFields[i].max)return false;
    }
    return true;
}
int modularControlPages(int type){return std::max(1,int((moduleFields(type).size()+7)/8));}
const char* modularControlLabel(const ToneSlot& slot,int page,int control){
    const int index=moduleField(slot,page,control);
    return index<0?"":anks::rackFields[index].label;
}
double modularControlRatio(const ToneSlot& slot,int page,int control){
    const int index=moduleField(slot,page,control);
    if(index<0)return 0.;
    const auto& field=anks::rackFields[index];
    auto materialized=slot;
    materializeFields(materialized);
    return std::pow(double((materialized.fields[index]-field.min)/(field.max-field.min)),field.skew);
}
double modularControlStep(const ToneSlot& slot,int page,int control){
    const int index=moduleField(slot,page,control);
    if(index<0)return .01;
    const auto& field=anks::rackFields[index];
    return field.max-field.min<=25.f&&field.step>=1.f?field.step/(field.max-field.min):.01;
}
std::string modularControlValue(const ToneSlot& slot,int page,int control){
    const int index=moduleField(slot,page,control);
    if(index<0)return {};
    auto materialized=slot;
    materializeFields(materialized);
    const auto value=materialized.fields[index];
    std::ostringstream text;
    text<<std::setprecision(4)<<value;
    return text.str();
}
void setModularControl(ToneSlot& slot,int page,int control,double ratio){
    const int index=moduleField(slot,page,control);
    if(index<0)return;
    const auto& field=anks::rackFields[index];
    materializeFields(slot);
    const auto unit=std::pow(std::clamp(ratio,0.,1.),1./field.skew);
    const auto offset=std::round(unit*(field.max-field.min)/field.step)*field.step;
    slot.fields[index]=std::clamp(float(field.min+offset),field.min,field.max);
}

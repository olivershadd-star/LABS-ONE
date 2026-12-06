struct ModularSource {
    std::string encoding;
    anks::Sample sample;
};

const std::string& modularSourceEncoding(const ModularSource& source){return source.encoding;}

namespace {
constexpr size_t MaxModularAudioBytes=16u*1024u*1024u;
constexpr int MaxModularAudioSeconds=60;
constexpr std::string_view ModularAudioAlphabet=".ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+";
}

std::shared_ptr<const ModularSource> decodeModularSource(std::string encoding){
    const auto dot=encoding.find('.');
    if(dot==std::string::npos)return {};
    size_t size=0;
    const auto prefix=std::from_chars(encoding.data(),encoding.data()+dot,size);
    if(prefix.ec!=std::errc{}||prefix.ptr!=encoding.data()+dot||size==0||size>MaxModularAudioBytes||
       encoding.size()-dot-1!=(size*8+5)/6)return {};
    std::vector<uint8_t> bytes(size);
    uint32_t bits=0;
    int count=0;
    size_t output=0;
    for(size_t pos=dot+1;pos<encoding.size();++pos){
        const auto digit=ModularAudioAlphabet.find(encoding[pos]);
        if(digit==std::string_view::npos)return {};
        bits|=uint32_t(digit)<<count;
        count+=6;
        if(count>=8){bytes[output++]=uint8_t(bits);bits>>=8;count-=8;}
    }
    AudioFile<float> file;
    file.shouldLogErrorsToConsole(false);
    if(!file.loadFromMemory(bytes)||file.getNumChannels()<1||file.getNumChannels()>2||
       file.getSampleRate()<8000||file.getSampleRate()>192000||
       file.getNumSamplesPerChannel()<2||file.getNumSamplesPerChannel()>int(file.getSampleRate()*MaxModularAudioSeconds))return {};
    auto source=std::make_shared<ModularSource>();
    source->encoding=std::move(encoding);
    source->sample.rate=file.getSampleRate();
    source->sample.mono=std::move(file.samples[0]);
    for(size_t frame=0;frame<source->sample.mono.size();++frame){
        auto& value=source->sample.mono[frame];
        if(file.getNumChannels()==2)value=(value+file.samples[1][frame])*.5f;
        if(!std::isfinite(value))return {};
        value=std::clamp(value,-1.f,1.f);
    }
    return source;
}

std::shared_ptr<const ModularSource> loadModularAudio(const std::string& path,std::string& error){
    try{
        std::ifstream input(std::filesystem::u8path(path),std::ios::binary|std::ios::ate);
        if(!input){error="Impossible d’ouvrir la source audio.";return {};}
        const auto size=input.tellg();
        if(size<=0||size>std::streamoff(MaxModularAudioBytes)){
            error="La source audio doit faire au maximum 16 Mio.";
            return {};
        }
        input.seekg(0);
        std::string encoding=std::to_string(static_cast<std::streamoff>(size))+'.';
        encoding.reserve(encoding.size()+(size_t(size)*8+5)/6);
        uint32_t bits=0;
        int available=0;
        for(std::streamoff pos=0;pos<size;++pos){
            const auto byte=input.get();
            if(byte==std::char_traits<char>::eof()){error="Lecture audio interrompue.";return {};}
            bits|=uint32_t(byte)<<available;
            available+=8;
            while(available>=6){
                encoding+=ModularAudioAlphabet[bits&63];
                bits>>=6;
                available-=6;
            }
        }
        if(available)encoding+=ModularAudioAlphabet[bits&63];
        auto source=decodeModularSource(std::move(encoding));
        if(!source)error="Source audio invalide. Choisis un WAV ou AIFF mono ou stéréo de 60 s au maximum (8 à 192 kHz).";
        return source;
    }catch(const std::exception& exception){
        error=exception.what();
        return {};
    }
}

namespace {
std::string_view presetAttribute(std::string_view element,std::string_view key){
    size_t pos=0;
    while((pos=element.find(key,pos))!=std::string_view::npos){
        const auto first=pos;
        pos+=key.size();
        if(first==0||!std::isspace(static_cast<unsigned char>(element[first-1])))continue;
        while(pos<element.size()&&std::isspace(static_cast<unsigned char>(element[pos])))++pos;
        if(pos>=element.size()||element[pos++]!='=')continue;
        while(pos<element.size()&&std::isspace(static_cast<unsigned char>(element[pos])))++pos;
        if(pos>=element.size()||(element[pos]!='"'&&element[pos]!='\''))continue;
        const char quote=element[pos++];
        const auto end=element.find(quote,pos);
        if(end!=std::string_view::npos)return element.substr(pos,end-pos);
    }
    return {};
}
bool readPresetNumber(std::string_view text,double& result){
    if(text.empty())return false;
    const auto value=std::from_chars(text.data(),text.data()+text.size(),result);
    return value.ec==std::errc{}&&value.ptr==text.data()+text.size()&&std::isfinite(result);
}
}

bool importModularPreset(const std::string& path,TonePatch& patch,std::string& error){
    try{
        std::ifstream input(std::filesystem::u8path(path),std::ios::binary|std::ios::ate);
        if(!input||input.tellg()<1||input.tellg()>24*1024*1024){
            error="Preset Modular introuvable ou trop volumineux.";return false;
        }
        std::string data(size_t(input.tellg()),'\0');
        input.seekg(0);
        if(!input.read(data.data(),std::streamsize(data.size()))){
            error="Lecture du preset Modular impossible.";return false;
        }
        const auto chain=data.find("<ANKS_RECIPE");
        const auto creation=data.find("<ANKS3");
        const bool full=creation!=std::string::npos;
        const auto start=full?creation:chain;
        const auto end=start==std::string::npos?start:data.find('>',start);
        if(end==std::string::npos){
            error="Format attendu : .ankschain ou .anksres Modular.";return false;
        }
        const std::string_view root(data.data()+start,end-start+1);
        if(!full&&presetAttribute(root,"kind")!="chain"){
            error="Ce fichier décrit un module seul. Choisis une chaîne Modular.";return false;
        }
        TonePatch result;
        if(!full&&patch.instrument==ToneInstrument::Modular){
            result.waveform=patch.waveform;
            result.modular=patch.modular;
            result.source=patch.source;
        }
        std::array<std::array<int,3>,8> types{};
        for(auto& type:types)type={0,-1,-1};
        for(auto& slot:result.slots)for(const auto& field:anks::rackFields)slot.fields.push_back(field.initial);
        int oldOrder=0,newOrder=-1;
        bool useSample=false,noSource=false;
        bool rackEnabled=!full;
        std::vector<std::pair<std::string_view,double>> globals;
        size_t recognized=0;
        for(auto latest=data.find("<PARAM ",end);latest!=std::string::npos;latest=data.find("<PARAM ",latest+7)){
            const auto close=data.find('>',latest);
            if(close==std::string::npos){error="XML Modular incomplet.";return false;}
            const std::string_view item(data.data()+latest,close-latest+1);
            const auto id=presetAttribute(item,"id");
            double value=0;
            if(!readPresetNumber(presetAttribute(item,"value"),value)){
                error="Paramètre Modular illisible.";return false;
            }
            const auto integer=[&](int low,int high){return int(std::clamp(value,double(low),double(high)));};
            if(id.size()>3&&id[0]=='m'&&id[1]>='1'&&id[1]<='8'&&id[2]=='_'){
                const int slot=id[1]-'1';
                const auto field=id.substr(3);
                const int index=rackFieldIndex(field);
                if(index>=0){
                    const auto& meta=anks::rackFields[index];
                    result.slots[slot].fields[index]=std::clamp(float(value),meta.min,meta.max);
                    if(index==0)result.slots[slot].bypass=value<.5;
                    ++recognized;
                }else if(field=="type")types[slot][0]=integer(0,13);
                else if(field=="kind")types[slot][1]=integer(-1,15);
                else if(field=="surge_kind")types[slot][2]=integer(-1,19);
            }else if(id=="rack_order")oldOrder=integer(0,719);
            else if(id=="rack_order8")newOrder=integer(-1,40319);
            else if(id=="waveform")result.waveform=integer(0,4);
            else if(id=="source_none")noSource=value>.5;
            else if(id=="sample")useSample=value>.5;
            else if(id=="fm_on")result.modular.legacyFm=value>.5;
            else if(id=="rack_on")rackEnabled=value>.5;
            else if(id=="loop")result.modular.loop=value>.5;
            else if(id=="input")result.modular.inputDb=std::clamp(value,-24.,24.);
            else if(id=="output")result.modular.outputDb=std::clamp(value,-24.,24.);
            else if(id=="attack")result.modular.attack=std::clamp(value,0.,1.);
            else if(id=="release")result.modular.release=std::clamp(value,.01,4.);
            else if(id=="root")result.modular.root=std::clamp(value,0.,127.);
            else if(full)globals.emplace_back(id,value);
        }
        if(!recognized&&(!full||globals.empty())){error="Le preset ne contient pas de rack Modular.";return false;}
        const auto global=[&](std::string_view id,double fallback,double low,double high){
            const auto item=std::find_if(globals.begin(),globals.end(),[&](const auto& entry){return entry.first==id;});
            return item==globals.end()?fallback:std::clamp(item->second,low,high);
        };
        struct FmField {const char* id;double low,high;};
        constexpr FmField fmFields[]={{"fm_ratio",.125,16},{"fm_index",0,12},{"fm_feedback",0,.95},
            {"fm_mod_attack",.001,2},{"fm_mod_decay",.005,8},{"fm_mod_sustain",0,1},{"fm_mod_release",.005,8},
            {"fm_velocity",0,1},{"fm_amp_decay",.005,8},{"fm_amp_sustain",0,1}};
        for(size_t i=0;i<result.modular.fm.size();++i)
            result.modular.fm[i]=global(fmFields[i].id,result.modular.fm[i],fmFields[i].low,fmFields[i].high);
        if(useSample){
            result.source=decodeModularSource(std::string(presetAttribute(root,"audioBase64")));
            if(!result.source){error="L’audio embarqué dans ce preset Modular est illisible.";return false;}
        }
        result.order=newOrder>=0?newOrder:oldOrder;
        if(noSource)result.waveform=5;
        for(size_t i=0;i<types.size();++i){
            const auto& type=types[i];
            auto& target=result.slots[i];
            target.type=type[2]>=16?type[2]:type[1]>=14?type[1]:type[0];
            if(!target.type)target.fields.clear();
        }
        if(full&&!rackEnabled){
            result.slots={};
            result.slots[0]=defaultModularSlot(1);
            result.slots[1]=defaultModularSlot(2);
            result.slots[2]=defaultModularSlot(3);
            result.slots[0].bypass=global("bodies_on",1,0,1)<.5;
            result.slots[1].bypass=global("filter_on",0,0,1)<.5;
            result.slots[2].bypass=global("drive_on",0,0,1)<.5;
            auto& body=result.slots[0].fields;
            body[1]=float(global("mix",.8,0,1));
            body[3]=float(global("balance",.5,0,1));
            constexpr const char* names[]={"decay","brightness","position","detune","level","on","odd"};
            for(int i=0;i<2;++i)for(int field=0;field<7;++field){
                const int index=5+7*i+field;
                const auto& meta=anks::rackFields[index];
                body[index]=float(global(std::string(i?"b_":"a_")+names[field],meta.initial,meta.min,meta.max));
            }
            result.slots[1].fields[1]=1;
            result.slots[1].fields[20]=float(global("cutoff",6000,30,18000));
            result.slots[2].fields[1]=1;
            result.slots[2].fields[39]=float(global("drive",6,0,24));
            result.slots[2].fields[40]=18000;
            const auto legacy=anks::routes[size_t(global("route",0,0,5))];
            const std::array<int,8> order{(legacy[0]+1)%3,(legacy[1]+1)%3,(legacy[2]+1)%3,3,4,5,6,7};
            const auto& orders=anks::rackOrders();
            result.order=int(std::find(orders.begin(),orders.end(),order)-orders.begin());
        }
        patch=std::move(result);
        return true;
    }catch(const std::exception& e){error=e.what();return false;}
}

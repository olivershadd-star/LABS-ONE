#pragma once
#include <algorithm>
#include <array>
#include <cstdint>

namespace lab {
enum class ArpOrder { Up, Down, UpDown, DownUp, AsPlayed, Random };
inline constexpr std::array<int,7> ArpDivisions{4,8,12,16,24,32,48};
struct ArpStep {
    bool enabled=true;
    int transpose=0,velocity=100,chance=100;
    bool operator==(const ArpStep& other)const{
        return enabled==other.enabled&&transpose==other.transpose&&velocity==other.velocity&&chance==other.chance;
    }
};
struct ArpSettings {
    ArpOrder order=ArpOrder::Up;
    int rate=3,octaves=1,gate=65,swing=50,length=8;
    std::array<ArpStep,16> steps{};
    bool operator==(const ArpSettings& other)const{
        return order==other.order&&rate==other.rate&&octaves==other.octaves&&gate==other.gate&&
            swing==other.swing&&length==other.length&&steps==other.steps;
    }
};
inline bool validArp(const ArpSettings& arp){
    return int(arp.order)>=0&&int(arp.order)<=5&&arp.rate>=0&&arp.rate<int(ArpDivisions.size())&&
        arp.octaves>=1&&arp.octaves<=4&&arp.gate>=5&&arp.gate<=100&&arp.swing>=50&&arp.swing<=75&&
        arp.length>=1&&arp.length<=16&&std::all_of(arp.steps.begin(),arp.steps.end(),[](const ArpStep& step){
            return step.transpose>=-24&&step.transpose<=24&&step.velocity>=1&&step.velocity<=127&&step.chance>=0&&step.chance<=100;
        });
}
struct ArpNote {int pitch,velocity;};
inline ArpNote arpeggioNote(const ArpSettings& arp,const int* pitches,const int* velocities,int count,
                            unsigned pulse,uint32_t& random){
    if(!count)return {-1,0};
    const auto& step=arp.steps[pulse%unsigned(arp.length)];
    const auto roll=[&](unsigned limit){random=random*1664525u+1013904223u;return (random>>8)%limit;};
    const unsigned span=unsigned(count*arp.octaves);
    unsigned index=pulse%span;
    switch(arp.order){
    case ArpOrder::Down:index=span-1-index;break;
    case ArpOrder::UpDown:case ArpOrder::DownUp:
        if(span>1){index=pulse%(span*2-2);if(index>=span)index=span*2-2-index;}
        if(arp.order==ArpOrder::DownUp)index=span-1-index;
        break;
    case ArpOrder::Random:index=roll(span);break;
    default:break;
    }
    if(!step.enabled||(step.chance<100&&int(roll(100))>=step.chance))return {-1,0};
    const int pitch=pitches[index%count]+12*int(index/count)+step.transpose;
    return {pitch<=127&&pitch>=0?pitch:-1,std::clamp(velocities[index%count]*step.velocity/100,1,127)};
}
}

// SPDX-License-Identifier: AGPL-3.0-or-later
#include "AudIO.h"
#include "airwindows/audioeffectx.h"
#include <set>

#define __audioeffect__
namespace kickfx_Biquad {
#include "Biquad/Biquad.h"
REG_AIRWIN(Biquad, Effect)
#include "Biquad/Biquad.cpp"
#include "Biquad/BiquadProc.cpp"
}
namespace kickfx_BiquadDouble {
#include "BiquadDouble/BiquadDouble.h"
REG_AIRWIN(BiquadDouble, Effect)
#include "BiquadDouble/BiquadDouble.cpp"
#include "BiquadDouble/BiquadDoubleProc.cpp"
}
namespace kickfx_BiquadPlus {
#include "BiquadPlus/BiquadPlus.h"
REG_AIRWIN(BiquadPlus, Effect)
#include "BiquadPlus/BiquadPlus.cpp"
#include "BiquadPlus/BiquadPlusProc.cpp"
}
namespace kickfx_BiquadTriple {
#include "BiquadTriple/BiquadTriple.h"
REG_AIRWIN(BiquadTriple, Effect)
#include "BiquadTriple/BiquadTriple.cpp"
#include "BiquadTriple/BiquadTripleProc.cpp"
}
namespace kickfx_Capacitor {
#include "Capacitor/Capacitor.h"
REG_AIRWIN(Capacitor, Effect)
#include "Capacitor/Capacitor.cpp"
#include "Capacitor/CapacitorProc.cpp"
}
namespace kickfx_Highpass2 {
#include "Highpass2/Highpass2.h"
REG_AIRWIN(Highpass2, Effect)
#include "Highpass2/Highpass2.cpp"
#include "Highpass2/Highpass2Proc.cpp"
}
namespace kickfx_Lowpass2 {
#include "Lowpass2/Lowpass2.h"
REG_AIRWIN(Lowpass2, Effect)
#include "Lowpass2/Lowpass2.cpp"
#include "Lowpass2/Lowpass2Proc.cpp"
}
namespace kickfx_ZRegion2 {
#include "ZRegion2/ZRegion2.h"
REG_AIRWIN(ZRegion2, Effect)
#include "ZRegion2/ZRegion2.cpp"
#include "ZRegion2/ZRegion2Proc.cpp"
}
namespace kickfx_XRegion {
#include "XRegion/XRegion.h"
REG_AIRWIN(XRegion, Effect)
#include "XRegion/XRegion.cpp"
#include "XRegion/XRegionProc.cpp"
}
namespace kickfx_Holt2 {
#include "Holt2/Holt2.h"
REG_AIRWIN(Holt2, Effect)
#include "Holt2/Holt2.cpp"
#include "Holt2/Holt2Proc.cpp"
}
namespace kickfx_Hermepass {
#include "Hermepass/Hermepass.h"
REG_AIRWIN(Hermepass, Effect)
#include "Hermepass/Hermepass.cpp"
#include "Hermepass/HermepassProc.cpp"
}
namespace kickfx_Infrasonic {
#include "Infrasonic/Infrasonic.h"
REG_AIRWIN(Infrasonic, Effect)
#include "Infrasonic/Infrasonic.cpp"
#include "Infrasonic/InfrasonicProc.cpp"
}
namespace kickfx_Air {
#include "Air/Air.h"
REG_AIRWIN(Air, Effect)
#include "Air/Air.cpp"
#include "Air/AirProc.cpp"
}
namespace kickfx_Baxandall {
#include "Baxandall/Baxandall.h"
REG_AIRWIN(Baxandall, Effect)
#include "Baxandall/Baxandall.cpp"
#include "Baxandall/BaxandallProc.cpp"
}
namespace kickfx_Energy {
#include "Energy/Energy.h"
REG_AIRWIN(Energy, Effect)
#include "Energy/Energy.cpp"
#include "Energy/EnergyProc.cpp"
}
namespace kickfx_Energy2 {
#include "Energy2/Energy2.h"
REG_AIRWIN(Energy2, Effect)
#include "Energy2/Energy2.cpp"
#include "Energy2/Energy2Proc.cpp"
}
namespace kickfx_Exciter {
#include "Exciter/Exciter.h"
REG_AIRWIN(Exciter, Effect)
#include "Exciter/Exciter.cpp"
#include "Exciter/ExciterProc.cpp"
}
namespace kickfx_Hull {
#include "Hull/Hull.h"
REG_AIRWIN(Hull, Effect)
#include "Hull/Hull.cpp"
#include "Hull/HullProc.cpp"
}
namespace kickfx_Hype {
#include "Hype/Hype.h"
REG_AIRWIN(Hype, Effect)
#include "Hype/Hype.cpp"
#include "Hype/HypeProc.cpp"
}
namespace kickfx_Luxor {
#include "Luxor/Luxor.h"
REG_AIRWIN(Luxor, Effect)
#include "Luxor/Luxor.cpp"
#include "Luxor/LuxorProc.cpp"
}
namespace kickfx_FathomFive {
#include "FathomFive/FathomFive.h"
REG_AIRWIN(FathomFive, Effect)
#include "FathomFive/FathomFive.cpp"
#include "FathomFive/FathomFiveProc.cpp"
}
namespace kickfx_Acceleration2 {
#include "Acceleration2/Acceleration2.h"
REG_AIRWIN(Acceleration2, Effect)
#include "Acceleration2/Acceleration2.cpp"
#include "Acceleration2/Acceleration2Proc.cpp"
}
namespace kickfx_BlockParty {
#include "BlockParty/BlockParty.h"
REG_AIRWIN(BlockParty, Effect)
#include "BlockParty/BlockParty.cpp"
#include "BlockParty/BlockPartyProc.cpp"
}
namespace kickfx_ButterComp {
#include "ButterComp/ButterComp.h"
REG_AIRWIN(ButterComp, Effect)
#include "ButterComp/ButterComp.cpp"
#include "ButterComp/ButterCompProc.cpp"
}
namespace kickfx_ClipSoftly {
#include "ClipSoftly/ClipSoftly.h"
REG_AIRWIN(ClipSoftly, Effect)
#include "ClipSoftly/ClipSoftly.cpp"
#include "ClipSoftly/ClipSoftlyProc.cpp"
}
#undef __audioeffect__

// The catalog references this function to keep these registrations linked.
void linkKickEffects4(){}

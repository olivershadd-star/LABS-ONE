// SPDX-License-Identifier: AGPL-3.0-or-later
#include "AudIO.h"
#include "airwindows/audioeffectx.h"
#include <set>

#define __audioeffect__
namespace kickfx_GrooveWear {
#include "GrooveWear/GrooveWear.h"
REG_AIRWIN(GrooveWear, Effect)
#include "GrooveWear/GrooveWear.cpp"
#include "GrooveWear/GrooveWearProc.cpp"
}
namespace kickfx_PowerSag2 {
#include "PowerSag2/PowerSag2.h"
REG_AIRWIN(PowerSag2, Effect)
#include "PowerSag2/PowerSag2.cpp"
#include "PowerSag2/PowerSag2Proc.cpp"
}
namespace kickfx_SurgeTide {
#include "SurgeTide/SurgeTide.h"
REG_AIRWIN(SurgeTide, Effect)
#include "SurgeTide/SurgeTide.cpp"
#include "SurgeTide/SurgeTideProc.cpp"
}
namespace kickfx_DarkNoise {
#include "DarkNoise/DarkNoise.h"
REG_AIRWIN(DarkNoise, Effect)
#include "DarkNoise/DarkNoise.cpp"
#include "DarkNoise/DarkNoiseProc.cpp"
}
namespace kickfx_DustBunny {
#include "DustBunny/DustBunny.h"
REG_AIRWIN(DustBunny, Effect)
#include "DustBunny/DustBunny.cpp"
#include "DustBunny/DustBunnyProc.cpp"
}
namespace kickfx_Pockey {
#include "Pockey/Pockey.h"
REG_AIRWIN(Pockey, Effect)
#include "Pockey/Pockey.cpp"
#include "Pockey/PockeyProc.cpp"
}
namespace kickfx_Pockey2 {
#include "Pockey2/Pockey2.h"
REG_AIRWIN(Pockey2, Effect)
#include "Pockey2/Pockey2.cpp"
#include "Pockey2/Pockey2Proc.cpp"
}
namespace kickfx_RawGlitters {
#include "RawGlitters/RawGlitters.h"
REG_AIRWIN(RawGlitters, Effect)
#include "RawGlitters/RawGlitters.cpp"
#include "RawGlitters/RawGlittersProc.cpp"
}
namespace kickfx_RawTimbers {
#include "RawTimbers/RawTimbers.h"
REG_AIRWIN(RawTimbers, Effect)
#include "RawTimbers/RawTimbers.cpp"
#include "RawTimbers/RawTimbersProc.cpp"
}
namespace kickfx_uLawDecode {
#include "uLawDecode/uLawDecode.h"
REG_AIRWIN(uLawDecode, Effect)
#include "uLawDecode/uLawDecode.cpp"
#include "uLawDecode/uLawDecodeProc.cpp"
}
namespace kickfx_uLawEncode {
#include "uLawEncode/uLawEncode.h"
REG_AIRWIN(uLawEncode, Effect)
#include "uLawEncode/uLawEncode.cpp"
#include "uLawEncode/uLawEncodeProc.cpp"
}
namespace kickfx_StereoEnsemble {
#include "StereoEnsemble/StereoEnsemble.h"
REG_AIRWIN(StereoEnsemble, Effect)
#include "StereoEnsemble/StereoEnsemble.cpp"
#include "StereoEnsemble/StereoEnsembleProc.cpp"
}
namespace kickfx_DubCenter {
#include "DubCenter/DubCenter.h"
REG_AIRWIN(DubCenter, Effect)
#include "DubCenter/DubCenter.cpp"
#include "DubCenter/DubCenterProc.cpp"
}
namespace kickfx_EdIsDim {
#include "EdIsDim/EdIsDim.h"
REG_AIRWIN(EdIsDim, Effect)
#include "EdIsDim/EdIsDim.cpp"
#include "EdIsDim/EdIsDimProc.cpp"
}
namespace kickfx_Flipity {
#include "Flipity/Flipity.h"
REG_AIRWIN(Flipity, Effect)
#include "Flipity/Flipity.cpp"
#include "Flipity/FlipityProc.cpp"
}
namespace kickfx_Golem {
#include "Golem/Golem.h"
REG_AIRWIN(Golem, Effect)
#include "Golem/Golem.cpp"
#include "Golem/GolemProc.cpp"
}
namespace kickfx_HermeTrim {
#include "HermeTrim/HermeTrim.h"
REG_AIRWIN(HermeTrim, Effect)
#include "HermeTrim/HermeTrim.cpp"
#include "HermeTrim/HermeTrimProc.cpp"
}
namespace kickfx_LeftoMono {
#include "LeftoMono/LeftoMono.h"
REG_AIRWIN(LeftoMono, Effect)
#include "LeftoMono/LeftoMono.cpp"
#include "LeftoMono/LeftoMonoProc.cpp"
}
namespace kickfx_MoNoam {
#include "MoNoam/MoNoam.h"
REG_AIRWIN(MoNoam, Effect)
#include "MoNoam/MoNoam.cpp"
#include "MoNoam/MoNoamProc.cpp"
}
namespace kickfx_PurestFade {
#include "PurestFade/PurestFade.h"
REG_AIRWIN(PurestFade, Effect)
#include "PurestFade/PurestFade.cpp"
#include "PurestFade/PurestFadeProc.cpp"
}
namespace kickfx_RightoMono {
#include "RightoMono/RightoMono.h"
REG_AIRWIN(RightoMono, Effect)
#include "RightoMono/RightoMono.cpp"
#include "RightoMono/RightoMonoProc.cpp"
}
namespace kickfx_SideDull {
#include "SideDull/SideDull.h"
REG_AIRWIN(SideDull, Effect)
#include "SideDull/SideDull.cpp"
#include "SideDull/SideDullProc.cpp"
}
namespace kickfx_Sidepass {
#include "Sidepass/Sidepass.h"
REG_AIRWIN(Sidepass, Effect)
#include "Sidepass/Sidepass.cpp"
#include "Sidepass/SidepassProc.cpp"
}
namespace kickfx_Srsly2 {
#include "Srsly2/Srsly2.h"
REG_AIRWIN(Srsly2, Effect)
#include "Srsly2/Srsly2.cpp"
#include "Srsly2/Srsly2Proc.cpp"
}
namespace kickfx_Wider {
#include "Wider/Wider.h"
REG_AIRWIN(Wider, Effect)
#include "Wider/Wider.cpp"
#include "Wider/WiderProc.cpp"
}
#undef __audioeffect__

// The catalog references this function to keep these registrations linked.
void linkKickEffects7(){}

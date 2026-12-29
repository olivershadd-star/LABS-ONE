// SPDX-License-Identifier: AGPL-3.0-or-later
#include "AudIO.h"
#include "airwindows/audioeffectx.h"
#include <set>

#define __audioeffect__
namespace kickfx_Cojones {
#include "Cojones/Cojones.h"
REG_AIRWIN(Cojones, Effect)
#include "Cojones/Cojones.cpp"
#include "Cojones/CojonesProc.cpp"
}
namespace kickfx_Crystal {
#include "Crystal/Crystal.h"
REG_AIRWIN(Crystal, Effect)
#include "Crystal/Crystal.cpp"
#include "Crystal/CrystalProc.cpp"
}
namespace kickfx_Dirt {
#include "Dirt/Dirt.h"
REG_AIRWIN(Dirt, Effect)
#include "Dirt/Dirt.cpp"
#include "Dirt/DirtProc.cpp"
}
namespace kickfx_Distortion {
#include "Distortion/Distortion.h"
REG_AIRWIN(Distortion, Effect)
#include "Distortion/Distortion.cpp"
#include "Distortion/DistortionProc.cpp"
}
namespace kickfx_Dyno {
#include "Dyno/Dyno.h"
REG_AIRWIN(Dyno, Effect)
#include "Dyno/Dyno.cpp"
#include "Dyno/DynoProc.cpp"
}
namespace kickfx_Facet {
#include "Facet/Facet.h"
REG_AIRWIN(Facet, Effect)
#include "Facet/Facet.cpp"
#include "Facet/FacetProc.cpp"
}
namespace kickfx_Focus {
#include "Focus/Focus.h"
REG_AIRWIN(Focus, Effect)
#include "Focus/Focus.cpp"
#include "Focus/FocusProc.cpp"
}
namespace kickfx_NCSeventeen {
#include "NCSeventeen/NCSeventeen.h"
REG_AIRWIN(NCSeventeen, Effect)
#include "NCSeventeen/NCSeventeen.cpp"
#include "NCSeventeen/NCSeventeenProc.cpp"
}
namespace kickfx_Shape {
#include "Shape/Shape.h"
REG_AIRWIN(Shape, Effect)
#include "Shape/Shape.cpp"
#include "Shape/ShapeProc.cpp"
}
namespace kickfx_BassAmp {
#include "BassAmp/BassAmp.h"
REG_AIRWIN(BassAmp, Effect)
#include "BassAmp/BassAmp.cpp"
#include "BassAmp/BassAmpProc.cpp"
}
namespace kickfx_BigAmp {
#include "BigAmp/BigAmp.h"
REG_AIRWIN(BigAmp, Effect)
#include "BigAmp/BigAmp.cpp"
#include "BigAmp/BigAmpProc.cpp"
}
namespace kickfx_Cabs {
#include "Cabs/Cabs.h"
REG_AIRWIN(Cabs, Effect)
#include "Cabs/Cabs.cpp"
#include "Cabs/CabsProc.cpp"
}
namespace kickfx_FireAmp {
#include "FireAmp/FireAmp.h"
REG_AIRWIN(FireAmp, Effect)
#include "FireAmp/FireAmp.cpp"
#include "FireAmp/FireAmpProc.cpp"
}
namespace kickfx_GrindAmp {
#include "GrindAmp/GrindAmp.h"
REG_AIRWIN(GrindAmp, Effect)
#include "GrindAmp/GrindAmp.cpp"
#include "GrindAmp/GrindAmpProc.cpp"
}
namespace kickfx_LeadAmp {
#include "LeadAmp/LeadAmp.h"
REG_AIRWIN(LeadAmp, Effect)
#include "LeadAmp/LeadAmp.cpp"
#include "LeadAmp/LeadAmpProc.cpp"
}
namespace kickfx_LilAmp {
#include "LilAmp/LilAmp.h"
REG_AIRWIN(LilAmp, Effect)
#include "LilAmp/LilAmp.cpp"
#include "LilAmp/LilAmpProc.cpp"
}
namespace kickfx_MidAmp {
#include "MidAmp/MidAmp.h"
REG_AIRWIN(MidAmp, Effect)
#include "MidAmp/MidAmp.cpp"
#include "MidAmp/MidAmpProc.cpp"
}
namespace kickfx_BrightAmbience {
#include "BrightAmbience/BrightAmbience.h"
REG_AIRWIN(BrightAmbience, Effect)
#include "BrightAmbience/BrightAmbience.cpp"
#include "BrightAmbience/BrightAmbienceProc.cpp"
}
namespace kickfx_PitchDelay {
#include "PitchDelay/PitchDelay.h"
REG_AIRWIN(PitchDelay, Effect)
#include "PitchDelay/PitchDelay.cpp"
#include "PitchDelay/PitchDelayProc.cpp"
}
namespace kickfx_CrunchyGrooveWear {
#include "CrunchyGrooveWear/CrunchyGrooveWear.h"
REG_AIRWIN(CrunchyGrooveWear, Effect)
#include "CrunchyGrooveWear/CrunchyGrooveWear.cpp"
#include "CrunchyGrooveWear/CrunchyGrooveWearProc.cpp"
}
namespace kickfx_Melt {
#include "Melt/Melt.h"
REG_AIRWIN(Melt, Effect)
#include "Melt/Melt.cpp"
#include "Melt/MeltProc.cpp"
}
namespace kickfx_StereoDoubler {
#include "StereoDoubler/StereoDoubler.h"
REG_AIRWIN(StereoDoubler, Effect)
#include "StereoDoubler/StereoDoubler.cpp"
#include "StereoDoubler/StereoDoublerProc.cpp"
}
namespace kickfx_TripleSpread {
#include "TripleSpread/TripleSpread.h"
REG_AIRWIN(TripleSpread, Effect)
#include "TripleSpread/TripleSpread.cpp"
#include "TripleSpread/TripleSpreadProc.cpp"
}
namespace kickfx_ElectroHat {
#include "ElectroHat/ElectroHat.h"
REG_AIRWIN(ElectroHat, Effect)
#include "ElectroHat/ElectroHat.cpp"
#include "ElectroHat/ElectroHatProc.cpp"
}
namespace kickfx_Flutter {
#include "Flutter/Flutter.h"
REG_AIRWIN(Flutter, Effect)
#include "Flutter/Flutter.cpp"
#include "Flutter/FlutterProc.cpp"
}
#undef __audioeffect__

// The catalog references this function to keep these registrations linked.
void linkKickEffects6(){}

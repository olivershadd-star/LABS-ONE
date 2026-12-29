// SPDX-License-Identifier: AGPL-3.0-or-later
#include "AudIO.h"
#include "airwindows/audioeffectx.h"
#include <set>

#define __audioeffect__
namespace kickfx_DeBess {
#include "DeBess/DeBess.h"
REG_AIRWIN(DeBess, Effect)
#include "DeBess/DeBess.cpp"
#include "DeBess/DeBessProc.cpp"
}
namespace kickfx_DeEss {
#include "DeEss/DeEss.h"
REG_AIRWIN(DeEss, Effect)
#include "DeEss/DeEss.cpp"
#include "DeEss/DeEssProc.cpp"
}
namespace kickfx_Gatelope {
#include "Gatelope/Gatelope.h"
REG_AIRWIN(Gatelope, Effect)
#include "Gatelope/Gatelope.cpp"
#include "Gatelope/GatelopeProc.cpp"
}
namespace kickfx_HighImpact {
#include "HighImpact/HighImpact.h"
REG_AIRWIN(HighImpact, Effect)
#include "HighImpact/HighImpact.cpp"
#include "HighImpact/HighImpactProc.cpp"
}
namespace kickfx_Interstage {
#include "Interstage/Interstage.h"
REG_AIRWIN(Interstage, Effect)
#include "Interstage/Interstage.cpp"
#include "Interstage/InterstageProc.cpp"
}
namespace kickfx_Point {
#include "Point/Point.h"
REG_AIRWIN(Point, Effect)
#include "Point/Point.cpp"
#include "Point/PointProc.cpp"
}
namespace kickfx_PurestSquish {
#include "PurestSquish/PurestSquish.h"
REG_AIRWIN(PurestSquish, Effect)
#include "PurestSquish/PurestSquish.cpp"
#include "PurestSquish/PurestSquishProc.cpp"
}
namespace kickfx_Pyewacket {
#include "Pyewacket/Pyewacket.h"
REG_AIRWIN(Pyewacket, Effect)
#include "Pyewacket/Pyewacket.cpp"
#include "Pyewacket/PyewacketProc.cpp"
}
namespace kickfx_Swell {
#include "Swell/Swell.h"
REG_AIRWIN(Swell, Effect)
#include "Swell/Swell.cpp"
#include "Swell/SwellProc.cpp"
}
namespace kickfx_ChromeOxide {
#include "ChromeOxide/ChromeOxide.h"
REG_AIRWIN(ChromeOxide, Effect)
#include "ChromeOxide/ChromeOxide.cpp"
#include "ChromeOxide/ChromeOxideProc.cpp"
}
namespace kickfx_Density {
#include "Density/Density.h"
REG_AIRWIN(Density, Effect)
#include "Density/Density.cpp"
#include "Density/DensityProc.cpp"
}
namespace kickfx_Desk {
#include "Desk/Desk.h"
REG_AIRWIN(Desk, Effect)
#include "Desk/Desk.cpp"
#include "Desk/DeskProc.cpp"
}
namespace kickfx_FromTape {
#include "FromTape/FromTape.h"
REG_AIRWIN(FromTape, Effect)
#include "FromTape/FromTape.cpp"
#include "FromTape/FromTapeProc.cpp"
}
namespace kickfx_IronOxideClassic2 {
#include "IronOxideClassic2/IronOxideClassic2.h"
REG_AIRWIN(IronOxideClassic2, Effect)
#include "IronOxideClassic2/IronOxideClassic2.cpp"
#include "IronOxideClassic2/IronOxideClassic2Proc.cpp"
}
namespace kickfx_SingleEndedTriode {
#include "SingleEndedTriode/SingleEndedTriode.h"
REG_AIRWIN(SingleEndedTriode, Effect)
#include "SingleEndedTriode/SingleEndedTriode.cpp"
#include "SingleEndedTriode/SingleEndedTriodeProc.cpp"
}
namespace kickfx_Spiral {
#include "Spiral/Spiral.h"
REG_AIRWIN(Spiral, Effect)
#include "Spiral/Spiral.cpp"
#include "Spiral/SpiralProc.cpp"
}
namespace kickfx_Tape {
#include "Tape/Tape.h"
REG_AIRWIN(Tape, Effect)
#include "Tape/Tape.cpp"
#include "Tape/TapeProc.cpp"
}
namespace kickfx_TapeDust {
#include "TapeDust/TapeDust.h"
REG_AIRWIN(TapeDust, Effect)
#include "TapeDust/TapeDust.cpp"
#include "TapeDust/TapeDustProc.cpp"
}
namespace kickfx_TapeFat {
#include "TapeFat/TapeFat.h"
REG_AIRWIN(TapeFat, Effect)
#include "TapeFat/TapeFat.cpp"
#include "TapeFat/TapeFatProc.cpp"
}
namespace kickfx_ToTape5 {
#include "ToTape5/ToTape5.h"
REG_AIRWIN(ToTape5, Effect)
#include "ToTape5/ToTape5.cpp"
#include "ToTape5/ToTape5Proc.cpp"
}
namespace kickfx_Tube {
#include "Tube/Tube.h"
REG_AIRWIN(Tube, Effect)
#include "Tube/Tube.cpp"
#include "Tube/TubeProc.cpp"
}
namespace kickfx_TubeDesk {
#include "TubeDesk/TubeDesk.h"
REG_AIRWIN(TubeDesk, Effect)
#include "TubeDesk/TubeDesk.cpp"
#include "TubeDesk/TubeDeskProc.cpp"
}
namespace kickfx_Apicolypse {
#include "Apicolypse/Apicolypse.h"
REG_AIRWIN(Apicolypse, Effect)
#include "Apicolypse/Apicolypse.cpp"
#include "Apicolypse/ApicolypseProc.cpp"
}
namespace kickfx_Cider {
#include "Cider/Cider.h"
REG_AIRWIN(Cider, Effect)
#include "Cider/Cider.cpp"
#include "Cider/CiderProc.cpp"
}
namespace kickfx_Coils {
#include "Coils/Coils.h"
REG_AIRWIN(Coils, Effect)
#include "Coils/Coils.cpp"
#include "Coils/CoilsProc.cpp"
}
#undef __audioeffect__

// The catalog references this function to keep these registrations linked.
void linkKickEffects5(){}

#pragma once

#include <array>

namespace lab {
enum Ms1Page { Ms1Osc, Ms1Sources, Ms1Filters, Ms1Envelopes, Ms1Lfo, Ms1Routes, Ms1Effects, Ms1Output, Ms1PageCount };
inline constexpr int Ms1ControlsPerPage=16;
using Ms1Controls=std::array<std::array<double,Ms1ControlsPerPage>,Ms1PageCount>;

inline constexpr Ms1Controls DefaultMs1Controls{{
    {{.36,.5,.5,.5,1.,0.,0.,0., .63,.5,.5,.5,1.,0.,0.,0.}},
    {{.40,0.,0.,0.,1.,.8,0.,0., .27,.5,0.,0.,0.,0.,0.,.5}},
    {{0.,.75,.12,0.,.5,0.,0.,1., 0.,.85,.02,0.,.5,0.,0.,0.}},
    {{.02,.2,1.,.22, .06,.25,.3,.2, .06,.4,.5,.25, .02,.1,0.,.1}},
    {{0.,.24,0.,1., .25,.18,0.,1., .5,.32,0.,1., .75,.12,0.,1.}},
    {{0.,0.,.5,0., 0.,0.,.5,0., 0.,0.,.5,0., 0.,0.,.5,0.}},
    {{.25,.4,.25,.5,0., .28,.33,0.,0.,.10, .25,.40,0., .45,.4,0.}},
    {{.75,.5,.5,1.,.5,0.,0.,0., .2,0.,.5,1.,0.,.14,.20,0.}}
}};

inline constexpr std::array<double,8> LegacyMs1Defaults{.36,.63,.40,.5,.75,.12,.02,.22};
inline Ms1Controls migrateMs1Controls(const std::array<double,8>& legacy){
    auto controls=DefaultMs1Controls;
    controls[Ms1Osc][0]=legacy[0];
    controls[Ms1Osc][8]=legacy[1];
    controls[Ms1Osc][10]=legacy[3];
    controls[Ms1Sources][0]=legacy[2];
    controls[Ms1Filters][1]=legacy[4];
    controls[Ms1Filters][2]=legacy[5];
    controls[Ms1Envelopes][0]=legacy[6];
    controls[Ms1Envelopes][3]=legacy[7];
    return controls;
}
}

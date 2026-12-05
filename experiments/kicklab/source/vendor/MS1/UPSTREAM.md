MS1 by ANKS Labs
https://github.com/olivershadd-star/MS1/tree/c27fd720e3addc24c0d734a04255c38b9ecd6e75

Engine.h is unchanged. Character.h replaces a JUCE max call with std::max. BasicWaves.h contains the BASIC harmonic coefficients from PluginProcessor.cpp, with the JUCE constant replaced by the equivalent MS1 DSP constant.

FactoryBank.inc preserves the upstream factory preset entries. The standalone JUCE loader is replaced by the LABS ONE parameter adapter in src/tone_presets.cpp. Preset timbre can differ because LABS ONE uses the BASIC wavetable bank and a smaller modulation matrix.

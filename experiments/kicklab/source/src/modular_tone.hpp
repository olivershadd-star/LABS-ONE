#pragma once

#include "ms1_controls.hpp"
#include <array>
#include <cstdint>
#include <memory>

namespace lab {
struct ToneSlot {
    int type = 0;
    bool bypass = false;
    std::array<double, 8> values{};
};

enum class ToneInstrument { Modular, Ms1 };

struct TonePatch {
    // Internal sine, triangle, saw or square source.
    int waveform = 1;
    int order = 0;
    std::array<ToneSlot, 8> slots{};
    ToneInstrument instrument = ToneInstrument::Modular;
    Ms1Controls ms1=DefaultMs1Controls;
};

int toneSlotIdentity(const TonePatch&, int slot);
void moveToneSlot(TonePatch&, int from, int to);

class ModularTone {
public:
    explicit ModularTone(const TonePatch&);
    ~ModularTone();
    void setPatch(const TonePatch&);
    void play(int note, int velocity, uint64_t token, int steps, int ratchets, double interval);
    void release(uint64_t token);
    void advanceStep();
    void stop();
    bool active() const;
    bool render(float* left, float* right, double tempo, double ppq, bool playing);

private:
    struct Impl;
    std::unique_ptr<Impl> impl;
};
}

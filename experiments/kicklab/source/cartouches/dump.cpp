// SPDX-License-Identifier: AGPL-3.0-or-later
// Loads a cartridge, lists its parameters, pages and sounds, and plays it.
#include "cartridge_abi.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#else
#include <dlfcn.h>
#endif

int main(int argc, char** argv) {
    if (argc < 2)
        return 2;
    const std::string what = argc > 2 ? argv[2] : "";
#ifdef _WIN32
    auto library = LoadLibraryA(argv[1]);
    auto entry = library ? (LabsCartridgeEntry)GetProcAddress(library, "labs_cartridge") : nullptr;
    if (!entry) {
        std::printf("refused %lu\n", GetLastError());
        return 1;
    }
#else
    auto* library = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    auto entry = library ? (LabsCartridgeEntry)dlsym(library, "labs_cartridge") : nullptr;
    if (!entry) {
        std::printf("refused %s\n", dlerror());
        return 1;
    }
#endif
    const auto& cart = *entry();
    for (int product = 0; product < cart.products(); ++product) {
        const auto& info = *cart.product(product);
        const auto begin = std::chrono::steady_clock::now();
        void* self = cart.create(product, 48000, 256);
        const double opening =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begin).count();
        if (!self) {
            std::printf("%s: not created\n", info.id);
            return 1;
        }
        std::printf("%s | %s | %s: %d parameters, %d pages, %d sounds, %d bricks, %.0f ms\n", info.id, info.name,
                    info.text, cart.parameters(self), cart.pages(self), cart.sounds(self), cart.bricks(self), opening);
        if (what == "params")
            for (int index = 0; index < cart.parameters(self); ++index) {
                LabsParameter p;
                cart.parameter(self, index, &p);
                char text[64];
                cart.text(self, index, cart.get(self, index), text, sizeof text);
                std::printf("  %s = %s [%s]%s\n", p.id, p.name, text, p.steps ? " *" : "");
            }
        if (what == "pages")
            for (int index = 0; index < cart.pages(self); ++index) {
                LabsPage page;
                cart.page(self, index, &page);
                std::printf("  %d %s / %s:", page.sectionIndex, page.section, page.name);
                for (int knob = 0; knob < 8; ++knob) {
                    char text[64] = "";
                    if (page.parameters[knob] >= 0)
                        cart.text(self, page.parameters[knob], cart.get(self, page.parameters[knob]), text, sizeof text);
                    std::printf(" %s=%s,", page.labels[knob], text);
                }
                std::printf("\n");
            }
        const int sounds = what == "sounds" ? cart.sounds(self) : 0;
        for (int sound = -1; sound < sounds; ++sound) {
            LabsSound name{};
            if (sound >= 0) {
                cart.sound(self, sound, &name);
                cart.load(self, sound);
            }
            std::vector<float> audio(512);
            double cost = 0, energy = 0, quiet = 0;
            float peak = 0;
            LabsClock clock{124., 0., 1};
            const int blocks = 48000 * 3 / 256;
            for (int block = 0; block < blocks; ++block) {
                LabsNote notes[3] = {{0, 48, 100}, {0, 55, 100}, {0, 60, 100}};
                int count = block == 60 ? 3 : 0;
                if (block == blocks - 60) {
                    for (auto& note : notes)
                        note.velocity = 0;
                    count = 3;
                }
                for (int i = 0; i < 512; ++i)
                    audio[size_t(i)] = info.kind == LABS_EFFECT && block >= 60
                                           ? .4f * float(std::sin((block * 256 + i / 2) * .0288 * (1 + (i & 1) * .01)))
                                           : 0.f;
                clock.quarters += 256. / 48000. * 124. / 60.;
                const auto start = std::chrono::steady_clock::now();
                cart.process(self, audio.data(), 256, notes, count, &clock);
                if (block > 60)
                    cost += std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
                for (float sample : audio) {
                    (block < 60 ? quiet : energy) += double(sample) * sample;
                    peak = std::max(peak, std::fabs(sample));
                }
            }
            std::printf("  %-28s %-18s rms %6.1f dB, peak %.2f, before the note %.1f dB, %.1f %% of a core\n",
                        name.name, name.family, 10 * std::log10(energy / (blocks - 60) / 512 + 1e-12), peak,
                        10 * std::log10(quiet / 60 / 512 + 1e-12), cost / ((blocks - 61) * 256 / 48000.) * 100);
            std::fflush(stdout);
        }
        std::string state(size_t(cart.save(self, nullptr, 0)), 0);
        cart.save(self, state.data(), int(state.size()));
        const int back = cart.restore(self, state.data(), int(state.size()));
        std::printf("  state %d bytes, restored %d\n", int(state.size()), back);
        cart.destroy(self);
    }
    cart.finish();
    return 0;
}

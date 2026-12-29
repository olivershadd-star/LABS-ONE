// SPDX-License-Identifier: AGPL-3.0-or-later
// Filtres « caractère » de MORPHOR (ANKS Labs), copiés de Source/Character.h.
// https://github.com/olivershadd-star/MORPHOR
#pragma once
#include <algorithm>
#include <cmath>
#include <cstring>

namespace morphor
{
constexpr double pi = 3.14159265358979323846;
constexpr double twoPi = 2.0 * pi;

// tanh rationnel : précis à mieux que 2 % sur [-3, 3], borné au-delà. Bien moins cher que std::tanh.
inline float fastTanh (float x) noexcept
{
    if (x > 3.0f)  return 1.0f;
    if (x < -3.0f) return -1.0f;
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

//==============================================================================
// Filtres à caractère. Chaque canal a ses états. Tout tourne à 2x la fréquence d'échantillonnage (2 sous-pas),
// la sortie est la moyenne des deux : les harmoniques de la saturation se replient moins.
//   type 0 ECHELLE : 4 pôles, tanh à chaque étage (rondeur, réaction à la dynamique, résonance qui s'écrase)
//   type 1 DIODE   : 3 pôles, retour passe-haut (la résonance mange moins le grave : son « acide »)
//   type 2 SALE LP / 3 SALE BP / 4 SALE HP : SVF dont la bande passante sature (résonance rugueuse)
//   type 5 CASCADE : deux SVF saturants en série (pente raide et grain)
//   type 6 MS-20   : passe-haut léger devant un passe-bas 12 dB très résonant, bande passante saturée (agressif, bruyant)
//   type 7 SEM     : SVF doux, une commande glisse du passe-bas au coupe-bande puis au passe-haut
//   type 8 OTA     : 4 pôles doux, la saturation n'est que dans la boucle de résonance (peu de distorsion, grave conservé)
struct NlFilter
{
    enum Type { Ladder = 0, Diode = 1, SvfLp = 2, SvfBp = 3, SvfHp = 4, Cascade = 5, Ms20 = 6, Sem = 7, Ota = 8 };

    float s[2][4] {};
    float hp[2] {};
    float xPrev[2] {};
    int   type = 0;
    float g1 = 0.1f;      // coefficient d'un pôle (échelle, diode)
    float gT = 0.1f;      // tan(pi fc / fs2) pour les SVF
    float k = 0.0f;       // retour de l'échelle ou amortissement du SVF
    float drv = 1.6f;
    float hpA = 0.01f;
    float outGain = 1.0f;
    float hpG = 0.02f;        // MS-20 : coefficient du passe-haut d'entrée
    float wLp = 1.0f, wHp = 0.0f;      // SEM : poids du passe-bas et du passe-haut

    void reset() noexcept { std::memset (s, 0, sizeof (s)); std::memset (hp, 0, sizeof (hp)); std::memset (xPrev, 0, sizeof (xPrev)); }

    // fc en Hz, q de 0,5 à 10, drive de 0 à 1 ; extra de 0 à 1 : passe-haut du MS-20, forme du SEM
    void set (int t, double sr, float fc, float q, float drive, float extra = 0.5f) noexcept
    {
        type = t;
        const double fs2 = sr * 2.0;
        fc = std::min (fc, (float) (0.46 * sr));
        g1 = (float) (1.0 - std::exp (-twoPi * (double) fc / fs2));
        gT = (float) std::tan (pi * (double) fc / fs2);
        drv = 1.6f + 3.0f * drive;
        const float r = std::min (1.0f, std::max (0.0f, (q - 0.5f) / 9.5f));
        hpA = (float) (1.0 - std::exp (-twoPi * 140.0 / fs2));
        switch (t)
        {
            case Ladder:
                k = 4.0f * r * (1.0f - 0.55f * g1);        // marge de stabilité vers les fréquences hautes
                outGain = (1.0f + 0.4f * k) / drv;
                break;
            case Diode:
                k = 4.6f * r * (1.0f - 0.55f * g1);
                outGain = (1.0f + 0.3f * k) / drv * 1.6f;
                break;
            case Ms20:
            {
                k = 1.0f / std::max (0.6f, q * 1.6f);
                outGain = 0.8f;
                const float hpFc = 20.0f * std::pow (100.0f, std::min (1.0f, std::max (0.0f, extra)));
                hpG = (float) (1.0 - std::exp (-twoPi * (double) hpFc / fs2));
                break;
            }
            case Sem:
            {
                k = 1.0f / std::min (4.0f, std::max (0.5f, q));
                outGain = 1.0f;
                const float m = std::min (1.0f, std::max (0.0f, extra));
                wLp = m <= 0.5f ? 1.0f : 2.0f * (1.0f - m);
                wHp = m <= 0.5f ? 2.0f * m : 1.0f;
                break;
            }
            case Ota:
                k = 3.8f * r * (1.0f - 0.55f * g1);
                outGain = (1.0f + 0.5f * k) / (0.7f * drv);
                break;
            default:
                k = 1.0f / std::max (0.5f, q);
                outGain = 1.0f;
                break;
        }
    }

    inline float ladderStep (int ch, float x, bool diode) noexcept
    {
        float* st = s[ch];
        const float fbSrc = diode ? (st[3] - hp[ch]) : st[3];
        if (diode) hp[ch] += hpA * (st[3] - hp[ch]);
        const float u = fastTanh (drv * x - k * fbSrc);
        st[0] += g1 * (u - fastTanh (st[0]));
        st[1] += g1 * (fastTanh (st[0]) - fastTanh (st[1]));
        st[2] += g1 * (fastTanh (st[1]) - fastTanh (st[2]));
        st[3] += g1 * (fastTanh (st[2]) - fastTanh (st[3]));
        return diode ? st[2] : st[3];
    }

    // SVF de Simper ; la bande passante est écrêtée avant d'être réinjectée
    inline void svfStep (float* ic, float x, float kk, float satD, float gg, float& lp, float& bp, float& hpOut) noexcept
    {
        const float a1 = 1.0f / (1.0f + gg * (gg + kk));
        const float a2 = gg * a1;
        const float a3 = gg * a2;
        const float v3 = x - ic[1];
        float v1 = a1 * ic[0] + a2 * v3;
        const float v2 = ic[1] + a2 * ic[0] + a3 * v3;
        v1 = fastTanh (v1 * satD) / satD;
        ic[0] = 2.0f * v1 - ic[0];
        ic[1] = 2.0f * v2 - ic[1];
        ic[0] = std::max (-8.0f, std::min (8.0f, ic[0]));
        ic[1] = std::max (-8.0f, std::min (8.0f, ic[1]));
        lp = v2; bp = v1; hpOut = x - kk * v1 - v2;
    }

    inline float sub (int ch, float x) noexcept
    {
        switch (type)
        {
            case Ladder: return ladderStep (ch, x, false) * outGain;
            case Diode:  return ladderStep (ch, x, true) * outGain;
            case SvfLp: case SvfBp: case SvfHp:
            {
                float lp, bp, h;
                svfStep (s[ch], x, k, drv * 1.2f, gT, lp, bp, h);
                return type == SvfLp ? lp : (type == SvfBp ? bp * 2.0f : h);
            }
            case Ms20:
            {
                hp[ch] += hpG * (x - hp[ch]);                            // passe-haut d'entrée (un pôle)
                const float g = 0.8f + 0.5f * drv;
                const float u = fastTanh ((x - hp[ch]) * g) / g;        // l'entrée est déjà écrêtée, comme sur la machine
                float lp, bp, h;
                svfStep (s[ch], u, k, drv * 1.5f, gT, lp, bp, h);
                return lp * outGain;
            }
            case Sem:
            {
                float lp, bp, h;
                svfStep (s[ch], x, k, 1.0f, gT, lp, bp, h);
                return wLp * lp + wHp * h;
            }
            case Ota:
            {
                float* st = s[ch];
                const float u = fastTanh (0.7f * drv * x - k * st[3]);   // saturation seulement ici, les étages restent linéaires
                st[0] += g1 * (u - st[0]);
                st[1] += g1 * (st[0] - st[1]);
                st[2] += g1 * (st[1] - st[2]);
                st[3] += g1 * (st[2] - st[3]);
                return st[3] * outGain;
            }
            default:     // CASCADE
            {
                float lp, bp, h;
                svfStep (s[ch], x, k, drv * 0.9f, gT, lp, bp, h);
                float lp2, bp2, h2;
                svfStep (s[ch] + 2, lp, 0.9f, drv * 1.6f, gT * 1.6f, lp2, bp2, h2);
                return lp2;
            }
        }
    }

    inline float process (int ch, float x) noexcept
    {
        const float xm = 0.5f * (x + xPrev[ch]);
        xPrev[ch] = x;
        const float y1 = sub (ch, xm);
        const float y2 = sub (ch, x);
        return 0.5f * (y1 + y2);
    }
};
} // namespace morphor

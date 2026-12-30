// SPDX-License-Identifier: AGPL-3.0-or-later
// The bricks of MODULAR and of BBD Lab, by their number.
#pragma once
#include "machine.hpp"
#include <string>
#include <unordered_map>

namespace cart {
struct BrickName {
    int type;
    const char *id, *name, *family;
    int picture;
};
inline constexpr BrickName brickNames[] = {
    {1, "corps", "Double corps", "Résonance", LABS_PICTURE_SPACE},
    {2, "filtre", "Filtre / EQ", "Filtre", LABS_PICTURE_FILTER},
    {3, "saturation", "Disto / Saturation", "Disto", LABS_PICTURE_DRIVE},
    {4, "granulaire", "Granulaire", "Grain", LABS_PICTURE_GRAIN},
    {5, "delai", "Délai", "Délai", LABS_PICTURE_DELAY},
    {6, "chorus", "Chorus", "Rythme", LABS_PICTURE_LFO},
    {7, "decalage", "Décalage de fréquence", "Glitch", LABS_PICTURE_LFO},
    {8, "gel", "Gel spectral", "Grain", LABS_PICTURE_GRAIN},
    {9, "semimod", "Semi-modulaire", "Filtre", LABS_PICTURE_FILTER},
    {10, "anneau", "Ring mod", "Glitch", LABS_PICTURE_LFO},
    {11, "crusher", "Bitcrusher", "Lo-Fi", LABS_PICTURE_DRIVE},
    {12, "phaser", "Phaser", "Rythme", LABS_PICTURE_LFO},
    {13, "peigne", "Peigne", "Résonance", LABS_PICTURE_SPACE},
    {14, "fm", "FM", "Glitch", LABS_PICTURE_WAVE},
    {15, "table", "Table d'onde", "Glitch", LABS_PICTURE_WAVE},
    {16, "surge.onde", "Surge Waveshaper", "Disto", LABS_PICTURE_DRIVE},
    {17, "surge.monstre", "Surge Treemonster", "Glitch", LABS_PICTURE_WAVE},
    {18, "surge.rotatif", "Surge Rotary", "Rythme", LABS_PICTURE_LFO},
    {19, "surge.peignes", "Surge Combulator", "Résonance", LABS_PICTURE_SPACE},
    {20, "lpg", "Porte passe-bas", "Filtre", LABS_PICTURE_ENVELOPE},
    {21, "slew", "Texture slew", "Lo-Fi", LABS_PICTURE_DRIVE},
    {22, "memoire", "Saturation à mémoire", "Disto", LABS_PICTURE_DRIVE},
    {23, "suiveur", "Suiveur", "Outil", LABS_PICTURE_ENVELOPE},
    {24, "fxrack", "FX Rack", "Outil", LABS_PICTURE_DRIVE},
    {25, "derive", "Dérive", "Outil", LABS_PICTURE_LFO},
    {26, "bande", "Bande", "Saturation", LABS_PICTURE_DRIVE},
    {27, "kick", "Kick", "Percussion", LABS_PICTURE_ENVELOPE},
#ifdef LABS_BBD
    {30, "bbd.core", "BBD Core", "Délai", LABS_PICTURE_GRAIN},
    {31, "bbd.filtre", "BBD Filter Lab", "Filtre", LABS_PICTURE_FILTER},
    {32, "bbd.excitateur", "BBD Exciter", "Percussion", LABS_PICTURE_WAVE},
    {33, "bbd.ligne", "BBD Engine", "Résonance", LABS_PICTURE_GRAIN},
    {34, "bbd.sortie", "BBD Out", "Espace", LABS_PICTURE_SPACE},
#endif
};
inline const BrickName* brickName(int type) {
    for (const auto& brick : brickNames)
        if (brick.type == type)
            return &brick;
    return nullptr;
}
// Short words under the knobs, for the fields of MODULAR and of BBD Lab.
inline juce::String brickLabel(const juce::String& field, const juce::String& name) {
    static const std::unordered_map<std::string, const char*> labels = {
        {"mix", "MÉLANGE"},
        {"level", "SORTIE"},
        {"balance", "BALANCE A/B"},
        {"link", "LIER 1 ET 2"},
        {"b1_decay", "RÉSON. 1"},
        {"b1_brightness", "BRILL. 1"},
        {"b1_position", "POSITION 1"},
        {"b1_detune", "ACCORD 1"},
        {"b1_level", "NIVEAU 1"},
        {"b1_on", "CORPS 1"},
        {"b1_odd", "IMPAIR 1"},
        {"b2_decay", "RÉSON. 2"},
        {"b2_brightness", "BRILL. 2"},
        {"b2_position", "POSITION 2"},
        {"b2_detune", "ACCORD 2"},
        {"b2_level", "NIVEAU 2"},
        {"b2_on", "CORPS 2"},
        {"b2_odd", "IMPAIR 2"},
        {"filter_mode", "MODE"},
        {"cutoff", "FRÉQUENCE"},
        {"q", "RÉSONANCE"},
        {"lfo_rate", "LFO VITESSE"},
        {"lfo_depth", "LFO OCTAVES"},
        {"lfo_shape", "LFO FORME"},
        {"lfo_sync", "LFO SYNCHRO"},
        {"lfo_beats", "LFO DURÉE"},
        {"eq1_freq", "FRÉQ. 1"},
        {"eq1_gain", "GAIN 1"},
        {"eq1_q", "Q 1"},
        {"eq2_freq", "FRÉQ. 2"},
        {"eq2_gain", "GAIN 2"},
        {"eq2_q", "Q 2"},
        {"eq3_freq", "FRÉQ. 3"},
        {"eq3_gain", "GAIN 3"},
        {"eq3_q", "Q 3"},
        {"eq4_freq", "FRÉQ. 4"},
        {"eq4_gain", "GAIN 4"},
        {"eq4_q", "Q 4"},
        {"drive", "DRIVE"},
        {"tone", "COULEUR"},
        {"grain_size", "GRAIN"},
        {"density", "DENSITÉ"},
        {"position", "RECUL"},
        {"scatter", "DISPERSION"},
        {"pitch", "HAUTEUR"},
        {"time", "TEMPS"},
        {"feedback", "RETOUR"},
        {"rate", "VITESSE"},
        {"depth", "PROFONDEUR"},
        {"disto_mode", "TYPE"},
        {"shift_hz", "DÉCALAGE"},
        {"freeze_hold", "TENIR"},
        {"sm_cutoff", "FRÉQUENCE"},
        {"sm_resonance", "RÉSONANCE"},
        {"sm_drive", "DRIVE"},
        {"sm_highpass", "PASSE-HAUT"},
        {"sm_attack", "ATTAQUE"},
        {"sm_decay", "DÉCLIN"},
        {"sm_sustain", "MAINTIEN"},
        {"sm_release", "RELÂCHE"},
        {"sm_drone", "DRONE"},
        {"sm_lfo_rate", "LFO VITESSE"},
        {"sm_lfo_shape", "LFO TRIANGLE"},
        {"sm_patch1_source", "SOURCE 1"},
        {"sm_patch1_dest", "CIBLE 1"},
        {"sm_patch1_amount", "DOSE 1"},
        {"sm_patch2_source", "SOURCE 2"},
        {"sm_patch2_dest", "CIBLE 2"},
        {"sm_patch2_amount", "DOSE 2"},
        {"fx_frequency", "FRÉQUENCE"},
        {"fx_feedback", "RETOUR"},
        {"fx_bits", "BITS"},
        {"fx_hold", "RÉDUCTION"},
        {"fine_hz", "ACCORD FIN"},
        {"color", "COULEUR"},
        {"motion_rate", "MOUVEMENT"},
        {"motion_depth", "PROFONDEUR"},
        {"ring_shape", "PORTEUSE"},
        {"ring_offset", "RING > AM"},
        {"crush_jitter", "INSTABLE"},
        {"crush_dither", "DITHER"},
        {"crush_drive", "ENTRÉE"},
        {"filter_morph", "MORPH"},
        {"filter_follow", "SUIVI"},
        {"eq_shift", "DÉPLACER"},
        {"eq_width", "LARGEUR EQ"},
        {"disto_bias", "BIAIS"},
        {"disto_asym", "ASYMÉTRIE"},
        {"input_hp", "COUPE-BAS"},
        {"grain_softness", "DOUCEUR"},
        {"delay_spread", "ÉCART G/D"},
        {"delay_sat", "SATURATION"},
        {"chorus_delay", "RETARD"},
        {"chorus_width", "LARGEUR"},
        {"chorus_balance", "RÉPARTIR"},
        {"chorus_feedback", "RETOUR 2"},
        {"phaser_spread", "ÉTALEMENT"},
        {"phaser_stereo", "STÉRÉO"},
        {"freeze_attack", "FONDU ENTRÉE"},
        {"freeze_release", "FONDU SORTIE"},
        {"freeze_hp", "COUPE-BAS"},
        {"shift_feedback", "RETOUR"},
        {"gen_tune", "ACCORD"},
        {"gen_ratio", "RAPPORT"},
        {"gen_index", "INTENSITÉ"},
        {"gen_feedback", "RETOUR FM"},
        {"gen_decay", "DÉCLIN"},
        {"gen_sustain", "MAINTIEN"},
        {"wt_position", "POSITION"},
        {"wt_rate", "MOUVEMENT"},
        {"wt_depth", "PROFONDEUR"},
        {"wt_color", "COULEUR"},
        {"sg_threshold", "SEUIL"},
        {"sg_speed", "VITESSE SUIVI"},
        {"sg_pitch", "TRANSPOSE"},
        {"sg_ring", "SINUS / RING"},
        {"sg_low", "COUPE-BAS"},
        {"sg_high", "COUPE-HAUT"},
        {"sg_drive", "DRIVE"},
        {"sg_shape", "FORME"},
        {"sg_bias", "BIAIS"},
        {"sg_asym", "ASYMÉTRIE"},
        {"sg_rate", "ROTATION"},
        {"sg_rotor", "ROTOR"},
        {"sg_doppler", "DOPPLER"},
        {"sg_tremolo", "TRÉMOLO"},
        {"sg_width", "LARGEUR"},
        {"sg_frequency", "ACCORD"},
        {"sg_offset2", "PEIGNE 2"},
        {"sg_offset3", "PEIGNE 3"},
        {"sg_feedback", "RÉSONANCE"},
        {"sg_noise", "BRUIT"},
        {"sg_spread", "ÉCART G/D"},
        {"grain_mode", "MODE"},
        {"grain_width", "LARGEUR"},
        {"grain_scan", "PARCOURS"},
        {"grain_reverse", "ENVERS"},
        {"grain_freeze", "GELER"},
        {"grain_window", "FENÊTRE"},
        {"fm_input_gain", "ENTRÉE FM"},
        {"fm_input_tone", "FILTRE ENTRÉE"},
        {"lg_attack", "ATTAQUE"},
        {"lg_decay", "DÉCROISS."},
        {"lg_tone", "OUVERTURE"},
        {"lg_couple", "COUPLAGE"},
        {"lg_drive", "DRIVE"},
        {"lg_bleed", "FUITE AIGUS"},
        {"lg_bias", "OUV. MINI"},
        {"lg_response", "COURBE"},
        {"lg_mode", "FRAPPE / TENU"},
        {"lg_resonance", "RÉSONANCE"},
        {"sl_rise", "MONTÉE"},
        {"sl_fall", "DESCENTE"},
        {"sl_focus", "SÉPARATION"},
        {"sl_asym", "ASYMÉTRIE"},
        {"sl_follow", "SUIVI"},
        {"sl_color", "COULEUR"},
        {"sl_bass", "GRAVES"},
        {"sl_drive", "ENTRÉE"},
        {"sl_hpf", "COUPE-BAS"},
        {"sl_stereo", "STÉRÉO"},
        {"ps_drive", "DRIVE"},
        {"ps_sag", "AFFAISS."},
        {"ps_attack", "DÉCHARGE"},
        {"ps_recover", "REPRISE"},
        {"ps_color", "COULEUR"},
        {"ps_bias", "BIAIS"},
        {"ps_sensitivity", "SENSIBILITÉ"},
        {"ps_stereo", "LIEN STÉRÉO"},
        {"ps_curve", "COURBE"},
        {"ps_floor", "RÉSERVE"},
        {"ps_hpf", "COUPE-BAS"},
        {"ef_sensitivity", "SENSIBILITÉ"},
        {"ef_attack", "ATTAQUE"},
        {"ef_release", "RELÂCHE"},
        {"ef_curve", "COURBE"},
        {"ef_amount", "DOSE 1"},
        {"ef_smooth", "LISSAGE"},
        {"ef_offset", "DÉCALAGE"},
        {"ef_target", "CIBLE 1"},
        {"ef_target2", "CIBLE 2"},
        {"ef_amount2", "DOSE 2"},
        {"ef_target3", "CIBLE 3"},
        {"ef_amount3", "DOSE 3"},
        {"ef_target4", "CIBLE 4"},
        {"ef_amount4", "DOSE 4"},
        {"dr_amount", "QUANTITÉ"},
        {"dr_speed", "VITESSE"},
        {"dr_character", "CARACTÈRE"},
        {"dr_pitch", "HAUTEUR"},
        {"dr_modules", "MODULES"},
        {"dr_start", "DÉPART"},
        {"dr_spread", "ÉCART VOIX"},
        {"tp_push", "POUSSER"},
        {"tp_warmth", "CHALEUR"},
        {"tp_speed", "VITESSE"},
        {"tp_wow", "PLEURAGE"},
        {"tp_flutter", "SCINTILL."},
        {"tp_hiss", "SOUFFLE"},
        {"tp_bass", "GRAVE INTACT"},
        {"tp_worn", "ABÎMÉE"},
        {"kk_tune", "ACCORD"},
        {"kk_sweep", "BALAYAGE"},
        {"kk_time", "CHUTE"},
        {"kk_curve", "COURBE"},
        {"kk_decay", "LONGUEUR"},
        {"kk_click", "CLIC"},
    };
    const auto found = labels.find(field.toStdString());
    if (found != labels.end())
        return fr(found->second);
    auto text = name.contains(" : ") ? name.fromFirstOccurrenceOf(" : ", false, false) : name;
    for (const char* unit : {" cents", " dB", " Hz", " kHz", " ms", " s", " demi-tons"})
        if (text.endsWith(unit) && text.length() > int(juce::String(unit).length()) + 3)
            text = text.dropLastCharacters(juce::String(unit).length());
    return capitals(text);
}
// Lists that the plugins show as numbers.
inline juce::String brickWords(const juce::String& field, int choice) {
    const auto pick = [&](std::initializer_list<const char*> names) {
        return list(names)[juce::jlimit(0, int(names.size()) - 1, choice)];
    };
    if (field == "filter_mode")
        return pick({"Passe-bas", "Passe-haut", "Bande", "Rejet", "EQ 4 bandes"});
    if (field == "grain_mode")
        return pick({"Classique", "Direct", "Nuage", "Synchro"});
    if (field == "disto_mode")
        return pick({"Doux", "Dur", "Repli"});
    if (field == "lfo_shape")
        return pick({"Sinus", "Triangle"});
    if (field == "sm_patch1_source" || field == "sm_patch2_source")
        return pick({"Rien", "LFO", "Enveloppe", "Suivi"});
    if (field == "sm_patch1_dest" || field == "sm_patch2_dest")
        return pick({"Filtre", "Volume"});
    for (const char* name : {"link", "b1_on", "b1_odd", "b2_on", "b2_odd", "lfo_sync", "freeze_hold", "sm_highpass", "sm_drone",
                             "sm_lfo_shape", "grain_reverse", "grain_freeze", "ps_stereo"})
        if (field == name)
            return choice ? "Oui" : "Non";
    return {};
}
} // namespace cart

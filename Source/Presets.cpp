#include "PluginProcessor.h"

// 30 presets originales de Vaso Loco. Todo parámetro no listado vuelve a su valor por defecto.
// Opciones: mode 0=B7K 1=Vintage | attack/grunt 0=Low 1=Mid 2=High
//           lomidf 0=500Hz 1=1kHz 2=250Hz | himidf 0=1.5kHz 1=3kHz 2=750Hz | cab_model 0=2x10 1=8x10
const std::vector<VL::PresetDef>& VL::getPresets()
{
    static const std::vector<PresetDef> presets = {
        { "01 Init", {} },

        // ---------------- B7K ----------------
        { "02 B7K Modern Grind", { {"mode",0}, {"drive",6.5f}, {"blend",8}, {"bass",6}, {"lomid",4}, {"lomidf",0},
                                   {"himid",6.5f}, {"himidf",1}, {"treble",6}, {"attack",2}, {"grunt",1} } },
        { "03 B7K Tight Metal", { {"drive",8}, {"blend",9}, {"bass",5}, {"lomid",3.5f}, {"lomidf",0}, {"himid",7},
                                  {"himidf",0}, {"treble",6.5f}, {"attack",2}, {"grunt",0}, {"comp_on",1},
                                  {"comp_sus",6}, {"eq_hpf",35}, {"gate",-60} } },
        { "04 B7K Djent Clank", { {"drive",9}, {"blend",10}, {"bass",4.5f}, {"lomid",3}, {"lomidf",2}, {"himid",8},
                                  {"himidf",1}, {"treble",7}, {"attack",2}, {"grunt",0}, {"gate",-55} } },
        { "05 B7K Clean Edge", { {"drive",2.5f}, {"blend",5}, {"bass",6}, {"treble",6}, {"himid",6}, {"grunt",2},
                                 {"comp_on",1}, {"comp_sus",5} } },
        { "06 B7K Slap Attack", { {"drive",3}, {"blend",5}, {"bass",7}, {"lomid",2.5f}, {"lomidf",0}, {"himid",4},
                                  {"treble",7.5f}, {"attack",2}, {"comp_on",1}, {"comp_sus",7} } },
        { "07 B7K Post-Hardcore", { {"drive",7}, {"blend",8.5f}, {"lomid",6}, {"himid",5}, {"treble",6}, {"grunt",2},
                                    {"attack",1} } },
        { "08 B7K Stoner Fuzz", { {"drive",5.5f}, {"blend",7}, {"bass",6.5f}, {"grunt",2}, {"cab_model",1}, {"cab_sub",4},
                                  {"fuzz_on",1}, {"fuzz_sus",7}, {"fuzz_tone",4}, {"fuzz_lvl",5}, {"fuzz_blend",8} } },
        { "09 B7K Wall of Sub", { {"drive",6}, {"blend",7}, {"bass",6.5f}, {"grunt",2}, {"cab_model",1}, {"cab_reflex",1},
                                  {"cab_sub",5}, {"oct_on",1}, {"oct_1",6}, {"oct_2",3}, {"oct_dry",7} } },
        { "10 B7K Funk Wah", { {"drive",3.5f}, {"blend",5}, {"wah_on",1}, {"wah_sens",6}, {"wah_atk",3}, {"wah_rel",4},
                               {"wah_mix",8}, {"comp_on",1}, {"comp_sus",6} } },
        { "11 B7K Scooped Rock", { {"drive",6}, {"blend",7.5f}, {"bass",6.5f}, {"lomid",3.5f}, {"lomidf",0}, {"himid",4},
                                   {"himidf",1}, {"treble",7}, {"grunt",1}, {"attack",1} } },
        { "12 B7K Chorus Lead", { {"drive",5}, {"blend",6}, {"himid",6}, {"ch_on",1}, {"ch_rate",2.5f}, {"ch_depth",5},
                                  {"ch_mix",5}, {"dl_on",1}, {"dl_time",380}, {"dl_fb",3}, {"dl_mix",2} } },
        { "13 B7K Industrial", { {"drive",8.5f}, {"blend",10}, {"lomid",6}, {"lomidf",2}, {"himid",7}, {"himidf",0},
                                 {"treble",6.5f}, {"eq_lpf",9000}, {"fuzz_on",1}, {"fuzz_sus",5}, {"fuzz_blend",6} } },
        { "14 B7K Direct DI", { {"drive",6}, {"blend",8}, {"bass",5}, {"treble",5.5f}, {"cab_on",0}, {"eq_hpf",30},
                                {"eq_lpf",12000} } },

        // ---------------- Vintage ----------------
        { "15 Vintage Warm Rock", { {"mode",1}, {"drive",4.5f}, {"blend",7}, {"bass",6}, {"lomid",6}, {"lomidf",2},
                                    {"himid",4.5f}, {"himidf",2}, {"treble",4.5f}, {"grunt",2}, {"attack",0} } },
        { "16 Vintage Motown DI", { {"mode",1}, {"drive",2}, {"blend",4}, {"bass",6.5f}, {"lomid",5}, {"lomidf",0},
                                    {"treble",3.5f}, {"attack",0}, {"comp_on",1}, {"comp_sus",6}, {"cab_on",0},
                                    {"eq_lpf",6000} } },
        { "17 Vintage Tube Crunch", { {"mode",1}, {"drive",6.5f}, {"blend",8}, {"bass",5.5f}, {"lomid",6}, {"himid",5},
                                      {"treble",5}, {"grunt",1}, {"attack",1} } },
        { "18 Vintage Big Fuzz", { {"mode",1}, {"drive",3.5f}, {"blend",6}, {"bass",6}, {"cab_model",1}, {"fuzz_on",1},
                                   {"fuzz_sus",8}, {"fuzz_tone",3}, {"fuzz_lvl",5}, {"fuzz_blend",9} } },
        { "19 Vintage Dub Delay", { {"mode",1}, {"drive",2.5f}, {"blend",4}, {"bass",7.5f}, {"treble",3}, {"grunt",2},
                                    {"attack",0}, {"dl_on",1}, {"dl_time",420}, {"dl_fb",5}, {"dl_mix",4}, {"dl_pp",1},
                                    {"dl_tone",4}, {"comp_on",1} } },
        { "20 Vintage Round Wound", { {"mode",1}, {"drive",3}, {"blend",5}, {"lomid",5}, {"himid",6}, {"treble",5.5f},
                                      {"attack",1} } },
        { "21 Vintage Octave Synth", { {"mode",1}, {"drive",4}, {"blend",7}, {"oct_on",1}, {"oct_1",7}, {"oct_2",0},
                                       {"oct_dry",4}, {"ch_on",1}, {"ch_mix",4} } },
        { "22 Vintage Ambient Pad", { {"mode",1}, {"drive",2}, {"blend",4}, {"ch_on",1}, {"ch_depth",6}, {"ch_mix",6},
                                      {"dl_on",1}, {"dl_time",600}, {"dl_fb",6}, {"dl_mix",5}, {"dl_pp",1}, {"eq_hpf",60} } },
        { "23 Vintage Reggae", { {"mode",1}, {"drive",1.5f}, {"blend",3}, {"bass",7}, {"lomid",5}, {"himid",3.5f},
                                 {"treble",2.5f}, {"cab_model",1}, {"cab_mic",7} } },
        { "24 Vintage Blues Growl", { {"mode",1}, {"drive",5.5f}, {"blend",7}, {"lomid",6.5f}, {"lomidf",1}, {"himid",5},
                                      {"himidf",2}, {"treble",4}, {"grunt",1} } },

        // ---------------- Creativos ----------------
        { "25 Dual Fuzz Octaver", { {"drive",5}, {"blend",7}, {"oct_on",1}, {"oct_1",6}, {"oct_2",4}, {"oct_dry",6},
                                    {"fuzz_on",1}, {"fuzz_sus",6}, {"fuzz_tone",5}, {"fuzz_blend",7}, {"cab_model",1} } },
        { "26 Envelope Wah Rock", { {"drive",4}, {"blend",6}, {"wah_on",1}, {"wah_sens",8}, {"wah_atk",2}, {"wah_rel",6},
                                    {"wah_mix",9} } },
        { "27 Parallel Compression", { {"drive",4}, {"blend",6}, {"comp_on",1}, {"comp_sus",8}, {"comp_lvl",6},
                                       {"comp_blend",6} } },
        { "28 Fusion Chorus", { {"mode",1}, {"drive",2}, {"blend",4}, {"himid",6}, {"treble",6}, {"ch_on",1}, {"ch_rate",3.5f},
                                {"ch_depth",5.5f}, {"ch_mix",6} } },
        { "29 Heavy 8x10 Reflex", { {"drive",7}, {"blend",8}, {"grunt",2}, {"cab_model",1}, {"cab_reflex",1}, {"cab_sub",6},
                                    {"cab_tweeter",3}, {"bass",6} } },
        { "30 Tweeter Bite", { {"drive",5}, {"blend",7}, {"attack",2}, {"himid",6}, {"cab_tweeter",7}, {"treble",6} } }
    };
    return presets;
}

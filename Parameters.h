#pragma once
#include <JuceHeader.h>

namespace PID
{
    inline const juce::String inGain      { "in_gain" },     outGain     { "out_gain" };
    inline const juce::String tuneOn      { "tune_on" },     tuneKey     { "tune_key" },    tuneScale  { "tune_scale" },
                              tuneSpeed   { "tune_speed" },  tuneAmount  { "tune_amount" };
    inline const juce::String gateOn      { "gate_on" },     gateThresh  { "gate_thresh" }, gateRelease { "gate_release" };
    inline const juce::String eqOn        { "eq_on" },       eqHpf       { "eq_hpf" },      eqLow      { "eq_low" },
                              eqMid       { "eq_mid" },      eqMidF      { "eq_midf" },     eqHigh     { "eq_high" };
    inline const juce::String compOn      { "comp_on" },     compThresh  { "comp_thresh" }, compRatio  { "comp_ratio" },
                              compAttack  { "comp_attack" }, compRelease { "comp_release" }, compMakeup { "comp_makeup" };
    inline const juce::String deessOn     { "deess_on" },    deessFreq   { "deess_freq" },  deessAmount { "deess_amount" };
    inline const juce::String driveOn     { "drive_on" },    driveAmount { "drive_amount" }, driveMix  { "drive_mix" };
    inline const juce::String doubleOn    { "double_on" },   doubleAmount { "double_amount" }, doubleTime { "double_time" };
    inline const juce::String chorusOn    { "chorus_on" },   chorusRate  { "chorus_rate" }, chorusDepth { "chorus_depth" },
                              chorusMix   { "chorus_mix" };
    inline const juce::String delayOn     { "delay_on" },    delayDiv    { "delay_div" },   delayFb    { "delay_fb" },
                              delayMix    { "delay_mix" };
    inline const juce::String verbOn      { "verb_on" },     verbSize    { "verb_size" },   verbDamp   { "verb_damp" },
                              verbMix     { "verb_mix" };
    inline const juce::String stutterOn   { "stutter_on" },  stutterRate { "stutter_rate" }, stutterRepeats { "stutter_repeats" },
                              stutterGate { "stutter_gate" }, stutterMix { "stutter_mix" };
    inline const juce::String riserOn     { "riser_on" },    riserTrig   { "riser_trig" },  riserType  { "riser_type" },
                              riserLen    { "riser_len" },   riserLevel  { "riser_level" }, riserTone  { "riser_tone" };
    inline const juce::String limitOn     { "limit_on" },    limitCeil   { "limit_ceil" };
}

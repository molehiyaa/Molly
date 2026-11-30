# Molly - vocal chain (VST3 / AU / Standalone, macOS Universal)

Tabs: Tune, Gate, EQ, Comp, De-ess, Drive, Double, Chorus, Stutter, Delay, Verb, Riser, Master.
Signal order: Tune > Gate > EQ > Comp > De-ess > Drive > Double > Chorus > Stutter > Delay > Verb > Riser > Output > Limiter.

* Stutter: beat-repeat slice (1/4 - 1/32), repeats, gate, mix. Switch it on to start the stutter from that moment.
* Riser: hold the HOLD TO RISE button (or automate "Riser Trigger") to build a noise / siren sweep. Length follows host tempo.
* 22 factory presets + Save/Load (.mollypreset, native macOS file dialogs).
* Fixed reported latency (~15 ms) so toggling Tune never shifts timing.

Install: copy Molly.vst3 to ~/Library/Audio/Plug-Ins/VST3 (AU: ~/Library/Audio/Plug-Ins/Components), rescan in FL Studio.
Downloaded files need: xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Molly.vst3

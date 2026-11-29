# Molly - vocal chain (VST3 / AU / Standalone, macOS Universal)

Modules, in signal order: Tune -> Gate -> EQ -> Comp -> De-ess -> Drive -> Double -> Chorus -> Delay -> Verb -> (Output) -> Limit.
Each module has its own on/off LED. Presets: factory list + Save/Load (.mollypreset, native macOS file dialogs).

Install: copy Molly.vst3 to ~/Library/Audio/Plug-Ins/VST3 (AU: ~/Library/Audio/Plug-Ins/Components), then rescan in FL Studio.
Downloaded files need: xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Molly.vst3

Reported latency is fixed (~15 ms) so toggling Tune never shifts timing.

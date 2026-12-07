# Noxenz Build – macro buildup per FL Studio (VST3)

Un solo controllo **Build** (0–1) muove insieme: filtro passa-alto che sale, echo ping-pong sincronizzato al BPM,
reverb che si apre, noise riser, larghezza stereo e (opzionale) gate/chop. Limiter di sicurezza a -0.1 dB.

## Come ottenere il .vst3 (Windows)
1. Crea un repo GitHub e carica questa cartella.
2. Tab **Actions** -> workflow "build" -> scarica l'artifact `NoxenzBuild-windows-latest`.
3. Copia la cartella `Noxenz Build.vst3` in `C:\Program Files\Common Files\VST3`.
(In alternativa in locale: `cmake -B build && cmake --build build --config Release`, serve Visual Studio + CMake.)

## Uso in FL Studio
1. Options > Manage plugins > Find installed plugins (scan).
2. Metti Noxenz Build su un mixer insert / bus.
3. Click destro sulla manopola **Build** > *Create automation clip*, disegna la rampa 0 -> 1 sulle battute del build.
4. Al drop porta Build a 0: effetto, riverbero ed echo si tagliano di netto.

## Parametri
Filter / Echo / Space / Rate / Noise / Width = quanto ogni stadio segue Build. Resonance e Gate = extra "weird".
Echo Time: 1/4, 1/8 puntato, 1/8, 1/16.

## Idee per estenderlo
Preset factory, pitch riser, phaser, GUI custom, tail di reverb opzionale al drop.

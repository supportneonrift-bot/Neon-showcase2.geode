# Neon Showcase
Mod de Geode para Geometry Dash: showcase con `.gdr2`.

## Features
- Icono dentro de la pantalla de pausa de GD
- Speed Hack x0.01 a x16
- Record / Play Showcase / Disable
- Import .gdr2 / Export .gdr2
- Replay Selector
- Extras: Hide UI, Click Sounds, NONG, Neon Trail

## Build
Sube este repo a GitHub y usa Actions > Build Geode Mod.
El workflow usa `geode-sdk/build-geode-mod`.

> Nota: el diseño visual esta recreado con nodos de Cocos2d (fondos oscuros, bordes neon cian/morado).
> La reproduccion/grabacion .gdr2 queda en `src/ReplayManager.hpp` como base para conectar el parser.

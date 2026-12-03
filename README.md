# umbrella-dota

GSI-based Dota 2 assistant: autocast, items, timers, launcher, config.
Memory-reading features (ESP, Roshan HP, target selection) pending schema dump.

## Structure
- `gsi/` — GSI listener, configs
- `src/` — menu, launcher, overlay
- `config/` — cfg.json, default.json
- `CMakeLists.txt`

## Build (PC)
cmake -B build
cmake --build build --config Release

## Status
- ready: menu, GSI, hex, armlet, lotus, combos, auto-items, launcher, config
- pending dump: ESP, Roshan HP, target selection, autostack by units, lasthit, enemy ult cd

# Road Dash PSP assets

This folder is reserved for original game assets created for this PSP homebrew project.

## Current build

The current prototype draws its road, lane markings, cars, and HUD directly with PSP GU primitives in `src/main.c`. It therefore does not need external image files at runtime, and there are no missing `assets` dependencies to copy to the Memory Stick.

## Asset rules for future additions

- Use original artwork made for this project; do not copy proprietary Moto X3M game files.
- Keep PSP textures small (prefer power-of-two dimensions such as 32x32, 64x64, or 128x128).
- Add each asset's loading code and packaging rule together with the asset, so the EBOOT can find it on the Memory Stick.
- If runtime files are introduced, install the complete `assets/` directory beside `EBOOT.PBP` in `ms0:/PSP/GAME/RoadDash/`.

At present, the EBOOT is self-contained and does not require this directory at runtime.

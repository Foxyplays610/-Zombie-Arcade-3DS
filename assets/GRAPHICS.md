# 3DS graphics settings

- **FX: STANDARD** (default on original 3DS/2DS): collision-aware night mask with a 16-pixel gradient mesh and fewer ray samples; legacy contact shadows; no optional reflection, heat-haze or vignette effects.
- **FX: ENHANCED** (default on New 3DS): finer 8-pixel flashlight mesh, softened contact shadows, brighter local light pools, rain reflections, heat shimmer, and damage vignette. Effects are GPU-friendly gradients and textures, not general-purpose fragment shaders.
- **3D: SLIDER**: opt-in stereoscopic rendering. The physical 3D slider controls modest layer separation. With the slider down or on a 2DS, only the left eye is rendered. Menu and bottom display remain 2D. For best performance, choose Standard and 3D Off on older hardware.
- At night, the directional flashlight reveals a wall-clipped cone plus a small spill around the player. D-pad Right toggles the flashlight. A full nighttime view with the light off is intentionally black; the bottom screen and map remain usable. Enemy and pickup visibility is also clipped at full night. Collision, stealth rules and combat are unchanged.
- Graphic preferences are saved separately from the existing high-score save.

The effects have been verified using host-side math, geometry and draw-budget tests. Frame-rate and stereoscopic appearance still need device testing.

## Enhanced atmosphere update

Enhanced FX now adds interpolated bloom on light sources, firing and flames, colored day/dusk grading, soft diagonal sunlight shafts, rolling fog, floating beam-lit dust, animated road puddles, a mild optical vignette, and wall-clipped projectile trails. All new passes are rendered before the night mask, so they cannot reveal areas outside the flashlight at full night. Standard mode skips the additional passes. These use the PICA200's vertex gradients and blending, not full-screen desktop fragment shaders. No new textures or render targets are allocated. Physical-device performance must be checked.

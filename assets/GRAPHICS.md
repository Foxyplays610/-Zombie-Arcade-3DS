# 3DS graphics settings

- **FX: STANDARD** (default on original 3DS/2DS): collision-aware night mask using a 128×64 bilinearly filtered light texture and 33 rays; legacy contact shadows; no optional reflection, heat-haze or vignette effects.
- **FX: BALANCED** (default on New 3DS, replaces Enhanced): 128×64 bilinearly filtered flashlight texture and 57 rays, softened contact shadows, brighter local light pools, rain reflections, heat shimmer, and damage vignette. Effects are GPU-friendly gradients and textures, not general-purpose fragment shaders.
- **3D: SLIDER**: opt-in stereoscopic rendering. The physical 3D slider controls modest layer separation. With the slider down or on a 2DS, only the left eye is rendered. Menu and bottom display remain 2D. For best performance, choose Standard and 3D Off on older hardware.
- At night, the directional flashlight reveals a wall-clipped cone plus a small spill around the player. D-pad Right toggles the flashlight. Night is dim blue-grey rather than pitch black, even with the light off. The bottom screen and map remain usable. Zombie silhouettes and red eyes are visible at limited line-of-sight range; loot and projectile visibility is still clipped by the flashlight at full night. Collision, stealth rules and combat are unchanged.
- Graphic preferences are saved separately from the existing high-score save.

The effects have been verified using host-side math, geometry and draw-budget tests. Frame-rate and stereoscopic appearance still need device testing.

## Enhanced atmosphere update

Enhanced FX now adds interpolated bloom on light sources, firing and flames, colored day/dusk grading, soft diagonal sunlight shafts, rolling fog, floating beam-lit dust, animated road puddles, a mild optical vignette, and wall-clipped projectile trails. Most effects render before the night mask; a dim fog layer, and line-of-sight-checked emissive zombie eyes are composited after it; wall reflections are integrated into the light texture. Standard mode skips the additional passes. These use the PICA200's vertex gradients and blending, not full-screen desktop fragment shaders. Light-mask textures are allocated once at startup, with one overscanned mask shared by both stereo eyes; no per-frame allocation or render targets. Physical-device performance must be checked.

## Night visibility revision

Both FX modes now use moonlit ambient darkness, slowly drifting fog, red eye glows mapped to each sprite's face, and warm diffuse surface illumination at the flashlight's first wall/prop contact. The current version integrates soft wall/prop reflections into the filtered light mask without drawing rectangular edge decals. Rays stop at the first solid cell and no eye glows are rendered through walls. The flashlight-off status is still shown on the bottom screen. No stealth rules or collision geometry have changed.

## Smooth lighting and wet surface polish

The beam uses exact ray/grid intersections, interpolated ray brightness, broader soft angular/range falloff and hardware linear texture sampling instead of visible shaded squares. A shared light texture is allocated once; the previous mesh is retained as a fallback if texture allocation fails. Wall illumination blends into the struck surface and is clipped to the first hit tile. Puddles are stable, hash-scattered irregular polygons of different sizes, orientations, positions and glints, not periodic diagonal marks. Tests check texture indexing, ray occlusion and stable puddle placement; physical 3DS visuals and performance need verification.

## Balanced performance revision

The former Enhanced profile becomes Balanced, preserving existing preferences. Both profiles reuse one 128×64 light mask, with four-pixel overscan for stereo; ray geometry and masks are reused when their inputs are unchanged. The mask evaluates at most 8,192 texels per rebuild (previous Enhanced: 32,768 per eye), skipping blocks outside the beam. Render-only exact tile traversal reduces repeated segment tests and uses the same tile-blocking rules as gameplay. A shared 32×32 soft gradient texture replaces twelve-triangle glow/fog rings and multiple ellipse shadows. Bloom and dust density are bounded. An FPS readout on the bottom HUD helps compare Standard, Balanced, and optional stereo. Game update timing, controls, and saved scores are unchanged. Actual frame rates must be measured on a console.

## Creator-drawn Walker (v75.2)
The hand-drawn 32×32 source by Foxyplays610 is preserved at user_sprites/walker_original.png. The in-game adaptation keeps its visual identity, and aligns its eye pixels and size with the existing render path. It adds no textures, draw calls or per-frame work.

## Creator-drawn Spitter (v75.3)
A 32px round-body Spitter follows the creator's sketch. Three attack poses in existing free atlas cells alternate belly expansion and contraction, with a lifted head and aligned night eyes. The shot uses a short visual lift from the mouth without changing collision, and a fixed-size ring of green spore particles expires on the ground. The existing atlas dimensions and other sprites remain unchanged.

**v78.0:** James uses the creator’s white shirt, blue trousers, brown hair and gray pack design. The existing 12 sprite IDs and 4 lighting grades are reused with the same draw size and animation timing. The dungeon scenes and player HUD automatically inherit the new frames. The original PNG and previous RLE art are kept for future edits and historical reconstruction.

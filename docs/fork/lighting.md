# Vulkan lighting controls

## Character lighting

Open **F1 → Graphics → Character lighting**. **Cel preset** is the default.
Press **F8** during play to switch between custom and original lighting
without losing slider positions. Remap **Toggle character lighting** in
**F1 → Shortcuts → Graphics**. **Original values** resets the sliders to
neutral, so select **Cel preset** again before comparing.

**Highlight affected materials for 2 seconds** marks matching surfaces
pink. The shader applies to Link and other characters or props sharing
the standard textured toon program. Eyes, effects, other material programs
and replacement shaders can remain unchanged.

| Control | Effect |
|---|---|
| Cel-shaded local lighting | Bands the combined light from nearby sources such as torches. |
| Ambient gradient strength | Lower values flatten the rounded appearance of faces in shade. |
| Local light intensity | Adjusts brightness on matching surfaces while preserving light colour. |
| Rim lighting strength | Controls the bright edge along silhouettes. |
| Cel transition sharpness | Sharpens the boundary between direct light and shade. |

HD adds smooth local light separately from the directional toon lookup.
Sharpening the lookup alone leaves the torch gradient intact. The custom
shader bands the peak local channel and scales RGB together. It also
moves the shaded colour toward the midpoint of the ambient palette when
the view block supplies both colours. Light placement, flicker, shadows
and fog still come from the game.

`runtime/src/fork/character_shader.h` checks the pixel program signature.
`gfx/vulkan/shaders.cpp` selects the original or edited program at a frame
boundary. `native_draw/j3d_desc_vk.h` must refresh cached material data on
settings and view changes. A stale support block can leave only Link's
mouth highlighted. Check `[character lighting] binding` in `wwhd.log` and
use the pink preview on the tunic, skin and hands to confirm coverage.

Live changes through F1 were confirmed in play. Check F8 near a torch
and in indirect light. Watch for seams and flicker on overlapping lights.

## Ambient occlusion

**F1 → Graphics → Effects → Ambient occlusion strength** defaults to 100%.
At zero the pass still runs but contact darkening disappears. Compare
corners and Link's feet while checking that cast shadows stay intact.

`runtime/src/fork/ao.h` moves red-channel visibility toward white after
clamping. `gfx/vulkan/draw.cpp` packs `fork.aoStrength` into constant
register 1.w for program `c2cae30e906b6255`. Unknown layouts keep the
original program. If a merge breaks matching, check the log for
`AO strength unavailable` and verify the register mapping.

Standalone tests live in `runtime/tools/fork/character_light_test.cpp`
and `runtime/tools/fork/ao_test.cpp`.

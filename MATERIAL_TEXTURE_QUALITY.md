# MATERIAL_TEXTURE_QUALITY — FORME material and texture standard

## Source and resolution
- Preserve original licensed source assets and immutable provenance. Native 8192×8192 source maps are required for designated 8K assets; up to 16K for hero assets when justified by texel density.
- Upscaling does not count as native 8K/16K. Record source dimensions, bit depth, color space, format, SHA-256, license and processing.
- Assign resolution by physical coverage and camera distance. Calculate texel density (pixels/metre) for hero surfaces; avoid one stretched texture across an entire building.
- Use tiled/UDIM materials and unique masks where needed. Keep mipmaps/streaming derivatives separate from immutable masters.

## PBR maps
Create applicable Base Color, Normal, Roughness, Metallic, Ambient Occlusion, Height/Displacement, Opacity, Emissive, Detail Normal, Micro Detail, Wetness Mask and Dirt Mask maps. Document omissions.
- Base Color must not contain baked lighting/shadows; define sRGB/linear spaces.
- Document normal convention, tangent basis, channel packing, bit depth and compression.
- Calibrate height/displacement in physical units; use sufficient bit depth.
- Roughness/metalness must represent the material, not merely look shiny in one lighting setup.
- Wetness, dirt, salt, sand, wear and weather response must be mask-driven and plausible for Queensland.

## Detail and anti-pixelation
At close range surfaces retain readable microstructure: concrete pores/cracks, asphalt aggregate, sand grains, glass imperfections, brushed metal and paint wear. Avoid visible tiling, stretched UVs, blurry mip selection, compression blocks, seams and incorrect scale. Verify at 30 cm, 1 m, 10 m and driving distance under daylight, night and wet conditions. Streaming must select adequate mip/UDIM pages before visible; no sudden low-resolution fallback.

Acceptance: source and all maps, dimensions/bit depth/color space, license/provenance, physical scale, texel-density report, UV/tiling test, client close-ups, wet/dry/night response, streaming/mip test and performance footprint. A material preview or enlarged image alone is not acceptance.


## Garments and dynamic wet/dry state
For clothing, footwear, hair and wearable materials, define material-specific water absorption, saturation, runoff, drying response, wet/dry roughness and color response, wetness masks, dirt/salt/sand accumulation and cleaning behavior where applicable. Wetness must evolve over time and depend on rain exposure, immersion, splashes, shelter, sun, temperature, humidity and wind. Different fabrics and layered garments must not all darken/dry identically. Wet cloth affects drape/secondary motion within safe simulation limits. Validate rain soak, swimming/ocean saltwater, dripping/runoff and gradual indoor/outdoor drying in the actual client.

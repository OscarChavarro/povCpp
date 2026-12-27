# Rendering on the GPU with Vulkan 1.4

`povray ... --vulkan` renders a scene on the GPU. It opens no window and needs
no display: compute shaders write the image in a buffer, which is copied to the
memory of the CPU and written by the usual output classes, as PNG unless
`+f<format>` asks for another one.

It is built where CMake finds Vulkan 1.4 and `glslc` (`-DPOVRAY_WITH_VULKAN=OFF`
leaves it out). The program never uses the CPU instead of what was asked. It
prints an error and exits with a status other than zero when:

- it was built without Vulkan, or there is no usable device; this is checked
  before the scene is read and before the output file is created,
- `+a` (antialiasing) or `+c` (continue an image) are given,
- the scene has something without a shader; none of the test scenes has it.

`+q`, `+s`, `+e`, `+w` and `+h` work as in the CPU. `-parallel` and `-csgRoth`
have no effect.

## Parts

```text
DeviceRaytracer                    what PovRayApplication knows of a device
  DeviceRaytracerAbsent.cpp        its implementation in a build without Vulkan
  vulkan14/VulkanPovrayRaytracer   pipeline, submission, image
    VulkanPovrayGeometry           bodies, conditions of CSG, bounding shapes
      VulkanPovrayRegions          where a body can be, for the hierarchy
    VulkanPovrayMaterials          pigments, bumps, layers, lights, camera, fog
    shaders/povray.comp            the recursion, as a list of pending rays
      povraySurfaces.glsl          queries, colors of the layers, shadows
      povrayMaterials.glsl         materials, material maps
      povrayBodies.glsl            CSG and the tolerances of the intersectors
```

VITRAL gives the rest: the device, the tables and the GLSL modules of the
geometries (`etc/vulkanShaders/geometry`) and of the solid textures
(`etc/vulkanShaders/solidTexture`).

## CSG

Each surface of a solid is a body of the scene, with a program of conditions
that a point of it has to meet: to be inside of the siblings of each
intersection above it, and of the clipping shapes. A condition says which body
to ask, and where to go on after each answer. A ray tests the surfaces, with
no list of crossings, and there is no limit for the size of a solid. Bounding
shapes are tested once per ray.

Some rules of the CPU are part of the images, and the shaders have them:

- of two surfaces at one distance the one of the last object is seen,
- rays that graze a sphere, a plane or a triangle miss it,
- a height field only has its first crossing, its sides are open, and its grid
  ends in a wall at the greatest x and z,
- an inverted triangle is its plane without the triangle.

## Precision

The shaders use `float`; `--vulkan=double` uses `double`, slower, to tell
rounding apart from errors. The images are not identical to the ones of the
CPU. `scripts/testVulkan.py` accepts 0.1 % of the pixels with a difference of
more than 8 of 255 levels. `scripts/vulkanLimits.txt` has the scenes that need
more, for one of these reasons:

- the dither of `texture_randomness` takes other random numbers,
- two surfaces are at the same place, and the CPU shows its own rounding noise,
- the polynomial solver of the CPU loses roots that the GPU finds,
- a texture of high frequency shows the rounding of `float`.

A pixel follows at most 32 pending rays, inside at most 8 transparent
materials. The program says how many pixels needed more.

## Compiled shaders

The driver compiles the shader for the types of geometry, pigment and bump that
the scene has, which takes from 6 s to more than 20 s; tracing takes less than
a second in almost every scene. The result is kept in `$XDG_CACHE_HOME/povCpp`
(`~/.cache/povCpp` by default), one file for each combination of types (and
with or without `DISPLAY`, which changes the settings of the driver), and the
next run loads it in some hundredths of a second (`VulkanComputeDevice` of
VITRAL). The folder can be deleted at
any time.

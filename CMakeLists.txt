cmake_minimum_required(VERSION 3.16)
project(povray LANGUAGES CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# Deliberately no CMAKE_RUNTIME_OUTPUT_DIRECTORY override: forcing every
# configuration to the fixed path "<repo>/build" made secondary build trees
# (e.g. -B build-gprof, -B build-lto) silently overwrite the primary
# build/povray binary (see doc/performanceReviewPlan11.md Trap 1 / Plan 12
# Phase 0). Without the override, CMake's default puts each target's binary
# under its own build tree's CMAKE_CURRENT_BINARY_DIR, so "cmake -S . -B
# build" still produces build/povray (matching every script that hardcodes
# that path) while any other -B tree keeps its binary to itself.

# vitral_base is the one libvitral_base.so of the shared build tree of the
# checkout of Vitral given by VITRAL_HOME, cloned from GitHub when it is
# missing (cmake/Vitral.cmake); this project never compiles a copy of it
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(Vitral)
vitral_checkout(cpp pkgs)
vitral_add_module(base)

# --vulkan (src/render/vulkan14) needs the Vulkan module of Vitral, that its
# shared tree has when the machine has the Vulkan SDK. Without it the program
# is the same one, and --vulkan ends with an error.
option(POVRAY_WITH_VULKAN "Render with Vulkan (--vulkan) when Vitral has its Vulkan module" ON)
set(POVRAY_HAS_VULKAN OFF)
if(POVRAY_WITH_VULKAN AND EXISTS "${VITRAL_SHARED_BUILD_DIR}/vitralExports/vitral_vulkan14.cmake")
    find_package(Vulkan)
    if(Vulkan_FOUND AND Vulkan_GLSLC_EXECUTABLE)
        vitral_checkout(etc/vulkanShaders)
        vitral_add_module(vulkan14)
        include("${VITRAL_HOME}/cpp/cmake/vulkanShaders.cmake")
        set(POVRAY_HAS_VULKAN ON)
    endif()
endif()
message(STATUS "Render with Vulkan (--vulkan): ${POVRAY_HAS_VULKAN}")

add_library(povray_core OBJECT
    src/environment/intersection/SurfaceDetailResolver.cpp
    src/environment/intersection/surface/QuadricIntersector.cpp
    src/environment/intersection/surface/BoxIntersector.cpp
    src/environment/intersection/surface/PlaneIntersector.cpp
    src/environment/intersection/surface/PolynomialIntersector.cpp
    src/environment/intersection/surface/BlobIntersector.cpp
    src/environment/intersection/surface/HeightFieldIntersector.cpp
    src/environment/intersection/surface/BicubicPatchIntersector.cpp
    src/environment/intersection/surface/NativeSurfaceIntersector.cpp
    src/environment/intersection/SurfaceIntersector.cpp
    src/environment/intersection/SurfaceBoundingVolume.cpp
    src/environment/intersection/ray/RayWithTracingState.cpp
    src/environment/intersection/surface/SphereIntersector.cpp
    src/environment/intersection/BoxInvertedCrossingSink.cpp
    src/environment/scene/constructiveSolidGeometry/ConstructiveSolidGeometry.cpp
    src/environment/scene/constructiveSolidGeometry/CsgMorganRulesEvaluator.cpp
    src/environment/scene/constructiveSolidGeometry/CsgRaySegmentEvaluator.cpp
    src/environment/scene/constructiveSolidGeometry/CsgOperandBodyView.cpp
    src/environment/scene/constructiveSolidGeometry/CsgOperand.cpp
    src/environment/scene/PovrayBody.cpp
    src/environment/scene/RayCastingCoreOperand.cpp
    src/environment/intersection/NativeGeometryCrossingSink.cpp
    src/environment/intersection/ProjectedTriangleTraversal.cpp
    src/environment/scene/RayCastingComposite.cpp
    src/render/shaders/PovRayRenderStatistics.cpp
    src/environment/material/povray/PovRayMaterial.cpp
    src/io/pov/material/PovRayMaterialUtils.cpp
    src/io/pov/material/PovRayMaterialBuilder.cpp
    src/environment/material/povray/PovRayMaterialConstancy.cpp
    src/environment/material/normal/BumpMapNormal.cpp
    src/environment/material/normal/BumpsNormal.cpp
    src/environment/material/normal/DentsNormal.cpp
    src/environment/material/normal/RipplesNormal.cpp
    src/environment/material/normal/UnsupportedBumpNormal.cpp
    src/environment/material/normal/WavesNormal.cpp
    src/environment/material/normal/WrinklesNormal.cpp
    src/environment/material/pigment/AgatePigment.cpp
    src/environment/material/pigment/BozoPigment.cpp
    src/environment/material/pigment/BrickPigment.cpp
    src/environment/material/pigment/CheckerColorPigment.cpp
    src/environment/material/pigment/CheckerTexturePigment.cpp
    src/environment/material/pigment/ColourPigment.cpp
    src/environment/material/pigment/GradientPigment.cpp
    src/environment/material/pigment/GranitePigment.cpp
    src/environment/material/pigment/ImageMapPigment.cpp
    src/environment/material/pigment/LeopardPigment.cpp
    src/environment/material/pigment/MarblePigment.cpp
    src/environment/material/pigment/MaterialMapPigment.cpp
    src/environment/material/pigment/OnionPigment.cpp
    src/environment/material/pigment/SolidTexturePigment.cpp
    src/environment/material/pigment/SpottedPigment.cpp
    src/environment/material/pigment/WoodPigment.cpp
    src/render/PovRayRendererConfiguration.cpp
    src/io/pov/material/DefaultTextureAliasTracker.cpp
    src/environment/scene/Scene.cpp
    src/io/pov/geometry/SimpleBodyBuilder.cpp
    src/io/pov/geometry/SceneBuilder.cpp
    src/render/shaders/LightSamplerShader.cpp
    src/render/shaders/ShadowShader.cpp
    src/render/shaders/PhongSpecularShader.cpp
    src/render/shaders/BlinnPhongSpecularShader.cpp
    src/render/shaders/LambertShader.cpp
    src/render/shaders/ExponentialFogShader.cpp
    src/render/shaders/BumpNormalShader.cpp
    src/render/shaders/AmbientLightShader.cpp
    src/render/shaders/DirectLightShader.cpp
    src/render/shaders/ShadowRayTest.cpp
    src/render/shaders/MirrorReflectionShader.cpp
    src/render/shaders/TransmissionRefractionShader.cpp
    src/render/shaders/LocalSurfaceShader.cpp
    src/render/AdaptiveAntiAliasing.cpp
    src/render/ColorOperations.cpp
    src/render/bakedScene/BakedGeometryBaker.cpp
    src/render/bakedScene/BakedSceneBuilder.cpp
    src/render/bakedScene/BakedTrace.cpp
    src/render/bakedScene/BakedQuadricIntersector.cpp
    src/render/bakedScene/BakedPlaneIntersector.cpp
    src/render/bakedScene/CsgContainmentCode.cpp
    src/render/bakedScene/CsgContainmentTest.cpp
    src/render/bakedScene/CsgOperandTrace.cpp
    src/render/bakedScene/SingleCorePlaneCsgTrace.cpp
    src/render/bakedScene/CsgMorganUnionTrace.cpp
    src/render/bakedScene/RaySegmentCsgCombiner.cpp
    src/render/bakedScene/CsgFirstHitTrace.cpp
    src/render/RenderWorker.cpp
    src/render/RenderTargetImage.cpp
    src/render/RayShaderPipeline.cpp
    src/render/RenderEngine.cpp
    src/render/RenderImageWriter.cpp
    src/io/context/RenderRuntimeState.cpp
    src/io/image/RawDumpFormat.cpp
    src/io/image/PngFormat.cpp
    src/io/image/GifFormat.cpp
    src/io/image/GifDecoder.cpp
    src/io/image/IffFormat.cpp
    src/io/image/RawFormat.cpp
    src/io/image/TargaFormat.cpp
    src/io/pov/geometry/GeometryBuilder.cpp
    src/io/pov/context/ParserContext.cpp
    src/io/pov/context/SymbolTable.cpp
    src/io/pov/context/TokenizerStream.cpp
    src/io/pov/parser/ParseErrorReporter.cpp
    src/io/pov/parser/ParseHelpers.cpp
    src/io/pov/parser/PrimitiveParser.cpp
    src/io/pov/material/PovColorMap.cpp
    src/io/pov/material/PovColorMapSpan.cpp
    src/io/pov/material/TextureParser.cpp
    src/io/pov/material/ColorMapParser.cpp
    src/io/pov/material/DefaultTextureParser.cpp
    src/io/pov/material/LoadedImageRegistry.cpp
    src/io/pov/geometry/SphereParser.cpp
    src/io/pov/light/LightSourceParser.cpp
    src/io/pov/geometry/PlaneParser.cpp
    src/io/pov/geometry/TriangleParser.cpp
    src/io/pov/geometry/QuadricParser.cpp
    src/io/pov/geometry/PolyParser.cpp
    src/io/pov/geometry/BicubicPatchParser.cpp
    src/io/pov/geometry/BoxParser.cpp
    src/io/pov/geometry/BlobParser.cpp
    src/io/pov/geometry/CsgParser.cpp
    src/io/pov/geometry/HeightFieldParser.cpp
    src/io/pov/scene/SceneParser.cpp
    src/io/pov/scene/ScenePostProcessor.cpp
    src/io/pov/scene/FogParser.cpp
    src/io/pov/scene/RenderSettingsParser.cpp
    src/io/pov/camera/PovCameraSpec.cpp
    src/io/pov/camera/CameraParser.cpp
    src/io/pov/scene/ObjectParser.cpp
    src/io/pov/scene/DeclarationParser.cpp
    src/io/pov/scene/SceneBodyParser.cpp
    src/io/pov/lexer/Tokenizer.cpp
    src/app/ImageOutputAdapter.cpp
    src/app/options/CommandLineOptions.cpp
    src/app/PovRayApplication.cpp
)

target_include_directories(povray_core PUBLIC
    src
)
target_compile_options(povray_core PRIVATE -O3 -Wall -pedantic)

target_link_libraries(povray_core PUBLIC vitral_base m)
if(POVRAY_HAS_VULKAN)
    set(POVRAY_VULKAN_SHADERS "${CMAKE_CURRENT_BINARY_DIR}/spir-v")
    vitral_compile_vulkan_shaders(povray_vulkan_shaders
        SRC "${CMAKE_CURRENT_SOURCE_DIR}/src/render/vulkan14/shaders"
        DST "${POVRAY_VULKAN_SHADERS}"
        INCLUDES "${VITRAL_HOME}/etc/vulkanShaders")
    add_dependencies(povray_core povray_vulkan_shaders)
    target_sources(povray_core PRIVATE
        src/render/vulkan14/VulkanPovrayBounds.cpp
        src/render/vulkan14/VulkanPovrayGeometry.cpp
        src/render/vulkan14/VulkanPovrayMaterials.cpp
        src/render/vulkan14/VulkanPovrayRaytracer.cpp
        src/render/vulkan14/VulkanPovrayRegions.cpp
    )
    set_source_files_properties(src/render/vulkan14/VulkanPovrayRaytracer.cpp PROPERTIES
        COMPILE_DEFINITIONS "POVRAY_VULKAN_SHADERS=\"${POVRAY_VULKAN_SHADERS}\"")
    target_link_libraries(povray_core PUBLIC vitral_vulkan14)
else()
    target_sources(povray_core PRIVATE src/render/DeviceRaytracerAbsent.cpp)
endif()
add_executable(povray src/app/main.cpp)
target_link_libraries(povray PRIVATE povray_core)
target_compile_options(povray PRIVATE -O3 -Wall -pedantic)

option(POVRAY_BUILD_INTEGRATION_TESTS "Test the shared environment bridge" ON)
if(POVRAY_BUILD_INTEGRATION_TESTS)
    enable_testing()
    add_executable(povray_environment_tests tests/environmentIntegration.cpp)
    target_link_libraries(povray_environment_tests PRIVATE povray_core)
    add_test(NAME povray_shared_environment COMMAND povray_environment_tests)
    add_executable(povray_geometry_tests tests/sharedEnvironment.cpp
        tests/TestSlabGeometry.cpp tests/TestCrossingCollector.cpp)
    target_link_libraries(povray_geometry_tests PRIVATE povray_core)
    add_test(NAME povray_geometry_environment COMMAND povray_geometry_tests)
endif()

# LTO measured at -2.6% (drums) / -3.5% (iortest) wall-clock, byte-identical
# output, in doc/performanceReviewPlan11.md Section 3, when it also applied
# to the copy of vitral_base this project used to build; it now applies to
# the targets of this project only. Falls back to a warning (not a hard error) if the
# toolchain lacks IPO support, so the build still succeeds without it.
include(CheckIPOSupported)
check_ipo_supported(RESULT ipo_supported OUTPUT ipo_error LANGUAGES CXX)
if(ipo_supported)
    set_property(TARGET povray_core PROPERTY INTERPROCEDURAL_OPTIMIZATION ON)
    set_property(TARGET povray PROPERTY INTERPROCEDURAL_OPTIMIZATION ON)
    # vitral_base is the library of the shared tree of Vitral, built there with
    # the options of Vitral: no LTO of this project reaches it
    # CMake 3.22 passes a bare -flto, which makes GCC warn about running the
    # LTRANS jobs serially; "auto" runs them in parallel, same generated code.
    if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 10)
        target_link_options(povray_core INTERFACE -flto=auto)
        target_link_options(povray PRIVATE -flto=auto)
    endif()
else()
    message(WARNING "IPO/LTO not supported by this toolchain, building without it: ${ipo_error}")
endif()

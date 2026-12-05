cmake_minimum_required(VERSION 3.16)
project(vitral_base_cpp LANGUAGES CXX)

# IEEE 754 floating point everywhere: no fast-math (no reassociation, no
# finite-math or reciprocal shortcuts) and no fused multiply-add contraction,
# so results do not depend on how the compiler rewrites an expression
if(CMAKE_C_COMPILER_ID MATCHES "Clang|GNU" OR CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    add_compile_options(-fno-fast-math -ffp-contract=off)
endif()
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(VITRAL_BASE_ISOLATED_OUTPUT "Keep base artifacts inside the caller's build tree" OFF)
if(NOT VITRAL_BASE_ISOLATED_OUTPUT)
    set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}/build")
endif()

# Optional image format support
option(WITH_JPEG "Enable JPEG image format support" OFF)
option(WITH_PNG "Enable PNG image format support" ON)
option(WITH_FREETYPE "Enable TrueType font reading through FreeType 2" ON)
option(WITH_POSIX_THREADS "Enable POSIX thread based java.util.concurrent emulation" ON)

# Try to find JPEG library if requested
if(WITH_JPEG)
    find_package(JPEG)
    if(NOT JPEG_FOUND)
        message(WARNING "JPEG library not found. JPEG support will be disabled.")
        set(WITH_JPEG OFF)
    endif()
endif()

# Try to find PNG library if requested
if(WITH_PNG)
    find_package(PNG)
    if(NOT PNG_FOUND)
        message(WARNING "PNG library not found. PNG support will be disabled.")
        set(WITH_PNG OFF)
    endif()
endif()

# Try to find FreeType 2 library if requested
if(WITH_FREETYPE)
    find_package(Freetype)
    if(NOT FREETYPE_FOUND)
        message(WARNING "FreeType 2 library not found. Font reading will be disabled.")
        set(WITH_FREETYPE OFF)
    endif()
endif()

# Print configuration summary
message(STATUS "Vitral C++ Base Configuration:")
message(STATUS "  JPEG Support: ${WITH_JPEG}")
message(STATUS "  PNG Support:  ${WITH_PNG}")
message(STATUS "  FreeType Support: ${WITH_FREETYPE}")
message(STATUS "  POSIX Threads: ${WITH_POSIX_THREADS}")

# Source files for the base library
set(VITRAL_BASE_SOURCES
    src/main/vsdk/toolkit/common/numerics/FloatingInterval.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/QuadraticInteriorBound.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidMinimumDistance.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDualBound.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistanceBounds.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistance.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/OrthogonalEllipsoidDistance.cpp
    src/main/vsdk/toolkit/environment/scene/AffinePlacement.cpp
    src/main/vsdk/toolkit/environment/scene/InstanceRayCrossingBuffer.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgExpression.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgExpressionEquivalence.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgOperandView.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgBody.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgBodyOperand.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgExactArithmetic.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgDyadic.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgDyadicTransform.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgDyadicSolid.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgExactPlane.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgExactTransform.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgExactQuadric.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgSolidEquivalence.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgTree.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgPointClassification.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgPointWorkspace.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgSolidBounds.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgPointWitness.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgPointAttribution.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgPointCandidate.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgPointEvidence.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgPointProof.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayLeaf.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayPlacement.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayLeafBatch.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayLeafQuery.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayEventReference.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayEventGroup.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayEventBatch.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayEventQuery.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayEventCursor.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayWorkspace.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgVersionStamp.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRayClassification.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRothRayClassifier.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgRaySurfaceEvents.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgCrossingMembershipFilter.cpp
    src/main/vsdk/toolkit/environment/scene/AffineToleranceMap.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgPlacedExpression.cpp
    src/main/vsdk/toolkit/environment/geometry/element/GeometryBounds.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/RaySlabReciprocals.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBox.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/PreRayHitElement.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BoundingVolumeHierarchy.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBoundingVolume.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBinHierarchy.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleAccelerationStructure.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchy.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchy.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTraversalWorkspace.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/GridTraversalWorkspace.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/GridTriangleHierarchy.cpp
    src/main/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahInstanceHierarchy.cpp
    src/main/vsdk/toolkit/environment/geometry/element/GeometryQueryWorkspace.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RayInstanceStep.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RayInstancePath.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RayBoundary.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RaySolidBoundary.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RaySolidClassification.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RayCrossingQuery.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RayCrossing.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RayCrossingSink.cpp
    src/main/vsdk/toolkit/render/dithering/ColorCube.cpp
    src/main/vsdk/toolkit/render/dithering/Dithering.cpp
    src/main/vsdk/toolkit/animation/AnimationEventGenerator.cpp
    src/main/vsdk/toolkit/animation/Md2AnimationListener.cpp
    src/main/vsdk/toolkit/common/VSDK.cpp
    src/main/vsdk/toolkit/common/SystemProperties.cpp
    src/main/vsdk/toolkit/common/Entity.cpp
    src/main/vsdk/toolkit/common/EntityControlAccessor.cpp
    src/main/vsdk/toolkit/gui/editor/ControlSpecification.cpp
    src/main/vsdk/toolkit/gui/editor/GenericEditor.cpp
    src/main/vsdk/toolkit/common/logging/Logger.cpp
    src/main/vsdk/toolkit/common/statistics/RaytraceStatistics.cpp
    src/main/vsdk/toolkit/common/statistics/RaytraceCounters.cpp
    src/main/vsdk/toolkit/common/statistics/RenderRayStatistics.cpp
    src/main/vsdk/toolkit/common/memoryManagement/ArrayAllocator.cpp
    src/main/vsdk/toolkit/common/memoryManagement/HeapArrayAllocator.cpp
    src/main/vsdk/toolkit/common/statistics/SolidTextureStatistics.cpp
    src/main/vsdk/toolkit/common/statistics/GeometryStatistics.cpp
    src/main/vsdk/toolkit/common/color/ColorRgb.cpp
    src/main/vsdk/toolkit/common/color/Cie.cpp
    src/main/vsdk/toolkit/common/color/toneMapping/ToneMap.cpp
    src/main/vsdk/toolkit/common/color/toneMapping/ToneMappingContext.cpp
    src/main/vsdk/toolkit/common/color/toneMapping/WardToneMap.cpp
    src/main/vsdk/toolkit/common/color/toneMapping/TumblinRushmeierToneMap.cpp
    src/main/vsdk/toolkit/common/color/toneMapping/RevisedTumblinRushmeierToneMap.cpp
    src/main/vsdk/toolkit/common/color/toneMapping/FerwerdaToneMap.cpp
    src/main/vsdk/toolkit/common/color/toneMapping/LightnessToneMap.cpp
    src/main/vsdk/toolkit/common/linealAlgebra/Complex.cpp
    src/main/vsdk/toolkit/common/linealAlgebra/MatrixNxM.cpp
    src/main/vsdk/toolkit/common/linealAlgebra/Matrix4x4d.cpp
    src/main/vsdk/toolkit/common/linealAlgebra/Matrix4x4f.cpp
    src/main/vsdk/toolkit/common/linealAlgebra/AlgebraPrimitives.cpp
    src/main/vsdk/toolkit/common/linealAlgebra/CoordinateSystem.cpp
    src/main/vsdk/toolkit/common/linealAlgebra/processing/LinearAlgebraEngine.cpp
    src/main/vsdk/toolkit/processing/ComputationalGeometry.cpp
    src/main/vsdk/toolkit/numericalAnalysis/lookUpTables/LookUpTableChecksum16.cpp
    src/main/vsdk/toolkit/numericalAnalysis/lookUpTables/LookUpTableSine.cpp
    src/main/vsdk/toolkit/numericalAnalysis/polynomial/PolynomialSolver.cpp
    src/main/vsdk/toolkit/numericalAnalysis/polynomial/CubicSolver.cpp
    src/main/vsdk/toolkit/numericalAnalysis/polynomial/QuadraticSolver.cpp
    src/main/vsdk/toolkit/numericalAnalysis/polynomial/QuarticSolver.cpp
    src/main/java/lang/Object.cpp
    src/main/java/lang/String.cpp
    src/main/java/lang/System.cpp
    src/main/java/lang/Character.cpp
    src/main/java/lang/Float.cpp
    src/main/java/lang/Double.cpp
    src/main/java/lang/StringBuilder.cpp
    src/main/java/lang/ProcessBuilder.cpp
    src/main/java/lang/Thread.cpp
    src/main/java/io/InputStream.cpp
    src/main/java/io/File.cpp
    src/main/java/io/FileInputStream.cpp
    src/main/java/io/FileOutputStream.cpp
    src/main/java/io/RandomAccessFile.cpp
    src/main/java/nio/channels/FileChannel.cpp
    src/main/java/io/ByteArrayInputStream.cpp
    src/main/java/io/ByteArrayOutputStream.cpp
    src/main/java/io/BufferedInputStream.cpp
    src/main/java/io/BufferedOutputStream.cpp
    src/main/java/io/PrintStream.cpp
    src/main/java/io/BufferedReader.cpp
    src/main/java/io/PrintWriter.cpp
    src/main/java/io/Reader.cpp
    src/main/java/io/InputStreamReader.cpp
    src/main/java/io/FileReader.cpp
    src/main/java/nio/file/Files.cpp
    src/main/java/nio/file/Path.cpp
    src/main/java/io/StreamTokenizer.cpp
    src/main/java/net/DatagramPacket.cpp
    src/main/java/net/DatagramSocket.cpp
    src/main/java/net/InetAddress.cpp
    src/main/java/net/ServerSocket.cpp
    src/main/java/net/_SocketInputStream.cpp
    src/main/java/net/_SocketOutputStream.cpp
    src/main/java/net/Socket.cpp
    src/main/java/util/Formatter.cpp
    src/main/java/util/_CFormatter.cpp
    src/main/java/util/StringTokenizer.cpp
    src/main/java/util/regex/Pattern.cpp
    src/main/java/util/concurrent/Executors.cpp
    src/main/vsdk/toolkit/gui/KeyEvent.cpp
    src/main/vsdk/toolkit/gui/gizmo/LightGizmoOmniBillboard.cpp
    src/main/vsdk/toolkit/gui/gizmo/InfinitePlaneGizmo.cpp
    src/main/vsdk/toolkit/gui/gizmo/RayGizmo.cpp
    src/main/vsdk/toolkit/gui/gizmo/RayGizmoInteractionTechniques.cpp
    src/main/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent.cpp
    src/main/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent2InfinitePlaneGizmoMapper.cpp
    src/main/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEvent2RayGizmoMapper.cpp
    src/main/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceNetworkClient.cpp
    src/main/vsdk/toolkit/gui/RendererConfigurationController.cpp
    src/main/vsdk/toolkit/gui/HudIcon.cpp
    src/main/vsdk/toolkit/gui/TextVisualConfiguration.cpp
    src/main/vsdk/toolkit/gui/ViewportWindow.cpp
    src/main/vsdk/toolkit/gui/ViewportWindowSetManager.cpp
    src/main/vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidget.cpp
    src/main/vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidgetController.cpp
    src/main/vsdk/toolkit/gui/visualAnalytics/VisualVariableSet.cpp
    src/main/vsdk/toolkit/gui/feedback/ProgressMonitorConsole.cpp
    src/main/vsdk/toolkit/gui/feedback/ProgressMonitorConsoleLongFormat.cpp
    src/main/vsdk/toolkit/gui/feedback/ProgressMonitorInRam.cpp
    src/main/vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorProducer.cpp
    src/main/vsdk/toolkit/gui/feedback/parallel/ParallelProgressMonitorConsumer.cpp
    src/main/vsdk/toolkit/environment/camera/Camera.cpp
    src/main/vsdk/toolkit/environment/camera/CameraRaySampler.cpp
    src/main/vsdk/toolkit/environment/background/SimpleBackground.cpp
    src/main/vsdk/toolkit/environment/light/Light.cpp
    src/main/vsdk/toolkit/environment/light/AmbientLight.cpp
    src/main/vsdk/toolkit/environment/light/DirectionalLight.cpp
    src/main/vsdk/toolkit/environment/light/PointLight.cpp
    src/main/vsdk/toolkit/environment/light/SpotLight.cpp
    src/main/vsdk/toolkit/environment/scene/SimpleScene.cpp
    src/main/vsdk/toolkit/environment/scene/SimpleSceneSnapshot.cpp
    src/main/vsdk/toolkit/environment/scene/SimpleBodyGroup.cpp
    src/main/vsdk/toolkit/environment/scene/SceneSolid.cpp
    src/main/vsdk/toolkit/environment/scene/SimpleBody.cpp
    src/main/vsdk/toolkit/processing/StopWatch.cpp
    src/main/vsdk/toolkit/common/symbolicAlgebra/AlgebraicExpression.cpp
    src/main/vsdk/toolkit/environment/geometry/element/Ray.cpp
    src/main/vsdk/toolkit/environment/geometry/element/RayHit.cpp
    src/main/vsdk/toolkit/environment/geometry/element/PlanarFace.cpp
    src/main/vsdk/toolkit/environment/geometry/spatialIndex/PrimitiveRayTest.cpp
    src/main/vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndex.cpp
    src/main/vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexWorkspace.cpp
    src/main/vsdk/toolkit/environment/geometry/spatialIndex/LinearSpatialIndex.cpp
    src/main/vsdk/toolkit/environment/geometry/spatialIndex/BinnedSahSpatialIndex.cpp
    src/main/vsdk/toolkit/environment/geometry/spatialIndex/SpatialGroupTree.cpp
    src/main/vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndex.cpp
    src/main/vsdk/toolkit/environment/geometry/element/Triangle.cpp
    src/main/vsdk/toolkit/environment/geometry/element/Vertex.cpp
    src/main/vsdk/toolkit/environment/geometry/element/Vertex2D.cpp
    src/main/vsdk/toolkit/environment/geometry/curve/Curve.cpp
    src/main/vsdk/toolkit/environment/geometry/curve/ParametricCurve.cpp
    src/main/vsdk/toolkit/environment/geometry/Geometry.cpp
    src/main/vsdk/toolkit/environment/geometry/RayQueryWorkspace.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/Surface.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/HalfSpace.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/InfinitePlane.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/FunctionalExplicitSurface.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/Md2Mesh.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatch.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/_ParametricBiCubicPatchIntersector.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/TriangleStripMesh.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/TriangleMesh.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatch.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/QuadMesh.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/TriangleMeshGroup.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/Voxelization.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/TriangleMeshVoxelization.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/TriangleMeshGroupVoxelization.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/FunctionalExplicitSurfaceVoxelization.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/SurfaceRayIntersection.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/GeometryTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/GeometryCalligraphicExporter.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulation.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/contourHierarchy/_FilledRegionFinder.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_BoundaryExtractor.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMesh.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/_ConstrainedMeshTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarBox.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarConstructions.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarLine.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarPredicates.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarSegment.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/_PlanarTriangle.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/centroidalVoronoi/OptimizedTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/conforming/ConformingTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunay/DelaunayTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/RefinedTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/earClipping/EarClippingTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/gabriel/GabrielTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Construct.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_IncrementalSegmentInserter.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_InsertionBatchSchedule.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_Monotone.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_RandomSegmentOrder.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_SegmentTableBuilder.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_TriangulationTrapezoid.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/_TriangulationTrapezoidQueryNode.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/_Polygon2DWA.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/PolygonTopologicalMerger.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/WeilerAthertonPolygonClipper.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/convexPolygonClipper/ConvexWindowClipper.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/polygon/_Polygon2DContour.cpp
    src/main/vsdk/toolkit/environment/geometry/surface/polygon/Polygon2D.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Volume.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Solid.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Sphere.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Box.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Cone.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Arrow.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/QuadricSurface.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/ImplicitSolid.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/PolynomialSurface.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/BlobComponent.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/BlobSolid.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Torus.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Tube.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Prism.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/VoxelVolume.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolid.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperators.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerConstructions.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFieldConstructions.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidMeshConstructions.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidNumericPolicy.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidPredicates.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidGeometricValidator.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidValidationEngine.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditing.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometry.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidRepair.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopy.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidTopologicalValidator.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidBooleanTopologyPredicates.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/_PolyhedralBoundedSolidValidationStrategies.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologySummary.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidEdge.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidHalfEdge.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidLoop.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidFace.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/nodes/_PolyhedralBoundedSolidNodesToString.cpp
    src/main/vsdk/toolkit/gui/CameraController.cpp
    src/main/vsdk/toolkit/gui/CameraControllerAquynza.cpp
    src/main/vsdk/toolkit/gui/CameraControllerOrbiter.cpp
    src/main/vsdk/toolkit/gui/CameraControllerBlender.cpp
    src/main/vsdk/toolkit/gui/CameraControllerGoogleEarth.cpp
    src/main/vsdk/toolkit/gui/controllers/GuiViewerController.cpp
    src/main/vsdk/toolkit/gui/controllers/GuiViewerCommand.cpp
    src/main/vsdk/toolkit/gui/controllers/GuiViewerCommandQueue.cpp
    src/main/vsdk/toolkit/gui/controllers/GuiViewerCommandFilePoller.cpp
    src/main/vsdk/toolkit/gui/viewer/md2/Md2ViewerCornerLabel.cpp
    src/main/vsdk/toolkit/gui/viewer/md2/Md2ViewerElementPath.cpp
    src/main/vsdk/toolkit/gui/viewer/md2/Md2ViewerSelection.cpp
    src/main/vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionGeometry.cpp
    src/main/vsdk/toolkit/render/TraceWorkspace.cpp
    src/main/vsdk/toolkit/render/SpherePolyhedralCache.cpp
    src/main/vsdk/toolkit/render/ClipSpaceLineProjector.cpp
    src/main/vsdk/toolkit/render/CurvedArrowOverPlaneBuilder.cpp
    src/main/vsdk/toolkit/render/HomogeneousClipper.cpp
    src/main/vsdk/toolkit/render/LabelImageCache.cpp
    src/main/vsdk/toolkit/render/LabelImageComposer.cpp
    src/main/vsdk/toolkit/render/SelectionCorners.cpp
    src/main/vsdk/toolkit/render/ThickLineTessellator.cpp
    src/main/vsdk/toolkit/render/raytracing/DepthBufferEncoder.cpp
    src/main/vsdk/toolkit/render/raytracing/ParallelRaytracer.cpp
    src/main/vsdk/toolkit/render/raytracing/RasterTileArea.cpp
    src/main/vsdk/toolkit/render/raytracing/RasterTileGenerator.cpp
    src/main/vsdk/toolkit/render/raytracing/SimpleRaytracer.cpp
    src/main/vsdk/toolkit/render/raytracing/SnellRefraction.cpp
    src/main/vsdk/toolkit/render/AutoStereogramGenerator.cpp
    src/main/vsdk/toolkit/render/hiddenLine/HiddenLineRenderer.cpp
    src/main/vsdk/toolkit/render/hiddenLine/ParallelHiddenLineRenderer.cpp
    src/main/vsdk/toolkit/render/hiddenLine/ParallelHiddenLineTimings.cpp
    src/main/vsdk/toolkit/render/raster/Rasterizer2D.cpp
    src/main/vsdk/toolkit/render/hiddenLine/WireframeRenderer.cpp
    src/main/vsdk/toolkit/render/hiddenSurface/HiddenSurfaceRenderer.cpp
    src/main/vsdk/toolkit/render/raster/polygonScanConverter/PolygonBoxClipper.cpp
    src/main/vsdk/toolkit/render/raster/polygonScanConverter/PolygonRasterContext.cpp
    src/main/vsdk/toolkit/render/PolyhedralBoundedSolidDebugger.cpp
    src/main/vsdk/toolkit/render/shaders/CpuTextureSamplingConfig.cpp
    src/main/vsdk/toolkit/render/shaders/LightingShader.cpp
    src/main/vsdk/toolkit/render/shaders/ShadowTransmittance.cpp
    src/main/vsdk/toolkit/render/shaders/ConstantShader.cpp
    src/main/vsdk/toolkit/render/shaders/ConstantTextureShader.cpp
    src/main/vsdk/toolkit/render/shaders/CookTorranceShader.cpp
    src/main/vsdk/toolkit/render/shaders/ShaderSelector.cpp
    src/main/vsdk/toolkit/io/FilePersistenceElement.cpp
    src/main/vsdk/toolkit/io/PersistenceElement.cpp
    src/main/vsdk/toolkit/io/PersistenceLabel.cpp
    src/main/vsdk/toolkit/io/PersistenceEvent.cpp
    src/main/vsdk/toolkit/io/PersistenceEventSink.cpp
    src/main/vsdk/toolkit/io/MonitoredPersistenceElement.cpp
    src/main/vsdk/toolkit/io/ConcurrentPersistenceEventQueue.cpp
    src/main/vsdk/toolkit/io/SocketGuiViewerCommandReceiver.cpp
    src/main/vsdk/toolkit/io/FileLocator.cpp
    src/main/vsdk/toolkit/io/network/WebSocketClient.cpp
    src/main/vsdk/toolkit/io/wrapper/FileUncompressWrapper.cpp
    src/main/vsdk/toolkit/io/wrapper/PipeInputStream.cpp
    src/main/vsdk/toolkit/io/wrapper/PipeOutputStream.cpp
    src/main/vsdk/toolkit/io/wrapper/Matrix2x2Printer.cpp
    src/main/vsdk/toolkit/io/wrapper/Vector3DPrinter.cpp
    src/main/vsdk/toolkit/io/gui/DialogPersistence.cpp
    src/main/vsdk/toolkit/io/gui/GuiPersistence.cpp
    src/main/vsdk/toolkit/io/geometry/EnvironmentPersistence.cpp
    src/main/vsdk/toolkit/io/geometry/Md2Persistence.cpp
    src/main/vsdk/toolkit/io/geometry/Reader3ds.cpp
    src/main/vsdk/toolkit/io/geometry/_Reader3dsChunk.cpp
    src/main/vsdk/toolkit/io/geometry/_Reader3dsMaterialLibrary.cpp
    src/main/vsdk/toolkit/io/geometry/_Reader3dsMaterialMapping.cpp
    src/main/vsdk/toolkit/io/geometry/_Reader3dsMeshBuilder.cpp
    src/main/vsdk/toolkit/io/geometry/WriterObj.cpp
    src/main/vsdk/toolkit/io/geometry/WriterGts.cpp
    src/main/vsdk/toolkit/io/geometry/WriterVtk.cpp
    src/main/vsdk/toolkit/io/geometry/ReaderObj.cpp
    src/main/vsdk/toolkit/io/geometry/ReaderPly.cpp
    src/main/vsdk/toolkit/io/geometry/ReaderPlyResult.cpp
    src/main/vsdk/toolkit/io/geometry/_ReaderObjLines.cpp
    src/main/vsdk/toolkit/io/geometry/_ReaderObjMaterialLibrary.cpp
    src/main/vsdk/toolkit/io/geometry/_ReaderObjMeshBuilder.cpp
    src/main/vsdk/toolkit/io/geometry/_ReaderObjVertex.cpp
    src/main/vsdk/toolkit/io/geometry/_ReaderPlyHeader.cpp
    src/main/vsdk/toolkit/io/geometry/_ReaderPlyRecords.cpp
    src/main/vsdk/toolkit/io/geometry/ReaderAltimetry.cpp
    src/main/vsdk/toolkit/io/geometry/ReaderMitScene.cpp
    src/main/vsdk/toolkit/io/geometry/ReaderMitTriangleGroup.cpp
    src/main/vsdk/toolkit/io/geometry/ReaderMitQuadGroup.cpp
    src/main/vsdk/toolkit/io/geometry/stepCad/reader/StepReader.cpp
    src/main/vsdk/toolkit/io/geometry/stepCad/reader/_StepSolidBuilder.cpp
    src/main/vsdk/toolkit/io/geometry/stepCad/reader/_StepTokenizer.cpp
    src/main/vsdk/toolkit/io/geometry/stl/StlWriter.cpp
    src/main/vsdk/toolkit/io/geometry/stl/_StlFaceTriangulator.cpp
    src/main/vsdk/toolkit/io/geometry/stl/_StlFacetEmitter.cpp
    src/main/vsdk/toolkit/io/geometry/stl/_StlSolidValidator.cpp
    src/main/vsdk/toolkit/io/image/ImagePersistence.cpp
    src/main/vsdk/toolkit/io/image/ImagePersistenceRgbe.cpp
    src/main/vsdk/toolkit/io/image/ImagePersistenceTarga.cpp
    src/main/java/io/BufferedOutputStream.cpp
    src/main/vsdk/toolkit/media/MediaEntity.h
    src/main/vsdk/toolkit/media/solidTexture/TextureUtils.cpp
    src/main/vsdk/toolkit/media/solidTexture/from2d/ControlledRGBAImageHDRUncompressed.cpp
    src/main/vsdk/toolkit/media/solidTexture/from2d/ImageTexture.cpp
    src/main/vsdk/toolkit/media/solidTexture/from2d/SolidTextureCoordinateMapper.cpp
    src/main/vsdk/toolkit/media/solidTexture/procedural/BumpTextureFixture.cpp
    src/main/vsdk/toolkit/media/solidTexture/procedural/ColorTextureFixture.cpp
    src/main/vsdk/toolkit/media/solidTexture/procedural/ProceduralNoise.cpp
    src/main/vsdk/toolkit/media/RGBPixel.cpp
    src/main/vsdk/toolkit/media/RGBAPixel.cpp
    src/main/vsdk/toolkit/media/ShapeDescriptor.cpp
    src/main/vsdk/toolkit/media/RGBColorPalette.cpp
    src/main/vsdk/toolkit/media/RGBAColorPalette.cpp
    src/main/vsdk/toolkit/media/RGBProceduralColorPalette.cpp
    src/main/vsdk/toolkit/media/GrayScalePalette.cpp
    src/main/vsdk/toolkit/media/Image.cpp
    src/main/vsdk/toolkit/media/RGBImageUncompressed.cpp
    src/main/vsdk/toolkit/media/RGBImageFloatUncompressed.cpp
    src/main/vsdk/toolkit/media/RGBAImageUncompressed.cpp
    src/main/vsdk/toolkit/media/RGBAImageHDRUncompressed.cpp
    src/main/vsdk/toolkit/media/IndexedColorImageUncompressed.cpp
    src/main/vsdk/toolkit/media/IndexedColorImageHDRUncompressed.cpp
    src/main/vsdk/toolkit/media/RGBAImageCompressed.cpp
    src/main/vsdk/toolkit/media/ZBuffer.cpp
    src/main/vsdk/toolkit/media/NormalMap.cpp
    src/main/vsdk/toolkit/media/Calligraphic2DBuffer.cpp
    src/main/vsdk/toolkit/media/Calligraphic3DBuffer.cpp
    src/main/vsdk/toolkit/media/PrimitiveCountShapeDescriptor.cpp
    src/main/vsdk/toolkit/media/FourierShapeDescriptor.cpp
    src/main/vsdk/toolkit/media/GeometryMetadata.cpp
    src/main/vsdk/toolkit/environment/material/SimpleMaterial.cpp
    src/main/vsdk/toolkit/environment/material/MicroFacetedMaterial.cpp
    src/main/vsdk/toolkit/environment/material/ShadingType.cpp
    src/main/vsdk/toolkit/environment/material/RendererConfiguration.cpp
    src/main/vsdk/toolkit/environment/material/PhongLobe.cpp
    src/main/vsdk/toolkit/environment/material/PhongMaterial.cpp
    src/main/vsdk/toolkit/environment/material/ScatteringFrame.cpp
    src/main/vsdk/toolkit/environment/material/Texture.cpp
    src/main/vsdk/toolkit/processing/CurveModeler.cpp
    src/main/vsdk/toolkit/processing/ImageProcessing.cpp
    src/main/vsdk/toolkit/processing/BezierPatchTessellator.cpp
    src/main/vsdk/toolkit/processing/SolidBoundaryTessellationReport.cpp
    src/main/vsdk/toolkit/processing/SolidBoundaryTessellator.cpp
    src/main/vsdk/toolkit/environment/background/CubemapBackground.cpp
    src/main/vsdk/toolkit/environment/background/FixedBackground.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidOperator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/_PolyhedralBoundedSolidVertexNeighborhood.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperandAligner.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidInteriorOverlap.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fallbacks/_PolyhedralBoundedSolidIdNamespace.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/slicing/_PolyhedralBoundedSolidSplitter.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationContext.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_SetOperationTrace.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidFaceTriangulator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetNullEdgesConnector.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/_PolyhedralBoundedSolidSetFinisher.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/intersection/_PolyhedralBoundedSolidSetIntersector.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/_PolyhedralBoundedSolidSetOperator.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNeighborhoodClassifier.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetNonIntersectingClassifier.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexFace.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_PolyhedralBoundedSolidSetOperatorVertexVertex.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_SetOperationCurveRay.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/_SetOperationNeighborhood.cpp
    src/main/vsdk/toolkit/common/statistics/PolyhedralBoundedSolidStatistics.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/SimpleTestGeometryLibrary.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fixtures/CsgKurlanderBowlFixture.cpp
    src/main/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/validation/_PolyhedralBoundedSolidFaceValidator.cpp
    src/main/vsdk/toolkit/io/geometry/ParametricCurvePersistence.cpp
    src/main/vsdk/toolkit/io/geometry/ParametricBiCubicPatchPersistence.cpp
    src/main/vsdk/toolkit/io/image/RGBColorPalettePersistence.cpp
    src/main/org/w3c/dom/Node.cpp
    src/main/javax/xml/parsers/DocumentBuilder.cpp
    src/main/javax/xml/transform/Transformer.cpp
    src/main/vsdk/toolkit/gui/widget/Widget.cpp
    src/main/vsdk/toolkit/gui/widget/WidgetButtonGroup.cpp
    src/main/vsdk/toolkit/gui/widget/WidgetCommand.cpp
    src/main/vsdk/toolkit/gui/widget/WidgetDialog.cpp
    src/main/vsdk/toolkit/gui/widget/WidgetDialogElement.cpp
    src/main/vsdk/toolkit/gui/dialog/components/DialogFileFilter.cpp
    src/main/vsdk/toolkit/gui/dialog/components/DialogTreeNode.cpp
    src/main/vsdk/toolkit/gui/dialog/components/DialogTreeRows.cpp
    src/main/vsdk/toolkit/gui/dialog/runtime/DialogFormLayout.cpp
    src/main/vsdk/toolkit/gui/dialog/runtime/DialogSession.cpp
    src/main/jackson/databind/JsonNode.cpp
    src/main/jackson/databind/ObjectMapper.cpp
    src/main/vsdk/toolkit/gui/framebuffer/Framebuffer.cpp
    src/main/vsdk/toolkit/render/framebuffer/FramebufferGizmo2DDrawListRenderer.cpp
    src/main/vsdk/toolkit/render/gizmo/CameraControlGizmo3DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/Gizmo2DDrawList.cpp
    src/main/vsdk/toolkit/render/gizmo/Gizmo2DProjector.cpp
    src/main/vsdk/toolkit/render/gizmo/Gizmo3DDrawList.cpp
    src/main/vsdk/toolkit/render/gizmo/InfinitePlaneGizmo3DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/ReferenceFrameGizmo2DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/ReferenceFrameGizmo3DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/RotateGizmo3DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/ScaleGizmo3DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/TranslateGizmo3DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/InputGizmo2DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/RotateGizmo2DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/CameraControlGizmo2DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/ScaleGizmo2DPainter.cpp
    src/main/vsdk/toolkit/render/gizmo/TranslateGizmo2DPainter.cpp
    src/main/vsdk/toolkit/render/viewport/ViewportDecorationPainter.cpp
    src/main/vsdk/toolkit/render/feedback/ProgressMonitorPainter.cpp
    src/main/vsdk/toolkit/render/TriangleArrayBuilder.cpp
    src/main/vsdk/toolkit/render/CameraVolumePainter.cpp
    src/main/vsdk/toolkit/render/gizmo/LightGizmo3DPainter.cpp
    src/main/vsdk/toolkit/render/BoundingBoxPainter.cpp
    src/main/vsdk/toolkit/render/MatrixAxesPainter.cpp
    src/main/vsdk/toolkit/render/visualAnalytics/PercentageWheelWidgetPainter.cpp
    src/main/vsdk/toolkit/render/PolyhedralBoundedSolidDebugHUDPainter.cpp
    src/main/vsdk/toolkit/render/PolyhedralBoundedSolidDebugPainter.cpp
    src/main/vsdk/toolkit/render/Polygon2DPainter.cpp
    src/main/vsdk/toolkit/fixtures/SimpleCorridorSample.cpp
    src/main/vsdk/toolkit/render/Md2FrameBuilder.cpp
    src/main/vsdk/toolkit/render/GeometryTessellator.cpp
    src/main/vsdk/toolkit/render/MeshNormalLines.cpp
    src/main/vsdk/toolkit/render/TorusPainter.cpp
    src/main/vsdk/toolkit/render/stereo/AutoStereogramParameters.cpp
    src/main/vsdk/toolkit/render/stereo/StereoAnaglyphModel.cpp
    src/main/vsdk/toolkit/render/stereo/StereoChannel.cpp
    src/main/vsdk/toolkit/render/stereo/StereoWiggleSchedule.cpp
    src/main/vsdk/toolkit/render/ParametricCurvePainter.cpp
    src/main/vsdk/toolkit/render/PolyhedralBoundedSolidShading.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferMenuBar.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferMenuReader.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferPainter.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferSnapshot.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferTheme.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferWindowFrame.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferButton.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferDialog.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferDialogForm.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferFileDialog.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferImageView.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferLabel.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferList.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferText.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferTextField.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferToolBar.cpp
    src/main/vsdk/toolkit/gui/framebuffer/FramebufferSidePanel.cpp
    src/main/vsdk/toolkit/gui/widget/WidgetMenu.cpp
    src/main/vsdk/toolkit/gui/widget/WidgetMenuElement.cpp
    src/main/vsdk/toolkit/gui/widget/WidgetMenuItem.cpp
    src/main/vsdk/toolkit/gui/viewport/Viewport.cpp
    src/main/vsdk/toolkit/gui/viewport/ViewportElementScaler.cpp
    src/main/vsdk/toolkit/gui/viewport/ViewportSet.cpp
    src/main/vsdk/toolkit/gui/viewport/ViewportSetInteractionTechniques.cpp
    src/main/vsdk/toolkit/gui/viewport/ViewportInteractionTechniques.cpp
    src/main/vsdk/toolkit/gui/gizmo/GizmoSolidTessellator.cpp
    src/main/vsdk/toolkit/gui/gizmo/GizmoVertexArrayBuilder.cpp
    src/main/vsdk/toolkit/gui/gizmo/InputGizmo.cpp
    src/main/vsdk/toolkit/gui/gizmo/InputGizmoValueChangeRules.cpp
    src/main/vsdk/toolkit/gui/gizmo/ReferenceFrameGizmo.cpp
    src/main/vsdk/toolkit/gui/gizmo/TranslateGizmo.cpp
    src/main/vsdk/toolkit/gui/gizmo/TranslateGizmoInteractionTechnique.cpp
    src/main/vsdk/toolkit/gui/gizmo/RotateGizmo.cpp
    src/main/vsdk/toolkit/gui/gizmo/RotateGizmoInteractionTechnique.cpp
    src/main/vsdk/toolkit/gui/gizmo/CameraControlGizmo.cpp
    src/main/vsdk/toolkit/gui/gizmo/CameraControlGizmoAnimation.cpp
    src/main/vsdk/toolkit/gui/gizmo/CameraControlGizmoInteractionTechnique.cpp
    src/main/vsdk/toolkit/gui/gizmo/ScaleGizmo.cpp
    src/main/vsdk/toolkit/gui/gizmo/ScaleGizmoInteractionTechnique.cpp
)

if(WITH_FREETYPE)
    list(APPEND VITRAL_BASE_SOURCES
        src/main/vsdk/toolkit/io/geometry/Freetype2FontReader.cpp)
endif()

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  set_source_files_properties(
    src/main/vsdk/toolkit/common/numerics/FloatingInterval.cpp
    src/main/vsdk/toolkit/environment/scene/AffineToleranceMap.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgExactArithmetic.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgDyadic.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgDyadicTransform.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgDyadicSolid.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgExactPlane.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgExactTransform.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgExactQuadric.cpp
    src/main/vsdk/toolkit/environment/scene/csg/CsgSolidEquivalence.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/QuadraticInteriorBound.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidMinimumDistance.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDualBound.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistanceBounds.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Sphere.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/Box.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/PlanarHalfSpace.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/QuadricSurface.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/ImplicitSolid.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/PolynomialSurface.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/BlobComponent.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/BlobSolid.cpp
    src/main/vsdk/toolkit/environment/geometry/volume/HeightFieldSolid.cpp
    src/main/vsdk/toolkit/environment/scene/SceneSolid.cpp
    src/main/vsdk/toolkit/environment/scene/SimpleBody.cpp
    src/main/vsdk/toolkit/environment/geometry/element/GeometryBounds.cpp
    src/main/vsdk/toolkit/environment/geometry/element/PlanarFace.cpp
    src/main/java/lang/Double.cpp
    PROPERTIES COMPILE_OPTIONS "-fno-fast-math;-ffp-contract=off")
  # Without semantic interposition, PlanarFace's ray kernel (rayHit and the
  # functions it calls) is inlined inside the file instead of called through
  # the PLT of the shared library; this changes no arithmetic. Mach-O (macOS)
  # has no interposition of this kind, and clang ignores the flag there
  if(NOT APPLE)
    set_property(SOURCE src/main/vsdk/toolkit/environment/geometry/element/PlanarFace.cpp
      APPEND PROPERTY COMPILE_OPTIONS "-fno-semantic-interposition")
  endif()
endif()
add_library(vitral_base SHARED ${VITRAL_BASE_SOURCES})

# java::Thread runs over std::thread
find_package(Threads REQUIRED)
target_link_libraries(vitral_base PUBLIC Threads::Threads)

target_include_directories(vitral_base PUBLIC src src/main)

# Floating point parity with the Java port: Java never fuses a*b+c into a
# single fused multiply-add, while compilers do by default on some targets
# (e.g. clang on arm64). A fused operation rounds differently in the last
# bits, which changes exact comparisons (e.g. the null edges sort of the
# boolean set operations). PUBLIC because inline header math (Vector3Dd)
# is compiled in the client targets too.
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(vitral_base PUBLIC -ffp-contract=off)
endif()

# The library carries the ray tracing hot paths (solvers, noise, patches,
# height fields), so it must be optimized like its clients. PRIVATE: clients
# choose their own level. Without this, a client that adds base/ as a
# subdirectory without CMAKE_BUILD_TYPE compiles the library with no -O flag.
target_compile_options(vitral_base PRIVATE -O3)

# Link optional libraries and set compile definitions
if(WITH_JPEG)
    target_include_directories(vitral_base PRIVATE ${JPEG_INCLUDE_DIR})
    target_link_libraries(vitral_base PRIVATE ${JPEG_LIBRARIES})
    target_compile_definitions(vitral_base PRIVATE VITRAL_WITH_JPEG)
    message(STATUS "JPEG support enabled: ${JPEG_LIBRARIES}")
endif()

if(WITH_FREETYPE)
    target_link_libraries(vitral_base PRIVATE Freetype::Freetype)
    target_compile_definitions(vitral_base PUBLIC VITRAL_WITH_FREETYPE)
    message(STATUS "FreeType support enabled: ${FREETYPE_LIBRARIES}")
endif()

if(WITH_PNG)
    target_include_directories(vitral_base PRIVATE ${PNG_INCLUDE_DIR})
    target_link_libraries(vitral_base PRIVATE ${PNG_LIBRARIES})
    target_compile_definitions(vitral_base PRIVATE VITRAL_WITH_PNG)
    message(STATUS "PNG support enabled: ${PNG_LIBRARIES}")
endif()

if(WITH_POSIX_THREADS)
    target_compile_definitions(vitral_base PUBLIC VITRAL_WITH_POSIX_THREADS)
    target_link_libraries(vitral_base PUBLIC pthread)
endif()

# Coverage build (GCC or Clang), see cpp/scripts/coverage.sh. PUBLIC, so
# adapters linked to base and inline code used by tests are counted too.
option(VITRAL_COVERAGE "Instrument base and its linked adapters/tests for gcov" OFF)
if(VITRAL_COVERAGE)
    target_compile_options(vitral_base PUBLIC --coverage -O0)
    target_link_libraries(vitral_base PUBLIC --coverage)
endif()

option(VITRAL_BUILD_TESTS "Build tests" ON)
if(VITRAL_BUILD_TESTS)
  include(CTest)
  enable_testing()

  include(FetchContent)
  set(_gtest_url "https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip")
  if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.24")
    FetchContent_Declare(
      googletest
      URL "${_gtest_url}"
      DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
  else()
    FetchContent_Declare(
      googletest
      URL "${_gtest_url}"
    )
  endif()
  set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
  FetchContent_MakeAvailable(googletest)

  # Test support (oracles, fixtures, fuzz drivers), shared by the default
  # and the slow test executables
  set(VITRAL_BASE_TEST_SUPPORT_SOURCES
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanCompositeOracleFuzz.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanContactPairs.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanOracleFuzz.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanVolumeIdentityFuzz.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CellSolid.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CompositeShapeOracle.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgSampleCorpusFixtures.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/NearDegenerateBooleanFuzz.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidTestFixtures.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidVolumeOracle.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PrismFixtures.cpp
  )
  add_executable(vitral_base_tests
    src/test/vsdk/toolkit/common/linealAlgebra/ComplexTest.cpp
    src/test/vsdk/toolkit/environment/background/CubemapBackgroundTest.cpp
    src/test/java/io/BufferedReaderTest.cpp
    src/test/java/io/ByteArrayStreamsTest.cpp
    src/test/java/io/PrintWriterTest.cpp
    src/test/java/io/RandomAccessFileTest.cpp
    src/test/java/lang/DoubleTest.cpp
    src/test/java/lang/JavaEmulationTest.cpp
    src/test/java/lang/ProcessBuilderTest.cpp
    src/test/java/lang/StringBuilderTest.cpp
    src/test/java/lang/StringTest.cpp
    src/test/java/lang/ThreadTest.cpp
    src/test/java/net/DatagramSocketTest.cpp
    src/test/java/nio/file/FilesTest.cpp
    src/test/java/util/ArrayListTest.cpp
    src/test/java/util/FormatterTest.cpp
    src/test/java/util/HashMapTest.cpp
    src/test/java/util/JdkCollectionsApiTest.cpp
    src/test/java/util/JdkQueuesApiTest.cpp
    src/test/java/util/ObjectsTest.cpp
    src/test/java/util/TreeMapTest.cpp
    src/test/java/util/TreeSetTest.cpp
    src/test/java/util/concurrent/locks/ReentrantLockTest.cpp
    src/test/java/util/regex/PatternTest.cpp
    src/test/vsdk/toolkit/common/EntityTest.cpp
    src/test/vsdk/toolkit/common/color/toneMapping/ToneMapTest.cpp
    src/test/vsdk/toolkit/common/dataStructures/CircularArrayListTest.cpp
    src/test/vsdk/toolkit/common/dataStructures/KDTreeTest.cpp
    src/test/vsdk/toolkit/common/linealAlgebra/Matrix2x2Test.cpp
    src/test/vsdk/toolkit/common/linealAlgebra/Matrix4x4dTest.cpp
    src/test/vsdk/toolkit/common/linealAlgebra/Matrix4x4fTest.cpp
    src/test/vsdk/toolkit/common/linealAlgebra/MatrixNxMTest.cpp
    src/test/vsdk/toolkit/common/linealAlgebra/QuaterniondTest.cpp
    src/test/vsdk/toolkit/common/linealAlgebra/QuaternionfTest.cpp
    src/test/vsdk/toolkit/common/linealAlgebra/Vector2DdTest.cpp
    src/test/vsdk/toolkit/common/linealAlgebra/Vector2DfTest.cpp
    src/test/vsdk/toolkit/common/linealAlgebra/Vector3DdTest.cpp
    src/test/vsdk/toolkit/common/linealAlgebra/Vector3DfTest.cpp
    src/test/vsdk/toolkit/common/linealAlgebra/Vector4DdTest.cpp
    src/test/vsdk/toolkit/common/linealAlgebra/Vector4DfTest.cpp
    src/test/vsdk/toolkit/common/linealAlgebra/processing/LinearAlgebraEngineTest.cpp
    src/test/vsdk/toolkit/common/numerics/FloatingIntervalTest.cpp
    src/test/vsdk/toolkit/common/statistics/RaytraceStatisticsTest.cpp
    src/test/vsdk/toolkit/common/statistics/RenderRayStatisticsTest.cpp
    src/test/vsdk/toolkit/common/symbolicAlgebra/AlgebraicExpressionTest.cpp
    src/test/vsdk/toolkit/environment/background/FixedBackgroundTest.cpp
    src/test/vsdk/toolkit/environment/camera/CameraProjectionTest.cpp
    src/test/vsdk/toolkit/environment/camera/CameraRaySamplerTest.cpp
    src/test/vsdk/toolkit/environment/camera/CameraTest.cpp
    src/test/vsdk/toolkit/environment/geometry/curve/ParametricCurveTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/genericPolygonClipper/WeilerAthertonPolygonClipperTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/earClipping/EarClippingTriangulatorTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/monotoneDecomposition/MonotoneDecompositionTriangulatorTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/VoxelizationTest.cpp
    src/test/vsdk/toolkit/environment/geometry/GeometryTest.cpp
    src/test/vsdk/toolkit/environment/geometry/GeometryWorkspaceTestWorker.cpp
    src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBinHierarchyTest.cpp
    src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AabbBoundingVolumeTest.cpp
    src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/AxisAlignedBoundingBoxTest.cpp
    src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahHierarchyTest.cpp
    src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahInstanceHierarchyTest.cpp
    src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/BinnedSahTriangleHierarchyTest.cpp
    src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/GridTriangleHierarchyTest.cpp
    src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/RaySlabReciprocalsTest.cpp
    src/test/vsdk/toolkit/environment/geometry/boundingVolumeHierarchy/TriangleMeshAccelerationMethodTest.cpp
    src/test/vsdk/toolkit/environment/geometry/element/GeometryBoundsTest.cpp
    src/test/vsdk/toolkit/environment/geometry/element/PlanarFaceTest.cpp
    src/test/vsdk/toolkit/environment/geometry/element/RayCrossingTest.cpp
    src/test/vsdk/toolkit/environment/geometry/element/RayCrossingTestCollector.cpp
    src/test/vsdk/toolkit/environment/geometry/element/RayHitTest.cpp
    src/test/vsdk/toolkit/environment/geometry/element/RaySolidClassificationTest.cpp
    src/test/vsdk/toolkit/environment/geometry/element/RayTest.cpp
    src/test/vsdk/toolkit/environment/geometry/element/TriangleTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonMeasurer.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTestFiles.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/PolygonTriangulatorTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/basicTriangulationRoutines/planar/PlanarGeometryTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polygonTriangulation/delaunayRefinement/TreapTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanCellSolidsTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanCompositeOracleFuzzGateTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanContactPairsOracleTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanVolumeIdentityFuzzGateTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanVolumeOracleTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleansFromReferenceObjectPairsTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgKurlanderBowlAllMotifsRegressionTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgKurlanderBowlFirstStarRegressionTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/LaminaPolicyTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/NearDegenerateBooleanFuzzGateTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModelerTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SetOpContractTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SetOpDeterminismTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SetOpReentrancyTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SetOpResultPathTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/SetOpWholeShellTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/PolyhedralBoundedSolidSetOperandAlignerTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/SetOperationTraceTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/NeighborhoodClassifierCoplanarContactTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/PolyhedralBoundedSolidInteriorOverlapTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/classification/PolyhedralBoundedSolidSetNonIntersectingClassifierTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/intersection/SetIntersectorContactsTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/FaceTriangulatorTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/PolyhedralBoundedSolidSetConnectFinishTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/SetOpConnectNoLooseInvariantTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/SetOpConnectRingInvariantTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/booleans/topology/SetOpFinishInvariantsTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/fallbacks/PolyhedralBoundedSolidIdNamespaceTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/slicing/PolyhedralBoundedSolidSplitterDegeneratePlaneTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/slicing/PolyhedralBoundedSolidSplitterMantylaRegressionTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/slicing/SplitterGeneralPlaneOracleFuzzTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/slicing/SplitterOracleFuzzTest.cpp
    src/test/vsdk/toolkit/environment/geometry/spatialIndex/GridSpatialIndexTest.cpp
    src/test/vsdk/toolkit/environment/geometry/spatialIndex/SpatialIndexTest.cpp
    src/test/vsdk/toolkit/environment/geometry/surface/InfinitePlaneEquationTest.cpp
    src/test/vsdk/toolkit/environment/geometry/surface/InfinitePlaneTest.cpp
    src/test/vsdk/toolkit/environment/geometry/surface/ParametricBiCubicPatchTest.cpp
    src/test/vsdk/toolkit/environment/geometry/surface/SubdividedBezierPatchTest.cpp
    src/test/vsdk/toolkit/environment/geometry/surface/TriangleMeshEditionTest.cpp
    src/test/vsdk/toolkit/environment/geometry/surface/TriangleMeshGroupTest.cpp
    src/test/vsdk/toolkit/environment/geometry/surface/TriangleMeshSurfaceDataTest.cpp
    src/test/vsdk/toolkit/environment/geometry/surface/TriangleMeshTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistanceBoundsTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidDistanceTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/AffineEllipsoidMinimumDistanceTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/ArrowTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/BlobSolidTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/BoxConeContainmentTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/BoxTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/BrepExportVariantsTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/ConeTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/HeightFieldSolidTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/HeightFieldTestFactory.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/ImplicitSolidTestFactory.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/PlanarHalfSpaceTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperatorsRejectionTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/PolynomialSurfaceTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/PrismTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/QuadricRayExpansionTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/QuadricSurfaceTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/SphereTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/TubeTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/VoxelVolumePositionTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/VoxelVolumeTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/EulerOperatorSequenceFuzzTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperatorsEdgeCasesTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidEulerOperatorsTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidFaceGeometryTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidPredicatesTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStrictContactsTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidStructuralCopyTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/PolyhedralBoundedSolidTopologyEditingTest.cpp
    src/test/vsdk/toolkit/environment/geometry/volume/polyhedralBoundedSolid/ValidationDoesNotModifyTest.cpp
    src/test/vsdk/toolkit/environment/material/MicroFacetedMaterialTest.cpp
    src/test/vsdk/toolkit/environment/material/PhongLobeTest.cpp
    src/test/vsdk/toolkit/environment/material/PhongMaterialTest.cpp
    src/test/vsdk/toolkit/environment/material/RendererConfigurationTest.cpp
    src/test/vsdk/toolkit/environment/material/ScatteringComponentTest.cpp
    src/test/vsdk/toolkit/environment/material/ScatteringFrameTest.cpp
    src/test/vsdk/toolkit/environment/material/TextureTest.cpp
    src/test/vsdk/toolkit/environment/scene/AffinePlacementTest.cpp
    src/test/vsdk/toolkit/environment/scene/AffineToleranceMapTest.cpp
    src/test/vsdk/toolkit/environment/scene/SimpleBodyGroupTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CertifiedContainmentTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/ConservativeBoundsTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgBodyOperandTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgBodyTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgCrossingMembershipFilterTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgCycleTestOperand.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgDyadicTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgExactArithmeticTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgExactQuadricTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgMembershipRuleTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgOpaqueTestExpression.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgPlacedExpressionTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgPointAttributionTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgPointClassificationTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgPointProofTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgPointWitnessTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgPointWorkspaceTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgPolicyTestOperand.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgPolicyTestTree.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgRayEventQueryTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgRayLeafQueryTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgRayWorkspaceTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgRothRayClassifierTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgSegmentClassificationTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgSolidEquivalenceTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgStructureTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgTestOperand.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgTreeTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/CsgVersionStampTest.cpp
    src/test/vsdk/toolkit/environment/scene/csg/UncertifiedTestBody.cpp
    src/test/vsdk/toolkit/gui/CameraControllerAquynzaTest.cpp
    src/test/vsdk/toolkit/gui/CameraControllerBlenderTest.cpp
    src/test/vsdk/toolkit/gui/CameraControllerGoogleEarthTest.cpp
    src/test/vsdk/toolkit/gui/CameraControllerInteractionTest.cpp
    src/test/vsdk/toolkit/gui/CameraControllerOrbiterTest.cpp
    src/test/vsdk/toolkit/gui/controllers/GuiViewerCommandFilePollerTest.cpp
    src/test/vsdk/toolkit/gui/controllers/GuiViewerCommandQueueTest.cpp
    src/test/vsdk/toolkit/gui/controllers/GuiViewerCommandTest.cpp
    src/test/vsdk/toolkit/gui/controllers/GuiViewerControllerTest.cpp
    src/test/vsdk/toolkit/gui/viewer/md2/Md2ViewerElementPathTest.cpp
    src/test/vsdk/toolkit/gui/viewer/md2/Md2ViewerSelectionGeometryTest.cpp
    src/test/vsdk/toolkit/gui/KeyEventTest.cpp
    src/test/vsdk/toolkit/gui/HudIconTest.cpp
    src/test/vsdk/toolkit/gui/TextVisualConfigurationTest.cpp
    src/test/vsdk/toolkit/gui/ViewportWindowTest.cpp
    src/test/vsdk/toolkit/gui/ViewportWindowSetManagerTest.cpp
    src/test/vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidgetTest.cpp
    src/test/vsdk/toolkit/gui/visualAnalytics/PercentageWheelWidgetControllerTest.cpp
    src/test/vsdk/toolkit/gui/visualAnalytics/VisualDoubleVariableTest.cpp
    src/test/vsdk/toolkit/gui/visualAnalytics/VisualVariableSetTest.cpp
    src/test/vsdk/toolkit/gui/RendererConfigurationControllerTest.cpp
    src/test/vsdk/toolkit/gui/dialog/components/DialogFileFilterTest.cpp
    src/test/vsdk/toolkit/gui/dialog/components/DialogTreeNodeTest.cpp
    src/test/vsdk/toolkit/gui/dialog/components/DialogTreeRowsTest.cpp
    src/test/vsdk/toolkit/gui/dialog/runtime/DialogFormLayoutTest.cpp
    src/test/vsdk/toolkit/gui/dialog/runtime/DialogSessionTest.cpp
    src/test/vsdk/toolkit/gui/editor/GenericEditorTest.cpp
    src/test/vsdk/toolkit/gui/gizmo/CameraControlGizmoTest.cpp
    src/test/vsdk/toolkit/gui/gizmo/RayGizmoPresentationTest.cpp
    src/test/vsdk/toolkit/gui/gizmo/RayGizmoRollIndicatorTest.cpp
    src/test/vsdk/toolkit/gui/gizmo/RayGizmoViewThicknessTest.cpp
    src/test/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceEventTest.cpp
    src/test/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceGizmoMapperTest.cpp
    src/test/vsdk/toolkit/gui/tangibleInterfaces/TangibleInterfaceNetworkClientTest.cpp
    src/test/vsdk/toolkit/gui/widget/WidgetCommandTest.cpp
    src/test/vsdk/toolkit/gui/widget/WidgetDialogTest.cpp
    src/test/vsdk/toolkit/gui/widget/WidgetMenuTest.cpp
    src/test/vsdk/toolkit/gui/widget/WidgetTest.cpp
    src/test/vsdk/toolkit/gui/widget/variable/WidgetVariableTest.cpp
    src/test/vsdk/toolkit/gui/viewport/ViewportSetRenderModesTest.cpp
    src/test/vsdk/toolkit/io/FileLocatorTest.cpp
    src/test/vsdk/toolkit/io/FilePersistenceElementTest.cpp
    src/test/vsdk/toolkit/io/PersistenceElementContractTest.cpp
    src/test/vsdk/toolkit/io/MonitoredPersistenceElementTest.cpp
    src/test/vsdk/toolkit/io/geometry/Md2PersistenceTest.cpp
    src/test/vsdk/toolkit/io/geometry/Reader3dsTest.cpp
    src/test/vsdk/toolkit/io/geometry/EnvironmentPersistenceTest.cpp
    src/test/vsdk/toolkit/io/geometry/Freetype2FontReaderTest.cpp
    src/test/vsdk/toolkit/io/geometry/ReaderAltimetryTest.cpp
    src/test/vsdk/toolkit/io/geometry/ReaderMitSceneTest.cpp
    src/test/vsdk/toolkit/io/geometry/ReaderObjTest.cpp
    src/test/vsdk/toolkit/io/geometry/WriterObjTest.cpp
    src/test/vsdk/toolkit/io/geometry/ParametricCurvePersistenceTest.cpp
    src/test/vsdk/toolkit/io/geometry/ParametricBiCubicPatchPersistenceTest.cpp
    src/test/vsdk/toolkit/io/geometry/ReaderPlyTest.cpp
    src/test/vsdk/toolkit/io/geometry/stepCad/reader/_StepTokenizerTest.cpp
    src/test/vsdk/toolkit/io/geometry/stl/StlWriterTest.cpp
    src/test/vsdk/toolkit/io/gui/DialogPersistenceTest.cpp
    src/test/vsdk/toolkit/io/gui/GuiPersistenceTest.cpp
    src/test/vsdk/toolkit/io/image/ImagePersistenceRgbeTest.cpp
    src/test/vsdk/toolkit/io/image/ImagePersistenceTest.cpp
    src/test/vsdk/toolkit/io/image/RGBColorPalettePersistenceTest.cpp
    src/test/vsdk/toolkit/io/wrapper/Matrix2x2PrinterTest.cpp
    src/test/vsdk/toolkit/io/wrapper/FileUncompressWrapperTest.cpp
    src/test/vsdk/toolkit/media/GrayScalePaletteTest.cpp
    src/test/vsdk/toolkit/media/ImageTest.cpp
    src/test/vsdk/toolkit/media/IndexedColorImageUncompressedTest.cpp
    src/test/vsdk/toolkit/media/NormalMapTest.cpp
    src/test/vsdk/toolkit/media/NormalMapTextureTest.cpp
    src/test/vsdk/toolkit/media/RGBAImageCompressedTest.cpp
    src/test/vsdk/toolkit/media/RGBColorPaletteTest.cpp
    src/test/vsdk/toolkit/media/RGBImageFloatUncompressedTest.cpp
    src/test/vsdk/toolkit/media/ZBufferTest.cpp
    src/test/vsdk/toolkit/media/solidTexture/TextureUtilsTest.cpp
    src/test/vsdk/toolkit/media/solidTexture/from2d/ImageTextureTest.cpp
    src/test/vsdk/toolkit/media/solidTexture/from2d/SolidTextureCoordinateMapperTest.cpp
    src/test/vsdk/toolkit/numericalAnalysis/polynomial/CubicSolverTest.cpp
    src/test/vsdk/toolkit/numericalAnalysis/polynomial/PolynomialSolverTest.cpp
    src/test/vsdk/toolkit/numericalAnalysis/polynomial/QuadraticSolverTest.cpp
    src/test/vsdk/toolkit/numericalAnalysis/polynomial/QuarticSolverTest.cpp
    src/test/vsdk/toolkit/processing/BezierPatchTessellatorTest.cpp
    src/test/vsdk/toolkit/processing/ComputationalGeometryTest.cpp
    src/test/vsdk/toolkit/processing/ImageProcessingTest.cpp
    src/test/vsdk/toolkit/processing/SolidBoundaryTessellatorTest.cpp
    src/test/vsdk/toolkit/processing/TessellationMeshCheck.cpp
    src/test/vsdk/toolkit/render/hiddenLine/ParallelHiddenLineRendererTest.cpp
    src/test/vsdk/toolkit/render/hiddenLine/WireframeRendererTest.cpp
    src/test/vsdk/toolkit/render/ClipSpaceLineProjectorTest.cpp
    src/test/vsdk/toolkit/render/CurvedArrowOverPlaneBuilderTest.cpp
    src/test/vsdk/toolkit/render/HomogeneousClipperTest.cpp
    src/test/vsdk/toolkit/render/LabelImageCacheTest.cpp
    src/test/vsdk/toolkit/render/LabelImageComposerTest.cpp
    src/test/vsdk/toolkit/render/SpherePolyhedralCacheTest.cpp
    src/test/vsdk/toolkit/render/ThickLineTessellatorTest.cpp
    src/test/vsdk/toolkit/render/gizmo/CameraControlGizmo2DPainterTest.cpp
    src/test/vsdk/toolkit/render/gizmo/CameraControlGizmo3DPainterTest.cpp
    src/test/vsdk/toolkit/render/gizmo/Gizmo3DDrawListTest.cpp
    src/test/vsdk/toolkit/render/gizmo/InfinitePlaneGizmo3DPainterTest.cpp
    src/test/vsdk/toolkit/render/gizmo/ReferenceFrameGizmo2DPainterTest.cpp
    src/test/vsdk/toolkit/render/gizmo/RotateGizmo3DPainterTest.cpp
    src/test/vsdk/toolkit/render/gizmo/ScaleGizmo3DPainterTest.cpp
    src/test/vsdk/toolkit/render/gizmo/TranslateGizmo3DPainterTest.cpp
    src/test/vsdk/toolkit/render/viewport/ViewportDecorationPainterTest.cpp
    src/test/vsdk/toolkit/render/feedback/ProgressMonitorPainterTest.cpp
    src/test/vsdk/toolkit/render/TriangleArrayBuilderTest.cpp
    src/test/vsdk/toolkit/render/CameraVolumePainterTest.cpp
    src/test/vsdk/toolkit/render/gizmo/LightGizmo3DPainterTest.cpp
    src/test/vsdk/toolkit/render/BoundingBoxPainterTest.cpp
    src/test/vsdk/toolkit/render/MatrixAxesPainterTest.cpp
    src/test/vsdk/toolkit/render/SelectionCornersTest.cpp
    src/test/vsdk/toolkit/render/visualAnalytics/PercentageWheelWidgetPainterTest.cpp
    src/test/vsdk/toolkit/render/PolyhedralBoundedSolidDebugHUDPainterTest.cpp
    src/test/vsdk/toolkit/render/PolyhedralBoundedSolidDebugPainterTest.cpp
    src/test/vsdk/toolkit/render/Polygon2DPainterTest.cpp
    src/test/vsdk/toolkit/fixtures/SimpleCorridorSampleTest.cpp
    src/test/vsdk/toolkit/render/Md2FrameBuilderTest.cpp
    src/test/vsdk/toolkit/render/GeometryTessellatorTest.cpp
    src/test/vsdk/toolkit/render/MeshNormalLinesTest.cpp
    src/test/vsdk/toolkit/render/TorusPainterTest.cpp
    src/test/vsdk/toolkit/render/stereo/AutoStereogramParametersTest.cpp
    src/test/vsdk/toolkit/render/stereo/StereoAnaglyphModelTest.cpp
    src/test/vsdk/toolkit/render/stereo/StereoChannelTest.cpp
    src/test/vsdk/toolkit/render/stereo/StereoWiggleScheduleTest.cpp
    src/test/vsdk/toolkit/render/ParametricCurvePainterTest.cpp
    src/test/vsdk/toolkit/render/PolyhedralBoundedSolidShadingTest.cpp
    src/test/vsdk/toolkit/render/hiddenSurface/HiddenSurfaceRendererTest.cpp
    src/test/vsdk/toolkit/render/raytracing/ParallelRaytracerStressTest.cpp
    src/test/vsdk/toolkit/render/raytracing/ParallelRaytracerTest.cpp
    src/test/vsdk/toolkit/render/raytracing/RaytracerDepthBufferTest.cpp
    src/test/vsdk/toolkit/render/raytracing/RefractionRenderTest.cpp
    src/test/vsdk/toolkit/render/raytracing/SnellRefractionTest.cpp
    src/test/vsdk/toolkit/render/shaders/ShadowTransmittanceTest.cpp
    ${VITRAL_BASE_TEST_SUPPORT_SOURCES}
  )
  target_link_libraries(vitral_base_tests PRIVATE vitral_base GTest::gtest_main)
  # The test tree mirrors src/main; its support headers are included by their
  # path from src/test
  target_include_directories(vitral_base_tests PRIVATE src/test)
  # Repository root, for the test data under `etc/` (fonts)
  target_compile_definitions(vitral_base_tests PRIVATE
      VITRAL_REPOSITORY_ROOT="${CMAKE_CURRENT_LIST_DIR}/../..")
  # Tests that read JPEG files (cubemap faces) need the optional decoder.
  if(WITH_JPEG)
    target_compile_definitions(vitral_base_tests PRIVATE VITRAL_WITH_JPEG)
  endif()
  # Tests that write PNG files fail, and are not skipped, when it is built in.
  if(WITH_PNG)
    target_compile_definitions(vitral_base_tests PRIVATE VITRAL_WITH_PNG)
  endif()
  include(GoogleTest)
  gtest_discover_tests(vitral_base_tests DISCOVERY_TIMEOUT 60)

  # Slow tests (Java `@Tag("slow")`, excluded from Gradle's `test` task and
  # run by `slowTest`). Always built; registered with ctest, with the label
  # `slow`, only when VITRAL_SLOW_TESTS is ON, so the default ctest run stays
  # fast. See `cpp/scripts/testAllWithSlowCases.sh`.
  option(VITRAL_SLOW_TESTS "Register the slow tests with ctest" OFF)
  add_executable(vitral_base_slow_tests
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/BooleanOracleFuzzGateTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/CsgKurlanderBowlFullModelTest.cpp
    src/test/vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/RigidMotionInvarianceGateTest.cpp
    ${VITRAL_BASE_TEST_SUPPORT_SOURCES}
  )
  target_link_libraries(vitral_base_slow_tests PRIVATE vitral_base GTest::gtest_main)
  target_include_directories(vitral_base_slow_tests PRIVATE src/test)
  if(VITRAL_SLOW_TESTS)
    gtest_discover_tests(vitral_base_slow_tests DISCOVERY_TIMEOUT 60
      PROPERTIES LABELS slow)
  endif()
endif()

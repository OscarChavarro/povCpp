# Performance Analysis: why the render gate went from 60 s to 122 s

This document explains, with measurements, why `scripts/renderAll.sh` took
about 60 s on the early commits of this repository and takes about 122 s at
`a0a567ce`. It covers ray tracing only (intersection, CSG, traversal, shading
support code). Parsing and persistence of the `.pov` language are out of scope
and do not affect the numbers: parsing `drums.pov` takes 0.04 s of a 124 s
render.

## 1. Summary

1. **The 60 s and the 122 s are both the time of one scene, `drums.pov`.**
   `renderAll.sh` launches the 108 scenes in parallel, so its wall time is the
   slowest scene. Everything said about "the gate time" is a statement about
   `drums.pov`: nested transformed composites of quadric/plane CSG, nine light
   sources, reflections.
2. **On `drums.pov` the renderer does the same work with 1.84x the
   instructions.** Rays traced, shadow tests and quadric tests are unchanged
   within 2%; plane tests actually dropped 7.3x. The extra time is not more
   geometry work, it is more machinery around each geometry test. Instructions
   went from 33.0 G to 60.6 G (320x200), instructions per cycle fell from 2.59
   to 2.39, and the product is the observed 2.0x.
3. **The extra instructions have four structural sources**, in order of size
   (section 4):
   - annotated 176-byte intersection candidates and the large baked records
     they are built from (about 45% of the increase),
   - CSG evaluated by a layered plan interpreter instead of one flat loop
     (about 29%),
   - geometry that no longer lives in the ray's coordinate frame, so rays are
     cloned and transformed and the quadric ray products are recomputed per
     operand (about 17%, plus part of the first item),
   - a deeper object/composite traversal with bounding, clipping and
     finalization stages per body (about 16%),
   - partly offset by the savings of the compiled CSG plans (about -8%).
4. **Half of the slowdown predates the baked scene.** The object-oriented
   refactor of June (same algorithm, same tests) took `drums.pov` from 33.0 G
   to 48.5 G instructions. The baked-scene rebuild then recovered correctness
   after the transform decoupling and ended at 60.6 G.
5. **A second, larger cost is invisible in the gate time: the VITRAL library
   is compiled without optimization.** `vitral_base` has never been given an
   `-O` flag, so every piece of code moved into it dropped from `-O3` to
   `-O0`. `drums.pov` barely touches it (2.6%), but the suite's total CPU time
   went from 518 s to 1455 s (2.8x), and compiling the library with `-O3`
   brings that to 1120 s with byte-identical images (section 5).

## 2. What was measured

All numbers come from rebuilding historical commits from `git archive` and
running them on the same machine (72 hardware threads) in one session.

| Measurement | Tool | Use |
| --- | --- | --- |
| Gate wall time per commit, 430 commits | `../povrayTimes.csv` | Timeline |
| Per-scene CPU time, 14 milestone commits, 1280x800 | `renderAll.sh` with `/usr/bin/time` around each scene | Which scenes changed |
| `drums.pov` 320x200: instructions, cycles, flat profile | `perf stat`, `perf record` | Cost per milestone |
| `drums.pov` 160x100: exact instruction counts per source line | `valgrind --tool=callgrind` | Attribution by concern |

Per-scene CPU times were taken while all 108 scenes ran together, as the gate
does, so they carry a few percent of noise from core sharing. Instruction
counts are exact and load-independent; the analysis relies on them.

Commits are named by short hash; `seq` is the position in
`../povrayTimes.csv`. The reference "fast" build is `4c049b8` (seq 192), the
last commit of the 60 s plateau.

`doc/performanceNotes.md` compares against a different, later baseline
(85 s). This document goes back to the original 60 s.

## 3. Timeline of `drums.pov`

Gate wall time is from the CSV (1280x800). Instructions are for one
`drums.pov` render at 320x200.

| seq | Gate | Instr. | Commit that starts the interval | What changed in the hot path |
| --- | ---: | ---: | --- | --- |
| 1-192 | 56-63 s | 33.0 G | (original code) | Baseline. Transient spikes at 49-52, 124, 127-134 were fixed by the next commits. |
| 193-195 | 71 s | 37.9 G | `8c9ea9e` Decoupling pool from priority queue | Hand-written heap replaced by generic `java::PriorityQueue`; queue cost +74%. |
| 196-202 | 79 s | 39.3 G | `c8a0941` Geometry lists using ArrayList | Linked lists replaced by `ArrayList` indexing; CSG loop cost +23%. |
| 203-208 | 95 s | 47.6 G | `3e1fb0c` Geometry decoupling, part 3 | `TranslatedBody` wrapper around every geometry rescans the queue to restamp each crossing with its owner. |
| 209-229 | 88 s | 41.7 G | `25086b9` Performance improvements | Wrapper removed; owner passed down instead. |
| 230-336 | 93-98 s | 48.5 G | (gradual) immutability, globals removal, `-parallel` | Candidate grows from 48 to 96 bytes; queue pool becomes per-task. |
| 337-342 | 88 s | 45.8 G | `8b864f8` Architecture revisited | Less dispatch in body traversal. |
| 343-348 | 134-373 s | - | `94cfbc7`, `2333896` Decoupling TransformedGeometry | Transforms leave the geometry: every body and every CSG operand copies the whole ray. |
| 349-405 | 498 to 114 s | - | `6073494` (gate red, 48-53 failures) | Baking dispatcher removed; "Performance review" 1-28 rebuild it as the baked scene. |
| 406-416 | 114-122 s | 60.2 G | `1b01976`, `b2fd079` | Gate green again; baked records extracted to classes (+8 s). |
| 417-430 | 111-126 s | 60.6 G | `b5293b2e` VITRAL 1.4 sync and geometry migration | Flat for `drums.pov`. |

The work performed did not grow. Statistics printed by the renderer for
`drums.pov` at 320x200:

| Counter | seq 192 | `a0a567ce` |
| --- | ---: | ---: |
| Rays traced | 141,879 | 141,823 |
| Shadow ray tests | 6.16 M | 6.51 M |
| Quadric tests | 68.8 M | 67.7 M |
| Plane tests | 91.2 M | 12.4 M |
| Instructions | 33.0 G | 60.6 G |
| Instructions per primitive test | 205 | 744 |

About 79% of the current instruction count is spent under
`DirectLightShader::traceShadowObject` (nine lights), so the cost of a shadow
ray through a composite is what sets the gate time.

## 4. Where the extra instructions go

Exact instruction counts for `drums.pov` at 160x100, in millions, grouped by
the source file each instruction belongs to (inlined code is attributed to
the file it was written in).

| Concern | 192 | 195 | 208 | 229 | 336 | 342 | 407 | 430 | 430 - 192 |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Vector copies and zero-initialization | 118 | 135 | 134 | 155 | 75 | 74 | 1027 | 1493 | +1375 |
| Vector arithmetic (dot, products) | 2126 | 2110 | 2110 | 2112 | 2208 | 2214 | 1735 | 1566 | -560 |
| Primitive solvers (quadric, plane, sphere) | 2147 | 2222 | 2141 | 2130 | 2125 | 2132 | 1529 | 2165 | +18 |
| CSG evaluation | 1278 | 1616 | 1985 | 2508 | 2612 | 2813 | 3889 | 3291 | +2013 |
| Body and composite traversal, dispatch | 1014 | 1002 | 2966 | 1012 | 1426 | 731 | 2115 | 2131 | +1117 |
| Candidate queues (heap, pool, scratch) | 1118 | 1947 | 2174 | 1944 | 2812 | 2594 | 1889 | 1633 | +515 |
| Records and accessors | 59 | 7 | 6 | 23 | 439 | 440 | 948 | 1353 | +1294 |
| Ray state (clone, products, setters) | 9 | 9 | 9 | 34 | 108 | 117 | 1141 | 845 | +836 |
| Matrix transforms | 45 | 45 | 112 | 112 | 45 | 62 | 633 | 396 | +351 |
| Statistics counters | 184 | 184 | 188 | 307 | 92 | 92 | 27 | 26 | -158 |
| malloc/free | 10 | 44 | 2 | 2 | 39 | 38 | 697 | 35 | +25 |
| Shading, textures, rest | 252 | 258 | 241 | 256 | 273 | 275 | 524 | 421 | +169 |
| **Total** | **8360** | **9578** | **12068** | **10595** | **12253** | **11583** | **16153** | **15356** | **+6996** |

Reading the last column:

- Solving the primitives costs the same as in June (+18 M) and vector
  arithmetic went down. The mathematics of ray tracing is not what got
  slower.
- Everything else, 7.5 G of new instructions against 0.7 G of savings, is
  data movement and control: copying values, building and ordering
  candidates, walking records, cloning and transforming rays, and
  interpreting CSG plans.

The mechanisms behind those rows follow.

### 4.1 Geometry left the ray's frame

In the baseline every `translate`/`rotate`/`scale`, at any nesting level
(primitive, CSG operand, object, composite), was folded into the primitive's
own data at parse time: `Quadric::transformQuadric` rewrote the ten
coefficients, planes and spheres were rewritten likewise. At render time all
geometry lived in world space, so:

- no ray was ever transformed or copied on the way down a composite,
- the six ray product vectors a quadric needs (`position2`, `direction2`,
  `positionDirection` and the three mixed products) were computed once per
  ray by `makeRay()`: 325,579 calls for 17.3 M quadric tests at 160x100.

Today transforms are data (`TransformStep` lists compiled into matrices on
`TraceableObject`, `CompositeRecord` and `CsgOperandRecord`), and the hot
path pays for them per ray:

- `BakedTrace::traceCompositeAllCrossings`,
  `BakedTrace::traceSimpleBodyAllCrossings` and
  `BakedTrace::traceSimpleBodyFirstHit` create a
  `RayWithTracingState::localIntersectionClone` whenever the record has an
  object or geometry transform. That is 7.13 M ray clones at 160x100, 4.3
  per traced ray, against zero in the baseline. A clone copies a 360-byte
  object, constructs and destroys two `ArrayList` members
  (`containingTextures`, `containingIORs`: 14.0 M `java::Object::~Object`
  calls), and sets origin and direction through `Ray::setOrigin` and
  `Ray::setDirection`, which are out-of-line calls into the VITRAL shared
  library. The "ray state" and "matrix transforms" rows together cost about
  170 instructions per clone, more than a complete baseline quadric test
  (122 instructions including queueing its two crossings).
- Each clone invalidates the cached products, and transformed quadric
  operands do not use the cache at all: `BakedQuadricIntersector::expand`
  recomputes the six product vectors whenever `sharesRaySpace` is false,
  after two matrix-vector products to bring origin and direction into the
  operand's frame (`CsgMorganUnionTrace::traceMorganIntersectionGeneric`,
  `SingleCorePlaneCsgTrace::traceTransformedNestedSingleCorePlaneOperandAllCrossings`).
  The quadric solve alone now costs 159 instructions
  (`intersectBakedQuadricWithCoeffs`, 13.4 M calls) before any candidate is
  built.
- Hit points are produced in the local frame and carried back: one
  `transformPoint` per frame crossed, then a recomputation of `t` by dot
  product and division in `BakedTrace::finalizeSimpleBodyCandidate`, and
  again by `length()` in `traceCompositeAllCrossingsInCompositeSpace`.

This is why the quadric files cost 23% more than in the baseline for 2%
fewer tests, which cancels the saving from the 7.3x reduction in plane
tests inside the "primitive solvers" row.

The collapse at seq 343-348 was this mechanism in its first form:
`94cfbc7` copied the whole ray unconditionally in every `SimpleBody`
(`RayWithSegments localRay = *ray;`) and `2333896` did the same per CSG
operand. The later work made the clone conditional and pushed transforms
down at build time, which is what brought 373 s back to 114 s, but the
frames themselves stayed.

### 4.2 Crossings became annotated candidates

The baseline pushed a 48-byte `Intersection` (depth, point, object, shape)
into the heap. The current element is a 176-byte `IntersectionCandidate`: a
56-byte VITRAL `Intersection` plus `IntersectionAttributes` with hit
surface, hit body, an 8-slot detail-owner chain, surface index, material,
object texture, object color and flags. It carries what the texture-frame
fixes, per-operand materials and Roth CSG need.

The cost shows in three rows:

- **Vector copies and zero-initialization, +1375 M.** Every candidate is
  default-constructed (zeroing its vectors and the owner array) and then
  copied several times: into a scratch heap, out of it during the
  containment filter, into the parent heap, once more per composite level.
  `Vector3Dd` has a user-written copy constructor and assignment operator,
  so a candidate is not trivially copyable and is copied member by member.
  In the baseline the same category cost 118 M.
- **Records and accessors, +1294 M.** Candidates are assembled by reading
  baked records through accessors: `CsgOperandRecord` is 832 bytes,
  `TraceableObject` 1264 bytes, and operand lists are indexed through
  `ArrayList` (258 M instructions in `ArrayList::operator[]` alone).
- **Candidate queues, +515 M.** The current code inserts far fewer
  crossings than the baseline (6.2 M heap insertions at 160x100) yet spends
  more on queues, because each insertion moves 176 bytes, and because
  scratch queues are borrowed and returned per CSG node through
  `CsgScratchContext` (6.2 M `borrowQueue` calls) and
  `PriorityQueuePool::pop`/`push`, which became per-task state for
  `-parallel`.

The queue row also shows the first regression of the history: at seq 193 the
hand-written heap was replaced by the generic `java::PriorityQueue`, and the
queue cost went from 1118 M to 1947 M with the 48-byte element. The candidate
growth to 96 bytes at seq 230-336 took it to 2812 M. The compiled CSG plans
later reduced the number of insertions, which is why the row ends lower than
its peak.

### 4.3 CSG is interpreted in layers

The baseline evaluated an intersection with one loop
(`CSG::allCsgIntersectIntersections`): for each operand, collect its
crossings, keep those inside every other operand. Nested CSG was the same
function called recursively through a method table.

The current evaluator compiles each CSG into a `CsgProgram` with a plan kind
and per-kind operand buckets, and a crossing travels through several
functions before it is accepted:
`BakedTrace::traceSimpleBodyAllCrossings` to
`CsgOperandTrace::traceAllCrossings` to `traceAllCrossingsWithScratch` to
`CsgMorganUnionTrace::traceGenericMorganUnion` or
`traceMorganIntersectionGeneric` to
`CsgOperandTrace::traceOperandAllCrossings` to
`SingleCorePlaneCsgTrace::traceTransformedNestedSingleCorePlaneOperandAllCrossings`
to the solver, with a scratch queue at each CSG level and an operand-kind
dispatch at each step.

The compiled plans do what they were built for: plane tests fell from 22.8 M
to 3.1 M at 160x100, because a plane is no longer intersected when the core
quadric of its intersection is a definite miss. But the row still grew by
2.0 G: the saving in tests is spent on plan selection, operand-kind
switches, per-operand prescan arrays, material resolution and candidate
emission between frames. This row was already growing before the baked
scene existed (1278 M to 2813 M between seq 192 and 342), from list
indexing, owner and material arguments threaded through each call, and
containment tests returning a three-valued classification.

### 4.4 Body and composite traversal

A body in the baseline was a bounding loop, one call to the shape, and a
clipping loop. `BakedTrace::traceSimpleBodyAllCrossings` now has a fast path
for bare quadrics and, otherwise, nested stages for the object frame, the
bounding shapes (`passesBoundingShapes`, 8.4 M calls), the geometry frame,
the CSG program or surface family dispatch
(`BakedSurfaceIntersection`/`SurfaceIntersector`), and
`finalizeSimpleBodyCandidate` for each crossing. Composites add an AABB slab
test per child, the detail-owner push and the hit-body rewrite per
candidate. The row doubled (+1117 M).

This row also records the largest transient of June: the `TranslatedBody`
wrapper at seq 203-208 cost 2.0 G by rescanning the queue after every
geometry call, and was removed at `25086b9`.

### 4.5 What did not cost anything

- **Virtual dispatch by itself.** Replacing the C method tables with C++
  virtual methods (`5706870`) left the traversal row unchanged (1014 M to
  1002 M); the growth at that milestone is the generic heap.
- **Statistics.** Per-task counters reached through the ray are cheaper than
  the original global singleton (-158 M).
- **Memory allocation and cache misses.** Both are negligible at `a0a567ce`.
  The slowdown is executed instructions, not memory stalls.

## 5. The cost that the gate time does not show

`drums.pov` hides what happened to the other 107 scenes. Total CPU time of
the suite, and a few scenes, at 1280x800 (CPU seconds):

| Scene | `740ada0` (seq 123) | `20ee3cb` (342) | `87892f9` (416) | `a0a567ce` | `a0a567ce`, library at `-O3` |
| --- | ---: | ---: | ---: | ---: | ---: |
| Whole suite | 518 | 1066 | 1316 | 1455 | 1120 |
| Median scene | 2.7 | 6.3 | 6.9 | 8.2 | 5.4 |
| `drums` | 58.3 | 87.1 | 123.2 | 124.0 | 120.8 |
| `iortest` | 24.1 | 37.4 | 63.5 | 61.0 | 56.9 |
| `pawns` | 15.4 | 34.7 | 46.0 | 50.1 | 36.7 |
| `teapot` | 8.4 | 15.5 | 12.7 | 48.6 | 11.5 |
| `bezier` | 1.9 | 2.7 | 2.8 | 14.3 | 3.3 |
| `glass` | 5.1 | 18.8 | 18.2 | 19.6 | 12.3 |
| `arches` | 5.2 | 17.2 | 18.5 | 21.6 | 11.8 |
| `mtmand` | 1.4 | 3.0 | 3.4 | 8.2 | 3.0 |

The suite as a whole is 2.8x slower in CPU time, not 2.0x, and the median
scene is 2.9x slower. A large part of that is not architecture.

**`vitral_base` is compiled without an optimization flag.** The executable
targets get `-O3` from `target_compile_options` in `CMakeLists.txt`, but the
library target in `base/CMakeLists.txt` only receives `-fPIC`, `-flto` and
`-ffp-contract=off`, and no `CMAKE_BUILD_TYPE` is set. Its translation units
are therefore built at the compiler default, `-O0`. Profiles of the library
show it plainly: `Vector3Dd::x()`, `Vector3Dd::operator=` and
`java::Math::abs` appear as real function calls. This has been true since the
library was introduced at `740ada0` (seq 123), so each migration of code into
VITRAL silently moved that code from `-O3` to `-O0`:

| Commit | What moved into the library | Effect (320x200, CPU seconds) |
| --- | --- | --- |
| `9047540` (seq 124) | `Vector3Dd` | Gate 59 to 117 s; fixed at `a33e682` by inlining the header |
| `5dfcb27` (seq 127) | `Matrix4x4d` operations | Gate 59 to 107 s; fixed at `787896e` |
| `8568a13` (seq 187) | Solid textures and `ProceduralNoise` | `glass` 0.29 to 0.77, `arches` 0.32 to 0.81, `pawns` 0.93 to 1.33 |
| `4c049b8` (seq 192) | `PolynomialSolver` | `pawns` 1.36 to 1.71 |
| `d7a6a027` (seq 424) | Bicubic patch and height-field intersection (`SubdividedBezierPatch`) | `teapot` 0.59 to 2.73, `mtmand` 0.13 to 0.29 |

The first two were noticed because they hit `drums.pov`, and their fixes
moved the code into headers, where it is compiled at `-O3` inside the
executable. (Those two builds were not profiled here; the attribution rests
on the commit contents and on the fix that worked.) The other three never moved the gate time, because `drums.pov`
uses no procedural textures, quartics or patches, and are still in place.
The same cause is behind the note in `doc/performanceNotes.md` about
out-of-line box filters costing 6%.

Rebuilding `a0a567ce` with `-O3` applied to the library
(`scripts/compile.sh -DCMAKE_CXX_FLAGS=-O3`) and rendering the whole suite
gives 108 of 108 images byte-identical to the default build, 23% less total
CPU and a 35% faster median scene. `drums.pov` improves by only 2.6%: its
hot path is already header-inlined or lives in the executable, and what
remains in the library (`Ray::setOrigin`, `Ray::setDirection`, `ArrayList`
and `Object` destructors for ray clones) is small.

With the library optimized, the suite is still 2.2x the CPU of seq 123. That
remainder is the structural cost of section 4, which applies to every scene
with transformed objects, CSG or composites, not only to `drums.pov`.

## 6. Cost against what it bought

| Cost on `drums.pov` | Size | What it pays for | Inherent to the feature? |
| --- | ---: | --- | --- |
| Annotated candidates, records, queues | +3.2 G | Per-operand materials, texture frames through composites, Roth segment classification, deterministic ordering | Partly. The information is needed for the nearest hit only, but is built and copied for every crossing, including shadow rays that only need a boolean. |
| Layered CSG plans | +2.0 G | Correct nested CSG, Morgan and ray-segment algorithms side by side, culling | Partly. The plans already save 86% of plane tests; the cost is the generic path around the solver. |
| Rays cloned and transformed, products recomputed | +1.2 G | Transform-free geometry classes shared with VITRAL, no parse-time mutation of shapes | No for quadrics, planes and spheres, which can be expressed in the parent frame at build time with bit-identical arithmetic; yes for patches, height fields and polynomial surfaces. |
| Staged body and composite traversal | +1.1 G | Bounding and clipping in the right frames, composite detail owners, AABB culling | Mostly yes. |
| Thread-safe state (task pools, indexed caches) | small | `-parallel` | Yes, and cheap. |
| Unoptimized library | 335 CPU s over the suite | Nothing | No. It is a build configuration gap. |

The object-oriented structure, as such, is not what costs: the profile has
no significant weight in virtual calls, accessors that inline, or
allocation. What costs is that information which the 1992 code resolved once
at parse time (where a surface is, which object owns it) is now carried as
data and re-derived for each of the 80 million primitive tests of a
`drums.pov` frame.

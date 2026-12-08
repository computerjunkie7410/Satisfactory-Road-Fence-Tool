# Road Maker 1.7.0 roadmap

Started 2026-12-02, after 1.6.1 (released 2026-12-01).

## Fixes
- **Wall attachments under the sign gantry's beam** (asked 2026-12-02, built, to test): aimed at the cross beam's
  underside, wall outlets, hypertube wall supports and pipeline wall supports went on the front / back face at its bottom
  edge, sticking out sideways (the gantry only had upright faces: signs). On the game's beams they hang under it. Now
  `ARMBuildableGantry::GetAttachFace` also gives the beam's underside and top (a point every 2 m along its middle line,
  depth 0: the piece's back on the face, as on the game's beams), and `FindWallFace(..., bAttachment)` turns the piece's
  "out of the wall" axis down (up on top) with its up along the beam; the scroll wheel turns it. Signs keep the upright
  faces only. Used by every wall attachment and the wall outlet's surface check.
  - To check in game: the pieces hang like on a game beam (if one sits turned 90 degrees compared with the game's, its
    up should go across the beam instead of along it).
- **No V between two roads** (asked 2026-12-02): Smooth Joint (and the Bezier build mode) made a valley in the middle
  where both roads climb but the corner sat lower than the road just before it (each road rising away from the corner:
  a corner on the ground in a dip, a joint moved down, a road with level free ends on a slope). The curve follows each
  road's grade at its cut, down into the dip (checked outside the game: with grades that fit, the height already only
  climbs). Moving the joint up with Adjust Joint fixes it (tested by the user).
  - Tried 2026-12-02 and reverted: limiting the curve's end slopes so its height only climbs (Fritsch-Carlson). The
    curve then left the cuts level or flattened: a kink in the height at each cut, "segmented" seen from the side
    (tested by the user: worse). A dip in the roads cannot be smoothed away by the curve alone without a kink; the
    roads near the corner have to change too (as Adjust Joint does).
  - Tried 2026-12-02, reverted 2026-12-03 (on some curves it still made a double dune; to be tested again in another
    place, commit e159119 to bring it back): Smooth Joint lifts a corner in a dip before rounding it. When, at
    the cuts, road A goes down to the joint and road B climbs away from it, the joint is raised onto the straight line
    between the two far ends (shared by the roads' lengths; only ever up) and both roads reshaped up to it: each one's
    heights raised evenly from nothing at its far end to the lift at the joint (`TrimRoad(..., Lift)`; its shape kept,
    its grade changed), as when the joint is moved up with Adjust Joint. The preview shows the reshaped roads; building
    rebuilds both kept pieces with the new heights (`SpawnLike`, markings moved, old piece `DismantleReplaced`, as Adjust
    Joint does). The lifted roads are checked for grade (too steep: red). Bezier mode unchanged.


## Features
- **Walls at road ends** (asked 2026-12-07, tested OK): the game's plain walls (4 m and 1 m tall, any material; not
  angled, ramp, window or frame walls) snap to a free road end or intersection mouth like foundations do: across the
  end on the end line (half over the road, half beyond, as on a foundation edge), the foot on the road's top, in 4 m
  steps across from the road's middle (kept inside the road when it fits). Aimed below the road's top at or beyond the
  end, it hangs down with its top level with the road (covers the slab's end face). The scroll wheel turns it 180
  degrees. First step only (zooping afterwards is the game's). `PlaceWallAtRoadEnd` in RMVanillaSnapping.cpp.
  - 2026-12-07: stricter, like foundations: one wall-wide (8 m) section of the end at a time, counted from the road's
    left edge (the last one kept inside the road); anywhere else with the game's nudge (H). Also ramp walls, inverted
    ramp walls and tilted walls (every wall but glass, window, door, gate, frame and conveyor walls). To check in game:
    where the inverted ramp and tilted walls sit (their origin), and the hanging mode for them.
  - 2026-12-07: every wall again (window, door, gate, conveyor and frame walls snapped in the first version and were
    dropped by the second), with the same rule; gates in 4 m steps, as on foundations.
  - 2026-12-07: only the roll-up gate (the big one) in 4 m steps: told apart by size (wider than 8 m), not by name (the
    `Build_Gate...` name was the automated gate, the small one). Automated gate and gate walls follow the wall rule.
- **Poles at road ends** (asked 2026-12-07, tested OK): conveyor poles (normal and stackable), pipeline supports
  (normal and stackable) and every floor power pole snap to a free road end or intersection mouth: a point every 1 m
  across the end, on the end line and the road's top, turned square to the end (along the road, so a belt or pipe from
  it carries on in the road's line); the scroll wheel turns them in 90 degree steps. Aim at the road's last 3 m or the
  ground up to 3 m beyond. First step only (the pole's height step stays the game's). Wall and multi poles excluded.
  Hypertube supports (normal and stackable) added 2026-12-07.
- **Road end snapping for walls and poles, 2026-12-07 fixes:** on wide roads (4 lanes) the outer 4 m did not snap: the
  ends were looked for within 12-16 m of the aim and only the nearest 4, so the far end centre of a wide road (or the
  right mouth among an intersection's) was missed. Now every end within 50 m, and the one the aim is best inside of
  wins (`FindSnapEnd`). Intersection mouths (caps) take the same rules. Joints count too: where two roads (or a road and
  an intersection mouth) meet, the joint line has the same points; the aimed road's own end wins.
- **Road side snapping on intersection curbs, and for more poles** (asked 2026-12-07, tested OK): the road edge
  points that power poles and street lights take with the snap key (`FindFenceLinePoint`) now include intersection
  curbs (every 25 cm along each curb edge, facing into the junction; the cached outline, so `GetWorldOutline` no longer
  rebuilds the slab each call). Conveyor poles, pipeline and hypertube supports (normal and stackable) take the same
  road side and curb points with the snap key, turned along the edge (scroll: 90 degree steps).
- **Fences at road ends** (asked 2026-12-07, tested OK): free road fences and fence walls snap their start and end
  to the same points as the poles (every 1 m across a road end, intersection mouth or joint; the road's last 3 m or up
  to 3 m beyond; no key; with the snap key held, aiming at a road is still edge mode for the start). The start heads
  along the road (into it or away, whichever is nearer the view; the wheel turns it). Started on one end of a road and
  ended on its other end at the same distance from its middle (within 50 cm), the fence is that road's offset line,
  following its curve (`ARMFenceHologram::SnapToRoadEndPoint`). Hooks: `AFGPoleHologram` (existing), `AFGPipelinePoleHologram` and `AFGStackablePoleHologram`
  `SetHologramLocationAndRotation`, power poles in `HandleSetLocation` (no snap key needed there), scroll on
  `AFGBuildableHologram::ScrollRotate`.

## Matched to the 3D testbed (2026-12-03)
The user's web testbed (`D:\SFMods\road-maker-3d-testbed`, TypeScript port of the geometry) has fixes for the curve
heights; ported (built, to test):
- **Smooth Joint curve** (`RMGeometry::MakeFillet`): nearly in line (turn under 0.05 rad), one piece with the cuts' own
  directions; two rays that meet without an S (turn under 172 degrees, |det| > 0.04, both ray lengths over 4 % of the
  chord, ratio at most 4), one circle-like Hermite piece (tangents S and T times 2 (1 - tan^2(turn / 4)), at least 0.2);
  otherwise `MakeQuadratic` as before. Fewer two-piece curves.
- **Heights** (`RMGeometry::ApplySmoothVerticalProfile`): ends leave / arrive with the roads' slopes as before; a
  two-piece curve's middle point now gets its height and slope from one cubic height curve over the whole length (was
  the linear middle: the cause of the "double dune" between two sloped roads). Used by Smooth Joint and by Adjust Joint
  for curved roads.
- **Smooth (Bezier) build mode:** a free end arrives with the grade from start to end (was level), the start leaves with
  its direction's slope, and a two-piece curve's middle tangent takes the average of the two slopes (as in the testbed).
- **Intersections: smoother road approaches** (asked 2026-12-03, from the testbed's updated `buildIntersection`; built,
  to test):
  - Each mouth stores the road's grade going in (`FRMRoadEnd::Slope`, saved; set by the intersection hologram from the
    road end's direction, at most 0.6; 0 on intersections from before 1.7.0 and on free mouths).
  - Curbs (`BuildSmoothFilletCurb`): circle-like fillet in one piece where the two road edges meet without an S (turn
    under 130 degrees), leaving and arriving with the two roads' grades (one smooth height curve, not straight from
    corner to corner); corners on each other: a straight piece; corners pushed past each other: a short bounded piece;
    else `MakeQuadratic`. Finer curb steps (1.5 m; 4 m on coarse grids, 16 m far mesh). Fallback curbs: control point
    within 1.6x the corner distance, a point every 2.5 m, heights with the grades too.
  - Surface (`IsectSmoothTop`): inside points up to 4.5-8.5 m in front of a mouth are pulled towards the road's grade
    carried on into the junction (weight up to 0.45, fading with the square of the distance and over 1.5 m beside the
    road), so a sloped road eases in; grid at least as coarse as about 360 cells, and a second try coarser with a wider
    margin when the first does not fill the outline.
  - Not taken: the testbed's thinner curb line settings (ours already follow the curb with 6 degree / 2 m quads and
    keep the sample before a turn). The testbed's new "Smooth Intersection" (Smooth Joint on an intersection hub: its
    arms turned into real roads, a compact hub) is a separate feature: not ported yet.
- **Intersection setback** (asked 2026-12-03, from the testbed's setback; built, to test): two roads meeting at a shallow
  angle made a cramped curb (a lobe with a gap under it). After the confirming click (2+ ends picked, clicked away from
  them) the intersection tool now has a second step: the aim's distance from where that click was made sets how far
  every picked road is cut back (whole metres, at most 30 m and what each road allows, 0 = as before); the preview and
  the white outlines show the junction at the cut ends; a click builds. Building cuts each road like the Cut tool
  (`CutAt`; tracks and paths split), removes the piece at the junction with what rides on it, then builds the
  intersection on the new ends.
  - 2026-12-03 (hard to control on a big junction): the setback is now the distance along one of the picked roads from
    its end at the junction to where the aim is on it (on the road, or within its width + 1 m of its centre line);
    aiming elsewhere keeps the setback. Intersection mouths are never cut. Sent with the click: `mSetback`, `mCutRoads`,
  `mCutEnds`. Hint `IntersectionSetbackHint` (PO entry added). Unlike the testbed (a fillet radius that trims each arm
  as much as it needs), one setback for all roads.
- **Smooth Joint on three or more roads: an intersection** (asked 2026-12-03, built, to test): Straight mode lets
  several roads end at one point. Smooth Joint now marks those points too (Adjust Joint's end list with `mIncludeHubs`:
  one circle per point of 3+ road ends, not joined to an intersection). Click one, aim nearer or further: every road is
  cut back by the same setback (1 m steps, first 8 m, at most what the shortest road allows and 30 m), previewed as the
  intersection on the cut ends (the first road's look) with an orange bar at each cut. The click cuts each road like
  the Cut tool (tracks and paths split), removes the pieces at the old point with what rides on them, and spawns
  `Build_RoadIntersection` (its recipe for the refund, the first road's look and paint, side lines if any road has
  them, slab as thick as the thickest road, each mouth with its road's grade). More than 6 roads, or an outline that
  cannot be built: red. Hints `SmoothPickHint` (text changed) and `SmoothHubHint` (new); description updated (PO).
  Stress test (3 roads up, 3 down at one point): a mess (mouths at very different heights, curbs overshooting, a
  twisted surface). Ideas not done yet: level the hub (plane fit), keep curb heights between their corners, ease the
  surface only on a near-planar junction. First step asked: move such a point with Adjust Joint.
- **Adjust Joint on three or more roads** (asked 2026-12-03, used by the user): Adjust Joint marks the points where 3+
  road ends meet too (`mIncludeHubs` now set in Adjust; the hub lists `mHubRoads`/`mHubEnds` moved from Smooth to
  Adjust). Picking one grabs all of them (all hidden while moving); the joint moves freely (no snapping to road ends or
  foundations; H and nudge for the height, as with one road). Each road keeps its far end: a straight one stays
  straight to the joint, a curved one arrives level in its own direction (quadratic + smooth vertical profile). Road
  A previews in the first mesh, the others together in the second. Each road is checked (length, turn, grade); the
  click replaces them all (markings moved, cost by length).
  - 2026-12-03: "Road section is too long" on a long road (longer than one section: joined, long curve, straight
    mode). Adjust Joint (one, two or more roads) now lets a road that is already longer than a section stay long, up
    to 1 km (the long curve limit); other roads keep the section limit.
- **Intersection underside through the top** (found by the user 2026-12-03 on the 3-up / 3-down hub; tested OK):
  the underside was the outline alone, triangulated: long flat triangles straight from one mouth's height to another's.
  The top has inside points with smooth heights, so where it sags below those straight lines the underside came
  through it. The underside is now the top's own surface (same points and triangles) moved down by the slab thickness:
  an even slab everywhere. The top's first points are the outline, so it still meets the sides. More triangles on the
  underside (as many as the top). Same change in `BuildSlab` (the other piece with a smooth top).
- **Less wavy intersection top** (asked 2026-12-03 after the underside fix: bumps and creases on a big uneven hub; tested
  OK: smoother). `IsectSmoothTopAt` (intersections and `BuildSlab`):
  - inside points on a triangle lattice (rows shifted half a step, spacing 7.5 % wider so about as many points), not a
    square grid: the four corners of a square lie on one circle, so Delaunay picked each diagonal at random (streaks
    and creases on a slope);
  - neighbours weighted by 1 / distance (the dense curb points pulled harder than the grid: folds along the curb);
  - heights start from the nearest outline point and are over-relaxed (1.8) until no point moves more than 0.5 mm
    (at most 3000 passes); 300 plain passes from the flat mean left long waves on big junctions.
  Not changed: the mouth-grade pull, the curbs' own heights (if they overshoot, that still shows near the edge).
- **Gaps between intersection banks and curbs, slab sides through the banks** (found 2026-12-03, tested OK): since
  650fd51 the curb point spacing depended on the grid asked for (1.5 m at grid 250 for the slab, 4 m at grid 2000 for
  the outline the side slopes, paths and curb lines are built on). On long curbs the banks followed a coarser outline
  than the slab (gaps where the slab's curb bulges past them), and with the point counts no longer matching, the slab's
  sides under the banks were not left out (black slivers through the banks). Short curbs were the same both ways, so
  only some curbs showed it. Now 1.5 m for every grid (16 m far mesh as before). Intersections' slope key changed
  (`SlopeVersion + 1000`), so their banks are measured again once on load (their neighbours' banks too, once).
- **Black slivers at intersection bank feet** (found 2026-12-03 on the uneven hub, only with side slopes; tested OK): the floor closing the embankment underneath was one polygon through every foot, triangulated in plan. With feet
  at very different heights its long thin triangles (between feet far apart) stood almost upright and came out of the
  ground near the feet; facing down, seen from the front at a low angle they are black. Now a strip from each foot in to
  the slab's bottom edge under its curb (as roads do), facing down; the slab's underside closes the rest.
- Removed again: the `RM.JunctionLog` diagnostic (the missing junction paths were roads still carrying old paths).

## 1.7.1 (after the 1.7.0 release)
- **Issue #19** (WallyAU, 2026-12-07; fixed, to test): the intersection's setback hint ("roads cut back... click to
  build") stayed at the bottom of the screen after building or switching items. `ARMIntersectionHologram` never hid
  it: now `EndPlay` hides it (like the gantry, tunnel, barrier and Smooth Joint holograms), and so does the pick step.
- **Issue #17** (WallyAU, 2026-12-07; tested OK: the icon was the cause): the bought Road Maker milestone stayed white in the HUB (icon and
  name, no tick) while the game's bought milestones are grey with a tick. Log (diagnostic added on load): purchased 1,
  state Purchased, so the game knows it is bought. The milestone had no icon (`mSchematicIcon` empty: the game's
  default house icon); the HUB's purchased look is thought to need a real icon. Now a white glyph of the logo's road
  (`T_Icon_Schematic_RoadMaker`, Tools/Icons) is set on the schematic's default object at load (`SetMilestoneIcon`, as
  the Road Tools category icon), small icon too. Probably also #14 (empty cost, greyed Select button: a bought
  milestone drawn as not bought). Icon redrawn the same day (no guard rail, filling the icon): drawn from geometry by
  `Tools/IconSources/make_milestone_icon.py`.
- **Road Mode: street lights wired along** (asked 2026-12-08, built, to test): like power poles, a street light with
  no wire in the blueprint is wired to its copy on the next tile (`bChainPower`, recognised by "StreetLight" in its
  class name; same wiring and wire cost as the poles).

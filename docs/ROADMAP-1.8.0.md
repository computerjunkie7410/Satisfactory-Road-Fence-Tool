# Road Maker 1.8.0 roadmap

Started 2026-12-08, after 1.7.0 (released 2026-12-07) and 1.7.1 (fixes #14, #17, #19; street lights wired in Road Mode).
Feature requests from GitHub issues; nothing built yet.

## Side slopes: more kinds (issue #16)
computerjunkie7410 (2026-12-07): a raised road where the ground is too far below gets no bank (red lines: more than
8 m), so it hangs in the air. Today: cut the road there and leave that stretch without banks. Three new kinds, picked
in the Side Slopes tool (scroll, or a build mode):
- **Steeper slope (down to 16 m):** a steeper bank (about 1 : 1 instead of 1 : 1.5), so it reaches ground up to
  16 m below instead of 8 m. Same cement blocks; the "too deep" limit becomes 16 m for this kind.
- **Straight slope:** a vertical wall from the road's edge straight down to the ground (a retaining wall), no limit
  on the depth beyond the measured ground. The closing under the road stays as it is.
- **Straight slope with arches (a bridge):** the straight walls, opened up with arches between piers, so the road
  stands on a viaduct; the ground shows through under it. Piers at even spacing along the road (fitting the road's
  length), arches as high as the ground allows; where the ground is close under the road, a plain wall.
Questions to settle: one kind per road side or per road; the arch spacing and shape (round / flat); whether the
bridge kind also works over water and other buildings (no ground below: piers only where they reach the ground).

## Smooth Joint between a road and an intersection (issue #18)
computerjunkie7410 (2026-12-07): round off the corner where a road meets an intersection mouth at an angle, as Smooth
Joint does between two roads. The road can be cut back and curved; the intersection mouth can't move, so the curve
has to arrive square to the mouth (its direction fixed), only the road side is cut back. Option: also allow pulling
the mouth along its own road direction by rebuilding the intersection with the new end.

## Curved beams, and lining up with belts and pipes (issue #15)
2laky (2026-12-05, closed): Road Maker's curves don't run like the game's belts and pipes, so they are hard to line up;
curved versions of game pieces, beams above all, would help. Already there: Road Mode for blueprints bends belts and
pipes along a road's curve (answered on the issue). To add:
- **Curved beam:** a beam that follows a road's curve (like the fences: along a road edge, or freely between two
  points), in the game's beam look and paint (the Sign Gantry already uses the game's beam material). Square and
  H-beam profiles.
- Possibly: snap points along a road's edges for the game's belts and pipes, so a belt drawn from one to the next
  follows the road.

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

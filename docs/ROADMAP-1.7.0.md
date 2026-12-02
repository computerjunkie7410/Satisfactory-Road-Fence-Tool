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
- **No V between two roads** (asked 2026-12-02, built, to test): Smooth Joint (and the Bezier build mode) made a valley
  in the middle where both roads climb but the corner sat lower than the road just before it (each road rising away
  from the corner: a corner on the ground in a dip, a joint moved down, a road with level free ends on a slope). The
  curve followed each road's grade at its cut, down into the dip (checked outside the game: with grades that fit, the
  height already only climbs). Moving the joint up fixed it (tested by the user). Now `RMGeometry::MakeHeightsMonotone`
  (Fritsch-Carlson on each spline piece's height) runs after the end slopes are set: a tangent going against the
  climb becomes level, one steep enough to overshoot is reduced to 3x the climb; level pieces stay level. So the height
  only climbs or falls from one end to the other, never a V or a hump (decided: no exception for cuts at the same
  height: a deep V becomes level). Unchanged where the grades already fit.

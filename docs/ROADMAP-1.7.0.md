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

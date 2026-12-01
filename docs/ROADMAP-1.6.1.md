# Road Maker 1.6.1 roadmap

Started 2026-12-01, after 1.6.0 (released 2026-11-28). Fixes first.

**Released 2026-12-01 on ficsit.app; issue #13 answered (left open for muaxl to confirm).**

## Fixes
- **Crash right after loading a save from a running game** (issue #13, muaxl, on 1.6.0; built 2026-12-01, tested by the user 2026-12-01: no crash):
  `RMRoadLinePaint::IsAnyActive()` read a freed descriptor class 0.3 s after "Load map complete". The Road Lines
  selection (`GActiveSides` / `GActiveLanes` / `GActiveMarking`, the sampled marking, the pending sample recipe) is kept
  in namespace statics the garbage collector does not see, never cleared on a world change, and read every frame by
  tickers (the Quick Switch icons, the paint state hook). Only after a Road Lines option had been picked, then a save
  loaded without restarting. Fix: `ForgetSelection` on `FWorldDelegates::OnWorldCleanup` (game / PIE worlds only, not
  preview worlds) clears the whole selection before the old world's garbage is collected. Other module statics
  holding objects were checked: sounds, map material and textures are rooted.
  - To test: pick a lane line or marking in the customizer, load a save from the pause menu, twice; no crash, and the
    paint gun starts with no Road Lines option.
  - Replied on issue #13 2026-12-01 (user's go-ahead), after the release.

## Translations
- zh-Hans for the 1.6.0 texts (done 2026-12-01): muaxl's `RoadMaker-1.6.0-zh-Hans.po` (attached to issue #13, passed on
  by the user) taken as is: same 237 entries and English texts as ours, all translated (the 37 new 1.6.0 texts, and the
  3 whose English changed: RoadCut.Desc, RoadAdjust.Name / Desc), placeholders intact. To check after the build:
  GatherText exit code 0 in `localization-editor-log.txt`.

## Carried over
- Issue #10 (multiplayer rubberbanding, fixed in 1.6.0): closed 2026-11-29 without the reporter's confirmation.

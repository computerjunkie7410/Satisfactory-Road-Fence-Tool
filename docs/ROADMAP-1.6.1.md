# Road Maker 1.6.1 roadmap

Started 2026-12-01, after 1.6.0 (released 2026-11-28). Fixes first.

## Fixes
- **Crash right after loading a save from a running game** (issue #13, muaxl, on 1.6.0; built 2026-12-01, to test):
  `RMRoadLinePaint::IsAnyActive()` read a freed descriptor class 0.3 s after "Load map complete". The Road Lines
  selection (`GActiveSides` / `GActiveLanes` / `GActiveMarking`, the sampled marking, the pending sample recipe) is kept
  in namespace statics the garbage collector does not see, never cleared on a world change, and read every frame by
  tickers (the Quick Switch icons, the paint state hook). Only after a Road Lines option had been picked, then a save
  loaded without restarting. Fix: `ForgetSelection` on `FWorldDelegates::OnWorldCleanup` (game / PIE worlds only, not
  preview worlds) clears the whole selection before the old world's garbage is collected. Other module statics
  holding objects were checked: sounds, map material and textures are rooted.
  - To test: pick a lane line or marking in the customizer, load a save from the pause menu, twice; no crash, and the
    paint gun starts with no Road Lines option.
  - Reply on issue #13 once tested (with the user's go-ahead).

## Translations
- zh-Hans for the 1.6.0 texts: muaxl attached `RoadMaker-1.6.0-zh-Hans.zip` to issue #13 (cannot be downloaded from
  here: GitHub attachments are blocked; the user downloads it to the PC and it is staged from there). Merge into
  `Content/Localization/RoadMaker/zh-Hans/RoadMaker.po`, check against the current keys, build (GatherText exit code 0).

## Carried over
- Issue #10 (multiplayer rubberbanding, fixed in 1.6.0): closed 2026-11-29 without the reporter's confirmation.

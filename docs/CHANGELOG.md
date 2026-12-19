# Changelog

## 0.4.11 — Serana's Dawnguard follower membership

- Recognizes `DLC1SeranaFaction` together with player teammate state, so Serana remains visible when Dawnguard replaces her follow package with sandbox-around-player behavior and the engine follow link disappears.
- Faction membership without teammate state is insufficient. Casual, companions-only and other exclusions remain in effect. This adds one conditional faction check for teammates and preserves 0.4.10's discovery budget.
- Adds `seranaFollower` to candidate diagnostics and logs the resolved Dawnguard faction. Regression tests cover the observed follow/sandbox transition, waiting, dismissed state and option precedence. All four native suites pass. Local game tests confirmed stable follow/sandbox transitions, removal after dismissal and return after recruitment, with no slow-scan warnings or PartyLight errors in the tested sessions.

## 0.4.10 — spread follower discovery across game ticks

- Replaces the once-per-second full actor classification with resumable game-thread slices: at most 32 actors, stopping between actors after 2 ms. Current party members and high-process actors take priority; low/unloaded actors are discovered in background passes. An individual engine/API call or portrait read cannot be interrupted by that budget.
- Copies process-list handles without resolving and querying every actor in the collection loop. Checks SeverActions follow links only for roster companions and current-follower ranks only for teammates. The 0.4.9 recruitment/dismissal rules remain unchanged.
- Queued handles are resolved when processed, and discovery state resets on save load/new game. Cards are removed only after classification or loss of the reference, not because a discovery pass is incomplete.
- Logs scan slices exceeding 8 ms, at most once per 30 seconds, with remaining work and the slowest actor's membership/portrait/debug timing.
- All four native test suites pass. Two local HitchHunter runs recorded no PartyLight tasks during hitch frames and no scan warnings above 8 ms; the 0.4.9 baseline recorded 35 PartyLight task entries in its first three minutes. These were gameplay comparisons, not controlled benchmarks or measurements of every task.

## 0.4.9 — retain recruited companions through package interruptions

- Keeps recruited companions visible during combat, waiting and sandboxing using SeverActions' player follow LinkedRef and standard current-follower recruitment state, rather than requiring the current package to be Follow. Safe-interior waiting no longer vetoes a companion with live recruitment evidence.
- Dismissal removes companions when follow membership is cleared. Roster or teammate status alone remains insufficient; no previous-inclusion cache is used. Casual visibility, horse exclusion, surveillance exclusion, summons and companions-only settings remain authoritative. Travel, custody and schedule holds remain excluded.
- Logs the resolved membership sources and each candidate's `severFollowLink` and `currentFollower` state for diagnosing third-party frameworks.
- Regression coverage includes combat/sandbox/camp package interruptions and dismissal with stale roster/teammate flags. In-game verification remains pending.

## 0.4.8 — Magelight launcher card and unbound default shortcut

- Registers a **PartyFrames Light** card using Magelight 1.11.0's launcher API, with a small portrait/name/vital-bars icon. Selecting it opens the existing paused settings/layout view through Magelight's own handoff. The view is registered for use over the game's main menu where Magelight supports main-menu pages.
- Requires Magelight UI 1.11.0+. Open its mod list with the host's configured toggle (PageUp by default), then choose PartyFrames Light. Registration status and launcher availability are logged. If the player disables/hides the launcher, an existing shortcut, optional SMF page or config edit remains necessary.
- Fresh settings default to **Not set** (`hotkey: 0`, no modifiers). JSON `null` is accepted as unbound too. Existing nonzero hotkeys are preserved on upgrade. The Magelight selector includes Not set and disables/clears modifiers when unbound.
- The optional SMF page remains available and can save a cleared binding. Its default/clear action now selects Not set. Cross-thread requests distinguish an explicit zero binding from no pending request; disabled shortcuts never trigger.
- Four native suites and browser checks pass, covering cleared request delivery, disabled matching, existing bound shortcuts, modifier normalization, UI default/select/clear behavior and prior HUD features. Launcher icon generation is reproducible with tools/build-launcher-icon.cjs. Actual launcher navigation and main-menu behavior still need in-game testing.

## 0.4.7 — optional Menu Framework shortcut recovery

- Adds **PartyFrames Light / Keybinding** to a compatible SKSE Menu Framework 3.x installation, detected dynamically. The normal Magelight menu remains available without that framework; missing required exports disable only the optional page with a log explanation.
- Press-to-bind captures a key and any Shift/Ctrl/Alt combination into a draft. Pure modifier presses keep listening; Escape, menu close or a 30-second timeout cancel capture. Save binding applies the draft; discard/default controls and a mouse-operated key selector provide recovery without pressing a conflicting key.
- Temporarily guards the framework's own toggle during capture until the captured key is released, restoring its previous enabled state. PartyFrames' shortcut is ignored while framework menus block input. Other plugins and system overlays may still intercept/react to input; there is no universal conflict detector.
- **Open PartyFrames layout editor** closes the framework menu and queues a game-thread Magelight handoff after menus release input. It requires a loaded game and times out rather than opening unexpectedly later.
- Binding changes merge into existing validated settings and use the existing JSON save path. Rendering/input callbacks exchange binding requests with the game thread rather than accessing game settings directly.
- Four native suites pass, including a new capture/transfer suite, and existing browser checks pass. Optional SDK symbols were checked against the installed framework; DLL imports have no framework dependency. Actual framework rendering, live capture and menu handoff remain untested in game.

## 0.4.6 — default-on horse exclusion

- Adds **Exclude horses** under Follower selection, on by default, including when an older settings file lacks the key. Uses Skyrim's built-in horse-keyword classification; modded horses carrying that keyword are covered too.
- Horse exclusion precedes all follower, casual, camp and summon admission paths. Turning it off restores ordinary follower checks; ownership alone still does not qualify a horse.
- Effective-settings logs include `excludeHorses`; candidate diagnostics include `horse` and the explicit `horse-excluded-by-setting` reason.
- All three native suites and browser checks pass, including exclusion precedence, opt-out behavior, legacy settings defaults and checkbox persistence. In-game testing remains pending.

## 0.4.5 — surveillance package compatibility and exact package checks

- Excludes `0012CC:suspiciouscityguards.esp` (`SCGobservePack`) while it is the actor's current package. The observation quest assigns this player-targeted follow/watch task to its Observer alias; this is not recruitment. The exclusion precedes engine/package admission, so the reported guard's engine link cannot bypass it. Other packages on the same actor remain eligible normally.
- Resolves the optional package through TESDataHandler by plugin/local FormID, independent of load index. The mod need not be installed or active and is not enabled or modified.
- Fixes a broader classifier bug: package and procedure types are numbered enums despite CommonLib storing them in EnumSet. Bitmask `any()` treated overlapping numbers (including dialogue/observation and generic Package values) as follow types. Checks now use exact equality for Follow/Escort/Accompany types and procedures.
- State logs include raw package/procedure type numbers and an explicit SCG observation exclusion reason. Initialization logs whether the optional package resolved.
- All three native regression suites pass. Coverage uses CommonLib's actual EnumSet wrapper across all current package/procedure numbers and reproduces the reported guard signals. Live-game testing remains pending.
- True follow procedures and engine links are still shared by companions and some surveillance/approach tasks. This change does not claim universal detection of recruitment. Companions-only mode remains the existing stricter option; unknown packages need evidence-based compatibility rules.

## 0.4.4 — casual follow exclusion and state diagnostics

- SeverActions casual followers (`1` without recruited-roster bit `1024`) default off. A new setting enables them, with a default-on distance limit of 100 metres adjustable from 10 to 500 m. Unknown space and unloaded casuals are outside range. Turning the range limit off allows them at any distance.
- Only active SeverActions companions defaults off. When enabled, it takes priority over casual/summon options and requires recruited-roster membership plus active follow evidence or the supported Hearth camp package. Independent vanilla/quest followers and unrostered summons are excluded in this mode.
- Both SeverActions casual and recruited follow use its alias/package pool, so package presence alone cannot establish recruitment. This fixes the reported House Cat signal combination without blacklisting animals or adding manual hide controls.
- Logs excluded candidates as well as included ones, with explicit selection state and SeverActions recruitment status. Non-SA engine/package following is marked as recruitment not established by that API.
- Logs update when decision, signals, package or target changes; unchanged states are suppressed. Package plugin names are included, and death, disabled/hostile actors and unavailable references have specific reasons.
- Effective validated settings are logged once on initialization and when changed; unchanged settings echoes are suppressed. Filter decisions identify casual range exclusions and companions-only exclusions.
- All three native suites pass, including the reported cat signals, casual fallback/camp veto, recruited animals, vanilla/quest followers and existing camp/hold cases. This build still needs live-game testing; the guard's generic engine/package follow remains a separate unresolved case.

## 0.4.3 — active follower filtering fix

- A player-teammate flag alone no longer qualifies any actor, including actors outside SeverActions' roster. Quest actors or dismissed companions can keep that flag after following ends.
- Retains current SeverActions follow state, engine follower links, live player-targeted follow/escort/accompany packages, and the exact Hearth camping-package exception.
- Logs inclusion/removal transitions with actor FormID, SeverActions flags, teammate/wait state, engine link, live package, camp state and package/target FormIDs.
- Native regressions cover a quest escort ending while its teammate flag remains, plus recruitment afterward. This models the suspected failure; the reported Hadvar save has not been reproduced.

## 0.4.2 — PartyFrames Light, first public SE/AE package

- Public name and settings title changed from PartyLight to PartyFrames Light.
- Existing DLL, config, logs and asset paths retained for upgrade compatibility.
- Includes active follower filtering, camp occupancy, configurable compact layouts, distance/direction and Canine Drives indicators from the tested local builds.
- Includes the optional, off-by-default SIF overhead debug integration; live-game verification remains pending.
- VR package withheld until a tester requests it and verifies behavior with VR hardware.

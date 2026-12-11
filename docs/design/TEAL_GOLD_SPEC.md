# Melati Teal Gold — approved reference preparation

Status: phase 1 native shell and Dashboard implemented; awaiting local build and screenshot comparison. Reference is the user's approved teal/gold Dashboard mockup (1448 × 1086), not the other two concepts. Target visual similarity >=98% is an acceptance goal, not a measured result.

## Geometry

Measure the entire reference window, excluding OS shadow. Logical reference canvas 1024 × 768 (same 4:3 ratio); use native layouts, not a screenshot background for controls. Main sidebar width 190 (~18.6%). Main body left/right 13/12, gap 9. Native title bar height depends on Windows. Approximate screenshot-relative bounding boxes normalized to 0–1000, including title bar, before developer-edition adjustments:
| region | x | y | width | height |
|---|---:|---:|---:|---:|
| sidebar | 0 | 37 | 186 | 963 |
| title/header | 199 | 56 | 789 | 67 |
| overview cards | 199 | 134 | 789 | 136 |
| bot controls | 199 | 293 | 789 | 129 |
| attack mode | 199 | 441 | 789 | 233 |
| upgrade targets | 199 | 693 | 383 | 186 |
| advanced | 596 | 693 | 392 | 186 |
| footer | 199 | 906 | 789 | 51 |

Overview card widths approximate 23/27/23/24 percent with gaps. Bot control uses 3 equal stretch buttons. Attack mode row uses 3 equal choices; spell/after-rank rows use label column + 2 equal choices. Lower 2 cards are equal stretch, each a 2-column settings grid. Sidebar contains branding, runtime, Dashboard/Configuration/Lineup/Tools/Instances/Log, static castle, language, profile/auto-save and CRUD. Preserve Instances even though mockup omitted it. At 740 × 520 compact mode, use scroll or responsive layout; no forced tiny font, cropped labels, hidden controls or overlap. Exact visual matching applies only at the agreed reference size/DPI, not simultaneously at incompatible aspect ratios.

## Visual rules
Source of truth: tokens.json and TealGold.qss. Segoe UI; consistent outline icons with teal on dark surface, gold active navigation, white labels. Card radius 8, 1px borders, gap 9, inner padding 11. Gold gradient Start, red Stop, teal outline Attack Now, teal checked mode, teal on/grey off switch. Use only static gradients and cached pixmaps; no blur, animations, WebView, runtime threads, GPU effects or periodic decorative repaint. SVG sources are design assets; PNG atlas is the runtime alternative requiring only Qt Widgets. Bitmap art must use aspect-preserving scaled pixmap cached on size/DPI changes. Use live labels for brand, version, profile and counters (not baked into artwork).

## Functional preservation
Reuse current signal connections and data bindings. Never change DashboardData, ProfileManager schema, runtime/recovery/OCR/ADB/deployment, worker toggle, Battle Popup priority or timing, wall counters or runtime locks. Tools and asset editor continue using global configuration; dashboard settings remain per profile as in existing source. Existing global Battle Popup semantics must remain global. Preserve manual custom flow actions, all profile commands, language, auto-save, rank transition, spell mode, device/resolution, wall/worker settings, and all existing disabled states while runtime active. Developer Offline never shows a fabricated active license/expiry; use the existing offline information in the corresponding card. Licensed edition continues existing license gating. No duplicate upgrade multiple walls control unless existing data exposes independent settings.

## Implementation sequence
1. Activate new root and sidebar only after the current profile bindings and runtime status are mapped.
2. Dashboard overview, control row, modes, upgrade and advanced groups.
3. Configuration, Lineup, Tools/Visual Assets, Instances, Log, then dialogs using shared components.
4. Verify every existing action and profile round-trip before removing legacy layout. Keep rollback via git commit.
5. Local build with BUILD_DEVELOPER_OFFLINE.bat; screenshot at 100%, 125%, 150% DPI, reference size and compact size. No cloud build.

## Acceptance checklist (not yet run)
- Compare same-size screenshot with reference; align window bounds, use identical deterministic data for visual testing, mask only dynamic data/OS chrome explicitly. Report geometry error, color differences and SSIM (if installed), not an invented percent. Visual target >=0.98 SSIM on agreed static regions plus manual inspection; that metric is not a guarantee of usability.
- Verify normal, hovered, pressed, selected, focus, disabled and both toggles; keyboard navigation and EN/ID.
- Start/stop/attack/flow, profile add/load/save/delete/autosave, all settings, two independent instances, runtime edit locks, recovery and statistics.
- Compare idle and dual runtime CPU/RAM with baseline; no extra polling/capture or new threads. Verify asset memory after repeated page switches.
- No changes to user data folder and no build artifacts committed.

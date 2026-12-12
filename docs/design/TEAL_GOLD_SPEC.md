# Melati Teal Gold — approved reference preparation

The native Teal Gold design covers the shell, all six pages, all twelve Tools sections and the related dialogs. The approved Dashboard mockup is 1448 × 1086. Its 98% similarity target still needs a Windows screenshot comparison.

## Native previews

These captures show the Developer Offline application at 1024 × 740 with Qt 6.8.2 on Linux. They use two synthetic profiles, local UI glyphs as example assets, and idle sessions. Click any image to inspect it at full size.

| Dashboard | Configuration |
|---|---|
| ![Dashboard](../../preview/teal_gold_20261212/dashboard.png) | ![Configuration](../../preview/teal_gold_20261212/configuration.png) |
| **Lineup** | **Tools · Visual Assets** |
| ![Lineup](../../preview/teal_gold_20261212/lineup.png) | ![Visual Assets](../../preview/teal_gold_20261212/tools.png) |
| **Log** | **Instances** |
| ![Log](../../preview/teal_gold_20261212/log.png) | ![Instances](../../preview/teal_gold_20261212/instances.png) |

### Compact layout

The layout responds to the space left after the sidebar. At 740 × 520 the Dashboard overview wraps into two columns and the lower cards stack. Lineup keeps each hero's trigger, clicks and delay on a second row. Tools keeps the section selector and scope visible while the selected panel scrolls. The two instance controls remain side by side.

| Lineup at 740 × 520 | Tools · Timing at 740 × 520 |
|---|---|
| ![Compact lineup](../../preview/teal_gold_20261212/lineup_compact.png) | ![Compact timing](../../preview/teal_gold_20261212/timing_compact.png) |

The native layout tests exercise the real navigation buttons, ID/EN language changes, Tools section IDs, automation tabs, log states and numeric controls. Separate offscreen captures use Qt scale factors 1, 1.25 and 1.5. Windows font rendering, monitor DPI changes and MEmu behavior still need local validation.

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

## Remaining Windows acceptance checks
- Compare same-size screenshot with reference; align window bounds, use identical deterministic data for visual testing, mask only dynamic data/OS chrome explicitly. Report geometry error, color differences and SSIM (if installed), not an invented percent. Visual target >=0.98 SSIM on agreed static regions plus manual inspection; that metric is not a guarantee of usability.
- Verify normal, hovered, pressed, selected, focus, disabled and both toggles; keyboard navigation and EN/ID.
- Start/stop/attack/flow, profile add/load/save/delete/autosave, all settings, two independent instances, runtime edit locks, recovery and statistics.
- Compare idle and dual runtime CPU/RAM with baseline; no extra polling/capture or new threads. Verify asset memory after repeated page switches.
- No changes to user data folder and no build artifacts committed.

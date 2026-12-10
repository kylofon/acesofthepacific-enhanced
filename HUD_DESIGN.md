# External Flight HUD — Design Document

Status: agreed functional plan; layout and implementation pending.
Date: 2026-12-09.
Repository baseline: aaa1d93 (local native Windows build).

## Purpose

Add a compact HUD to the player's normal external flight view, using the original cockpit font. Keep flight status readable without opening the cockpit. Relocate temporary in-flight messages to the bottom so they do not obscure the HUD.

This document records the agreed design and source inspection. No HUD implementation is included. Source findings still require in-flight validation when implemented.

## Visibility

- Live flight only. Never display the HUD during replay, including fullscreen playback, seeking, or demo playback.
- Show it only in the player's external view entered by clicking Enter or the right mouse button.
- Hide it in cockpit views, F-key camera views, other-aircraft views, weapon cameras, and other camera modes.
- Preserve the existing hold-and-move camera-panning gesture. A click without panning performs the existing cockpit/external toggle.
- Returning to the cockpit hides the HUD.
- Camera ID alone is insufficient: the toggle selects view 7, which other commands can also select. Track entry through the approved toggle, player targeting, and subsequent camera changes.
- Automatic film recording during live flight must not suppress the HUD. Recording and playback are different states.

## Labels and readings

| Label | Reading and behavior |
|---|---|
| THR / THR (DMG) / THR (FAIL) | Player throttle percentage. Single-engine aircraft append a blinking red condition marker. Twin-engine aircraft show separate E1/E2 condition markers; FAIL takes precedence over DMG per engine. |
| IAS (MPH) / IAS (KT) | Whole-number airspeed, with the selected unit in the label only. The numeric value has no unit suffix. See the terminology note below. |
| ALT (FT) | Feet above sea level, using the cockpit altimeter reference rather than height above terrain. The numeric value has no unit suffix. |
| TMP | OK or OVERHEATING, driven by the same flags as the cockpit overheating lights. Either engine warning activates OVERHEATING on twin-engine aircraft. |
| GUNS | Selected gun count and weapon type; reflect the current gun-group selection. |
| AMMO | Combined remaining rounds followed by separate A and B totals. Mark active groups explicitly and identify each group's caliber/type, especially for mixed weapons. |
| BOMBS | Remaining bomb count, accounting for the ordnance-availability flag. |
| TORPEDO | Replace the bomb reading when carrying a torpedo; show availability as a count. |
| ROCKETS | Individual rockets remaining / normal rockets per salvo. |
| FUEL INT | Internal fuel percentage of full capacity. |
| FUEL EXT | External fuel percentage, EMPTY when attached but empty, and an absent indication when no tank is attached. Show [D] while a tank is attached. |

Use the stored numeric ammunition and fuel readings when unlimited settings are enabled. Do not substitute INF. Unsupported or absent equipment must not produce invented readings; the final layout should define consistent zero/absent treatment.

### Airspeed terminology

IAS is the user's chosen display label. Inspection found the cockpit gauge reads body-forward velocity, with no separate air-density correction in the gauge path. The label must not be taken as verification that the engine models conventional indicated airspeed. Match the existing cockpit source; do not silently introduce a different physical airspeed model.

## Airspeed units

Add a persistent MPH / knots choice to the launcher's Game settings. Use IAS (MPH) or IAS (KT) as the label, and display only the number beside it. MPH is the initial design default, matching the layout examples; changing the preference changes presentation only.

The conversion was derived from the engine's distance and mission-clock scales, not a documented IAS calibration:

- Position advance: raw velocity × 70 / 1024 world units per nominal step.
- Height conversion: 4 world units per foot.
- Mission-clock advance: 200 / 1024 seconds per nominal step.
- Therefore raw forward velocity × 7 / 80 gives feet per game second.
- MPH = raw velocity × 21 / 352, approximately 0.0596591.
- KT = raw velocity × 24003 / 463000, approximately 0.0518423.
- Round to the nearest whole displayed unit; do not derive speed from rendering frame rate or host wall time.

Example: raw 4000 gives 239 MPH or 207 KT. Validate this derived scale against the running game and cockpit artwork before treating calibration as final.

Sources: src/sim_world/fm_core.c (pos_step and forward velocity); src/sim_world/snario.c (scenario_module_init); src/sim_flow/flight_loop.c (clock_tick); src/sim_flow/fltmap.c (feet); src/sim_flow/gauges.c (gauge_airspeed).

## Guns and ammunition

The engine maintains two separate fixed gun-group counters. Selecting all guns fires both groups; it does not merge them into one pool. Present one HUD ammunition total by summing the remaining rounds represented by each group, including an unselected group.

### Thunderbolt reference case

Original P47.GL and P47.GLT data define:

| Group | Guns | Initial rounds per gun | Initial represented rounds |
|---|---:|---:|---:|
| A | 6 × .50 cal | 425 | 2550 |
| B | 2 × .50 cal | 425 | 850 |
| Combined | 8 × .50 cal | — | 3400 |

- Normal selection cycle: 6 → 8 → 2 → 6, skipping depleted groups.
- AMMO = 6 × remaining A counter + 2 × remaining B counter.
- Firing deducts a weapon-dependent amount from each active group's counter; visual projectiles are not necessarily individual physical rounds.
- Obtain counts and weapon descriptions from aircraft loadout data. Do not hardcode Thunderbolt values for other aircraft.
### Separate counters and active gunsets

Show AMMO total followed by separate A and B counts, for example:

```text
GUNS      6/8 .50 CAL
AMMO      3400  A: 2550  B: 850
```

- Use green text for the active gunset label (A or B, including its caliber/type where shown). Inactive gunset labels use the normal text color. With both groups selected, both labels are green. No asterisk is required; the plain-text examples cannot represent these colors.
- Keep both group counts visible, including the inactive group's remaining ammunition. Selection changes the green label highlighting, not what the total includes.
- A and B values are the total represented rounds in that group, not rounds per individual gun. For the fully loaded Thunderbolt they are 2550 and 850, summing to 3400.
- Read group identity, gun count, caliber/type, and selection from the aircraft's loadout/state; do not assume the same weapon arrangement for every aircraft.
- For mixed machine-gun/cannon aircraft, each group must retain its own counter and caliber/type label. The Zero's 7.7 mm guns and 20 mm cannon must not be reduced to an unlabeled combined count.
- Illustrative mixed-caliber content (x/y are placeholders, not verified Zero capacities or an asserted A/B mapping):

```text
AMMO      total
A  7.7MM  x
B  20MM   y
```

- A compact single-line equivalent is acceptable if it fits. Actual Zero A/B mapping and capacities must come from its loadout data during implementation.
- A combined total across calibers is an arithmetic round count only; it does not imply the rounds are interchangeable.
- For an aircraft with only one gunset, show that group's identity/count without inventing a second group.

Sources: src/sim_world/weapons.c (gun_state_init, gun_group, bullet_spawn, station_cycle); Game/SIM2.DYN (P47.GL and P47.GLT).

## Bombs, torpedoes, and rockets

### Bombs and torpedoes

- Bomb loadout quantities reside in three type/count entries.
- One release command releases the loaded bombs together as a stick.
- Torpedo availability is tracked separately.
- Use the ordnance-availability state after release: original loadout quantities can remain populated after the weapon is gone.
- Unlimited ammunition preserves weapon availability.

### Rockets

- The counter is individual rockets remaining, not remaining salvos.
- The player's firing command attempts two single-rocket releases.
- Normal salvo size is fixed at 2; it is not a selectable setting in the existing player firing path.
- If only one rocket remains, that final rocket is released alone.
- Example sequence: ROCKETS 8 / 2 → 6 / 2 → 4 / 2.
- The denominator describes normal salvo size, not guaranteed successful spawns or the smaller final salvo.

Sources: src/sim_flow/frame.c (guns_and_ordnance); src/sim_world/g_attack.c (release_ordnance, rocket_release, rockets_left); src/sim_world/weapons.c (bomb_release, rocket_fire).

## Fuel and drop tanks

- Internal and external fuel are separate quantities.
- Normal consumption draws external fuel first, then internal fuel; it does not transfer external fuel into the internal reservoir.
- An empty tank remains attached until jettisoned.
- D jettisons the attached tank, discards any remaining external fuel, and removes its tank mass.
- The engine distinguishes attached with fuel, attached empty, and absent.
- Never fitted and already jettisoned share the same current absent state. The first version uses an absent indication rather than claiming which occurred.
- Unlimited fuel stops normal consumption. Damage-related leaks use a separate path; display actual stored quantities rather than assuming they cannot change.

### Percentage references

Normal generated missions initialize their fuel byte to 128. The fuel initialization formulas establish a full-scale reservoir value of 0x08000000 (134217728):

- No drop tank: full internal = (128 × 4) << 18.
- With drop tank: full internal = 512 << 18; full external = (128 × 8 − 512) << 18.
- Each standard full reservoir therefore has the same numeric reference.
- Calculate each percentage independently against this full reference. Do not call a partially fueled mission's starting quantity 100%.
- Keep tank attachment separate from percentage. External 0% alone cannot distinguish an empty attached tank from no tank.

Examples: FUEL EXT 35% [D]; FUEL EXT EMPTY [D]; FUEL EXT — when absent. Numeric formatting and the absent glyph depend on the final layout and original font coverage.

Sources: src/shell_data/script.c (plane record initialization); src/sim_world/damage.c (dmg_state_create and fuel consumption); src/sim_world/weapons.c (drop_tank_release); src/sim_flow/frame.c (D command); src/sim_flow/autopilot.c (burn_fuel).

## Engine temperature

Keep this deliberately simple:

- TMP OK when neither cockpit overheating light is active.
- TMP OVERHEATING when either applicable engine light is active.
- Use the existing warning flags; do not calculate a second set of warning thresholds.
- Do not display numeric temperature, degrees, or a temperature bar.
- This mirrors the warning-light behavior under the existing realism setting; it does not introduce new engine simulation.

Source: src/sim_world/damage.c (player_engine_update); src/sim_flow/gauges.c (engine warning lamps).

## Damage indicators

Expose existing simulation damage in the HUD; do not introduce a new physical damage model.

### Fuel-system damage

- Make the FUEL label blink red when the existing player fuel-leak state is observed, and keep it blinking for the remainder of that mission even after depletion. The verified leak path drains the internal reservoir, so apply this warning to FUEL INT; do not falsely identify FUEL EXT as leaking.
- Keep the numeric fuel percentage continuously visible. Do not blink the whole row.
- Drive the warning from the actual leak state, not from ordinary fuel consumption, low fuel, an empty tank, or a jettison event.
- The current leak flag is DS:0FEA. player_engine_update drains internal fuel and clears the flag when the reservoir is exhausted. Latch the observed damage in HUD-only mission state so FUEL INT continues blinking red after depletion and after that flag clears. Do not treat flag clearing as repair. Reset the latch for a new mission or mission restart, never merely on a camera change.
- External tank damage can destroy/remove the tank and its fuel. Reflect that actual attachment/quantity change; the inspected code does not establish a separate ongoing external leak flag.

### Engine damage

- On single-engine aircraft, change the label to THR (DMG) when the engine has lost health/power capacity, or has an active oil leak / reduced oil condition. On twin-engine aircraft, evaluate and display each engine condition separately as described below.
- Only the condition marker (DMG or FAIL) blinks red. THR remains a stable label, and the throttle percentage remains continuously visible.
- Use actual engine condition, not current throttle, RPM, or commanded power. Engine health/power capacity starts at 0x400; the inspected direct-hit, zone-damage, and sustained-overheating paths reduce it. Check oil condition against its healthy 0x7FFF reference as well as active oil-leak flags, since leak flags clear once oil is exhausted.
- Damaged-at-mission-start engines must show the marker. Damage remains indicated after cooling; a zero throttle setting or fuel exhaustion alone must not create an engine-damage marker.
- Existing player engine condition fields are player+0xA4 and player+0xA6; the corresponding oil condition fields are DS:5196 and DS:5190, with active oil-leak flags DS:0FE8 and DS:0FE9. Evaluate only engines actually fitted.
- Keep all three signals independent: (DMG) describes condition, the red THR number describes the heating regime, and TMP OVERHEATING mirrors the cockpit light. Damage and heating warnings can appear together.

### Engine failure

- A fitted engine is failed when its actual health/power-capacity field reaches zero. Single-engine aircraft show THR (FAIL); twin-engine aircraft identify each failed engine individually.
- FAIL replaces DMG and takes precedence over it; blink only (FAIL) in red.
- Keep failure visible after oil or fuel depletion. Zero commanded throttle, stopped RPM alone, and fuel exhaustion without actual engine failure must not trigger FAIL.
- Twin-engine aircraft use separate E1 and E2 markers alongside the common THR reading, for example:

```text
THR       100%  E1 (FAIL)  E2 (DMG)
```

- Evaluate E1 and E2 independently. A healthy engine shows E1 OK or E2 OK in normal text; a damaged engine shows its own (DMG); a failed engine shows its own (FAIL). Both engines can show FAIL simultaneously.
- Keep E1/E2 identifiers stable and continuously visible; blink only their red (DMG)/(FAIL) text. The common throttle number remains readable and retains its separate heating-color rule.
- The E1/E2 identifiers refer to the game's engine indices. Verify their left/right mapping before adding physical-side labels; do not assume it from the numeric order.
- TMP remains the agreed single OK/OVERHEATING reading, triggered by either engine's cockpit light. Separate engine condition indicators do not expand TMP into numeric or per-engine temperatures.

### Gun jams and selection

- Show a red JAM status beside each jammed gunset, using the existing per-group jam states (Group A DS:4366, Group B DS:4364).
- JAM is independent of remaining ammunition and selection. Keep the affected group's counter visible; clear JAM when the game's unjam logic clears that group's jam state.
- Active gunset labels remain green, including when jammed or empty. Inactive gunset labels remain the normal color. A red JAM status and red/yellow ammunition number must not recolor the green selection label.
- If a group is jammed and empty simultaneously, show JAM and its red zero counter. JAM is steady red; only explicitly defined damage indicators blink.

### Blink behavior

- Initial presentation default: a synchronized one-second cycle, 500 ms visible red / 500 ms hidden, for the affected FUEL label and (DMG)/(FAIL) marker only.
- Reserve their full width even during the hidden phase so surrounding text never shifts.
- Use presentation time rather than frame counts; blinking must not depend on frame rate or simulation speed and must not write to simulation state. Pause freezes the blink phase exactly as displayed. On resume, continue from that phase without counting paused time or catching up. Apply this to fuel, DMG, and FAIL blinking, including both engine markers.
- Reset blink state at mission changes. Preserve live-flight-only visibility and replay exclusion.
- Fuel and throttle numbers retain their existing formatting and independent warning-color rules.

Sources: src/sim_world/damage.c (player_critical, player_engine_hit, plane_hit_zone, player_engine_update); src/sim_world/fm_core.c (initial engine power capacity); src/sim_world/weapons.c (drop-tank removal).

## Text colors and warnings

Use the existing in-game palette for warning text, retaining the original font. Reuse the game's red warning-text color and a suitable in-game yellow. Exact palette indices must be verified visually in the flight palette before implementation; do not assume an RGB color or claim an unverified index. The priority-3 message path currently uses index 0xCF, which is a candidate to inspect rather than a confirmed red mapping.

| Element | Condition | Color |
|---|---|---|
| Gunset label | Group is selected for firing | Green |
| Gunset label | Group is not selected | Normal text color |
| TMP value | Cockpit overheating warning is active for either applicable engine | OVERHEATING in red |
| TMP value | No overheating warning | OK in the normal text color |
| THR value | Current throttle and oil condition put either applicable engine in its heating regime | Red |
| Gunset ammunition count/indicator | Remaining ammunition is zero | Red |
| Gunset ammunition count/indicator | Remaining ammunition is greater than zero and at or below 20% of that gunset's full load | Yellow |
| Gunset ammunition count/indicator | Remaining ammunition is above 20% | Normal text color |
| Combined AMMO total | Both gun groups are empty | Red |
| ROCKETS remaining count | Zero | Red |
| BOMBS count | Zero after depletion | Red |
| TORPEDO count | Zero after depletion | Red |

- Apply warning colors to the affected values/indicators and the explicitly defined damage labels; keep unrelated labels and readings in their normal color. In particular TMP's OVERHEATING text is red.
- Red takes precedence over yellow. At exactly 20%, use yellow; at zero, use red. Determine the threshold from the unrounded count, not a rounded percentage.
- Compare each gunset with its own full-load reference from the aircraft loadout. Do not compare it with the other group's capacity, the combined pool, or a partially depleted mission-start count.
- Apply yellow/red ammunition thresholds independently to the visible A and B counts, whether active or inactive. Keep the green activation highlight on the gunset label separate from the ammunition number: the number independently uses normal, yellow, or red text. The combined total is red only when all gunset ammunition is zero; an empty group must not make a nonzero combined total appear empty.
- No low-ammunition yellow threshold is requested for rockets, bombs, or torpedoes; only their zero state is red.
- Keep an exhausted carried weapon's zero count visible so its red state can be shown. Equipment that was never fitted should use the agreed absent treatment, without implying depletion.
- Unlimited settings still display stored numbers; color is based on those same numbers, not on the unlimited toggle.

### THR heating warning versus TMP overheating warning

These are deliberately different signals. THR can turn red before the cockpit overheating light comes on. TMP remains OK until that light's flag is active, and can remain OVERHEATING while the pilot reduces throttle to cool the engine.

Mirror the existing heating condition in player_engine_update: effective heating input = player throttle + (255 - (engine oil condition >> 7)); the temperature rises when this input is greater than 244. The code holds temperature between the cooling and heating thresholds and cools below 232. Use the existing engine-realism enable state; do not warn that heat is being simulated when that simulation is disabled. On twin-engine aircraft evaluate the applicable oil conditions and warn if either engine meets the heating condition. Do not use a fixed displayed throttle percentage: oil damage changes the boundary.

This is a presentation warning only and must not alter throttle, temperature, or damage behavior.

## In-flight message placement

Move ordinary temporary top messages to the bottom of the flight view, retaining their font, colors, priority, duration, wrapping, and speaker names.

- Higher-priority messages already use the bottom. Stack both channels upward without overlap.
- Preserve priority, advisory ordering, repeat timers, replacement behavior, and message lifetimes. Do not introduce a new message queue or rotate HUD statuses through the message bar.
- Source inspection: advice_step selects the first matching advisory each simulation step; warn_tick applies repeat timing; msg_show uses priority-based message slots. This can produce messages appearing one after another, but does not guarantee every event is queued and displayed.
- Persistent HUD indicators remain visible together, independent of which temporary warning message is currently shown.
- Update background restoration together with drawing coordinates to avoid stale text or damaged cockpit artwork.
- For cockpit views, position messages above the instrument panel rather than covering instruments.
- Keep messages clear of the HUD in the external player view.

Sources: src/sim_flow/messages.c (msg_box, msg_unbox, msg_draw/msg_erase); src/sim_flow/frame.c (ap_draw_frame).

## Font and illustrative content

Use original FONT3.FNT, the cockpit's 8-pixel-high bitmap font, through the existing game text renderer. The enhanced renderer preserves/scales 2D text over the higher-resolution scene.

Layout assets are in release/font-layout/. FONT3-Layout.ttf reproduces the bitmap shapes for design applications; the runtime should reuse the original resource, not require the exported TTF.

Illustrative content, not final positioning or live readings:

```text
THR       100%
IAS (MPH) 250
ALT (FT)  12000
TMP       OK

GUNS      6/8 .50 CAL
AMMO      3400  A: 2550  B: 850
BOMBS     2
ROCKETS   8 / 2

FUEL INT  100%
FUEL EXT   35% [D]
```

Placement, spacing, normal text color, contrast treatment, and absent formatting remain part of the user's layout work. Warning colors and exhausted-weapon zero states follow the rules above. Allow for TMP OVERHEATING and long gun descriptions. Keep the aircraft and central flight view readable.

## Implementation boundaries

- Keep additions scoped to presentation, launcher preferences, and the minimum necessary camera-entry tracking.
- Preserve flight dynamics, damage, fuel consumption, weapon behavior, and original resources.
- Keep the existing native Windows build and SDL3/wxWidgets architecture.
- The HUD is unavailable with --classic. Bypass all new HUD rendering in Classic mode. Keep the original message placement and presentation in Classic mode too, preserving its faithful interface.
- Replay exclusion must cover playback even when its controls resemble live-flight controls. vcr_is_playing checks session mode 2; demo and live-session transitions must also be considered.
- Restrict rendering to an active live flight, not merely a non-replay session left active during debriefing or dialogs.

## Acceptance checks

1. Enter and right-mouse clicks show/hide the HUD in the approved player view; panning still works.
2. F-key, other-aircraft, weapon, death, replay, and demo cameras do not show it. Returning from another camera cannot accidentally retain visibility.
3. MPH/KT preference persists through launcher restart and changes the speed conversion and IAS (MPH)/IAS (KT) label only; the numeric value has no unit suffix. Compare the derived speed scale against cockpit readings and known motion.
4. ALT (FT) agrees with the cockpit reference and is not mislabeled as ground clearance; the numeric value has no unit suffix.
5. Thunderbolt starts with 3400 represented rounds at a full load; 6/8/2 selection and unequal group depletion update correctly. Verify that the total equals the visible A/B counts, green gunset labels follow 6/8/2 cycling, and inactive counts stay visible. Check the Zero with separately labeled 7.7 mm and 20 mm counters, using its actual loadout mapping/capacities.
6. Bombs disappear from the available count after release; torpedoes are labeled separately. Rockets decrease by two, or one for a final odd rocket.
7. Internal/external percentages match reservoir state. Check partial-fuel starts, external-first consumption, an empty attached tank, and D jettison with fuel remaining.
8. Unlimited modes retain numeric readings; normal firing/burn does not decrement them. Jettison and damage still reflect actual state.
9. TMP follows cockpit overheating lights exactly, including either engine on a twin-engine aircraft.
10. Simultaneous bottom messages wrap and stack correctly, expire cleanly, and leave no stale pixels; cockpit instruments remain clear.
11. Check standard and widescreen output, fullscreen/windowed modes, and multiple resolution scales for clipping and legibility.

12. TMP OVERHEATING uses the verified in-game red; OK returns to normal. THR turns red in the heating regime before overheating, and returns to normal when heating stops even if TMP is still warning. Check oil damage, both engines, and disabled engine realism.
13. Each gunset is normal above 20%, yellow at or below 20% while nonzero, and red at zero. Verify unequal group capacities, one group empty while the other has rounds, and red precedence at zero.
14. Exhausted rockets, bombs, and torpedoes retain red zero counts. Never-fitted equipment uses the absent treatment. Verify warning palette colors across flight lighting/palette changes.

15. Trigger an actual internal fuel leak: FUEL INT blinks red while its percentage stays readable. Normal fuel burn, low fuel, empty external tanks, and D jettison do not falsely trigger it. Verify the red blink remains latched after the leak flag clears at zero fuel, survives view changes, and resets on mission restart/new mission.
16. Direct engine hits, oil leaks/oil depletion, sustained overheating damage, and mission-start damage produce THR (DMG); only (DMG) blinks red. Verify one- and two-engine aircraft, independent heating/TMP states, and no false damage indication from zero throttle or fuel exhaustion alone. Actual zero engine health shows blinking (FAIL) instead of (DMG) for that engine. Verify E1 failed/E2 healthy, E1 healthy/E2 failed, one failed/one damaged, and both failed; each condition must be independently identifiable.
17. Blink timing remains consistent at different frame rates, reserves text width, resets between missions, and stays absent in replays. Pause during both visible and hidden phases: all warning blinks freeze, then resume from the same phase without catch-up.

18. Gun jams show steady red JAM beside the affected group and clear after unjamming; active labels stay green even when jammed or empty. Check simultaneous JAM and zero ammunition.
19. --classic shows no new HUD and retains original message placement. Enhanced live flight retains the approved view scope; replay/demo remain excluded.
20. Multiple simultaneous events preserve the original advisory order, repeat timing, and message replacement behavior. HUD indicators can coexist without depending on message sequencing.

## Next step

Finalize the visual layout using the exported FONT3 assets, then implement the agreed HUD and message relocation. Run the acceptance checks against the native build before marking the feature complete.

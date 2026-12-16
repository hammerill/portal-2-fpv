# Portal 2 FPV — MODLOG

Development journal. Historical: when it disagrees with libfpv's
docs/INTEGRATION.md or libfpv.h, those win.

## Environment (recon 2026-11-10)

- Portal 2 PatchVersion 2.0.0.1 (steam.inf), 32-bit (`portal2.exe`, `engine.dll`
  PE32). D3D9 through `shaderapidx9` (d3d9.dll); `-vulkan` uses `shaderapivk`
  over `dxvk_d3d9.dll`. A native Linux build is there too (not targeted yet).
- Interfaces: VEngineClient015, VEngineServer022, EngineTraceServer004,
  VEngineCvar007, VClient016, VClientEntityList003, VSERVERTOOLS001,
  ServerGameDLL005, PlayerInfoManager002, VFileSystem017.
- `engine.dll` loads server plugins from `addons/*.vdf` at startup; callbacks
  are version 3 (ClientFullyConnect after LevelShutdown).
- Portal 2 Authoring Tools installed: studiomdl.exe, vtex.exe, hlmv.exe, hammer.
- Default binds that matter: F7 = `load quick` (the mod takes it while
  loaded), E = +use, F = +mouse_menu (coop), C = voice, R = swap_ss_input,
  T = say, Q = taunt menu. F8, Y, G, 1, 2 are free.
- Workshop: maps only (BSP + packed content + VScript). No native code, so
  the mod can't be a Workshop item; it ships as a plugin zip.

## Decisions (agreed with the user 2026-11-10)

- Plugin zip, no Workshop map. Windows first. Single player only.
- Radio: fire portals (limited to what Chell's gun has), use, grab, fly
  through portals keeping momentum. All puzzle elements react.
- Pilot view (F): Chell walks while the drone keeps doing things (two players).
- Enemies aim at the drone: an npc_bullseye follows it (no stand-in needed;
  chambers are small and nothing streams).
- A real .mdl for the drone (generated, compiled with studiomdl).
- libfpv extended for this (uncommitted in ~/Projects/libfpv): game controls
  on radio switches, linked portals, pushes, cargo.

## Checklist (libfpv docs/INTEGRATION.md, synced with libfpv 1.9.1 on 2026-12-16)

Each line: **done** (verified in game), **to do**, or **n/a** (why).

Every game:
- The overlay owns all input while open: **done** on Windows (the cursor's
  re-centring stubbed, the user command zeroed). To do: check every channel
  (mouse look, click, wheel, keys) in a level and in the menus; macOS by hand.
- Lens distortion: **done** (a 64x36 warped grid, no shaders).
- The video feed: **to do**, built 2026-12-16, not seen in game yet.
  `src/video.cpp` draws it with libfpv's `fpv_video_d3d9.h` (shaders
  compiled on a thread by d3dcompiler_47.dll) and opts in with
  `FPV_INIT_VIDEO_FEED` only when the compiler loads; the FOV follows the
  camera's picture aspect with the resolution effect. Check: F8 > Camera >
  Video feed on and off, analog noise, digital, a 4:3 camera on 16:9
  (bars), signal lost (the feed's snow; with the noise off, our static),
  and that the game's next frame doesn't flicker (the renderer restores
  through a D3DSBT_ALL state block, which flickered here once before). macOS:
  **n/a** for now (no HLSL compiler for source-recomp's Metal device; the
  mod doesn't opt in, so F8 shows the feed as unavailable).
- World collision: **done**. Seeing the collision (x-ray): **to do**.
- No game UI in FPV: **done** for the HUD, viewmodel and crosshair. To do:
  check captions/subtitles and instructor hints in FPV.
- OSD disable switch: **to do** (nothing of the game's UI is kept in FPV,
  so it should hold; flip the switch in game).
- Wind: **to do** (`fpv_wind_*` unused; funnels are pushes, not wind).
  Weather: n/a (indoor chambers). Fans and explosions: to do.
- Damage: **done** for turrets, goo, `trigger_hurt`, fizzlers, impacts.
  To do: rocket turrets / explosions, lasers burning the props.
- The drone model: **done** (a compiled .mdl, chase and LOS views).
- Input (edges, focus, baseline, scancodes): **done** (physical keys).
- Spawning: **done** (on the floor in front of Chell, 4 units up).
- Audio: **done** on Windows; macOS not heard yet.
- Sound effects for reactions: impact bump **done**
  (`SolidMetal.ImpactSoft`, cooldown), refused **done**
  (`Portal.Button_Locked`), portal pass **done**. Launch, recall and the
  camera switch: **to do**.
- Game controls: **done** (portals, use, grab on radio switches).
- Replays: **to do** (no `fpv_record_host_data`, ghost, or free camera).
- About tab: `host_title`, `host_name`, `host_build` **done** (build_info.h,
  generated on every build; CI sets `P2FPV_VERSION=build-<run>`).
  `host_url`: **done**, https://github.com/hammerill/portal-2-fpv (given by
  the maintainer 2026-12-16, loads with 200; also in VERSIONINFO's Comments).
- Version info in the binaries: **done** (src/version.rc in core.dll and
  portal2-fpv.dll; objdump shows the resource directory).
- Label the mod `libfpv`: **to do**, renamed 2026-12-16 (the maintainer
  agreed), not seen in game yet: `addons/libfpv.vdf`, `addons/libfpv/`
  with `libfpv_portal2.dll` / `.so` and `libfpv_portal2.log`,
  `models/libfpv/` and `materials/models/libfpv/` (model recompiled),
  `scripts/vscripts/libfpv.nut` with `libfpv_*` helpers, entities
  `libfpv_model` / `libfpv_eye` / `libfpv_rel` / `libfpv_boom<n>`, the
  core's exports `libfpv_core_*`. The deploy scripts delete the old layout;
  the loader deletes an old `addons/portal2-fpv.vdf` and stays idle while
  the old plugin is loaded in the same session (a ZIP extracted over an old
  install). Kept: `host_name` `portal-2-fpv` (the recordings folder), the
  release ZIPs' names (download links), `core.dll`, `fpv-data/`.
- Testing without a human: **done** (devtools autotest, tools/p2.sh).

With a character:
- The pilot (F, links from the pilot, GPS home): **done**.
- The piloting pose: **to do**.
- The player's choices (`fpv_pilot_set_support`): **done** (stand-in).
- Standing in for the drone: **done** (doors, turrets).

When the game has them:
- Portals: **done**. Pushes and cargo: **done** (faith plates, funnels,
  cube on a line).
- Gravity: **n/a**, Earth's (libfpv's 9.81 m/s^2, not sv_gravity's 600
  u/s^2, by choice). The player's gravity factor (F8 > Fly > Gravity,
  libfpv 1.9) needs nothing from the mod, except that the funnel cancels
  exactly 1x gravity: at 2x the drone sags in a funnel (libfpv has no
  getter for the factor). Faith plates replace the velocity every tick, so
  they don't care.
- Moving surfaces: **to do** (elevators, moving platforms).
- Cheats: **n/a** (a puzzle game: the drone isn't spent, respawn stays).

## libfpv changes made for this mod

- `fpv_controls_set` / `fpv_control_poll`: the game's own actions on radio
  switches/buttons (per-radio, by name, in radio_mappings.json), keys
  (settings.json) and gamepad buttons; the wizard sets them up next to the
  flight modes ("Set up game controls"), F8 > Controls lists them.
- `fpv_portals_set`: linked openings; the sim passes the drone through at
  1 kHz (pose, velocity, spin turned), drops contacts inside an opening's
  hole, continues raycasts through it, and turns frame.camera through an
  opening the lens has passed. `frame.portal_passes` / `last_portal`.
- `fpv_drone_push`: set or add velocity (faith plates, funnels, gel).
- `fpv_drone_set_cargo`: mass, inertia and a collision sphere.
- Tests: portals, push, cargo, game_controls; wizard: game controls.

## Engine facts used (verify in game)

- ClientMode from IBaseClientDLL::HudProcessInput (vtable 10): call at +4 to
  GetClientMode, g_pClientMode at GetClientMode+19 (SAR). OverrideView 18,
  CreateMove 24.
- Server entity list: IServerTools vtable 1 (GetIServerEntity) + 61 = CEntInfo[]
  (SAR). 0x2000 entries, handle = index (16 bits) | serial << 16.
- CBaseEntity: GetServerClass 9, GetDataDescMap 11, GetRefEHandle 2.
  C_BaseEntity: GetDataDescMap 15, GetPredDescMap 17. GetClientClass through
  IClientNetworkable (entity + 8), slot 2; slot 18 of the entity is not it.
- D3D9: the game's device is D3D9Ex (shaderapidx9+da5d8 holds it). d3d9.dll
  gives each device its own heap copy of the vtable, so patching a dummy
  device's vtable does nothing: the loader finds the game's device (the
  object in shaderapidx9's data whose slot 17 is d3d9's Present) and patches
  its vtable (Present 17, Reset 16, PresentEx 121, ResetEx 132).
- npc_bullseye is solid: TraceFirePortal from the drone started inside it
  (result 9, PASSTHROUGH_SURFACE). It is made SOLID_NONE around the call.
- The console's `jpeg` command screenshots the game without the mod's hook.
- The cursor: Source re-centres it every frame through user32 SetCursorPos
  imported by inputsystem.dll (and vgui2.dll), even with cl_mouseenable 0.
  While the overlay is open those import slots point to a no-op.
- Console commands run from inside the server's GameFrame (`map`, `load`)
  shut the server down from inside its frame ("pack entities with invalid
  local client state") and drop the game to the menu. The bridge runs from
  a SetTimer timer on the main thread (between frames, also at the menu).
- Field names (server.dll): env_portal_laser m_vStartPoint / m_vEndPoint /
  m_bLaserOn; projected_tractor_beam_entity m_vecStartPoint /
  m_vecEndPoint, m_hOwnerEntity; prop_tractor_beam m_bEnabled,
  m_flLinearForce (negative = reversed); trigger_catapult
  m_flPhysicsVelocity / m_flPlayerVelocity, m_hLaunchTarget,
  m_vecLaunchAngles; trigger_hurt m_flDamage (goo: hundreds).
- A drone spawned with its centre on a floor's surface fell through it (the
  rays start in the solid): spawn 4 units up.
- Paint (gel) has no trace flag; it needs IVEngineServer's
  SphereTracePaintSurface (vtable slot not known yet).
- IServerTools: SetKeyValue(char) 13, CreateEntityByName 14, DispatchSpawn 15.
- PrecacheModel is IEngineTool (VENGINETOOL003) 61, not IVEngineServer
  (calling 61 there crashed in engine.dll). IVEngineClient: GetScreenSize 5,
  GetViewAngles 18, SetViewAngles 19, IsPaused 86, ExecuteClientCmd 104.
- ICvar::FindCommandBase 13; ConCommandBase::m_nFlags at +20.
- CWeaponPortalgun::TraceFirePortal and FindPortal by SAR's patterns (both
  match once in this server.dll). Placement result <= 2 is a success.
- VScript (server): no EntIndexToHScript; FindByClassnameNearest, FindByName,
  SetOrigin/SetAngles/SetVelocity, EntFireByHandle. The console splits on ';',
  so the mod writes scripts/vscripts/libfpv.nut with one helper per action.

- Player flags (m_fFlags): FL_NOTARGET is 0x8000 here (Source 2013's 1<<15
  shifted by FL_ANIMDUCKING); writing it on the server makes AI ignore her.
  m_takedamage 0 = no damage. (Neither is used: the stand-in is targeted
  and hurt like Chell, the damage goes to the drone.)
- AI aims at a player at origin + m_vecViewOffset * 0.7..1.0
  (CBasePlayer::BodyTarget), and the server's PVS is from origin + view
  offset. Writing m_vecViewOffset alone doesn't last: the player's movement
  resets it to the game's view vectors (CViewVectors::m_vView, server.dll
  data, found by its floats 0 0 64 / -16 -16 0 / 16 16 72) every tick.
  Patching m_vView itself holds (server and client see it).
- tools/deploy.sh used to hide a failed build and deploy the old core: it
  now stops. The `noclip` command's handler checks
  sv_cheats itself (clearing FCVAR_CHEAT is not enough), but writing
  m_MoveType (8 noclip, 2 walk) works and the client follows.
- `DisableDraw` / `EnableDraw` inputs work on the player (EF_NODRAW, also in
  portal views) and on her portal gun (VScript GetOwner() finds it).
- The player's hull touches triggers wherever the server puts her (VScript
  SetOrigin every tick, noclip): a door's proximity trigger opens it.
- `map` from the bridge while in a level drops the game to the menu (a
  network message dump in the console); from the menu it loads fine.
- A libfpv can't be unloaded (it pins itself) or replaced on disk while it
  runs, but `fpv_global_terminate` stops its threads, the Configurator
  server and SDL; a copy under another file name then starts fresh in the
  same process (its own globals, Betaflight included).

## Log

- 2026-11-10: libfpv extended and tested (Linux 41 tests / 794 checks,
  wizard 75 + 95; win32 built). Plugin written: loader
  (hot reload, D3D9 hooks, cmd.txt bridge), core (sdk, drone, world,
  gameplay, render, audio, devtools). Model generated and compiled.
  Nothing tested in game yet.

- 2026-11-10, first session in game (sp_a2_dual_lasers): fixed the
  PrecacheModel and GetClientClass crashes, added crash.txt (a vectored
  handler: module+offset and the stack's return addresses). Verified: launch,
  FPV / chase / LOS cameras, HUD hidden, Chell in third person, collision
  (flew into the girders), the model and its colours, firing portals from the
  drone (bumped next to the other), flying through a portal pair with the
  velocity turned and the camera through. The D3D9 hook rewritten (never
  fired before): needs the restart to verify.

- 2026-11-10, second session in game: D3D9 hook verified (OSD, fisheye,
  overlay drawn). Fixed: the overlay's mouse (cursor re-centred), the laser
  and funnel field names, the faith plate aim (libfpv's real gravity, held
  on the arc against drag), goo (a lethal trigger_hurt or falling out of the
  world respawns the drone; a respawn loop on the stale frame), the drone
  falling through a floor it spawned on, the bridge (`map` from GameFrame
  dropped the game to the menu). Verified by script: lasers, grab/carry/drop
  (a reflector cube keeps redirecting), pedestal button (cube dropper),
  cube on a floor button (the indicator lights), faith plate, goo, turrets
  (deploy and shoot the drone), excursion funnel (carried at its speed),
  fizzler (respawn). Dev: autotest words f8, at=x,y,z[,yaw]; status lists
  lasers and funnels.

- 2026-11-11, in the running game (no restart): libfpv swapped live
  (libfpv-live/, fpvapi.cpp). libfpv: game controls are INSTANT (default:
  once per press; on a radio switch once per flip, either way), HOLD or
  SWITCH, the setup's "It's a button" box and its hints say so; cargo on a
  winch line (its own body; the rigid cargo's inertia made the quad
  unflyable and its sphere started in the floor). Verified by script:
  a cube lifted on the line in angle mode at 0.35 kg, level and steady;
  the stand-in (Chell hidden, noclip, notarget, no damage, carried 12
  units above the drone) opens sp_a2_dual_lasers' entrance door from the
  arrival elevator and brings her back to her spot (on the elevator's
  floor brush, which moves).

- 2026-11-11, later: objects flickered during the stand-in (her eye, 76
  units above the drone, was inside ceilings: the PVS from there dropped
  them). Her eye is now the drone's centre (the first try only wrote her
  view offset, which the game reset every tick: the view vectors are
  patched now). The stand-in no longer makes
  her notarget or immune: turrets target the drone (Chell) and shoot at its
  exact position; her lost health breaks the drone's props. Game controls
  on a radio switch: hysteresis and a 30 ms debounce (a switch held ON
  fired by itself). Not checked in game yet: turrets against the stand-in.

- 2026-11-12, macOS (Apple silicon, Portal 2 recompiled by source-recomp):
  the mod builds as a native arm64 plugin (portal2-fpv.so, really a dylib,
  + core.dylib, hot-reloaded) that source-recomp's runtime loads in place of
  a Linux module (its branch feat/native-plugins: runtime/native_plugin.h).
  Engine pointers are 32-bit game addresses everywhere (src/guest.h); calls
  into the game go through the runtime. Linux ABI pitfalls found: vtable
  indices shift (GCC's two destructor slots; SAR's IEngineTool::PrecacheModel
  61 is wrong on Linux, 62 is right: 61 wrote a float over the client mode),
  typedescription_t's inputFunc is a two-word member pointer (64-byte
  records). Every Linux index checked against the binaries' vtables.
  Verified in game (kamikaze build): plugin load, hooks, map load, launch,
  arming and flight, stand-in, OSD, fisheye, chase view, model, F8 overlay,
  TraceFirePortal (result 8 on black metal). Not checked: a portal placed,
  the overlay's mouse by hand, a radio, audio by ear, the Windows build after
  the refactor (it should compile; CI will tell).

- 2026-12-16, synced with libfpv 1.9.1's integration guide: the spec's
  checklist copied above with each line's state. Added the video feed
  (src/video.cpp, libfpv's D3D9 renderer; Windows only), `host_build` from
  a generated build_info.h, and VERSIONINFO in both DLLs. libfpv 1.8-1.9's
  other changes need nothing here: the Configurator hint is libfpv's own
  toast, the gravity factor is applied by libfpv (see the checklist's
  Gravity line), and the D3D11 renderer is for other games. Built (kamikaze
  and release); nothing checked in game yet.

- 2026-12-16, later: `host_url` set (the maintainer's link), and the mod
  renamed to `libfpv` in game (see the checklist's label line). After the
  first deploy of this, restart the game: the loader's name changed.

## Next — start here

In game, with the hot reloader (tools/deploy.sh core, tools/p2.sh). After a
game restart the bridge works from the main menu: `tools/p2.sh cmd "map X"`.
1. Done: plugin, cameras, OSD/fisheye/overlay, collision, portals (fire and
   pass), use, grab (on a line), floor/pedestal buttons, lasers, turrets,
   faith plates, funnels, fizzlers, goo, the stand-in (doors).
   Not checked yet: a stand-in Chell over a floor button (her feet are 12
   units above the drone so a landed drone doesn't press it), the line
   through a portal, grab on a radio switch by hand.
2. By hand (the user): the keys F / C / R / Y, the overlay's controls page,
   a radio with the game controls on its switches.
3. Not verified: a cube fizzled while carried (same Dissolve path as
   drop), a turret knocked over by the drone, a reversed funnel.
4. Gel: find IVEngineServer::SphereTracePaintSurface's slot, map paint
   colours to the repulsion / propulsion materials (already declared).
5. The PVS around a far drone (pilot view), the game's sound listener.
6. The "nothing to use" sound (Portal.Button_Locked) once logged a missing
   buttons/button2.wav.

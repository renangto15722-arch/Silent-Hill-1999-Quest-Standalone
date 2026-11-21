/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "pc_config.h"
#include "lang_pack.h"
#include "pc_title_style.h"
#include "lang_text.h"
#include "pc_binds.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stddef.h>
#include "xa_player.h"
#include "sh_log.h"

static float PcCfg_ClampF(float v, float lo, float hi)
{
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}


s_PcConfig g_PcConfig = {
    .windowWidth    = 640,
    .windowHeight   = 480,
    .fullscreen     = 0,
    .confineCursor  = 1, /* borderless/fullscreen pointer trap; alt-tab still releases it */
    .disableCulling = 1,
    .drawDistancePct = 100, /* 100 = vanilla ~61u; 200 doubles it (worth it with fog turned down) */
    .preloadChunks  = 1,
    .vsync          = 0,
    .refreshRate    = 0,
    .fpsCap         = 30,
    .weatherSimHz      = 60,   /* per-frame weather sim; 30 = the console's cadence */
    .snowSize          = 100.0f, /* snow flakes at their original size */
    .cutsceneLineGapMs = 300,
    .darkHarry         = 1,   /* on by default for now */
    .darkHarryAfkSec   = 300, /* five minutes */
    .darkHarryDistance = 14,
    .darkHarryX        = 0,   /* unset: see dark_harry_x */
    .darkHarryZ        = 0,
    .msgVoiceTailMs    = 1000, /* added text-box voices hold 1s past the clip */
    .skipIntros     = 0,
    .showConsole    = 0,
    .psxDither      = -1, /* -1 = absent; see the dithering/texture_filter migration */
    .dithering      = 1,  /* PSX ordered dither on, the long-standing default */
    .textureFilter  = 0,  /* point sampling */
    .scaling        = 2,  /* bilinear: what the present blit always did */
    .imageAdjustScope = 1, /* world frames only; menus and FMVs left alone */
    .widescreenMode  = 1, /* 0=pillarbox, 1=Hor+ (default, no bars + correct proportions), 2=stretch */
    .menuPillarbox   = 1, /* 1=pillarbox 2D screens (black bars), 0=stretch to fill */
    .allowLooseFiles = 0, /* 0=disc image only, 1=scan gamedata/load/ first */
    .hdMaps  = 1, /* loose HD paper maps (gamedata/load/TIM/MP_*, MR_*) */
    .hdMenus = 1, /* every other loose HD image (menus, title, tips, logos) */
    .residentTextures = 1, /* 1=expanded chunk-texture pool w/ per-slot GL textures (whole map textured), 0=vanilla 8+2 VRAM pool */
    .texturePacks = 1, /* 1=scan gamedata/texturemods/ for DuckStation texture packs (loose dirs or .zip) */
    .texpackCacheMb = 2048, /* composed-canvas cache RAM cap; kills pack re-compose stutter on chunk churn */
    .texpackBudgetMb = 6144, /* HD pack GL-texture cap; generous for 64-bit/real VRAM + big packs (0 = unlimited) */
    .texpackWorkerThread = 1,
    .texpackLazyMs = 4, /* per-frame wall-clock budget for the on-demand pack composer (pop-in speed vs frame cost) */
    .dumpTextures = 0, /* 1=write every decoded texture upload to gamedata/dump/ as a pack-named PNG (modding aid) */
    .attractDemos = 1,
    .menuFpsUnlock = 0, /* PSX menu cadence: one vblank, 60fps. Opt in to follow fps_cap.
                         * Cursor and repeat speeds on those screens are per-frame, so a
                         * 240Hz menu moved them four times too fast (reported). */
    .lowHealthGlow = 0, /* 1=pulsing red edge glow below 20 hp (SH2 remake style); off by default */
    .bulletDecals = 0, /* 1=bullet-hole decals at player gunshot impacts (gamedata/decal.png); off by default */
    .globalCharaPool = 1, /* 1=all chara assets resident PC-side + chara_global.dll AI backfill (SPAWN anything anywhere) */
    .wholeMapExteriors = 0, /* EXPERIMENTAL: texture+draw every exterior chunk (whole town visible; heavy with fog weakened) */
    .usePgxp        = 0, /* 0=affine textures (PSX look), 1=PGXP perspective correct (WIP) */
    .itemDepthProbe = 0, /* 1=one-shot [ITEMDEPTH] depth dump per item-screen entry (diagnostic) */
    .charaPrimProbe = 0, /* 0=off, else e_CharaId to trace: one-shot [CHARAPRIM] per-model submit/reject dump */
    .psxPolySizeCull = 1, /* 1=PSX GPU parity: cull triangles with screen bbox >1023x511 (hardware never drew them) */
    .msaaSamples    = 0, /* 0=off, 2/4/8 = MSAA sample count */
    .renderer       = "gl", /* native OpenGL — the long-tested path */
    .postProcess    = 0, /* 0=off, 1.. = post-process look */
    .tonemap        = 0, /* 0=off, 1=Reinhard, 2=ACES, 3=Filmic */
    .flashlightMode = 0, /* 0=Classic (PSX), 1=Classic+Shadows, 2=Modern, 3=Modern+Shadows */
    .perPixelFlashlight = 0, /* DERIVED from flashlightMode */
    .flashlightShadows  = 1, /* per-pixel flashlight casts real-time shadows (on by default; only visible when perPixelFlashlight is on) */
    .fogStrength          = 1.10f, /* PSX-matched density; lower reveals more of the widened draw distance */
    .flashlightIntensity  = 1.20f, /* per-pixel flashlight cone brightness scale, 0..3 */
    .flashlightSize       = 3.00f, /* per-pixel flashlight cone coverage multiplier */
    .flashlightIntensityFps = 2.10f, /* FPS-mode brightness (head-mounted) */
    .flashlightSizeFps      = 1.30f, /* FPS-mode coverage (tighter than third-person) */
    .postProcessIntensity = 1.0f, /* post-process effect mix, 0..1 */
    .tonemapIntensity     = 1.0f, /* tone-map mix, 0..1 */
    .brightness           = 1.0f, /* output image brightness; 1.0 = neutral */
    .contrast             = 1.0f, /* output image contrast;   1.0 = neutral */
    .saturation           = 1.0f, /* output image saturation; 1.0 = neutral */
    .xaVolume             = 1.0f, /* XA cutscene-voice volume, 0..1; 1.0 = unchanged */
    .fmvVolume            = 1.0f, /* FMV movie (SDL PCM) volume, 0..1; 1.0 = unchanged */
    .fmvPsxVolume         = 1,    /* PSX-faithful 80/128 movie-audio attenuation (SsSetSerialVol) */
    .enableDebugLog = 0, /* 0=no SilentHill.log, 1=write SilentHill.log (debug builds) */
    .glVerbose      = 0, /* 1 = log GL/GLSL details + shader info logs on success; failures always log */
    .allowDebugControls = 0, /* 0=off (default), 1=enable dev/cheat keys */
    .controllerMovement = 2, /* 0=analog, 1=dpad, 2=both */
    .movementOriginal = 1,   /* 1 = PSX lower-body movement machine (default); 0 = legacy PC shim */

    .controlStyle        = 0, /* 0 = Classic (default), 1 = TPS */
    .allowMouseSecondary = 1, /* deprecated: mouse + alternate binds always active */
    .invertMouseY        = 0,
    .invertControllerY   = 0,
    .tpsCameraCollision  = 1, /* pull the TPS/OTS eye in off walls (off = eye may pass through geometry) */
    .tpsOtsAim           = 1, /* raising the gun in TPS eases the camera into the OTS shoulder framing */
    .crosshair           = 0, /* draw a center crosshair while aiming in TPS/OTS */
    .crosshairStyle      = 0, /* 0 = cross (+), 1 = dot, 2 = circle, 3 = dashes/gap */
    .crosshairSize       = 100.0f,
    .textSize            = 100.0f,
    .aimAssist           = 1, /* OTS/TPS free-aim aim assist (mouse body-coverage + controller auto-aim) */
    .mouseCursor         = 1, /* mouse controls cursor puzzles + clickable main menu */
    .altButtonSprint     = 0, /* alt cams sprint from the run control only (off = full stick push also sprints) */
    .immersiveFpsHeadTracking = 0, /* FPS view follows head-bone rotation (experiment, off by default) */
    .control2d               = 0, /* 2D screen-relative movement (experiment, off by default) */
    .control2dSnap           = 0, /* 2D control turns into the direction (0), doesn't snap */
    .minimap                 = 0, /* minimap overlay off by default */
    .anisoLevel              = 8,
    .shadowMapSize           = 1024,
    .minimapCorner           = 0, /* top-left */
    .minimapShape            = 1, /* deprecated; only feeds the old-config migration */
    .configVersion           = 0, /* absent key = pre-versioning; migration runs, then it is stamped */
    .minimapScale            = 100.0f,
    .minimapRequireMap       = 1, /* the map only appears once Harry has found it */
    .minimapShowWithoutMap   = 0, /* no map found: no minimap (1 = empty panel + arrow) */
    .dreamBlur               = 1, /* dream/ghosting screen blur (0 = loading trail only) */
    .dreamBlurStrength       = 1.0f, /* feedback gain of that blur; 1.0 = hardware */
    .loadScreenMin           = 3.0f, /* seconds the Harry loading screen stays up at least */
    .minimapOpacity          = 100.0f,
    .disableDpadMovement     = 0, /* D-pad still drives movement (off = byte-identical) */
    .menuFilter              = 0, /* menus unfiltered (off = byte-identical) */
    .adsr                = 1,    /* SPU ADSR envelopes on (BGM instrument fades) */
    .audioOutput         = 0,    /* auto: OpenAL detects the system speaker layout */
    .fpsFov              = 71.1f, /* first-person FOV; 71.1 = the game's own projection (H = gsScreenHeight = 224), so the default changes nothing */
    .tpsFov              = 71.1f, /* thirdperson FOV; 71.1 = the game's own projection, no-op */
    .tpsAimZoom          = 100.0f, /* aim dolly = the original zoom; 200 = closest, 0 = none, <0 = pull back */
    .otsFov              = 71.1f, /* OTS FOV (separate from tpsFov); no-op default */
    .otsAimZoom          = 100.0f, /* OTS aim dolly */
    .tpsRestX            = 0,     /* TPS rest offset: centred */
    .tpsRestY            = 0,
    .tpsAimX             = 3686,  /* TPS aim offset X = Q12(0.9) (matches old OTS_OFFSET_AIM when tps_ots_aim on) */
    .tpsAimY             = 0,
    .otsRestX            = 2252,  /* OTS rest offset X = Q12(0.55) (old OTS_OFFSET) */
    .otsRestY            = 0,
    .otsAimX             = 3686,  /* OTS aim offset X = Q12(0.9) (old OTS_OFFSET_AIM) */
    .otsAimY             = 0,
    .fpsHeadX            = -29,   /* FPS eye baseline, Harry body frame (Q12): right(+) */
    .fpsHeadY            = -6836, /* up (PSX +Y is down, so negative = up) */
    .fpsHeadZ            = 919,   /* forward(+) */
    .fpsMeleeSwing       = 0.5f,  /* melee-swing camera pullback cap (world units); 0 = off */
    .reverbScale         = 0.0f, /* 0 = PsyCross default depth->wet scale */
    /* View & aspect. The two Control Types must produce the SAME picture out of
     * the box, and the reference is the maintainer's side-by-side against
     * DuckStation: Advanced at hfov 1.00 / vfov 1.08. Advanced's on-screen shape
     * is hfov x vfov / par = 1.00 x 1.08 / (35/32) = 0.9874; Simple's is
     * (4:3)/(320/224) x trim = 0.93333 x trim, so trim = 0.9874 / 0.93333 =
     * 1.058 -> 1.06. The old 0.98 was this same solve at vfov 1.0 (0.9143 /
     * 0.93333); vfov is a uniform zoom in Simple but a shape change in Advanced,
     * so the trim that keeps the modes agreeing has to move with the vfov
     * default -- at 1.08 a 0.98 trim left Simple ~7% narrower than Advanced and
     * "Reset View Settings" (which lands in Simple) no longer restored the
     * matched picture. Round-trips: the Control Type toggle maps 1.06 <-> 1.00. */
    .aspectRaw           = 0,          /* crt: the framebuffer scanned out to 4:3 */
    .crtAspectTrim       = 1.06f,
    /* 1.0 = the console picture, and now derivable rather than eyeballed.
     * DuckStation's game area measures 465x357 for the 320x224 frame
     * (exactsize.png), i.e. an on-screen pixel aspect of 0.9118, and
     * shape = hfov x vfov / par, so hfov x vfov = 0.9118 x 1.09375 = 0.997.
     * Every value below 1.0 this ever had (0.872, then 0.76 = 0.872^2, then
     * 0.92) was cancelling the fabricated 3/4 world-Y squash in GsIDMATRIX2,
     * not correcting a real aspect error. That squash is gone, so these are
     * the honest numbers. */
    /* 1.0 = the console picture, and derivable rather than eyeballed.
     * DuckStation renders the 320x224 frame at 465x357 (exactsize.png), an
     * on-screen pixel aspect of 0.9118, and shape = hfov x vfov / par, so
     * hfov x vfov = 0.9118 x 1.09375 = 0.997. With vfov back at 1.0 this is
     * 1.0, which also puts Advanced on Simple's 0.93333 x 0.98 = 0.9147.
     *
     * Every sub-1.0 value this ever held (0.872, 0.76 = 0.872^2, 0.92) was
     * cancelling the fabricated 3/4 world-Y squash in GsIDMATRIX2, not
     * correcting a real aspect error; 0.944 was the arithmetic of pairing it
     * with vfov 1.06. Both reasons are gone. */
    .worldHScale         = 1.0f,
    /* Vertical FOV as a fraction of the console's 224-row frame. 1.08 matches
     * DuckStation's picture -- the port's visual reference throughout -- which
     * shows slightly more vertical world than a console's exact 224 rows. 1.0 is
     * console-exact but reads a touch tighter than DuckStation. FOV is a near-
     * uniform vertical zoom in Simple (the shape is held by the trim), so above
     * 1.0 reveals a little more geometry top and bottom.
     *
     * Non-1.0 does NOT distort held pickups: the item-take screen and the 2D UI
     * pass pin their ortho to vscale 1 AND the PAR solve (PsxDisplayPixelAspect)
     * matches that, so aspect stays consistent. The inventory renders with Hor+
     * off (g_PcHorPlusEnabled = 0), so the vfov crop never reaches it either. */
    .worldVScale         = 1.08f,
    .pixelAspect         = 35.0f / 32.0f, /* raw mode only: the 350x240 NTSC dot */
    .worldVShift         = 0.0f,       /* the console anchor needs no correction */
    .cutsceneVShift      = 0.0f,       /* cutscenes frame via letterbox bars; neutral by default */
    .mouseSensitivity        = 1.0f,
    .vrEnabled           = 1,    /* VR head tracking on */
    .vrPositional        = 1,    /* full 6DOF (0 = rotation-only 3DOF) */
    .vrRoomscale         = 1,    /* roomscale walking in Classic/FPS */
    .vrScale             = 1.0f, /* world scale: >1 = the world looks bigger */
    .vrRoomscaleScale    = 1.0f, /* roomscale step amplification */
    .vrTrackCutscenes    = 1,    /* keep positional tracking in cutscenes */
    .vrStereoDepth       = 0.032f, /* stereo half-IPD (meters) */
    .vrStereoConv        = 0.0f,   /* stereo convergence (pixels) */
    .vrGameViewMode      = 2,      /* gameplay defaults to Full VR */
    .vrCutsceneViewMode  = 0,      /* in-engine cutscenes on the cinema screen (FMV always there too) */
    .vrAutoScreen        = 1,
    .vrHeadsetPreset     = 3,      /* Quest 3S (dev baseline) */
    .vrFlattenPitch      = 1,
    .vrScreenWidth       = 1.6f,   /* ~44 deg wide at 2 m */
    .vrScreenDistance    = 2.0f,
    .vrScreenHeight      = 1.1f,   /* centre height, seated */
    .vrScreenFollow      = 0,      /* cinema screen fixed in the room */
    .vrScreenFollowS     = 0.5f,   /* follow lag (s) */
    .vrFovRollCover      = 10.0f,
    .vrSnapTurn          = 0,      /* smooth turning */
    .vrUiScreenSize      = 100.0f, /* 60 deg wide 2D interface panel */
    .vrHeadsetRes        = 100.0f, /* runtime's recommended eye size */
    .vrEyeRes            = 100.0f, /* eye images at the window's resolution */
    .vrWeaponSize        = 140.0f, /* weapons 40% bigger than the models they replace (tuned 17/11/2026) */
    /* per weapon; -1 = not in the config, filled from vr_weapon_size after load */
    .vrGripScale         = { 160.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, 200.0f, -1.0f },   /* knife 160% (Renan 19/11/2026), shotgun 200% (tuned 17/11/2026) */
    /* Default weapon placement in the hand (VR_Objects), tuned on the Quest 3
     * 17/11/2026. Per row: forward (Z), up (Y), right (X) cm, then pitch (X),
     * yaw (Y), roll (Z) deg; PcConfig_GripSlot order. A vr_grip_<id> line in
     * config.cfg overrides its row. */
    .vrGrip = {
        {  -8.0f,   4.0f, -1.0f,   0.0f,  0.0f,   0.0f },   /* 128 kitchen knife (Renan 19/11/2026) */
        { -16.5f,  -6.0f,  0.0f,  50.0f,  0.0f,   0.0f },   /* 129 steel pipe    */
        {   5.0f,  10.0f, -2.0f,   0.0f,  0.0f,   0.0f },   /* 130 rock drill    */
        {   0.0f,   0.0f,  0.0f,   0.0f,  0.0f,   0.0f },   /* 131 (none)        */
        { -20.0f,  -6.0f, -1.0f,  50.0f,  0.0f,   0.0f },   /* 132 hammer        */
        {   2.0f,   6.0f, -2.0f,   0.0f,  0.0f,   0.0f },   /* 133 chainsaw      */
        {   0.0f,   2.5f, -2.5f,   0.0f,  0.0f,   0.0f },   /* 134 katana        */
        { -10.0f,   2.0f, -1.0f,   0.0f,  0.0f,   0.0f },   /* 135 axe           */
        {  -3.0f,   5.0f, -1.0f,  20.0f,  0.0f,   5.0f },   /* 160 handgun       */
        { -13.0f,   5.0f,  0.0f,  30.0f,  0.0f,   0.0f },   /* 161 hunting rifle */
        { -23.0f,   4.0f, -2.0f,  40.0f,  0.0f,   0.0f },   /* 162 shotgun       */
        {   4.0f,   2.0f,  0.0f,   0.0f,  0.0f,   0.0f },   /* 163 hyper blaster */
    },
    /* Gun aim, tuned on the Quest 3 17/11/2026: forward, up, right (cm), pitch,
     * yaw (deg). vr_aim_* applies to every gun, vrGunAim (VR_Objects Aim rows,
     * values 8-12 of vr_grip_<id>) is each gun's own part on top of it. */
    .vrAimOfs = { 0.5f, 7.0f, -0.5f, -1.0f, -4.0f },
    .vrGunAim = {
        [8]  = {  5.0f,  -6.5f,  2.0f, -20.0f, 4.0f },   /* 160 handgun       */
        [9]  = { 13.0f,   0.0f, -1.0f, -21.0f, 4.0f },   /* 161 hunting rifle */
        [10] = { 33.5f, -12.0f,  3.0f, -24.0f, 4.0f },   /* 162 shotgun       */
        [11] = { 19.0f,  -5.0f,  0.0f,  -6.0f, 3.0f },   /* 163 hyper blaster */
    },
    .vrGunSight          = 2,      /* laser beam + dot on every gun */
    .vrMapScale          = 150.0f, /* Quest: the paper map 1.5x (45 x 34 cm), readable at the headset's resolution */
    .vrMoveDir           = 0,      /* walk where the body faces */
    .vrFlashlightHead    = 0,      /* flashlight along the body/view, as before */
    .vrHeadLock          = 0,
    .vrHolsterOn         = 1,
    .vrHolsterSlot       = { 1, 8, 0, 0, 2, 10 },   /* knife | handgun, -, pipe | shotgun */
    .vrWeaponSelect      = 0,      /* holsters */
    .vrBoxSize           = 16.0f,  /* cm */
    .vrTrainingDummy     = 0,
    .vrShowHitboxes      = 0,
    .vrDifficulty        = 0,
    .vrMeleeCooldownMs   = 500.0f,
    .vrSawHitMs          = 500.0f,
    .vrDrillHitMs        = 600.0f,
    .vrBoxOpacity        = 30.0f,  /* % */
    .vrWWheelDist        = 12.0f,  /* cm */
    .vrWWheelWidth       = 30.0f,  /* cm (1.3 : 1) */
    .vrWWheelHeight      = 23.0f,  /* cm */
    .vrHolsterFwd        = 8.0f,   /* cm: Renan, "holsters mais pra frente" */
    .vrGrabReach         = 6.0f,   /* cm: Renan, more reach, same box (was a fixed 2) */
    .vrCameraHeight      = 0.0f,
    .vrPlayerHeight      = 0.0f,
    .vrGrabRadius        = 0.35f,  /* m */
    .vrWheelSize         = 100.0f,
    .vrWheelOpacity      = 80.0f,
    .controllerSensitivity   = 1.0f,

    /* === CLASSIC scheme: tank controls + fixed PSX camera (the default). The
     * keyboard + controller alternates are intentionally unset (== unbound). === */
    .classic = {
        .keyUp = "Up", .keyDown = "Down", .keyLeft = "Left", .keyRight = "Right",
        .keyCross = "C", .keyCircle = "V", .keyTriangle = "Z", .keySquare = "X",
        .keyL1 = "A", .keyR1 = "D", .keyL2 = "Right Shift", .keyR2 = "Left Shift",
        .keyL3 = "NONE", .keyR3 = "NONE", .keyStart = "Return", .keySelect = "Space",
        .padCross = "a", .padCircle = "b", .padTriangle = "y", .padSquare = "x",
        .padL1 = "leftshoulder", .padR1 = "rightshoulder",
        .padL2 = "lefttrigger", .padR2 = "righttrigger",
        .padL3 = "leftstick", .padR3 = "rightstick",
        .padStart = "start", .padSelect = "back",
        .keyChangeCam = "F9", .padChangeCam = "rightstick",
        .keyReload = "R", .padReload = "NONE",
        .keyCycleWeapons = "NONE", .padCycleWeapons = "NONE",
        .keyQuickHeal = "NONE", .padQuickHeal = "NONE",
        .keyReload2 = "NONE",
        .keyQuickTurn = "NONE", .padQuickTurn = "NONE",
        .keyRearLook = "NONE", .padRearLook = "NONE",
    },
    /* === ALTCAM scheme: any alternate/modern camera (TPS/OTS). WASD move,
     * A/D strafe, mouse aim(RMB)/fire(LMB); controller LT aim / RT fire, A = use.
     * Unbound actions are "NONE" so they don't fall back to a classic default. === */
    .altcam = {
        .keyUp = "W", .keyDown = "S", .keyLeft = "Left", .keyRight = "Right",
        .keyCross = "Mouse1", .keyCircle = "F", .keyTriangle = "Tab", .keySquare = "Left Shift",
        .keyL1 = "A", .keyR1 = "D", .keyL2 = "NONE", .keyR2 = "Mouse2",
        .keyL3 = "NONE", .keyR3 = "NONE", .keyStart = "Return", .keySelect = "Space",
        .keyCross2 = "E",
        .padCross = "righttrigger", .padCircle = "b", .padTriangle = "y", .padSquare = "leftshoulder",
        .padL1 = "NONE", .padR1 = "NONE",
        .padL2 = "NONE", .padR2 = "lefttrigger",
        .padL3 = "leftstick", .padR3 = "rightstick",
        .padStart = "start", .padSelect = "back",
        .padCross2 = "a",
        /* Action binds default to the same as classic until the player rebinds
         * the altcam scheme (Change Camera stays F9/rightstick, reload keyboard R). */
        .keyChangeCam = "F9", .padChangeCam = "rightstick",
        .keyReload = "R", .padReload = "NONE",
        .keyCycleWeapons = "NONE", .padCycleWeapons = "NONE",
        .keyQuickHeal = "NONE", .padQuickHeal = "NONE",
        .keyReload2 = "NONE",
        .keyQuickTurn = "NONE", .padQuickTurn = "NONE",
        .keyRearLook = "NONE", .padRearLook = "NONE",
    },
    .keyQuickSave = "F6", .keyQuickLoad = "F8",
    .keyQuickOptions = "F10",
    .keySwapShoulder = "Mouse3",
    .keyConsole = "`",
    .keyGfxCycle = "\\",
    .keyGfxPrev  = "[",
    .keyGfxNext  = "]",
    .keyExitGame = "Escape",

    .languageCode   = "auto", /* resolved per disc in Pc_LangInit */
    .language       = 0, /* 0=en 1=de 2=fr 3=es 4=it — PAL-disc text language; USA: menu translations on fan-patched discs */
    .jpLanguage     = 0, /* 0=ja 1=zh 2=en — NTSC-J text language */
    .crossRegionLanguages = 1, /* see pc_config.h */
    .tpsRestZoom    = 0.0f, /* the original resting distance */
    .otsRestZoom    = 0.0f,
    .menuStyle      = TITLE_STYLE_AUTO, /* the disc's own title screen */
    .region         = 0, /* 0=auto (USA wins) 1=usa 2=pal 3=jap — preferred disc when several are present */
    .discImage      = "", /* exact .bin in gamedata/ (launcher Disc dropdown); empty = auto */
    .uncensored     = 0, /* 0=retail Mumblers (default); 1=restore Grey Children on EUR/JPN (matches US) */
    .pcPortCredits  = 1, /* 1=append the PC Port Credits block to the staff roll; 0=vanilla roll */
    .playerCharacter = "harry", /* play as: harry|lisa|cybil|kaufmann|dahlia|... (also - / = in K view) */
    .femaleVoicePitch = 140, /* voiced cries; breath caps at 118 of its own. 0 = off */
    .discordRichPresence = 1,  /* show current area on the player's Discord profile (needs a discord_app_id) */
    .discordAppId        = "", /* project's Discord application id; empty = compiled-in default / off */
    .retroAchievements   = 0,  /* opt-in; needs a launcher sign-in to do anything */
    .raUsername          = "",
    .raToken             = "", /* connect token from the launcher — never the password */
    .raSfx               = "playstation", /* trophy.wav, the cue this port shipped with */
    .raSpectator         = 0,  /* 1 = evaluate + toast locally but never submit (testing) */
    .mapName        = "map0_s00"
};

/* Blue-blood fix (#41): a per-map buffer overrun writes a stray value into
 * g_GameWork.config.extraBloodColor on some maps (e.g. 2 = green), re-paletting
 * all blood. The only legitimate writers (options menu, save load, settings
 * reset) mirror their value here; Map_EffectTexturesLoad re-applies it every map
 * load, so map corruption can't change the player's blood color. Default 0/red. */
unsigned char g_PcTrustedBloodColor = 0;

/* Per-scheme control-binding config keys -> offset within ControlScheme. The
 * same base key with an "_altcam" suffix targets the altcam scheme; without it,
 * the classic scheme (resolved in the parser below). */
static const struct { const char* key; size_t off; } s_SchemeBinds[] = {
    { "key_up",       offsetof(ControlScheme, keyUp)       },
    { "key_down",     offsetof(ControlScheme, keyDown)     },
    { "key_left",     offsetof(ControlScheme, keyLeft)     },
    { "key_right",    offsetof(ControlScheme, keyRight)    },
    { "key_cross",    offsetof(ControlScheme, keyCross)    },
    { "key_circle",   offsetof(ControlScheme, keyCircle)   },
    { "key_triangle", offsetof(ControlScheme, keyTriangle) },
    { "key_square",   offsetof(ControlScheme, keySquare)   },
    { "key_l1",       offsetof(ControlScheme, keyL1)       },
    { "key_r1",       offsetof(ControlScheme, keyR1)       },
    { "key_l2",       offsetof(ControlScheme, keyL2)       },
    { "key_r2",       offsetof(ControlScheme, keyR2)       },
    { "key_l3",       offsetof(ControlScheme, keyL3)       },
    { "key_r3",       offsetof(ControlScheme, keyR3)       },
    { "key_start",    offsetof(ControlScheme, keyStart)    },
    { "key_select",   offsetof(ControlScheme, keySelect)   },
    { "key_up_2",       offsetof(ControlScheme, keyUp2)       },
    { "key_down_2",     offsetof(ControlScheme, keyDown2)     },
    { "key_left_2",     offsetof(ControlScheme, keyLeft2)     },
    { "key_right_2",    offsetof(ControlScheme, keyRight2)    },
    { "key_cross_2",    offsetof(ControlScheme, keyCross2)    },
    { "key_circle_2",   offsetof(ControlScheme, keyCircle2)   },
    { "key_triangle_2", offsetof(ControlScheme, keyTriangle2) },
    { "key_square_2",   offsetof(ControlScheme, keySquare2)   },
    { "key_l1_2",       offsetof(ControlScheme, keyL12)       },
    { "key_r1_2",       offsetof(ControlScheme, keyR12)       },
    { "key_l2_2",       offsetof(ControlScheme, keyL22)       },
    { "key_r2_2",       offsetof(ControlScheme, keyR22)       },
    { "key_l3_2",       offsetof(ControlScheme, keyL32)       },
    { "key_r3_2",       offsetof(ControlScheme, keyR32)       },
    { "key_start_2",    offsetof(ControlScheme, keyStart2)    },
    { "key_select_2",   offsetof(ControlScheme, keySelect2)   },
    { "pad_cross",    offsetof(ControlScheme, padCross)    },
    { "pad_circle",   offsetof(ControlScheme, padCircle)   },
    { "pad_triangle", offsetof(ControlScheme, padTriangle) },
    { "pad_square",   offsetof(ControlScheme, padSquare)   },
    { "pad_l1",       offsetof(ControlScheme, padL1)       },
    { "pad_r1",       offsetof(ControlScheme, padR1)       },
    { "pad_l2",       offsetof(ControlScheme, padL2)       },
    { "pad_r2",       offsetof(ControlScheme, padR2)       },
    { "pad_l3",       offsetof(ControlScheme, padL3)       },
    { "pad_r3",       offsetof(ControlScheme, padR3)       },
    { "pad_start",    offsetof(ControlScheme, padStart)    },
    { "pad_select",   offsetof(ControlScheme, padSelect)   },
    { "pad_cross_2",    offsetof(ControlScheme, padCross2)    },
    { "pad_circle_2",   offsetof(ControlScheme, padCircle2)   },
    { "pad_triangle_2", offsetof(ControlScheme, padTriangle2) },
    { "pad_square_2",   offsetof(ControlScheme, padSquare2)   },
    { "pad_l1_2",       offsetof(ControlScheme, padL12)       },
    { "pad_r1_2",       offsetof(ControlScheme, padR12)       },
    { "pad_l2_2",       offsetof(ControlScheme, padL22)       },
    { "pad_r2_2",       offsetof(ControlScheme, padR22)       },
    { "pad_l3_2",       offsetof(ControlScheme, padL32)       },
    { "pad_r3_2",       offsetof(ControlScheme, padR32)       },
    { "pad_start_2",    offsetof(ControlScheme, padStart2)    },
    { "pad_select_2",   offsetof(ControlScheme, padSelect2)   },
    /* PC-only actions — per-scheme (base key = classic, "_altcam" = altcam). */
    { "key_change_cam",    offsetof(ControlScheme, keyChangeCam)    },
    { "pad_change_cam",    offsetof(ControlScheme, padChangeCam)    },
    { "key_reload",        offsetof(ControlScheme, keyReload)       },
    { "pad_reload",        offsetof(ControlScheme, padReload)       },
    { "key_cycle_weapons", offsetof(ControlScheme, keyCycleWeapons) },
    { "pad_cycle_weapons", offsetof(ControlScheme, padCycleWeapons) },
    { "key_quick_heal",    offsetof(ControlScheme, keyQuickHeal)    },
    { "pad_quick_heal",    offsetof(ControlScheme, padQuickHeal)    },
    { "key_reload_2",      offsetof(ControlScheme, keyReload2)      },
    { "key_quick_turn",    offsetof(ControlScheme, keyQuickTurn)    },
    { "pad_quick_turn",    offsetof(ControlScheme, padQuickTurn)    },
    { "key_rear_look",     offsetof(ControlScheme, keyRearLook)     },
    { "pad_rear_look",     offsetof(ControlScheme, padRearLook)     },
};

/* Global (scheme-independent) binds -> offset within s_PcConfig. */
static const struct { const char* key; size_t off; } s_GlobalBinds[] = {
    { "key_quicksave",     offsetof(s_PcConfig, keyQuickSave)    },
    { "key_quick_options", offsetof(s_PcConfig, keyQuickOptions) },
    { "pad_quick_options", offsetof(s_PcConfig, padQuickOptions) },
    { "key_quickload",     offsetof(s_PcConfig, keyQuickLoad)    },
    { "key_swap_shoulder", offsetof(s_PcConfig, keySwapShoulder) },
    { "pad_swap_shoulder", offsetof(s_PcConfig, padSwapShoulder) },
    { "key_console",       offsetof(s_PcConfig, keyConsole)      },
    { "key_gfx_cycle",     offsetof(s_PcConfig, keyGfxCycle)     },
    { "key_gfx_prev",      offsetof(s_PcConfig, keyGfxPrev)      },
    { "key_gfx_next",      offsetof(s_PcConfig, keyGfxNext)      },
    { "key_exit_game",     offsetof(s_PcConfig, keyExitGame)     },
};

/* Remembered at load time so PcConfig_SaveMapName writes the same file. */
static char s_configPath[512] = "config.cfg";

static void TrimWhitespace(char* s)
{
    /* trim trailing */
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == ' ' || s[len - 1] == '\t' ||
                       s[len - 1] == '\r' || s[len - 1] == '\n'))
    {
        s[--len] = '\0';
    }
    /* trim leading */
    char* start = s;
    while (*start == ' ' || *start == '\t') start++;
    if (start != s) memmove(s, start, strlen(start) + 1);
}

/* Set while parsing when the file carries an explicit flashlight_mode key;
 * without one, mode is derived from the legacy pp/shadows keys after the parse. */
static int s_sawFlashlightMode = 0;
static int s_minimapSeen       = 0;
/* Either independent key present means this config predates nothing and the
 * legacy psx_dither must NOT overwrite it. */
static int s_sawDitherKeys = 0;
static int s_minimapShapeSeen  = 0;

void Pc_FlashlightModeApply(int mode, int persist)
{
    extern int   g_PsyX_UsePerPixelFlashlight;
    extern int   g_PsyX_UseFlashlightShadows;
    extern int   g_PsyX_FlashlightStyle;
    extern float g_PsyX_FlashlightIntensity;
    extern float g_PsyX_FlashlightSize;

    int pp, style, shadows;
    int swapped = 0;

    if (mode < 0 || mode > 3) mode = 0;
    pp      = (mode != 0);
    style   = (mode == 1) ? 1 : 0; /* 1 = classic (PSX-calibrated), 0 = modern */
    shadows = (mode == 1 || mode == 3);

    /* Each per-pixel style has its own calibrated intensity/size defaults
     * (Modern 2.10/2.40, Classic+Shadows 1.20/3.00). Swap only when the
     * current value IS the other style's default — a customized value is a
     * user choice and follows them across styles. */
    if (pp)
    {
        float defInt  = style ? 1.20f : 2.10f, otherInt  = style ? 2.10f : 1.20f;
        float defSize = style ? 3.00f : 2.40f, otherSize = style ? 2.40f : 3.00f;
        if (g_PcConfig.flashlightIntensity > otherInt - 0.005f &&
            g_PcConfig.flashlightIntensity < otherInt + 0.005f)
        {
            g_PcConfig.flashlightIntensity = defInt;
            swapped = 1;
        }
        if (g_PcConfig.flashlightSize > otherSize - 0.005f &&
            g_PcConfig.flashlightSize < otherSize + 0.005f)
        {
            g_PcConfig.flashlightSize = defSize;
            swapped = 1;
        }
        g_PsyX_FlashlightIntensity = g_PcConfig.flashlightIntensity;
        g_PsyX_FlashlightSize      = g_PcConfig.flashlightSize;
    }

    g_PcConfig.flashlightMode     = mode;
    g_PcConfig.perPixelFlashlight = pp;
    g_PcConfig.flashlightShadows  = shadows;

    g_PsyX_UsePerPixelFlashlight = pp;
    g_PsyX_UseFlashlightShadows  = shadows;
    g_PsyX_FlashlightStyle       = style;

    if (persist)
    {
        char b[16];
        snprintf(b, sizeof(b), "%d", mode);
        PcConfig_SaveKeyValue("flashlight_mode", b);
        PcConfig_SaveKeyValue("per_pixel_flashlight", pp ? "1" : "0");
        PcConfig_SaveKeyValue("flashlight_shadows", shadows ? "1" : "0");
        if (swapped)
        {
            snprintf(b, sizeof(b), "%.2f", g_PcConfig.flashlightIntensity);
            PcConfig_SaveKeyValue("flashlight_intensity", b);
            snprintf(b, sizeof(b), "%.2f", g_PcConfig.flashlightSize);
            PcConfig_SaveKeyValue("flashlight_size", b);
        }
    }
}

const char* Pc_FlashlightModeLabel(int mode)
{
    static const char* const s_names[] = { "Classic", "Classic + Shadows", "Modern", "Modern + Shadows" };
    return s_names[(mode >= 0 && mode <= 3) ? mode : 0];
}

/* Snapshot of the compile-time defaults, taken before any config file is
 * parsed, so a runtime "reset to defaults" can restore them. */
static s_PcConfig s_PcConfigDefaults;
static int        s_defaultsCaptured = 0;

const s_PcConfig* PcConfig_Defaults(void)
{
    if (!s_defaultsCaptured) { s_PcConfigDefaults = g_PcConfig; s_defaultsCaptured = 1; }
    return &s_PcConfigDefaults;
}

void PcConfig_Load(const char* path)
{
    /* g_PcConfig still holds the static initializer here — capture it. */
    if (!s_defaultsCaptured) { s_PcConfigDefaults = g_PcConfig; s_defaultsCaptured = 1; }

    if (path) {
        strncpy(s_configPath, path, sizeof(s_configPath) - 1);
        s_configPath[sizeof(s_configPath) - 1] = '\0';
    }

    FILE* f = fopen(path, "r");
    if (!f)
    {
        fprintf(stderr, "[CONFIG] %s not found, using defaults (%dx%d, fullscreen=%d, map=%s)\n",
                path, g_PcConfig.windowWidth, g_PcConfig.windowHeight,
                g_PcConfig.fullscreen, g_PcConfig.mapName);
        return;
    }

    fprintf(stderr, "[CONFIG] Loading %s\n", path);

    char line[256];
    while (fgets(line, sizeof(line), f))
    {
        /* skip comments and empty lines */
        char* p = line;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#' || *p == ';' || *p == '\n' || *p == '\r' || *p == '\0')
            continue;

        char key[64] = {0};
        char value[128] = {0};

        /* Custom key binds are stored as the console line that made them,
         * not as key = value, so they are taken before the = test. */
        if (strncmp(p, "bind ", 5) == 0 || strncmp(p, "BIND ", 5) == 0)
        {
            PcBinds_ParseConfigLine(p + 5);
            continue;
        }

        char* eq = strchr(p, '=');
        if (!eq) continue;

        size_t keyLen = (size_t)(eq - p);
        if (keyLen >= sizeof(key)) keyLen = sizeof(key) - 1;
        strncpy(key, p, keyLen);
        key[keyLen] = '\0';
        TrimWhitespace(key);

        strncpy(value, eq + 1, sizeof(value) - 1);
        value[sizeof(value) - 1] = '\0';
        TrimWhitespace(value);

        if (strcmp(key, "width") == 0)
        {
            int v = atoi(value);
            if (v >= 320) g_PcConfig.windowWidth = v;
        }
        else if (strcmp(key, "height") == 0)
        {
            int v = atoi(value);
            if (v >= 240) g_PcConfig.windowHeight = v;
        }
        else if (strcmp(key, "fullscreen") == 0)
        {
            /* 0 = windowed, 1 = exclusive fullscreen, 2 = borderless. */
            int v = atoi(value);
            if (v < 0 || v > 2) v = 0;
            g_PcConfig.fullscreen = v;
        }
        else if (strcmp(key, "confine_cursor") == 0)
        {
            g_PcConfig.confineCursor = (atoi(value) != 0);
        }
        else if (strcmp(key, "disable_culling") == 0)
        {
            g_PcConfig.disableCulling = (atoi(value) != 0);
        }
        else if (strcmp(key, "fog_strength") == 0)
        {
            float f = (float)atof(value);
            if (f < 0.0f) f = 0.0f;
            if (f > 2.0f) f = 2.0f;
            g_PcConfig.fogStrength = f;
        }
        else if (strcmp(key, "draw_distance_pct") == 0)
        {
            /* Above ~210 the view-space Z (Q8 in an s16 scratch) wraps past 128u. */
            int pct = atoi(value);
            if (pct < 100) pct = 100;
            if (pct > 200) pct = 200;
            g_PcConfig.drawDistancePct = pct;
        }
        else if (strcmp(key, "preload_chunks") == 0)
        {
            g_PcConfig.preloadChunks = (atoi(value) != 0);
        }
        else if (strcmp(key, "vsync") == 0)
        {
            g_PcConfig.vsync = atoi(value);
        }
        else if (strcmp(key, "refresh_rate") == 0)
        {
            int v = atoi(value);
            if (v >= 0) g_PcConfig.refreshRate = v;
        }
        else if (strcmp(key, "fps_cap") == 0)
        {
            g_PcConfig.fpsCap = atoi(value);
        }
        else if (strcmp(key, "dark_harry") == 0)
        {
            g_PcConfig.darkHarry = (atoi(value) != 0);
        }
        else if (strcmp(key, "dark_harry_afk_sec") == 0)
        {
            int v = atoi(value);
            if (v < 5)    v = 5;
            if (v > 3600) v = 3600;
            g_PcConfig.darkHarryAfkSec = v;
        }
        else if (strcmp(key, "dark_harry_distance") == 0)
        {
            int v = atoi(value);
            if (v < 2)  v = 2;
            if (v > 60) v = 60;
            g_PcConfig.darkHarryDistance = v;
        }
        else if (strcmp(key, "dark_harry_x") == 0)
        {
            g_PcConfig.darkHarryX = atoi(value);
        }
        else if (strcmp(key, "dark_harry_z") == 0)
        {
            g_PcConfig.darkHarryZ = atoi(value);
        }
        else if (strcmp(key, "msg_voice_tail_ms") == 0)
        {
            int v = atoi(value);
            if (v < 0)     v = 0;
            if (v > 10000) v = 10000;
            g_PcConfig.msgVoiceTailMs = v;
        }
        else if (strcmp(key, "cutscene_line_gap_ms") == 0)
        {
            g_PcConfig.cutsceneLineGapMs = atoi(value);
        }
#if defined(__ANDROID__)
        else if (strcmp(key, "vr_fast_eyes") == 0)
        {
            /* Quest: eye passes without the per-batch framebuffer switch
             * (PsyX_render.cpp FAST EYE PASSES); 0 = the old path */
            extern int g_PsyX_FastEyes;
            g_PsyX_FastEyes = (atoi(value) != 0);
        }
        else if (strcmp(key, "vr_eye_instancing") == 0)
        {
            /* Quest: both eyes in one instanced draw (PsyX_render.cpp EYE INSTANCING) */
            extern int g_PsyX_EyeInstancing;
            g_PsyX_EyeInstancing = (atoi(value) != 0);
        }
        else if (strcmp(key, "vr_eye_crop") == 0)
        {
            /* Quest: shade only what each eye sees (PsyX_render.cpp QUEST EYE CROP) */
            extern int g_PsyX_EyeCrop;
            g_PsyX_EyeCrop = (atoi(value) != 0);
        }
#endif
        else if (strcmp(key, "snow_size") == 0)
        {
            g_PcConfig.snowSize = (float)atof(value);
            if (g_PcConfig.snowSize < 10.0f)  g_PcConfig.snowSize = 10.0f;
            if (g_PcConfig.snowSize > 200.0f) g_PcConfig.snowSize = 200.0f;
        }
        else if (strcmp(key, "weather_sim_hz") == 0)
        {
            g_PcConfig.weatherSimHz = (atoi(value) == 30) ? 30 : 60;
        }
        else if (strcmp(key, "skip_intros") == 0)
        {
            int v = atoi(value);
            if (v < 0) v = 0;
            if (v > 2) v = 2;
            g_PcConfig.skipIntros = v;
        }
        else if (strcmp(key, "show_console") == 0)
        {
            int v = atoi(value);
            if (v < 0 || v > 3) v = 0;
            g_PcConfig.showConsole = v;
        }
        else if (strcmp(key, "psx_dither") == 0)
        {
            /* 0..7: off, dither, bilinear, trilinear, aniso 2x/4x/8x/16x. The
             * old 0..2 clamp outlived the filter rework and folded every mode
             * above bilinear back to bilinear on each boot -- the setting saved
             * fine and was destroyed on load. */
            int v = atoi(value);
            if (v < 0) v = 0;
            if (v > 7) v = 7;
            g_PcConfig.psxDither = v;
        }
        else if (strcmp(key, "dithering") == 0)
        {
            g_PcConfig.dithering = (atoi(value) != 0);
            s_sawDitherKeys = 1;
        }
        else if (strcmp(key, "texture_filter") == 0)
        {
            int v = atoi(value);
            if (v < 0) v = 0;
            if (v > 6) v = 6;
            g_PcConfig.textureFilter = v;
            s_sawDitherKeys = 1;
        }
        else if (strcmp(key, "image_adjust_scope") == 0)
        {
            g_PcConfig.imageAdjustScope = (atoi(value) != 0);
        }
        else if (strcmp(key, "native_resolution") == 0)
        {
            g_PcConfig.nativeResolution = (atoi(value) != 0);
        }
        else if (strcmp(key, "scaling") == 0)
        {
            int v = atoi(value);
            if (v < 0 || v > 3) v = 2;
            g_PcConfig.scaling = v;
        }
        else if (strcmp(key, "menu_filter") == 0)
        {
            g_PcConfig.menuFilter = (atoi(value) != 0);
        }
        else if (strcmp(key, "widescreen_mode") == 0)
        {
            int v = atoi(value);
            if (v < 0 || v > 2) v = 0; /* invalid -> default to pillarbox */
            g_PcConfig.widescreenMode = v;
        }
        else if (strcmp(key, "menu_pillarbox") == 0)
        {
            g_PcConfig.menuPillarbox = (atoi(value) != 0);
        }
        else if (strcmp(key, "allow_loose_files") == 0)
        {
            g_PcConfig.allowLooseFiles = (atoi(value) != 0);
        }
        else if (strcmp(key, "hd_maps") == 0)
        {
            g_PcConfig.hdMaps = (atoi(value) != 0);
        }
        else if (strcmp(key, "hd_menus") == 0)
        {
            g_PcConfig.hdMenus = (atoi(value) != 0);
        }
        else if (strcmp(key, "global_chara_pool") == 0)
        {
            g_PcConfig.globalCharaPool = (atoi(value) != 0);
        }
        else if (strcmp(key, "resident_textures") == 0)
        {
            g_PcConfig.residentTextures = (atoi(value) != 0);
        }
        else if (strcmp(key, "texture_packs") == 0)
        {
            g_PcConfig.texturePacks = (atoi(value) != 0);
        }
        else if (strcmp(key, "texpack_cache_mb") == 0)
        {
            int mb = atoi(value);
            if (mb < 0) mb = 0;
            if (mb > 32768) mb = 32768;
            g_PcConfig.texpackCacheMb = mb;
        }
        else if (strcmp(key, "texpack_budget_mb") == 0)
        {
            int mb = atoi(value);
            if (mb < 0) mb = 0;
            if (mb > 65536) mb = 65536;
            g_PcConfig.texpackBudgetMb = mb;
            g_PcConfig.texpackBudgetUserSet = 1;
        }
        else if (strcmp(key, "texpack_lazy_ms") == 0)
        {
            int ms = atoi(value);
            if (ms < 1) ms = 1;
            if (ms > 100) ms = 100;
            g_PcConfig.texpackLazyMs = ms;
        }
        else if (strcmp(key, "texpack_worker") == 0)
        {
            g_PcConfig.texpackWorkerThread = (atoi(value) != 0);
        }
        else if (strcmp(key, "dump_textures") == 0)
        {
            g_PcConfig.dumpTextures = (atoi(value) != 0);
        }
        else if (strcmp(key, "attract_demos") == 0)
        {
            g_PcConfig.attractDemos = (atoi(value) != 0);
        }
        else if (strcmp(key, "menu_fps_unlock") == 0)
        {
            g_PcConfig.menuFpsUnlock = (atoi(value) != 0);
        }
        else if (strcmp(key, "low_health_glow") == 0)
        {
            g_PcConfig.lowHealthGlow = (atoi(value) != 0);
        }
        else if (strcmp(key, "bullet_decals") == 0)
        {
            g_PcConfig.bulletDecals = (atoi(value) != 0);
        }
        else if (strcmp(key, "whole_map_exteriors") == 0)
        {
            g_PcConfig.wholeMapExteriors = (atoi(value) != 0);
        }
        else if (strcmp(key, "use_pgxp") == 0)
        {
            g_PcConfig.usePgxp = (atoi(value) != 0);
        }
        else if (strcmp(key, "item_depth_probe") == 0)
        {
            g_PcConfig.itemDepthProbe = (atoi(value) != 0);
        }
        else if (strcmp(key, "chara_prim_probe") == 0)
        {
            /* charaId, not a bool — 0 means off and no chara is id 0 (Chara_None). */
            g_PcConfig.charaPrimProbe = atoi(value);
        }
        else if (strcmp(key, "psx_poly_size_cull") == 0)
        {
            g_PcConfig.psxPolySizeCull = (atoi(value) != 0);
        }
        else if (strcmp(key, "msaa") == 0)
        {
            /* Antialiasing sample count: 0 (off), 2, 4, 8. Anything else snaps
             * to the nearest sane value so a bad config can't wedge the driver. */
            int v = atoi(value);
            if      (v >= 8) v = 8;
            else if (v >= 4) v = 4;
            else if (v >= 2) v = 2;
            else             v = 0;
            g_PcConfig.msaaSamples = v;
        }
        else if (strcmp(key, "renderer") == 0)
        {
            /* Validated in main_pc.c against PsyX_Backend_FromName, which maps
             * anything unrecognised back to "gl" — a typo here must never stop
             * the game booting. */
            strncpy(g_PcConfig.renderer, value, sizeof(g_PcConfig.renderer) - 1);
            g_PcConfig.renderer[sizeof(g_PcConfig.renderer) - 1] = '\0';
        }
        else if (strcmp(key, "post_process") == 0)
        {
            int v = atoi(value);
            if (v < 0) v = 0;
            g_PcConfig.postProcess = v;
        }
        else if (strcmp(key, "tonemap") == 0)
        {
            int v = atoi(value);
            if (v < 0) v = 0;
            if (v > 3) v = 3;
            g_PcConfig.tonemap = v;
        }
        else if (strcmp(key, "flashlight_mode") == 0)
        {
            int v = atoi(value);
            if (v < 0) v = 0;
            if (v > 3) v = 3;
            g_PcConfig.flashlightMode = v;
            s_sawFlashlightMode = 1;
        }
        else if (strcmp(key, "per_pixel_flashlight") == 0)
        {
            g_PcConfig.perPixelFlashlight = (atoi(value) != 0);
        }
        else if (strcmp(key, "flashlight_shadows") == 0)
        {
            g_PcConfig.flashlightShadows = (atoi(value) != 0);
        }
        else if (strcmp(key, "flashlight_intensity") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.0f) v = 0.0f;
            if (v > 3.0f) v = 3.0f;
            g_PcConfig.flashlightIntensity = v;
        }
        else if (strcmp(key, "flashlight_size") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.0f) v = 0.0f;
            if (v > 3.0f) v = 3.0f;
            g_PcConfig.flashlightSize = v;
        }
        else if (strcmp(key, "flashlight_intensity_fps") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.0f) v = 0.0f;
            if (v > 3.0f) v = 3.0f;
            g_PcConfig.flashlightIntensityFps = v;
        }
        else if (strcmp(key, "flashlight_size_fps") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.0f) v = 0.0f;
            if (v > 3.0f) v = 3.0f;
            g_PcConfig.flashlightSizeFps = v;
        }
        else if (strcmp(key, "xa_volume") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.0f) v = 0.0f;
            if (v > 1.0f) v = 1.0f;
            g_PcConfig.xaVolume = v;
        }
        else if (strcmp(key, "fmv_volume") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.0f) v = 0.0f;
            if (v > 1.0f) v = 1.0f;
            g_PcConfig.fmvVolume = v;
        }
        else if (strcmp(key, "fmv_psx_volume") == 0)
        {
            g_PcConfig.fmvPsxVolume = atoi(value) ? 1 : 0;
        }
        else if (strcmp(key, "post_process_intensity") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.0f) v = 0.0f;
            if (v > 1.0f) v = 1.0f;
            g_PcConfig.postProcessIntensity = v;
        }
        else if (strcmp(key, "tonemap_intensity") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.0f) v = 0.0f;
            if (v > 1.0f) v = 1.0f;
            g_PcConfig.tonemapIntensity = v;
        }
        else if (strcmp(key, "brightness") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.25f) v = 0.25f;
            if (v > 2.0f)  v = 2.0f;
            g_PcConfig.brightness = v;
        }
        else if (strcmp(key, "contrast") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.5f) v = 0.5f;
            if (v > 2.0f) v = 2.0f;
            g_PcConfig.contrast = v;
        }
        else if (strcmp(key, "saturation") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.0f) v = 0.0f;
            if (v > 2.0f) v = 2.0f;
            g_PcConfig.saturation = v;
        }
        else if (strcmp(key, "enable_debug_log") == 0)
        {
            g_PcConfig.enableDebugLog = (atoi(value) != 0);
        }
        else if (strcmp(key, "gl_verbose") == 0)
        {
            g_PcConfig.glVerbose = (atoi(value) != 0);
        }
        else if (strcmp(key, "allow_debug_controls") == 0)
        {
            g_PcConfig.allowDebugControls = (atoi(value) != 0);
        }
        else if (strcmp(key, "controller_movement") == 0)
        {
            if (strcmp(value, "analog") == 0)    g_PcConfig.controllerMovement = 0;
            else if (strcmp(value, "dpad") == 0) g_PcConfig.controllerMovement = 1;
            else                                 g_PcConfig.controllerMovement = 2; /* both */
        }
        else if (strcmp(key, "movement_original") == 0)
        {
            g_PcConfig.movementOriginal = (atoi(value) != 0);
        }
        else if (strcmp(key, "cross_region_languages") == 0)
        {
            g_PcConfig.crossRegionLanguages = (atoi(value) != 0);
        }
        else if (strcmp(key, "language") == 0)
        {
            /* Kept verbatim; Pc_LangInit turns it into an id once the
             * region and the pack registry are both available. */
            snprintf(g_PcConfig.languageCode,
                     sizeof(g_PcConfig.languageCode), "%s", value);
            /* Not resolved here. The id a code means depends on the disc, and
             * the disc is not known yet; a region-blind guess made here used
             * to disagree with the real resolution until Pc_LangInit ran. */
            g_PcConfig.language = 0;
        }
        else if (strcmp(key, "menu_style") == 0)
        {
            /* Which title screen to show. Unknown -> follow the disc. */
            g_PcConfig.menuStyle = (strcmp(value, "us") == 0 ||
                                    strcmp(value, "western") == 0)  ? TITLE_STYLE_US
                                 : (strcmp(value, "pal") == 0)      ? TITLE_STYLE_PAL
                                 : (strcmp(value, "japanese") == 0 ||
                                    strcmp(value, "jp") == 0)       ? TITLE_STYLE_JP
                                                                    : TITLE_STYLE_AUTO;
        }
        else if (strcmp(key, "jp_language") == 0)
        {
            /* NTSC-J text language. Unknown -> Japanese. */
            g_PcConfig.jpLanguage = (strcmp(value, "zh") == 0) ? JP_LANG_CHINESE
                                  : (strcmp(value, "en") == 0) ? JP_LANG_ENGLISH
                                                               : JP_LANG_JAPANESE;
        }
        else if (strcmp(key, "region") == 0)
        {
            /* Preferred disc region (launcher Region dropdown). */
            if (strcmp(value, "usa") == 0)      g_PcConfig.region = 1;
            else if (strcmp(value, "pal") == 0) g_PcConfig.region = 2;
            else if (strcmp(value, "jap") == 0) g_PcConfig.region = 3;
            else                                g_PcConfig.region = 0;
        }
        else if (strcmp(key, "disc_image") == 0)
        {
            if (strlen(value) < sizeof(g_PcConfig.discImage))
            {
                strncpy(g_PcConfig.discImage, value, sizeof(g_PcConfig.discImage) - 1);
                g_PcConfig.discImage[sizeof(g_PcConfig.discImage) - 1] = '\0';
            }
        }
        else if (strcmp(key, "uncensored") == 0)
        {
            g_PcConfig.uncensored = (atoi(value) != 0);
        }
        else if (strcmp(key, "pc_port_credits") == 0)
        {
            g_PcConfig.pcPortCredits = (atoi(value) != 0);
        }
        else if (strcmp(key, "player_character") == 0)
        {
            strncpy(g_PcConfig.playerCharacter, value, sizeof(g_PcConfig.playerCharacter) - 1);
            g_PcConfig.playerCharacter[sizeof(g_PcConfig.playerCharacter) - 1] = '\0';
        }
        else if (strcmp(key, "female_voice_pitch") == 0)
        {
            /* Clamped at parse as well as at use: a typo'd 1180 would overflow
             * the s16 the engine stashes the pitch in and land negative. */
            int v = atoi(value);

            if (v != 0)
            {
                if (v < 100) v = 100;
                if (v > 200) v = 200;
            }
            g_PcConfig.femaleVoicePitch = v;
        }
        else if (strcmp(key, "control_style") == 0)
        {
            /* Style id string (matches the registry in control_style.c). The
             * launcher writes the id; map the known ones to the index. Unknown
             * -> Classic. control_style.c re-validates against its registry. */
            if (strcmp(value, "tps") == 0)      g_PcConfig.controlStyle = 1;
            else if (strcmp(value, "ots") == 0) g_PcConfig.controlStyle = 2;
            else if (strcmp(value, "fps") == 0) g_PcConfig.controlStyle = 3;
            else                                g_PcConfig.controlStyle = 0;
        }
        else if (strcmp(key, "allow_mouse_secondary") == 0)
        {
            g_PcConfig.allowMouseSecondary = (atoi(value) != 0);
        }
        else if (strcmp(key, "invert_mouse_y") == 0)
        {
            g_PcConfig.invertMouseY = (atoi(value) != 0);
        }
        else if (strcmp(key, "invert_controller_y") == 0)
        {
            g_PcConfig.invertControllerY = (atoi(value) != 0);
        }
        else if (strcmp(key, "tps_rest_zoom_amount") == 0 ||
                 strcmp(key, "ots_rest_zoom_amount") == 0)
        {
            float v = (float)atof(value);
            if (v < -200.0f) v = -200.0f;
            if (v >  200.0f) v =  200.0f;
            if (key[0] == 't') g_PcConfig.tpsRestZoom = v;
            else               g_PcConfig.otsRestZoom = v;
        }
        else if (strcmp(key, "tps_aim_zoom_amount") == 0)
        {
            float v = (float)atof(value);
            if (v < -200.0f) v = -200.0f;
            if (v >  200.0f) v =  200.0f;
            g_PcConfig.tpsAimZoom = v;
        }
        else if (strcmp(key, "ots_aim_zoom_amount") == 0)
        {
            float v = (float)atof(value);
            if (v < -200.0f) v = -200.0f;
            if (v >  200.0f) v =  200.0f;
            g_PcConfig.otsAimZoom = v;
        }
        else if (strcmp(key, "ots_fov") == 0)
        {
            float v = (float)atof(value);
            if (v < 40.0f)  v = 40.0f;
            if (v > 140.0f) v = 140.0f;
            g_PcConfig.otsFov = v;
        }
        else if (strcmp(key, "tps_rest_x") == 0) { int v = atoi(value); if (v < -20000) v = -20000; if (v > 20000) v = 20000; g_PcConfig.tpsRestX = v; }
        else if (strcmp(key, "tps_rest_y") == 0) { int v = atoi(value); if (v < -20000) v = -20000; if (v > 20000) v = 20000; g_PcConfig.tpsRestY = v; }
        else if (strcmp(key, "tps_aim_x")  == 0) { int v = atoi(value); if (v < -20000) v = -20000; if (v > 20000) v = 20000; g_PcConfig.tpsAimX  = v; }
        else if (strcmp(key, "tps_aim_y")  == 0) { int v = atoi(value); if (v < -20000) v = -20000; if (v > 20000) v = 20000; g_PcConfig.tpsAimY  = v; }
        else if (strcmp(key, "ots_rest_x") == 0) { int v = atoi(value); if (v < -20000) v = -20000; if (v > 20000) v = 20000; g_PcConfig.otsRestX = v; }
        else if (strcmp(key, "ots_rest_y") == 0) { int v = atoi(value); if (v < -20000) v = -20000; if (v > 20000) v = 20000; g_PcConfig.otsRestY = v; }
        else if (strcmp(key, "ots_aim_x")  == 0) { int v = atoi(value); if (v < -20000) v = -20000; if (v > 20000) v = 20000; g_PcConfig.otsAimX  = v; }
        else if (strcmp(key, "ots_aim_y")  == 0) { int v = atoi(value); if (v < -20000) v = -20000; if (v > 20000) v = 20000; g_PcConfig.otsAimY  = v; }
        else if (strcmp(key, "tps_aim_zoom") == 0)
        {
            /* Superseded by the tps_aim_zoom_amount slider. Kept so an existing
             * config that still carries the old on/off key lands on the matching
             * end of the new range instead of silently reverting to the default.
             * The old "on" full zoom is the 100% (default) position; 200% is a
             * new, deeper 2x zoom that the checkbox never reached. */
            g_PcConfig.tpsAimZoom = (atoi(value) != 0) ? 100.0f : 0.0f;
        }
        else if (strcmp(key, "tps_fov") == 0)
        {
            float v = (float)atof(value);
            if (v < 40.0f)  v = 40.0f;
            if (v > 140.0f) v = 140.0f;
            g_PcConfig.tpsFov = v;
        }
        else if (strcmp(key, "fps_head_x") == 0) { int v = atoi(value); if (v < -20000) v = -20000; if (v > 20000) v = 20000; g_PcConfig.fpsHeadX = v; }
        else if (strcmp(key, "fps_head_y") == 0) { int v = atoi(value); if (v < -20000) v = -20000; if (v > 20000) v = 20000; g_PcConfig.fpsHeadY = v; }
        else if (strcmp(key, "fps_head_z") == 0) { int v = atoi(value); if (v < -20000) v = -20000; if (v > 20000) v = 20000; g_PcConfig.fpsHeadZ = v; }
        else if (strcmp(key, "fps_melee_swing") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.0f) v = 0.0f;
            if (v > 1.0f) v = 1.0f;
            g_PcConfig.fpsMeleeSwing = v;
        }
        else if (strcmp(key, "tps_ots_aim") == 0)
        {
            g_PcConfig.tpsOtsAim = (atoi(value) != 0);
        }
        else if (strcmp(key, "tps_camera_collision") == 0)
        {
            g_PcConfig.tpsCameraCollision = (atoi(value) != 0);
        }
        else if (strcmp(key, "crosshair") == 0)
        {
            g_PcConfig.crosshair = (atoi(value) != 0);
        }
        else if (strcmp(key, "crosshair_style") == 0)
        {
            int v = atoi(value);
            if (v < 0) v = 0;
            if (v > 3) v = 3;
            g_PcConfig.crosshairStyle = v;
        }
        else if (strcmp(key, "crosshair_size") == 0)
        {
            float v = (float)atof(value);
            if (v < 25.0f) v = 25.0f;
            if (v > 125.0f) v = 125.0f;
            g_PcConfig.crosshairSize = v;
        }
        else if (strcmp(key, "text_size") == 0)
        {
            float v = (float)atof(value);
            if (v < 100.0f) v = 100.0f;
            if (v > 150.0f) v = 150.0f;
            g_PcConfig.textSize = v;
        }
        else if (strcmp(key, "mouse_cursor") == 0)
        {
            g_PcConfig.mouseCursor = (atoi(value) != 0);
        }
        else if (strcmp(key, "aim_assist") == 0)
        {
            g_PcConfig.aimAssist = (atoi(value) != 0);
        }
        else if (strcmp(key, "altcam_button_sprint") == 0)
        {
            g_PcConfig.altButtonSprint = (atoi(value) != 0);
        }
        else if (strcmp(key, "adsr") == 0)
        {
            g_PcConfig.adsr = (atoi(value) != 0);
        }
        else if (strcmp(key, "audio_output") == 0)
        {
            /* Unknown values map to auto so a hand-edited config can't wedge audio. */
            if      (strcmp(value, "stereo") == 0) g_PcConfig.audioOutput = 1;
            else if (strcmp(value, "quad")   == 0) g_PcConfig.audioOutput = 2;
            else if (strcmp(value, "51")     == 0) g_PcConfig.audioOutput = 3;
            else if (strcmp(value, "71")     == 0) g_PcConfig.audioOutput = 4;
            else if (strcmp(value, "hrtf")   == 0) g_PcConfig.audioOutput = 5;
            else                                   g_PcConfig.audioOutput = 0;
        }
        else if (strcmp(key, "fps_fov") == 0)
        {
            float v = (float)atof(value);
            if (v < 40.0f)  v = 40.0f;
            if (v > 140.0f) v = 140.0f;
            g_PcConfig.fpsFov = v;
        }
        else if (strcmp(key, "crt_aspect_trim") == 0)
        {
            float v = (float)atof(value);
            if (v > 0.0f) g_PcConfig.crtAspectTrim = PcCfg_ClampF(v, 0.50f, 1.50f);
        }
        else if (strcmp(key, "world_hscale") == 0)
        {
            float v = (float)atof(value);
            if (v > 0.0f) g_PcConfig.worldHScale = PcCfg_ClampF(v, 0.25f, 2.00f);
        }
        else if (strcmp(key, "world_vscale") == 0)
        {
            float v = (float)atof(value);
            if (v > 0.0f) g_PcConfig.worldVScale = PcCfg_ClampF(v, 0.25f, 2.00f);
        }
        else if (strcmp(key, "pixel_aspect") == 0)
        {
            float v = (float)atof(value);
            if (v > 0.0f) g_PcConfig.pixelAspect = PcCfg_ClampF(v, 0.50f, 2.00f);
        }
        else if (strcmp(key, "world_vshift") == 0)
        {
            g_PcConfig.worldVShift = PcCfg_ClampF((float)atof(value), -60.0f, 60.0f);
        }

        else if (strcmp(key, "cutscene_vshift") == 0)
        {
            g_PcConfig.cutsceneVShift = PcCfg_ClampF((float)atof(value), -60.0f, 60.0f);
        }
        else if (strcmp(key, "display_aspect") == 0)
        {
            g_PcConfig.aspectRaw = (strcmp(value, "raw") == 0 ||
                                    strcmp(value, "accurate") == 0) ? 1 : 0;
        }
        else if (strcmp(key, "reverb_scale") == 0)
        {
            g_PcConfig.reverbScale = (float)atof(value);
        }
        else if (strcmp(key, "immersive_fps_head_tracking") == 0)
        {
            g_PcConfig.immersiveFpsHeadTracking = (atoi(value) != 0);
        }
        else if (strcmp(key, "vr_enabled") == 0)
        {
            g_PcConfig.vrEnabled = (atoi(value) != 0);
        }
        else if (strcmp(key, "vr_positional") == 0)
        {
            g_PcConfig.vrPositional = (atoi(value) != 0);
        }
        else if (strcmp(key, "vr_roomscale") == 0)
        {
            g_PcConfig.vrRoomscale = (atoi(value) != 0);
        }
        else if (strcmp(key, "vr_scale") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.25f) v = 0.25f;
            if (v > 4.0f)  v = 4.0f;
            g_PcConfig.vrScale = v;
        }
        else if (strcmp(key, "vr_roomscale_scale") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.25f) v = 0.25f;
            if (v > 4.0f)  v = 4.0f;
            g_PcConfig.vrRoomscaleScale = v;
        }
        else if (strcmp(key, "vr_track_cutscenes") == 0)
        {
            g_PcConfig.vrTrackCutscenes = (atoi(value) != 0);
        }
        else if (strcmp(key, "vr_stereo_depth") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.005f) v = 0.005f;
            if (v > 0.15f)  v = 0.15f;
            g_PcConfig.vrStereoDepth = v;
        }
        else if (strcmp(key, "vr_stereo_convergence") == 0)
        {
            float v = (float)atof(value);
            if (v < -100.0f) v = -100.0f;
            if (v >  100.0f) v =  100.0f;
            g_PcConfig.vrStereoConv = v;
        }
        else if (strcmp(key, "vr_game_view_mode") == 0)
        {
            int v = atoi(value);
            g_PcConfig.vrGameViewMode = (v < 0 || v > 2) ? 2 : v;
        }
        else if (strcmp(key, "vr_cutscene_view_mode") == 0)
        {
            int v = atoi(value);
            /* 0 = 2D screen, 2 = Full VR; older saves: 1 (3D screen) -> 0, 3 (same as game) -> 2 */
            g_PcConfig.vrCutsceneViewMode = (v == 0 || v == 1) ? 0 : 2;
        }
        else if (strcmp(key, "vr_auto_screen") == 0)
        {
            g_PcConfig.vrAutoScreen = (atoi(value) != 0);
        }
        else if (strcmp(key, "vr_screen_width") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrScreenWidth = (v < 0.5f) ? 0.5f : (v > 8.0f) ? 8.0f : v;
        }
        else if (strcmp(key, "vr_screen_distance") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrScreenDistance = (v < 0.5f) ? 0.5f : (v > 10.0f) ? 10.0f : v;
        }
        else if (strcmp(key, "vr_screen_height") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrScreenHeight = (v < 0.3f) ? 0.3f : (v > 2.5f) ? 2.5f : v;
        }
        else if (strcmp(key, "vr_screen_follow") == 0)
        {
            g_PcConfig.vrScreenFollow = (atoi(value) != 0);
        }
        else if (strcmp(key, "vr_screen_follow_s") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrScreenFollowS = (v < 0.1f) ? 0.1f : (v > 2.0f) ? 2.0f : v;
        }
        else if (strcmp(key, "vr_fov_roll_cover") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrFovRollCover = (v < 0.0f) ? 0.0f : (v > 30.0f) ? 30.0f : v;
        }
        else if (strcmp(key, "vr_head_lock") == 0)
        {
            g_PcConfig.vrHeadLock = (atoi(value) != 0);
        }
        else if (strcmp(key, "vr_camera_height") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrCameraHeight = (v < -50.0f) ? -50.0f : (v > 50.0f) ? 50.0f : v;
        }
        else if (strcmp(key, "vr_player_height") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrPlayerHeight = (v < 1.0f) ? 0.0f : (v < 120.0f) ? 120.0f : (v > 220.0f) ? 220.0f : v;
        }
        else if (strcmp(key, "vr_holster") == 0)
        {
            g_PcConfig.vrHolsterOn = (atoi(value) != 0);
        }
        else if (strcmp(key, "vr_weapon_select") == 0)
        {
            g_PcConfig.vrWeaponSelect = (atoi(value) == 1) ? 1 : 0;
        }
        else if (strcmp(key, "vr_show_hitboxes") == 0)
        {
            g_PcConfig.vrShowHitboxes = atoi(value) != 0;
        }
        else if (strcmp(key, "vr_training_dummy") == 0)
        {
            g_PcConfig.vrTrainingDummy = atoi(value) != 0;
        }
        else if (strcmp(key, "vr_difficulty") == 0)
        {
            int v = atoi(value);
            g_PcConfig.vrDifficulty = (v < 0 || v > 2) ? 0 : v;
        }
        else if (strcmp(key, "vr_melee_cooldown_ms") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrMeleeCooldownMs = (v < 0.0f) ? 0.0f : (v > 2000.0f) ? 2000.0f : v;
        }
        else if (strcmp(key, "vr_saw_hit_ms") == 0 || strcmp(key, "vr_drill_hit_ms") == 0)
        {
            float v = (float)atof(value);
            v = (v < 100.0f) ? 100.0f : (v > 1000.0f) ? 1000.0f : v;
            if (key[3] == 's') g_PcConfig.vrSawHitMs = v; else g_PcConfig.vrDrillHitMs = v;
        }
        else if (strcmp(key, "vr_hbox_size") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrBoxSize = (v < 8.0f) ? 8.0f : (v > 30.0f) ? 30.0f : v;
        }
        else if (strcmp(key, "vr_hbox_opacity") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrBoxOpacity = (v < 0.0f) ? 0.0f : (v > 100.0f) ? 100.0f : v;
        }
        else if (strcmp(key, "vr_wwheel_dist") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrWWheelDist = (v < 0.0f) ? 0.0f : (v > 40.0f) ? 40.0f : v;
        }
        else if (strcmp(key, "vr_wwheel_width") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrWWheelWidth = (v < 15.0f) ? 15.0f : (v > 60.0f) ? 60.0f : v;
        }
        else if (strcmp(key, "vr_wwheel_height") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrWWheelHeight = (v < 10.0f) ? 10.0f : (v > 50.0f) ? 50.0f : v;
        }
        else if (strcmp(key, "vr_hbox_reach") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrGrabReach = (v < 0.0f) ? 0.0f : (v > 20.0f) ? 20.0f : v;
        }
        else if (strcmp(key, "vr_hbox_fwd") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrHolsterFwd = (v < -20.0f) ? -20.0f : (v > 30.0f) ? 30.0f : v;
        }
        else if (strncmp(key, "vr_holster_", 11) == 0)
        {
            static const char* const names[6] = { "hip_l", "hip_r", "chest_l", "chest_r", "back_l", "back_r" };
            int i, v = atoi(value);
            for (i = 0; i < 6; i++)
                if (strcmp(key + 11, names[i]) == 0)
                    g_PcConfig.vrHolsterSlot[i] = (v < 0 || v > PCCFG_HOLSTER_MAP) ? 0 : v;
        }
        else if (strcmp(key, "vr_gun_sight") == 0)
        {
            int v = atoi(value);
            g_PcConfig.vrGunSight = (v < 0) ? 0 : (v > 2) ? 2 : v;
        }
        else if (strncmp(key, "vr_aim_", 7) == 0)
        {
            static const char* const names[5] = { "fwd", "up", "right", "pitch", "yaw" };
            static const float       lim[5]   = { 30.0f, 30.0f, 30.0f, 45.0f, 45.0f };
            int   i;
            float v = (float)atof(value);
            for (i = 0; i < 5; i++)
                if (strcmp(key + 7, names[i]) == 0)
                    g_PcConfig.vrAimOfs[i] = (v < -lim[i]) ? -lim[i] : (v > lim[i]) ? lim[i] : v;
        }
        else if (strncmp(key, "vr_map_", 7) == 0)
        {
            static const char* const names[6] = { "fwd", "up", "right", "pitch", "yaw", "roll" };
            static const float       lim[6]   = { 30.0f, 30.0f, 30.0f, 90.0f, 90.0f, 180.0f };
            int   i;
            float v = (float)atof(value);
            for (i = 0; i < 6; i++)
                if (strcmp(key + 7, names[i]) == 0)
                    g_PcConfig.vrMapOfs[i] = (v < -lim[i]) ? -lim[i] : (v > lim[i]) ? lim[i] : v;
        }
        else if (strncmp(key, "vr_grip_", 8) == 0)
        {
            const int w = PcConfig_GripSlot(atoi(key + 8));
            float*    g;
            if (w >= 0)
            {
                /* forward up right (cm), pitch yaw roll (deg), and since the VR
                 * Objects page the model's scale (%) - older lines have six */
                /* ... and since 17/11/2026 a gun's own aim (5 more values) */
                float sc = -1.0f, am[5];
                int   n;
                g = g_PcConfig.vrGrip[w];
                n = sscanf(value, "%f %f %f %f %f %f %f %f %f %f %f %f", &g[0], &g[1], &g[2], &g[3], &g[4], &g[5],
                           &sc, &am[0], &am[1], &am[2], &am[3], &am[4]);
                if (n < 6)
                    memset(g, 0, sizeof(g_PcConfig.vrGrip[w]));
                if (n >= 7)
                    g_PcConfig.vrGripScale[w] = (sc < 50.0f) ? 50.0f : (sc > 200.0f) ? 200.0f : sc;
                if (n == 12)
                    memcpy(g_PcConfig.vrGunAim[w], am, sizeof(am));
            }
        }
        else if (strcmp(key, "vr_move_dir") == 0)
        {
            g_PcConfig.vrMoveDir = (atoi(value) != 0);
        }
        else if (strcmp(key, "vr_flashlight_head") == 0)
        {
            g_PcConfig.vrFlashlightHead = (atoi(value) != 0);
        }
        else if (strcmp(key, "vr_map_scale") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrMapScale = (v < 50.0f) ? 50.0f : (v > 300.0f) ? 300.0f : v;
        }
        else if (strcmp(key, "vr_grab_radius") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrGrabRadius = (v < 0.1f) ? 0.1f : (v > 1.5f) ? 1.5f : v;
        }
        else if (strcmp(key, "vr_wheel_size") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrWheelSize = (v < 50.0f) ? 50.0f : (v > 200.0f) ? 200.0f : v;
        }
        else if (strcmp(key, "vr_wheel_opacity") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrWheelOpacity = (v < 20.0f) ? 20.0f : (v > 100.0f) ? 100.0f : v;
        }
        else if (strcmp(key, "vr_ui_screen_size") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrUiScreenSize = (v < 50.0f) ? 50.0f : (v > 150.0f) ? 150.0f : v;
        }
        else if (strcmp(key, "vr_headset_res") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrHeadsetRes = (v < 100.0f) ? 100.0f : (v > 150.0f) ? 150.0f : v;
        }
        else if (strcmp(key, "vr_eye_res") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrEyeRes = (v < 100.0f) ? 100.0f : (v > 200.0f) ? 200.0f : v;
        }
        else if (strcmp(key, "pc_options_last_page") == 0)
        {
            g_PcConfig.pcOptionsLastPage = atoi(value);
        }
        else if (strcmp(key, "vr_weapon_size") == 0)
        {
            float v = (float)atof(value);
            g_PcConfig.vrWeaponSize = (v < 50.0f) ? 50.0f : (v > 200.0f) ? 200.0f : v;
        }
        else if (strcmp(key, "vr_snap_turn") == 0)
        {
            /* 0 (smooth) or a multiple of 15 up to 90 */
            int v = (atoi(value) + 7) / 15 * 15;
            g_PcConfig.vrSnapTurn = (v < 0) ? 0 : (v > 90) ? 90 : v;
        }
        else if (strcmp(key, "vr_headset_preset") == 0)
        {
            int v = atoi(value);
            g_PcConfig.vrHeadsetPreset = (v < 0 || v > 6) ? 0 : v;
        }
        else if (strcmp(key, "vr_flatten_pitch") == 0)
        {
            g_PcConfig.vrFlattenPitch = (atoi(value) != 0);
        }
        else if (strcmp(key, "control_2d") == 0)
        {
            g_PcConfig.control2d = (atoi(value) != 0);
        }
        else if (strcmp(key, "control_2d_snap") == 0)
        {
            g_PcConfig.control2dSnap = (atoi(value) != 0);
        }
        else if (strcmp(key, "minimap") == 0)
        {
            /* 0 = off, 1 = square, 2 = circle. Older configs only ever wrote
             * 0/1 here and kept the shape in minimap_shape, so a bare 1 is
             * promoted below once both keys have been seen. */
            int v = atoi(value);
            g_PcConfig.minimap = (v < 0) ? 0 : ((v > 2) ? 2 : v);
            s_minimapSeen = 1;
        }
else if (strcmp(key, "enable_plugins") == 0)
        {
            g_PcConfig.enablePlugins = (atoi(value) != 0);
        }
        else if (strcmp(key, "allow_unrecognized_dlls") == 0)
        {
            /* Downgrades ONLY the map-DLL unknown-import verdict to a logged
             * pass (toolchain-drift escape hatch). Flagrant imports and
             * invalid binaries always block. */
            extern int g_DllAllowUnrecognized;
            g_DllAllowUnrecognized = (atoi(value) != 0);
        }
        else if (strcmp(key, "minimap_require_map") == 0)
        {
            g_PcConfig.minimapRequireMap = (atoi(value) != 0);
        }
        else if (strcmp(key, "minimap_show_without_map") == 0)
        {
            g_PcConfig.minimapShowWithoutMap = (atoi(value) != 0);
        }
        else if (strcmp(key, "dream_blur") == 0)
        {
            extern int g_cfg_dreamFeedback;
            g_PcConfig.dreamBlur = (atoi(value) != 0);
            g_cfg_dreamFeedback  = g_PcConfig.dreamBlur;
        }
        else if (strcmp(key, "dream_blur_strength") == 0)
        {
            extern float g_PsxFeedbackDampBlend;
            float v = (float)atof(value);
            if (v < 0.0f) v = 0.0f;
            if (v > 1.0f) v = 1.0f;
            g_PcConfig.dreamBlurStrength = v;
            g_PsxFeedbackDampBlend       = v;
        }
        else if (strcmp(key, "load_screen_min") == 0)
        {
            extern int g_PcLoadScreenMinVblanks;
            float v = (float)atof(value);
            if (v < 0.0f)  v = 0.0f;
            if (v > 10.0f) v = 10.0f;
            g_PcConfig.loadScreenMin = v;
            g_PcLoadScreenMinVblanks = (int)(v * 60.0f + 0.5f);
        }
        else if (strcmp(key, "minimap_scale") == 0)
        {
            float v = (float)atof(value);
            if (v < MINIMAP_SCALE_MIN) v = MINIMAP_SCALE_MIN;
            if (v > MINIMAP_SCALE_MAX) v = MINIMAP_SCALE_MAX;
            g_PcConfig.minimapScale = v;
        }
        else if (strcmp(key, "aniso_level") == 0)
        {
            int v = atoi(value);
            g_PcConfig.anisoLevel = (v < 1) ? 1 : ((v > 16) ? 16 : v);
        }
        else if (strcmp(key, "shadow_resolution") == 0)
        {
            int v = atoi(value);
            g_PcConfig.shadowMapSize = (v < 256) ? 256 : ((v > 8192) ? 8192 : v);
        }
        else if (strcmp(key, "minimap_corner") == 0)
        {
            int v = atoi(value);
            g_PcConfig.minimapCorner = (v < 0) ? 0 : ((v > 3) ? 3 : v);
        }
        else if (strcmp(key, "minimap_shape") == 0)
        {
            /* Deprecated: the shape now lives in `minimap` itself. Still read so
             * an existing config keeps the shape the player had. */
            g_PcConfig.minimapShape = (atoi(value) != 0);
            s_minimapShapeSeen = 1;
        }
        else if (strcmp(key, "config_version") == 0)
        {
            g_PcConfig.configVersion = atoi(value);
        }
        else if (strcmp(key, "minimap_opacity") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.0f)   v = 0.0f;
            if (v > 100.0f) v = 100.0f;
            g_PcConfig.minimapOpacity = v;
        }
        else if (strcmp(key, "disable_dpad_movement") == 0)
        {
            g_PcConfig.disableDpadMovement = (atoi(value) != 0);
        }
        else if (strcmp(key, "mouse_sensitivity") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.1f) v = 0.1f;
            if (v > 4.0f) v = 4.0f;
            g_PcConfig.mouseSensitivity = v;
        }
        else if (strcmp(key, "controller_sensitivity") == 0)
        {
            float v = (float)atof(value);
            if (v < 0.1f) v = 0.1f;
            if (v > 4.0f) v = 4.0f;
            g_PcConfig.controllerSensitivity = v;
        }
        else if (strcmp(key, "unlimited_enemies") == 0)
        {
            g_PcConfig.unlimitedEnemies = (atoi(value) != 0);
        }
        else if (strcmp(key, "randomizer") == 0)
        {
            g_PcConfig.randomizer = (atoi(value) != 0);
        }
        else if (strcmp(key, "discord_rich_presence") == 0)
        {
            g_PcConfig.discordRichPresence = (atoi(value) != 0);
        }
        else if (strcmp(key, "discord_app_id") == 0)
        {
            if (strlen(value) < sizeof(g_PcConfig.discordAppId))
            {
                strncpy(g_PcConfig.discordAppId, value, sizeof(g_PcConfig.discordAppId) - 1);
                g_PcConfig.discordAppId[sizeof(g_PcConfig.discordAppId) - 1] = '\0';
            }
        }
        else if (strcmp(key, "retroachievements") == 0)
        {
            g_PcConfig.retroAchievements = atoi(value) ? 1 : 0;
        }
        else if (strcmp(key, "ra_username") == 0)
        {
            if (strlen(value) < sizeof(g_PcConfig.raUsername))
            {
                strncpy(g_PcConfig.raUsername, value, sizeof(g_PcConfig.raUsername) - 1);
                g_PcConfig.raUsername[sizeof(g_PcConfig.raUsername) - 1] = '\0';
            }
        }
        else if (strcmp(key, "ra_token") == 0)
        {
            if (strlen(value) < sizeof(g_PcConfig.raToken))
            {
                strncpy(g_PcConfig.raToken, value, sizeof(g_PcConfig.raToken) - 1);
                g_PcConfig.raToken[sizeof(g_PcConfig.raToken) - 1] = '\0';
            }
        }
        else if (strcmp(key, "ra_spectator") == 0)
        {
            g_PcConfig.raSpectator = (atoi(value) != 0);
        }
        else if (strcmp(key, "ra_hash_override") == 0)
        {
            if (strlen(value) < sizeof(g_PcConfig.raHashOverride))
            {
                strncpy(g_PcConfig.raHashOverride, value,
                        sizeof(g_PcConfig.raHashOverride) - 1);
                g_PcConfig.raHashOverride[sizeof(g_PcConfig.raHashOverride) - 1] = '\0';
            }
        }
        else if (strcmp(key, "ra_sfx") == 0)
        {
            if (strlen(value) < sizeof(g_PcConfig.raSfx))
            {
                strncpy(g_PcConfig.raSfx, value, sizeof(g_PcConfig.raSfx) - 1);
                g_PcConfig.raSfx[sizeof(g_PcConfig.raSfx) - 1] = '\0';
            }
        }
        else if (strcmp(key, "control_styles") == 0)
        {
            /* Game-owned registry list, published for the launcher's dropdown.
             * The game writes it on boot; it reads nothing back. Ignore. */
        }
        else if (strcmp(key, "map") == 0)
        {
            if (strlen(value) > 0 && strlen(value) < sizeof(g_PcConfig.mapName))
            {
                strncpy(g_PcConfig.mapName, value, sizeof(g_PcConfig.mapName) - 1);
                g_PcConfig.mapName[sizeof(g_PcConfig.mapName) - 1] = '\0';
            }
        }
        else if (strncmp(key, "launcher_", 9) == 0)
        {
            /* Launcher-managed keys (launcher_repo_url / _branch / _build) live in
             * this same config.cfg under the "## Launcher" section. The game owns
             * none of them — ignore silently so they don't hit the unknown-key
             * warning below. */
        }
        else
        {
            /* Control bindings. Per-scheme keys (key_*, pad_*, +_2) optionally
             * carry an "_altcam" suffix selecting the alternate-camera scheme;
             * without it they target classic. Global meta-binds (quicksave /
             * change_cam / swap_shoulder) have no scheme. Table-driven copy. */
            char base[64];
            ControlScheme* scheme = &g_PcConfig.classic;
            size_t klen = strlen(key);
            size_t bi;
            int matched = 0;
            const size_t suflen = 7; /* strlen("_altcam") */

            strncpy(base, key, sizeof(base) - 1);
            base[sizeof(base) - 1] = '\0';
            if (klen > suflen && strcmp(key + klen - suflen, "_altcam") == 0)
            {
                scheme = &g_PcConfig.altcam;
                base[klen - suflen] = '\0';
            }

            for (bi = 0; bi < sizeof(s_SchemeBinds) / sizeof(s_SchemeBinds[0]); bi++)
            {
                if (strcmp(base, s_SchemeBinds[bi].key) == 0)
                {
                    char* field = (char*)scheme + s_SchemeBinds[bi].off;
                    strncpy(field, value, 23);
                    field[23] = '\0';
                    matched = 1;
                    break;
                }
            }
            for (bi = 0; !matched && bi < sizeof(s_GlobalBinds) / sizeof(s_GlobalBinds[0]); bi++)
            {
                if (strcmp(key, s_GlobalBinds[bi].key) == 0)
                {
                    char* field = (char*)&g_PcConfig + s_GlobalBinds[bi].off;
                    strncpy(field, value, 23);
                    field[23] = '\0';
                    matched = 1;
                }
            }
            if (!matched)
                {
                    /* Not a game key and not a keybind: keep it for mods so a map
                     * DLL can read its own settings via Pc_ModConfig_Value. */
                    extern void Pc_ModConfig_Store(const char* k, const char* v);
                    Pc_ModConfig_Store(key, value);
                    fprintf(stderr, "[CONFIG] key '%s' kept for mods\n", key);
                }
        }
    }

    fclose(f);

    /* Weapon scale became per weapon (VR Objects page): a weapon whose
     * vr_grip_<id> line has no scale yet keeps the size the single
     * vr_weapon_size gave every weapon. */
    {
        int w;
        for (w = 0; w < 12; w++)
            if (g_PcConfig.vrGripScale[w] < 0.0f)
                g_PcConfig.vrGripScale[w] = g_PcConfig.vrWeaponSize;
    }

    /* Configs from before flashlight_mode existed carry only the legacy
     * pp/shadows keys. pp+shadows was the pre-calibration per-pixel look, so
     * it maps to Modern + Shadows — those users keep the flashlight they had. */
    if (!s_sawFlashlightMode && g_PcConfig.perPixelFlashlight)
    {
        g_PcConfig.flashlightMode = g_PcConfig.flashlightShadows ? 3 : 2;
    }

    /* Before the shape folded into `minimap`, "on" was minimap=1 with the shape
     * in its own key. A bare 1 from such a config means "on, with whatever
     * minimap_shape said", so promote it to keep the player's shape. */
    if (s_minimapSeen && s_minimapShapeSeen &&
        g_PcConfig.minimap == 1 && g_PcConfig.minimapShape != 0)
    {
        g_PcConfig.minimap = 2;
    }

    /* psx_dither used to carry the dither flag AND the filtering mode in one
     * value, so the two could not be combined. Translate it into the pair when
     * the config has not been written by a build that knows them, and leave the
     * player's look exactly as it was. */
    if (g_PcConfig.psxDither >= 0 && !s_sawDitherKeys)
    {
        switch (g_PcConfig.psxDither)
        {
            case 1:  g_PcConfig.dithering = 1; g_PcConfig.textureFilter = 0; break;
            case 2:  g_PcConfig.dithering = 0; g_PcConfig.textureFilter = 1; break;
            case 3:  g_PcConfig.dithering = 0; g_PcConfig.textureFilter = 2; break;
            case 4:  g_PcConfig.dithering = 0; g_PcConfig.textureFilter = 3; break;
            case 5:  g_PcConfig.dithering = 0; g_PcConfig.textureFilter = 4; break;
            case 6:  g_PcConfig.dithering = 0; g_PcConfig.textureFilter = 5; break;
            case 7:  g_PcConfig.dithering = 0; g_PcConfig.textureFilter = 6; break;
            default: g_PcConfig.dithering = 0; g_PcConfig.textureFilter = 0; break;
        }
        SH_LOG("[CFG] psx_dither = %d migrated to dithering = %d, texture_filter = %d",
               g_PcConfig.psxDither, g_PcConfig.dithering, g_PcConfig.textureFilter);
    }
    else
    {
        /* The reverse: psxDither is what the in-game Texture_Filter row cycles,
         * one 8-way value over the pair. Composed here so the row opens on
         * what is in effect instead of on a stale legacy key -- without this it
         * showed whatever psx_dither happened to say, which for everyone whose
         * config has the new keys is the default, not their setting. */
        g_PcConfig.psxDither = g_PcConfig.dithering ? 1
                             : (g_PcConfig.textureFilter == 0 ? 0
                                                              : g_PcConfig.textureFilter + 1);
    }

    /* Default migration: reapply a changed persisted DEFAULT to users still sitting
     * on the previous default, so an improved default reaches everyone on update
     * while a value the player deliberately set is left alone. Each step only fires
     * when the value still equals the OLD default; version-gated so it runs once,
     * then config_version is stamped forward and saved. Absent keys already loaded
     * as the new default, so only a persisted old value needs rewriting. Add a step
     * and bump PC_CONFIG_VERSION whenever a config-written default changes. */
    if (g_PcConfig.configVersion < PC_CONFIG_VERSION)
    {
        char vbuf[24];

        /* v1: vertical FOV default 1.0 -> 1.08 (DuckStation match). */
        if (g_PcConfig.configVersion < 1 &&
            g_PcConfig.worldVScale > 0.999f && g_PcConfig.worldVScale < 1.001f)
        {
            extern float g_PsxWorldVScale;
            g_PcConfig.worldVScale = 1.08f;
            g_PsxWorldVScale       = 1.08f;
            snprintf(vbuf, sizeof(vbuf), "%.2f", g_PcConfig.worldVScale);
            PcConfig_SaveKeyValue("world_vscale", vbuf);
        }

        /* v2: Simple aspect trim 0.98 -> 1.06, so Simple's default shape equals
         * Advanced's (hfov 1.00, vfov 1.08) again. The two diverged once vfov
         * moved to 1.08: a uniform zoom in Simple, a shape change in Advanced.
         * Inert while display_aspect = raw, but migrating it keeps the Control
         * Type toggle round-tripping 1.06 <-> 1.00 for that user too. */
        if (g_PcConfig.configVersion < 2 &&
            g_PcConfig.crtAspectTrim > 0.979f && g_PcConfig.crtAspectTrim < 0.981f)
        {
            extern float g_PsxCrtAspectTrim;
            g_PcConfig.crtAspectTrim = 1.06f;
            g_PsxCrtAspectTrim       = 1.06f;
            snprintf(vbuf, sizeof(vbuf), "%.2f", g_PcConfig.crtAspectTrim);
            PcConfig_SaveKeyValue("crt_aspect_trim", vbuf);
        }

        /* v3: menu_fps_unlock 1 -> 0. Every screen it covers counts cursor
         * movement and input repeat per FRAME, not per second, so a menu running
         * at the display rate moved them several times too fast (reported). The
         * PSX ran all of them on a single vblank. Anyone who wants the smoother
         * menus back sets the key again. */
        if (g_PcConfig.configVersion < 3 && g_PcConfig.menuFpsUnlock == 1)
        {
            g_PcConfig.menuFpsUnlock = 0;
            PcConfig_SaveKeyValue("menu_fps_unlock", "0");
        }

        g_PcConfig.configVersion = PC_CONFIG_VERSION;
        snprintf(vbuf, sizeof(vbuf), "%d", g_PcConfig.configVersion);
        PcConfig_SaveKeyValue("config_version", vbuf);
    }

    fprintf(stderr, "[CONFIG] Resolution: %dx%d, Fullscreen: %d, DisableCulling: %d, Map: %s\n",
            g_PcConfig.windowWidth, g_PcConfig.windowHeight,
            g_PcConfig.fullscreen, g_PcConfig.disableCulling, g_PcConfig.mapName);
}

/* Rewrite (or append) a single `key = value` line in the loaded config file,
 * preserving every other line and comment. */
/* Echo the config file as it was actually read, so a user-submitted log says
 * what the run was configured with instead of us guessing. Dumps the raw lines
 * rather than the parsed struct on purpose: it costs nothing to maintain as
 * keys come and go, and it also shows keys we do NOT parse, which is how a
 * typo in someone's config becomes visible instead of silently doing nothing.
 * ra_token is redacted -- logs get posted in public issues. */
void PcConfig_LogEffective(const char* path)
{
    FILE* f = fopen(path, "r");
    char  line[512];
    int   n = 0;

    if (f == NULL)
    {
        SH_DBG("[CFG] %s not found -- every setting is at its compiled-in default", path);
        return;
    }

    SH_DBG("[CFG] ---- %s ----", path);
    while (fgets(line, sizeof(line), f) != NULL)
    {
        char* p = line;
        char* e;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#' || *p == ';' || *p == '\r' ||
            *p == '\n' || *p == '\0')
            continue;
        e = p + strlen(p);
        while (e > p && (e[-1] == '\r' || e[-1] == '\n' ||
                         e[-1] == ' ' || e[-1] == '\t'))
            *--e = '\0';
        if (*p == '\0')
            continue;
        if (strncmp(p, "ra_token", 8) == 0)
            SH_DBG("[CFG] ra_token = <redacted>");
        else
            SH_DBG("[CFG] %s", p);
        n++;
    }
    fclose(f);
    SH_DBG("[CFG] ---- %d setting(s) ----", n);
}

void PcConfig_SaveKeyValues(const char* const* keys, const char* const* values, int count)
{
    /* Big enough to hold the whole config with headroom: the file grows as new
     * settings are toggled (each unknown key appends a line), and any line past
     * this cap would be dropped on the next save — silently resetting those keys
     * to their defaults. The full keybind config is ~380 lines already. */
    static char lines[1024][256];
    static char found[256];
    int   n = 0;
    int   i, k;
    FILE* f;

    if (keys == NULL || values == NULL || count <= 0)
        return;
    if (count > (int)sizeof(found))
        count = (int)sizeof(found);
    memset(found, 0, (size_t)count);

    f = fopen(s_configPath, "r");
    if (!f)
        return;
    while (n < (int)(sizeof(lines) / sizeof(lines[0])) &&
           fgets(lines[n], sizeof(lines[n]), f))
        n++;
    fclose(f);

    for (i = 0; i < n; i++)
    {
        char*  p = lines[i];
        char   key[64] = {0};
        char*  eq;
        size_t kl;
        while (*p == ' ' || *p == '\t') p++;
        if (*p == '#' || *p == ';') continue;
        eq = strchr(p, '=');
        if (!eq) continue;
        kl = (size_t)(eq - p);
        if (kl >= sizeof(key)) kl = sizeof(key) - 1;
        strncpy(key, p, kl);
        key[kl] = '\0';
        TrimWhitespace(key);
        for (k = 0; k < count; k++)
        {
            if (!found[k] && keys[k] != NULL && values[k] != NULL && strcmp(key, keys[k]) == 0)
            {
                snprintf(lines[i], sizeof(lines[i]), "%s = %s\n", keys[k], values[k]);
                found[k] = 1;
                break;
            }
        }
    }

    f = fopen(s_configPath, "w");
    if (!f)
        return;
    for (i = 0; i < n; i++)
        fputs(lines[i], f);
    for (k = 0; k < count; k++)
    {
        if (!found[k] && keys[k] != NULL && keys[k][0] != '\0' && values[k] != NULL)
            fprintf(f, "%s = %s\n", keys[k], values[k]);
    }
    fclose(f);
}

/* Custom key binds are not key = value lines, so they get their own writer:
 * drop every existing bind line and its header, then re-append the section.
 * They are written exactly as typed so a bind set can be copied out of the
 * file, pasted into a message, and pasted back. */
void PcConfig_SaveBindLines(const char* const* lines, int count)
{
    static char buf[1024][256];
    int   n = 0;
    int   i;
    FILE* f;

    f = fopen(s_configPath, "r");
    if (!f)
        return;
    while (n < (int)(sizeof(buf) / sizeof(buf[0])) && fgets(buf[n], sizeof(buf[n]), f))
    {
        char* p = buf[n];
        while (*p == 0x20 || *p == 0x09) p++;
        if (strncmp(p, "bind ", 5) == 0 || strncmp(p, "BIND ", 5) == 0)
            continue;
        if (strncmp(p, "# --- Custom key binds", 22) == 0)
            continue;
        n++;
    }
    fclose(f);

    /* Trim trailing blank lines so the section does not drift down the file
     * every time it is rewritten. */
    while (n > 0)
    {
        char* p = buf[n - 1];
        while (*p == 0x20 || *p == 0x09 || *p == 0x0D || *p == 0x0A) p++;
        if (*p != 0)
            break;
        n--;
    }

    f = fopen(s_configPath, "w");
    if (!f)
        return;
    for (i = 0; i < n; i++)
        fputs(buf[i], f);
    if (count > 0)
    {
        fputs("\n# --- Custom key binds (console: bind / unbind / unbindall) ---\n", f);
        for (i = 0; i < count; i++)
        {
            if (lines[i] != NULL && lines[i][0] != 0)
                fprintf(f, "%s\n", lines[i]);
        }
    }
    fclose(f);
}

/* One weapon's vr_grip_<id> line: its grip offset and its model scale. */
void PcConfig_SaveGrip(int invItemId)
{
    const int w = PcConfig_GripSlot(invItemId);
    char      key[24], val[160];
    const float* g;
    const float* am;

    if (w < 0)
        return;
    g  = g_PcConfig.vrGrip[w];
    am = g_PcConfig.vrGunAim[w];
    snprintf(key, sizeof(key), "vr_grip_%d", invItemId);
    if (invItemId >= 160 && invItemId <= 163)   /* guns: + their own aim */
        snprintf(val, sizeof(val), "%.1f %.1f %.1f %.1f %.1f %.1f %.0f %.1f %.1f %.1f %.1f %.1f",
                 (double)g[0], (double)g[1], (double)g[2], (double)g[3], (double)g[4], (double)g[5],
                 (double)g_PcConfig.vrGripScale[w],
                 (double)am[0], (double)am[1], (double)am[2], (double)am[3], (double)am[4]);
    else
        snprintf(val, sizeof(val), "%.1f %.1f %.1f %.1f %.1f %.1f %.0f", (double)g[0], (double)g[1], (double)g[2],
                 (double)g[3], (double)g[4], (double)g[5], (double)g_PcConfig.vrGripScale[w]);
    PcConfig_SaveKeyValue(key, val);
}

void PcConfig_SaveKeyValue(const char* cfgKey, const char* cfgValue)
{
    if (cfgKey == NULL || cfgKey[0] == '\0' || cfgValue == NULL)
        return;
    PcConfig_SaveKeyValues(&cfgKey, &cfgValue, 1);
}

void PcConfig_ApplyXaVolume(float norm)
{
    char buf[16];
    if (norm < 0.0f) norm = 0.0f;
    if (norm > 1.0f) norm = 1.0f;
    g_PcConfig.xaVolume = norm;
    XaPlayer_SetMasterVolume(norm); /* sets g_PcXaVolume + live source gain */
    snprintf(buf, sizeof(buf), "%.3f", norm);
    PcConfig_SaveKeyValue("xa_volume", buf);
}

/* Rewrite the `map = ...` line. Used by the in-game map-cycle debug keys so the
 * choice persists to the next New Game / launch. */
void PcConfig_SaveMapName(const char* mapName)
{
    if (mapName == NULL || mapName[0] == '\0')
        return;
    PcConfig_SaveKeyValue("map", mapName);
}


/* The controller-configuration screen displays these; nothing writes through
 * them. The pad D-pad is movement owned by PsyCross, not a bindable scheme
 * field, so those bits return "". */
const char* PcConfig_BindName(unsigned short btnFlag, int device, int scheme, int slot)
{
    const ControlScheme* s = (scheme != 0) ? &g_PcConfig.altcam : &g_PcConfig.classic;
    const char*          v = NULL;

#define PICK(BTN)                                                                  \
    (device != 0 ? (slot != 0 ? s->pad##BTN##2 : s->pad##BTN)                      \
                 : (slot != 0 ? s->key##BTN##2 : s->key##BTN))

    switch (btnFlag)
    {
        case 1u << 0:  v = PICK(Select);   break;
        case 1u << 1:  v = PICK(L3);       break;
        case 1u << 2:  v = PICK(R3);       break;
        case 1u << 3:  v = PICK(Start);    break;
        case 1u << 8:  v = PICK(L2);       break;
        case 1u << 9:  v = PICK(R2);       break;
        case 1u << 10: v = PICK(L1);       break;
        case 1u << 11: v = PICK(R1);       break;
        case 1u << 12: v = PICK(Triangle); break;
        case 1u << 13: v = PICK(Circle);   break;
        case 1u << 14: v = PICK(Cross);    break;
        case 1u << 15: v = PICK(Square);   break;
        default:       return "";
    }

#undef PICK

    if (v == NULL || v[0] == '\0' || strcmp(v, "NONE") == 0)
        return "";

    return v;
}

int g_PcBindsGen = 0;

static char* PcConfig_BindFieldIn(s_PcConfig* cfg, const char* key, int scheme, int* outPerScheme)
{
    size_t i;

    if (outPerScheme) *outPerScheme = 0;
    if (key == NULL)
        return NULL;
    for (i = 0; i < sizeof(s_SchemeBinds) / sizeof(s_SchemeBinds[0]); i++)
    {
        if (strcmp(key, s_SchemeBinds[i].key) == 0)
        {
            ControlScheme* sc = (scheme != 0) ? &cfg->altcam : &cfg->classic;
            if (outPerScheme) *outPerScheme = 1;
            return (char*)sc + s_SchemeBinds[i].off;
        }
    }
    for (i = 0; i < sizeof(s_GlobalBinds) / sizeof(s_GlobalBinds[0]); i++)
    {
        if (strcmp(key, s_GlobalBinds[i].key) == 0)
            return (char*)cfg + s_GlobalBinds[i].off;
    }
    return NULL;
}

char* PcConfig_BindField(const char* key, int scheme, int* outPerScheme)
{
    return PcConfig_BindFieldIn(&g_PcConfig, key, scheme, outPerScheme);
}

const char* PcConfig_BindDefault(const char* key, int scheme)
{
    const char* v;

    if (!s_defaultsCaptured) { s_PcConfigDefaults = g_PcConfig; s_defaultsCaptured = 1; }
    v = PcConfig_BindFieldIn(&s_PcConfigDefaults, key, scheme, NULL);
    return v ? v : "";
}

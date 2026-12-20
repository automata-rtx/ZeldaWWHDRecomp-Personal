# Offline ship controls with native chases, procedure bodies and actor movement.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot '..')
try {
    $out = "build/hybrid_sailing-$PID"
    New-Item -ItemType Directory -Path $out -Force | Out-Null
    $src = 'decomp/wwhd_src'
    $ship = "$src/d/actor/d_a_ship.cpp"
    $exec = "$src/d/actor/d_a_ship_exec.cpp"
    $timing = "$src/include/d/actor/d_a_ship_t60.h"
    $lib = "$src/SSystem/SComponent/c_lib.cpp"
    $weather = "$src/d/d_kankyo_wether.cpp"
    $flags = @('-std=c++20', '-ffp-contract=off', '-DGABI_GAME_BUILD=1',
               '-isystem', "$src/include", '-isystem', 'decomp/tools/verify/include', '-isystem', 'runtime/include')
    # The normal guest data mapper supplies these guards and initializers.
    foreach ($unit in @($ship, $exec)) {
        $code = (Get-Content $unit -Raw) -creplace 'static u32 (\w+(?:Guard|_guard));','static be<u32> $1;'
        $code -replace '(static (?:GXColor|cXyz) ship_\w+) = \{[^\}]*\};','$1;' |
            Set-Content "$out/$(Split-Path $unit -Leaf)" -Encoding utf8
    }
    & $Compiler @flags -Wno-invalid-offsetof -Wno-deprecated-anon-enum-enum-conversion -fsyntax-only "$out/d_a_ship.cpp" "$out/d_a_ship_exec.cpp"
    if ($LASTEXITCODE) { throw 'Ship syntax check failed' }

    function Get-SailingCode($file, $first, $stop) {
        $code = Get-Content $file -Raw
        $start = $code.IndexOf($first)
        if ($start -lt 0) { throw "Missing $first in $file" }
        $end = $code.IndexOf($stop, $start)
        if ($end -le $start) { throw "Missing $stop in $file" }
        $code.Substring($start, $end - $start)
    }
    & {
        Get-SailingCode $timing 'static inline bool ship60_tick30' '/* setYPos'
        Get-SailingCode $timing 'template <int = 0> struct Ship60Dt1' '/* the water shadow'
        Get-SailingCode $lib '#define T60_SMOOTH(' '#define T60_SMOOTH2('
        Get-SailingCode $lib 'f32 cLib_addCalc(be<f32>* pValue' '/* 0200ED84 */'
        Get-SailingCode $weather '// FORK: Two exponential chases' '/* 0257D398 */'
        Get-SailingCode $weather 'static void dKyw_tact_wind_set(' '/* 0257E52C */'
        Get-SailingCode 'runtime/src/mods/traversal.cpp' 'void ship_normal_sail_wind(' 'float ship_sail_target('
        Get-SailingCode $weather 'static s32 dKyw_get_tactwind_dir(' '/* 0257E594 */'
        # dKyw_wind_set, ordinary sea with no override. Keep angle selection,
        # lookup and direction chases. Room power is controlled independently.
        'static void consumeWind() { float x,y,z;'
        Get-SailingCode $weather '        u32 first = 0, second = 0;' '        u32 mode = roomWind'
        '        (void)yBits; float damping=.1f, step=.01f, minimum=.001f;'
        Get-SailingCode $weather '        forkWindChase(0, environment()' '        env = dKy_getWeatherEnvlight();'
        '}'
        's16 cLib_addCalcAngleS(be<s16>* pValue, s32 target, s32 scale, s32 maxStep, s32 minStep) {'
        # A resumed cannon can reach the stationary tiller on just the closing step.
        '    if (t60::dt()!=1) { assert(boat->mCurMode==MODE_CANNON_e && pValue==&boat->mTillerAngle && *pValue==target); return 0; }'
        $angle = Get-SailingCode $lib 's16 cLib_addCalcAngleS(be<s16>*' '/* 0200F428 */'
        $angle.Substring($angle.IndexOf('    s32 x = *pValue;'))
        '#include "d/actor/fork_sailing.h"'
        'static Ship60Carry s_ship60Turn; static Ship60Start s_ship60FwdVel;'
        Get-SailingCode $ship 'static inline f32 ship60_fwdVelStart' 'static Ship60Float'
        Get-SailingCode $ship 'static Ship60Speed s_ship60SteerSpeed' 'static Ship60Hold'
        Get-SailingCode $ship 'static s32 s_ship60TurnAmount' 'static Ship60Lean'
        Get-SailingCode $ship 'void daShip_c::firstDecrementShipSpeed' '/* 02475030 */'
        Get-SailingCode $ship 'f32 daShip_c::decrementShipSpeed' '/* 02481038 */'
        Get-SailingCode $ship 'void daShip_c::setMoveAngle' '/* 0247D760 */'
        Get-SailingCode $ship 'void daShip_c::setSelfMove' '/* 0247C300 */'
        Get-SailingCode $ship 'BOOL daShip_c::procPaddleMove()' '/* 0247BE9C */'
        Get-SailingCode $ship 'BOOL daShip_c::procSteerMove()' '/* 0247D684 */'
        # Free aim. Skip only the attention search and locked target.
        'static Ship60Carry s_ship60CannonX, s_ship60CannonY; static Ship60Once s_ship60CannonMove;'
        Get-SailingCode $ship 'BOOL daShip_c::procCannon_init()' '    u32 attention = dComIfGp_ea() + 0x5804;'
        Get-SailingCode $ship '    s16 prev0396 = mCannonAngleX;' '    if (target) {'
        '{'
        Get-SailingCode $ship '        BOOL rlock = CPad_R_LOCK_BUTTON(0);' '/* 0247D6EC */'
        'void daShip_c::cannonSpawn() {'
        Get-SailingCode $exec '            if (mProcVar0 == 30 && (sailing::active() ?' '            // HD: the cannon sight'
        '}'
        'namespace {'
        Get-SailingCode "$src/f_op/f_op_actor_mng_2.cpp" 'struct T60ArcRecord' '/* 025D6894 */'
        'namespace t60c {'
        Get-SailingCode "$src/include/d/t60conv.h" 'struct MoveEntry {' '/* the 30 Hz visual-motion rule (2)'
        '}'
        'void daShip_c::move() { if (checkStateFlg(daSFLG_FLY_e)) {'
        Get-SailingCode $exec '                auto* helm = sailing::sample(this);' '                mBeltSpeed.copy'
        '} else {'
        Get-SailingCode $exec '                auto* const helm = sailing::sample(this);' '                if ((u8)ship_exec_play()->mEventRun'
        '}'
        'gabi::Local<cXyz> xz3; xz3->x=current.pos.x-start.x; xz3->z=current.pos.z-start.z; float prev_fwdvel=mFwdVel;'
        Get-SailingCode $exec '    bool t60fwd = true;' '    setEffectData(mWaterY'
        '}'
    } | Set-Content "$out/ship.inc" -Encoding utf8
    & $Compiler @flags -static "-I$out" tests/hybrid_sailing.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Sailing fixture compilation failed' }
    & "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Sailing checks failed' }
} finally { Pop-Location }

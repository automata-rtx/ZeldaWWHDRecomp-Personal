# Offline guest layouts, extracted actor functions and simulated engine services.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe',
      [string]$Python)
$ErrorActionPreference='Stop'
$src=Join-Path $PSScriptRoot '../decomp/wwhd_src'
$out=Join-Path $PSScriptRoot "../build/hybrid-water-$PID"
New-Item -ItemType Directory -Force $out | Out-Null
$flags=@('-std=c++20','-DGABI_GAME_BUILD=1','-DGABI_T60=1','-isystem',"$src/include",'-isystem',"$src/../tools/verify/include",'-isystem',"$src/../../runtime/include")
$units=@{}
foreach ($unit in 'obj_tide','ship','ship_exec','player_main_02') {
    $code=Get-Content -Raw "$src/d/actor/d_a_$unit.cpp"
    $units[$unit]=$code
    # Stand in for data declarations rewritten by autoglue.
    $code=$code -replace '(?m)^static (player02::TexAnmTableEntry|BokoByteTable) ([^=]+) = \{[^;]*\};','static $1 $2;'
    $code=$code -replace '(?ms)^static (daObjTide::Attr_c|TideModeEntry) (\w+\[\d\]) = \{.*?^\};','static $1 $2;'
    $code=$code -replace '(?m)^static (cXyz|GXColor) (\w+) = \{[^;]*\};','static $1 $2;'
    $code=$code -creplace '(?m)^static u32 (\w+[Gg]uard);','static be<u32> $1;'
    Set-Content "$out/$unit.cpp" $code
    & $Compiler @flags -Wno-invalid-offsetof -Wno-deprecated-anon-enum-enum-conversion -fsyntax-only "$out/$unit.cpp"
    if ($LASTEXITCODE) { throw "$unit syntax failed" }
}
$units['player_main_06']=Get-Content -Raw "$src/d/actor/d_a_player_main_06.cpp"
$units['arc']=Get-Content -Raw "$src/f_op/f_op_actor_mng_2.cpp"
$units['ease']=Get-Content -Raw "$src/SSystem/SComponent/c_lib.cpp"
$units['anim']=Get-Content -Raw "$src/J3DAnimation.cpp"
function Export-WaterSource($unit,$pattern) {
    $found=[regex]::Matches($units[$unit],"(?ms)$pattern")
    if ($found.Count -ne 1) { throw "Cannot isolate $pattern in $unit" }
    $found[0].Value
}
function Export-WaterBody($unit,$name) {
    Export-WaterSource $unit "^(?:static )?\w+ $name\([^\r\n;]*\) \{.*?^\}"
}
& {
    Export-WaterSource ease '^#define T60_SMOOTH\(.*?(?=^#define T60_SMOOTH2)'
    Export-WaterBody ease cLib_addCalc
    Export-WaterSource ease '^#define T60_STEP\(.*?^\}'
    Export-WaterBody ease cLib_chaseF
    Export-WaterSource arc '^struct T60ArcRecord .*?^T60ArcRecord t60Arc;'
    foreach ($fn in 'calcSpeed','posMoveRegister','posMoveFRegister') { Export-WaterBody arc "fopAcM_$fn" }
} | Set-Content "$out/motion.inc"
& {
    foreach ($fn in 'getMaxWaterY','setWaveAngle','getWaterY') { Export-WaterBody ship "daShip_c::$fn" }
    Export-WaterBody ship ship60_setYPosStep
    Export-WaterBody ship daShip_c::setYPos
    Export-WaterSource ship_exec '^#if defined\(GABI_GAME_BUILD\) && GABI_T60\s+// Frame flags.*?^#endif'
    'struct Hull : daShip_c { void move(); void orbit(); void timers() {'
    Export-WaterSource ship_exec '^    if \(ship60_first\(\)\) \{\s+offStateFlg\(daSFLG_JUMP_e.*?^    const bool waterStep = .*?mLandTimer--;\s+\}'
    '} bool skipped() {'
    Export-WaterSource ship_exec '^    if \(fork60::mode\(\) == 1 && !dComIfGp_getLinkPlayer\(\)\) \{.*?^    \}'
    'return false; } void contact() {'
    Export-WaterSource ship_exec '^    const bool waterStep = [^;]*;'
    Export-WaterSource ship_exec '^    const bool airborne = waterStep.*?shipPublishRide\(this\);\s+#endif'
    '} bool impact() { const float param_1=mWaterY;'
    Export-WaterSource ship '^    if \(!checkStateFlg\(daSFLG_FLY_e\) \|\| param_1 > current.pos.y\) \{\s+if \(std::fabs\(\(f32\)mFwdVel\).*?\{'
    Export-WaterSource ship '^            if \(checkStateFlg\(daSFLG_FLY_e \| daSFLG_LAND_e\).*?\{'
    'return true; } } } return false; } };'
} | Set-Content "$out/hull.inc"
& {
    Export-WaterSource ship_exec '^struct Ship60Orbit \{.*?(?=^static inline cXyz\* ship_exec_staticVec)'
    Export-WaterBody ship daShip_c::setWhirlActor
    'void Hull::orbit() { const float prev_speedF=speedF;'
    Export-WaterSource ship_exec '^            const bool splitWhirl = .*?(?=^            s16 d = )'
    'if (checkStateFlg(daSFLG_FLY_e)) {'
    Export-WaterSource ship_exec '^            \} else if \(\(mTornadoActor \|\| mWhirlActor\) && .*?(?=^            \} else \{\s+/\* true60 \(frame form\): the frame-start wave pitch)'
    '} }'
} | Set-Content "$out/orbit.inc"
& {
    Export-WaterSource player_main_02 '^    const u32 rideFlags = .*?(?=^    if \(LK_underIdx\(\) == player02::dRes_INDEX_LKANM_BCK_SHIP_JUMP2_e)'
} | Set-Content "$out/rider.inc"
Export-WaterSource player_main_02 '^    sailing::RideEvents::tilt\(this, sh, .*?^    \}\);' | Set-Content "$out/tilt.inc"
& {
    'static s16 damp(be<s16>* pValue,s32 target,s32 scale,s32 maxStep,s32 minStep) { CHECK(t60::dt()==1);'
    $angle=Export-WaterBody ease cLib_addCalcAngleS
    $angle.Substring($angle.IndexOf('    s32 x = *pValue;'))
} | Set-Content "$out/damp.inc"
& {
    Export-WaterBody player_main_02 daPy_lk_c::initShipRideUseItem
    Export-WaterBody player_main_06 daPy_lk_c::dProcBossWarp_init
    Export-WaterBody player_main_06 daPy_lk_c::dProcBossWarp
} | ForEach-Object { $_.Replace('daPy_lk_c::','Passenger::') } | Set-Content "$out/warp.inc"
& {
    # Hybrid's tiller uses the native integer chase under Ship60Dt1.
    'static s16 turnChase(be<s16>* pValue,s32 target,s32 scale,s32 maxStep,s32 minStep) { CHECK(t60::dt()==1);'
    $angle=Export-WaterBody ease cLib_addCalcAngleS
    $angle.Substring($angle.IndexOf('    s32 x = *pValue;'))
    '#include "d/actor/fork_sailing.h"'
    Export-WaterSource ship '^static Ship60Speed s_ship60SteerSpeed.*?^static Ship60Start s_ship60TurnSpeedF;'
    Export-WaterSource ship '^static Ship60Start s_ship60FwdVel;.*?^\}'
    foreach ($fn in 'firstDecrementShipSpeed','decrementShipSpeed','getAimControllAngle','setMoveAngle','procSteerMove') {
        Export-WaterBody ship "daShip_c::$fn"
    }
} | Set-Content "$out/steering.inc"
& {
    'void Hull::move() { const bool t60ff=ship60_frameForm(); if (checkStateFlg(daSFLG_FLY_e)) {'
    Export-WaterSource ship_exec '^                auto\* helm = sailing::sample\(this\);.*?(?=^                mBeltSpeed.copy)'
    '} else {'
    Export-WaterSource ship_exec '^                auto\* const helm = sailing::sample\(this\);.*?(?=^                if \(\(u8\)ship_exec_play\(\)->mEventRun)'
    '} }'
} | Set-Content "$out/water_move.inc"
& {
    Export-WaterBody obj_tide tideChase
    foreach ($fn in 'move_to_aim','set_mtx','mode_norm','mode_gmtw','mode_gmtw_demo','Execute') {
        Export-WaterBody obj_tide "daObjTide::Act_c::$fn"
    }
} | Set-Content "$out/tide.inc"
Export-WaterBody anim J3DFrameCtrl::update | Set-Content "$out/animation.inc"
# Link the real ship publisher and Link reader as separate units. With
# -Python, apply the Windows decomp build's hidden-symbol isolation too.
if ($Python) {
    $llvm=(Get-ChildItem (Split-Path $Compiler) -Filter 'libLLVM-*.dll' | Select-Object -First 1).FullName
    if (!$llvm) { throw 'Missing libLLVM for water unit localization' }
}
foreach ($unit in 'ship','rider') {
    $options=@('-c','-O2','-Wall','-Werror','-ffp-contract=off','-fvisibility=hidden','-fvisibility-inlines-hidden',"-I$out")
    if ($unit -eq 'rider') { $options+='-DWATER_RIDER' }
    $object="$out/$unit.o"
    if ($Python) { $options+='-flto=thin'; $object="$out/$unit.bc" }
    & $Compiler @flags @options "$PSScriptRoot/hybrid_water.cpp" -o $object
    if ($LASTEXITCODE) { throw "Water $unit compilation failed" }
    if ($Python) {
        & $Python -B "$PSScriptRoot/../tools/decomp_build/unit_ir.py" "$out/$unit.o" --libllvm $llvm --cc $Compiler --native $object
        if ($LASTEXITCODE) { throw "Water $unit localization failed" }
    }
}
& $Compiler -static "$out/ship.o" "$out/rider.o" -o "$out/water.exe"
if ($LASTEXITCODE) { throw 'Water fixture link failed' }
& "$out/water.exe"
if ($LASTEXITCODE) { throw 'Water regression' }

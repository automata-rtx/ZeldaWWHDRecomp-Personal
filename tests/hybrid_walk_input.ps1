# Real Link procedures with supplied engine services, toe samples, ground planes and a fixed swim phase.
param(
    [string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe',
    [string]$Python = 'python',
    [switch]$NegativeControls
)
$ErrorActionPreference = 'Stop'
# Inspect each exit code explicitly, including the fault injections.
$PSNativeCommandUseErrorActionPreference = $false
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-walk-input'
    New-Item -ItemType Directory -Force $out | Out-Null
    function Export-WalkCode($unit, $pattern) {
        $path = if ($unit -eq 'lib') { 'SSystem/SComponent/c_lib.cpp' }
            elseif ($unit -eq 'play') { 'd/d_s_play.cpp' }
            elseif ($unit -eq 'ship') { 'include/d/actor/d_a_ship_t60.h' }
            elseif ($unit -eq 'main') { 'd/actor/d_a_player_main.cpp' }
            else { "d/actor/d_a_player_main_$unit.cpp" }
        $found = [regex]::Matches((Get-Content -Raw "decomp/wwhd_src/$path"), "(?ms)$pattern")
        if ($found.Count -ne 1) { throw "Cannot isolate $pattern in $unit" }
        $found[0].Value
    }
    & {
        Export-WalkCode lib '^static s32 divideSignedPPC\(.*?^\}'
        'static s16 nativeTurn(be<s16>* pValue,s32 target,s32 scale,s32 maxStep,s32 minStep) {'
        Export-WalkCode lib '^    s32 x = \*pValue;\s+s16 diff = .*?^    \*pValue = target;\s+return 0;\s*\}(?=\s*/\* 0200F428)'
        'f32 player04bAddCalc(be<f32>* pValue,float target,float scale,float maxStep,float minStep) {'
        Export-WalkCode lib '^    f32 x = \*pValue;\s+if \(x == target\)\s+return std::fabs.*?^\}'
        Export-WalkCode '04b' '^static inline f32 cLib_addCalc_l\(.*?^\}'
        Export-WalkCode '04b' '^void daPy_lk_c::setNormalSpeedF\(.*?^\}'
        '#ifdef WALK_DRIVER'
        Export-WalkCode '05' '^static uint32_t s_lk05AjSpeedFirst .*?^#endif'
        Export-WalkCode lib '^#define T60_STEP\(step\).*?^static inline f32 t60ArriveSlack\(.*?^\}'
        Export-WalkCode lib '^s32 cLib_chaseF\(.*?^\}'
        Export-WalkCode main '^int daPy_lk_c::getDirectionFromCurrentAngle\(.*?^\}'
        # The actual input and chase through the last write of mNormalSpeed.
        Export-WalkCode '05' '^BOOL daPy_lk_c::procAutoJump\(\) \{.*?(?=^    checkNextActionItemFly\(\);)'
        '    return TRUE; }'
        Export-WalkCode '04b' '^struct LkT60ShapeSnap .*?^static LkT60ShapeSnap g_lkT60ShapeSnap;'
        Export-WalkCode '04b' '^static bool lk_walkStep\(.*?^\}'
        Export-WalkCode '04b' '^namespace hybridLink \{\s+extern "C" .*?wwhd_fork_walk\(\).*?^\}\s*\}(?=\s*#endif)'
        foreach ($fn in 'setSpeedAndAngleNormal','procMove') {
            Export-WalkCode '04b' "^(?:BOOL|void) daPy_lk_c::$fn\(.*?^\}"
        }
        'BOOL daPy_lk_c::procWait() {'
        Export-WalkCode '04b' '^    bool atnTurn = lk_checkAttentionLock.*?^    if \(checkNextMode\(0\)\) \{.*?(?=^        if \(lkT60_waitTurnStep\(\)\))'
        '    } return TRUE; }'
        '#else'
        Export-WalkCode '03' '^static inline void forkDodgeRemainder\(.*?^static inline void forkNoteHop\(.*?^\}'
        Export-WalkCode '03' '^static inline f32 lk_fmaddsD\(.*?^\}'
        Export-WalkCode '02' '^s16 daPy_lk_c::getGroundAngle\(.*?^\}'
        'void daPy_lk_c::posMoveFromFootPos() { const float dt = t60::dt(); double step = toe;'
        Export-WalkCode '03' '^    auto& walk = .*?;.*?^    if \(stopped\) r = 0;'
        Export-WalkCode '03' '^    const float oldForward = part.*?^    lkT60_footGaEnd\(.*?;'
        Export-WalkCode '03' '^    float strokeDx = .*?\s+s32 proc = mCurProc;\s+speedF = v;'
        Export-WalkCode '03' '^        if \(proc == LinkMotionConstants::daPyProc_SWIM_MOVE_e\) \{.*?^        \}(?= else if \(proc == LinkMotionConstants::daPyProc_CUT_ROLL_e)'
        '        else {'
        Export-WalkCode '03' '^            u16 ay = part .*?(?=^    z0 = )'
        Export-WalkCode '03' '^    const float strokeX = stroke .*?^        current.pos.z = q\[2\];'
        '    }'
        Export-WalkCode '03' '^    if \(adjust\) \{\s+speed.x = actualX;.*?^    if \(part\) \{\s+speed.x = \(mOldSpeed.x .*?^    \}'
        '    mOldSpeed.copy(speed); }'
        '#endif'
    } | Set-Content "$out/walk.inc" -Encoding UTF8
    & {
        # Shared procedure entry stamps and the actual hold decision in execute.
        (Export-WalkCode play '^s8 dScnPly::dScnPly_ply_c::calcPauseTimer\(.*?^\}').Replace('dScnPly::dScnPly_ply_c::','')
        'BOOL daPy_lk_c::commonProcInit(int proc) {'
        Export-WalkCode '01' '^    lkT60_procEntered\(.*?^    lkT60_procInitTurn\(.*?;'
        Export-WalkCode '01' '^    mCurProc = proc;'
        Export-WalkCode '01' '^    m3598 = 0\.0f;(?=\s+reinterpret_cast<Player01ProcFuncWords)'
        '    mProcStartPos.copy(current.pos); return true; }'
        Export-WalkCode '04' '^static inline bool lk_t60FirstExec\(.*?s_lkT60ProcHold;'
        'BOOL daPy_lk_c::execute() { const u32 b = gabi::ea(this);'
        Export-WalkCode '04' '^    if \(t60::dt\(\) != 1.0f && !t60::first_step\(\) && s_lkT60ProcHold.tag.*?^    \}'
        Export-WalkCode '04' '^    const bool liveTerrain = lkT60Bg::decisionBegin\(.*?;'
        Export-WalkCode '04' '^    setStickData\(\);'
        '    sampledA = (mItemTrigger & 1) != 0;'
        Export-WalkCode '04' '^    lkT60_procOpen\(.*?;'
        Export-WalkCode '04' '^    const bool freshLanding = .*?(?=^    forkTactNote\()'
        Export-WalkCode '04' '^    if \(liveTerrain && mCurProc != .*?^        hybridLink::remainder.begin\(this\);'
        Export-WalkCode '04' '^    lkT60Bg::end\(.*?;(?= /\* true60: the real hits back)'
        '    return true; }'

        # Normal pad mode, no items competing for the action, no hint/door actor.
        'void daPy_lk_c::setStickData() {'
        Export-WalkCode '03' '^    mItemTrigger = 0;.*?^    mOldItemButton = old;'
        '    u8 bVar2 = buttonMode; [[maybe_unused]] bool bVar1 = false;'
        Export-WalkCode '03' '^        if \(CPad_CHECK_TRIG_A\(0\)\) \{.*?^        \}'
        Export-WalkCode '03' '^        if \(CPad_CHECK_HOLD_A\(0\).*?^            mItemButton = .*?;'
        '}'
        foreach ($fn in 'getDirectionFromAngle','getDirectionFromCurrentAngle','getDirectionFromShapeAngle') {
            Export-WalkCode main "^int daPy_lk_c::$fn\(.*?^\}"
        }
        Export-WalkCode '02' '^void daPy_lk_c::setDoStatusBasic\(.*?^\}'
        # The fixed lock actor is present and no action entry competes.
        'void daPy_lk_c::setDoStatus() { setDoStatusBasic(); }'
        'BOOL daPy_lk_c::checkNextActionFromButton() {'
        Export-WalkCode '03' '^        setDoStatus\(\);\s+// HD: the GameCube.*?^        if \(orderTalk\(\)\) \{.*?^        \}'
        Export-WalkCode '03' '^    if \(mItemTrigger & 1\) \{\s+if \(dComIfGp_getDoStatus\(\) == 0x12.*?^    \}'
        '    return false; }'
        '#define procWaitTurn_init(...) (std::abort(),false)'
        '#define procMoveTurn_init(...) (std::abort(),false)'
        '#define procSlip_init(...) (std::abort(),false)'
        Export-WalkCode '03' '^BOOL daPy_lk_c::checkNextMode\(.*?^\}'
        Export-WalkCode '03' '^BOOL daPy_lk_c::procMove_init\(.*?^\}'
        foreach ($fn in 'procAtnActorMove_init','procAtnMove_init','procSideStep_init','procBackJump_init','procFrontRoll_init') {
            Export-WalkCode '03' "^BOOL daPy_lk_c::$fn\(.*?^\}"
        }
        Export-WalkCode '04b' '^static uint32_t g_lkT60AtnFlipStep .*?^\}'
        Export-WalkCode '04b' '^static inline f32 lk_atnTurnCos\(.*?^static inline f32 lk_atnTurnCosFrame\(.*?^\}'
        'BOOL daPy_lk_c::procWait() {'
        Export-WalkCode '04b' '^    if \(lkT60_waitTurnStep\(\)\) /\* true60: 30 Hz visual-motion \(2\) addendum 2 .*?^    \}(?=\s+if \(m34C3 == 0\))'
        '    return TRUE; }'
        Export-WalkCode '04b' '^void daPy_lk_c::setSpeedAndAngleAtn\(.*?^BOOL daPy_lk_c::procAtnMove\(.*?^\}'
        Export-WalkCode '04b' '^static bool g_lkT60AtnMoveCall .*?^BOOL daPy_lk_c::procAtnActorMove\(.*?^\}'
        Export-WalkCode '05' '^BOOL daPy_lk_c::procSideStep\(.*?^\}'
        '#define linkCopyPositionWords(...) ((void)0)'
        Export-WalkCode '03' '^BOOL daPy_lk_c::procAutoJump_init\(.*?^\}'
        '#undef linkCopyPositionWords'
        (Export-WalkCode '07' '^void daPy_lk_c::setSpeedAndAngleSwim\(.*?^\}').Replace('Link07::gameInfo()->play.mEvtCtrl.mMode == 0','!eventRunning')
        Export-WalkCode '07' '^BOOL daPy_lk_c::checkNextModeSwim\(.*?^\}'
        Export-WalkCode '03' '^void daPy_lk_c::setWaterY\(.*?^\}'
        Export-WalkCode '03' '^BOOL daPy_lk_c::checkSwimFallCheck\(.*?^\}'
        (Export-WalkCode '01' '^void daPy_lk_c::swimOutAfter\(.*?^\}').Replace('dComIfGp_ea()', '0')
        (Export-WalkCode '07' '^BOOL daPy_lk_c::changeSwimOutProc\(.*?^\}').Replace('Link07::gameInfo()->play','swimGame.play')
        '#undef setTextureAnime'
        '#define setTextureAnime(...) ((void)0)'
        '#define resetSeAnime() ((void)0)'
        Export-WalkCode '03' '^BOOL daPy_lk_c::procFall_init\(.*?^\}'
        '#undef setTextureAnime'
        '#define setTextureAnime(...) std::abort()'
        Export-WalkCode '07' '^BOOL daPy_lk_c::procSwimWait\(.*?^\}'
        Export-WalkCode '07' '^BOOL daPy_lk_c::procSwimMove\(.*?^\}'
        Export-WalkCode '04b' '^BOOL daPy_lk_c::procSwimMove_init\(.*?^\}'
        Export-WalkCode '03' '^BOOL daPy_lk_c::procSwimWait_init\(.*?^\}'
    } | Set-Content "$out/hop.inc" -Encoding UTF8
    & {
        Export-WalkCode ship '^struct Ship60NextMode \{.*?^static inline void ship60_nextModeLeave\(.*?^\}'
        'BOOL daPy_lk_c::procShipReady_init() { ++boards; auto* ship = shipActor;'
        Export-WalkCode '02' '^    commonProcInit\(player02tail::daPyProc_SHIP_READY_e\);'
        Export-WalkCode '02' '^    reinterpret_cast<player02tail::ShipView\*>\(ship\)->mNextMode = 3;'
        '    mNormalSpeed=0; return true; }'
    } | Set-Content "$out/boarding.inc" -Encoding UTF8
    $llvm = (Get-ChildItem (Split-Path $Compiler) -Filter 'libLLVM-*.dll' | Select-Object -First 1).FullName
    foreach ($unit in 'driver','motion') {
        $flags = @()
        if ($unit -eq 'driver') { $flags += '-DWALK_DRIVER' }
        & $Compiler @flags -c -flto=thin -fvisibility=hidden -std=c++20 -O2 -UNDEBUG -ffp-contract=off -Wall -Wextra -Werror "-I$out" -Iruntime/include -isystem decomp/wwhd_src/include -isystem decomp/tools/verify/include tests/hybrid_walk_input.cpp -o "$out/$unit.bc"
        if ($LASTEXITCODE) { throw "$unit compilation failed" }
        & $Python -B tools/decomp_build/unit_ir.py "$out/$unit.o" --libllvm $llvm --cc $Compiler --native "$out/$unit.bc"
        if ($LASTEXITCODE) { throw "$unit localization failed" }
    }
    & $Compiler -static "$out/driver.o" "$out/motion.o" -o "$out/walk.exe"
    if ($LASTEXITCODE) { throw 'Walk compilation failed' }
    $missed = @()
    if ($NegativeControls) {
        foreach ($fault in 'held','whole','steer','clip','recompute','short','slope','air-hold','air-chord','roof','swim-hold','river') {
            & "./$out/walk.exe" $fault
            if ($LASTEXITCODE -ne 3) { $missed += $fault }
        }
    }
    & "./$out/walk.exe"
    $result = $LASTEXITCODE
    if ($missed.Count) { throw "Missed walk controls $($missed -join ', ')" }
    if ($result) { throw "Walk and hop fixture exited with $result" }
} finally {
    Pop-Location
}

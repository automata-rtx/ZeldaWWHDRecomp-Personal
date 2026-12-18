# FORK: offline Gohma actors with simulated collision, sound and event services.
param([string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid_boss_rock'
    $src = 'decomp/wwhd_src'
    New-Item -ItemType Directory -Force $out | Out-Null
    $units = @('bita','dr2','himo2_move') | ForEach-Object { "$src/d/actor/d_a_$_.cpp" }
    & $Compiler -std=c++20 -DGABI_GAME_BUILD=1 -DGABI_T60=1 -isystem "$src/include" -isystem decomp/tools/verify/include -isystem runtime/include -fsyntax-only @units
    if ($LASTEXITCODE) { throw 'Gohma actor syntax' }
    Set-Content "$out/true60.h" ''
    New-Item -ItemType Directory -Force "$out/d" | Out-Null
    Set-Content "$out/d/t60_whole.h" ''
    function Read-RockSection([string]$actor, [string]$from, [string]$to = "`n}") {
        $s = (Get-Content -Raw "$src/d/actor/d_a_$actor.cpp").Replace("`r",'')
        $i = $s.IndexOf($from)
        if ($i -lt 0) { throw "Missing $from" }
        $j = $s.IndexOf($to,$i)
        if ($j -lt 0) { throw "Missing $to after $from" }
        if ($to -eq "`n}") { $j += 2 }
        $s.Substring($i, $j-$i)
    }
    @(
        Read-RockSection bita 'static inline bool mode_normal('
        Read-RockSection bita 'static inline bool mode_dead('
        Read-RockSection bita 'static void boardCylinder('
        Read-RockSection bita 'static BOOL daBita_Execute('
        Read-RockSection bita 'static BOOL daBita_Delete('
        Read-RockSection dr2 'static inline void yuka_move('
        Read-RockSection dr2 'static BOOL daDr2_Delete('
        Read-RockSection dr2 'static inline fopAc_ac_c* dr2_live_boss('
        Read-RockSection dr2 'static inline void dr2_fall('
        Read-RockSection dr2 'struct RockFollow :' '// The peg reads'
        'void dr2TailHalf(dr2_class* a){rockFollow.advance(a,&boss);}'
        'BOOL dragonStep(dr2_class* i_this) {'
        Read-RockSection dr2 '    if (!fork60::step()) return TRUE;' '    i_this->mFrameCounter ='
        '    auto* a_this = i_this; auto* btd = i_this->mpBtd;'
        Read-RockSection dr2 '    if (i_this->mRockFallTimer != 0)' '    switch (i_this->mRockState)'
        '    switch (i_this->mRockState) {'
        Read-RockSection dr2 '    case DR2_ROCK_ATTACHED:' '    case DR2_ROCK_RIDE_GOHMA:'
        '    }'
        '    yuka_move(i_this); return TRUE; }'
        'void damage(BtdDamageViewHD* i_this) { auto* actor = i_this; auto* self = i_this;'
        Read-RockSection btd_damage '    if (i_this->mRockHitState == 1)' '    s32 hit ='
        '}'
        Read-RockSection btd 'static fork60::forest::Pair rockAnimation' 'void btdActionDamage('
        Read-RockSection btd 'static bool takeRock(btd_class* a, bool half) {'
        'void onRockPose(btd_class* a) {'
        Read-RockSection btd '        if (a->mAction == ACT_DAMAGE && a->mGohmaState == 20' '        if (a->mActionState != before)'
        '}'
        'void btdActionBreakShell(btd_class* i_this,u32 morf) {unsigned p=gabi::ea(i_this);'
        Read-RockSection btd '    i_this->mCrackStage = (u8)(u8((u8)i_this->mCrackStage + 1));'
        'void closeRockPose(btd_class* i_this) { unsigned p=gabi::ea(i_this);int morf=0,state=i_this->mGohmaState;switch(state){case 20:'
        Read-RockSection btd '        rockPose(btdActor(p), false);' '        if (timer == 0) {'
        'break;}}}'
        Read-RockSection himo2_move 'static inline bool himo2_catchTest('
        Read-RockSection himo2_move 'static inline bool himo2_catchHeld('
        Read-RockSection himo2_move 'static inline bool himo2_tailPeg('
        'void ropeStep(himo2_class* i_this, Player* player) { bool stickBlock=false;'
        Read-RockSection himo2_move '    const bool perFrame = himo2_perFrame();' '    u32 att ='
        '(void)share; auto ropeState=i_this->mState; switch(himo2_catchHeld() ? 0xFFFFFFFFu : ropeState) {'
        Read-RockSection himo2_move '    case 2: {' '    case 3: {'
        Read-RockSection himo2_move '    case 10:' '    default:'
        '} switch(i_this->mDemoState) {'
        Read-RockSection himo2_move '    case HIMO2_DEMO_JUMP: {' '    case HIMO2_DEMO_RESET: {'
        '} (void)stickBlock; }'
    ) | Set-Content "$out/actors.inc"
    & $Compiler -std=c++20 -static -ffp-contract=off -Wall -Werror "-I$out" "-I$src/include" tests/hybrid_boss_rock.cpp -o "$out/check.exe"
    if ($LASTEXITCODE) { throw 'Gohma fixture compilation' }
    & "./$out/check.exe"
    if ($LASTEXITCODE) { throw 'Gohma fixture failure' }
} finally { Pop-Location }

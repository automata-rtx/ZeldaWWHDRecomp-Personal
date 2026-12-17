# Physical camera paths with synthetic guest addresses and simulated engine services.
param(
    [string]$Compiler = 'F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe',
    [switch]$NegativeControls
)
$ErrorActionPreference = 'Stop'
Push-Location (Split-Path -Parent $PSScriptRoot)
try {
    $out = 'build/hybrid-follow'
    New-Item -ItemType Directory -Force $out | Out-Null
    function Read-FollowBlock($unit, $pattern) {
        $source = Get-Content -Raw "decomp/wwhd_src/d/d_camera_$unit.cpp"
        $found = [regex]::Matches($source, "(?ms)$pattern")
        if ($found.Count -ne 1) { throw "Cannot isolate $pattern in $unit" }
        $found[0].Value
    }
    & {
        Read-FollowBlock bg '^static inline f32 bgRatio.*?^static camera_key_t60::PerCam<WallStep> s_wallStep;'
        'void View::recover(u32 flags) {'
        Read-FollowBlock bg '^        const bool returning = s_wallStep.*?^            mDirection.mRadius = .*?;'
        '} }'
        'void View::lift(cXyz* w) { gabi::Local<cXyz> d,h;'
        Read-FollowBlock bg '^                const bool second = s_wallStep.*?^                auto wallRatio = .*?\};'
        Read-FollowBlock bg '^                        cXyz_mi\(w, d, &mEye\);\s+cXyz_ml\(d, h, wallRatio.*?^                        PSVECAdd\(&mEye, h, &mEye\);'
        'mEventFlags |= 0x4000; s_wallStep().save(this,true); }'
        'namespace camera_follow {'
        # Place guest objects on the synthetic PPC stack as the build glue does.
        (Read-FollowBlock follow '^static bool followWallCheck.*?^static camera_key_t60::PerCam<hybridCamera::Centre> s_followGoal;').Replace('dBgS_LinChk lc;', 'gabi::Local<dBgS_LinChk> local; auto& lc=*local;')
        Read-FollowBlock follow '^static inline f32 fr\(.*?\}'
        Read-FollowBlock follow '^static camera_key_t60::PerCam<CamChaseTarget> s_followCentreTarget;'
        '} using namespace camera_follow;'
        Read-FollowBlock engine2 '^static inline f32 e2R\(.*?\}'
        Read-FollowBlock engine2 '^static camera_key_t60::PerCam<hybridCamera::Centre> s_rideCentre;'
        Read-FollowBlock engine2 '^static camera_key_t60::PerCam<hybridCamera::Centre> s_rideTarget;'
        Read-FollowBlock lockon '^static camera_key_t60::PerCam<hybridCamera::Sample> s_lockonHidden, s_lockonGoal;'
        Read-FollowBlock lockon '^static camera_key_t60::PerCam<CamChaseAngle> s_lockonYawTarget;'
        Read-FollowBlock lockon '^static inline bool lkFrameEnd\(.*?\}'
        'void View::follow(cXyz& tgt,cXyz& mul) { gabi::Local<cXyz> d0,s0; auto& d=*d0; auto& s=*s0;'
        (Read-FollowBlock follow '^    cXyz_mi\(&tgt, &d, &mViewCache.mCenter\);.*?(?=^    cSGlobe_l g484;)').Replace('cXyz a;', 'gabi::Local<cXyz> tmp; auto& a=*tmp;').Replace('cXyz dm;', 'gabi::Local<cXyz> tmp; auto& dm=*tmp;')
        '}'
        'void View::ride(cXyz* r,float centerFollowXZ,float centerFollowY) { auto* p=reinterpret_cast<camera_engine2::RideWorkHD*>(mWork); { gabi::Local<cXyz> d,s;'
        Read-FollowBlock engine2 '^    cXyz_mi\(r, d, &p->mCenterTarget\);.*?^    PSVECAdd\(&p->mCenterTarget, s, &p->mCenterTarget\);'
        '}'
        Read-FollowBlock engine2 '^    gabi::Local<cXyz> mul, d, s;\s+mul->x = e2R\(centerFollowXZ\);.*?^    PSVECAdd\(&mViewCache.mCenter, s, &mViewCache.mCenter\);'
        '}'
        'bool View::hidden() { auto* work=reinterpret_cast<LockonWork*>(mWork); bool playerHidden=false; gabi::Local<cXyz> playerAttention; playerAttention->copy(mpPlayerActor->current.pos);'
        Read-FollowBlock lockon '^    bool obstructed = lockon_lineBGCheckBack.*?(?=^    f32 cRatio =)'
        'return playerHidden; }'
        's16 View::yaw(s16 inv, float k) { gabi::Local<cSAngle_l> longitudeError; *longitudeError=inv-mViewCache.mDirection.mU;'
        Read-FollowBlock lockon '^            s16 dT = camChaseAngleMove.*?^                \*longitudeError = .*?;'
        'return *longitudeError; }'
    } | Set-Content "$out/follow.inc" -Encoding utf8
    $flags = @('-std=c++20','-O2','-DGABI_GAME_BUILD=1','-ffp-contract=off','-Wall','-Wextra','-Werror','-Wno-invalid-offsetof',"-I$out",'-Iruntime/include','-isystem','decomp/wwhd_src/include','-isystem','decomp/tools/verify/include')
    & $Compiler @flags -static tests/hybrid_follow.cpp -o "$out/follow.exe"
    if ($LASTEXITCODE) { throw 'Camera compilation failed' }
    & "./$out/follow.exe"
    if ($LASTEXITCODE) { throw 'Camera checks failed' }
    if ($NegativeControls) {
        $controls = [ordered]@{
            lag = 'mCenter.x==6*i-4'
            rewind = 'mCenter.x==expected'
            lost = 'hit==(i>=first && i<=120)'
            stale = '!c->hidden()'
            double = 'work->m388=='
            picture = '!previews'
            wall = 'mDirection.mRadius==80'
        }
        foreach ($key in $controls.Keys) {
            $result = & "./$out/follow.exe" $key
            if ($LASTEXITCODE -ne 1 -or !"$result".StartsWith("Failed $key ") -or !"$result".Contains($controls[$key])) {
                throw "Unexpected $key control result. $result"
            }
            Write-Output "Rejected $key"
        }
        $global:LASTEXITCODE = 0
    }
} finally { Pop-Location }

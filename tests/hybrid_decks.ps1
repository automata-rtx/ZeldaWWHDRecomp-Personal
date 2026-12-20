# Offline rigid-carry fixtures and historical deck diagnostics.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
$out = Join-Path $PSScriptRoot "../build/hybrid-decks-$PID"
New-Item -ItemType Directory -Force "$out/d" | Out-Null
Set-Content "$out/d/t60_whole.h" ''
$src = Join-Path $PSScriptRoot '../decomp/wwhd_src'
function Read-DeckSource([string]$file) {
    Get-Content -Raw -LiteralPath (Join-Path $src $file)
}
function Get-DeckFunction([string]$code, [string]$signature) {
    $start = $code.IndexOf("`nvoid $signature(")
    if ($start -lt 0) { throw "Missing $signature" }
    $end = $code.IndexOf("`n}", $start)
    if ($end -lt 0) { throw "Unclosed $signature" }
    $code.Substring($start + 1, $end + 1 - $start)
}
$mesh = Read-DeckSource 'SSystem/SComponent/c_bg_w.cpp'
$bg = Read-DeckSource 'd/d_bg_s.cpp'
$raft = Read-DeckSource 'd/actor/d_a_obj_ikada.cpp'

# Preserve the historical audit leads. Source patterns cannot establish
# whether live Hybrid contacts, carrier correction, or script triggers work.
function Write-DeckReview([string]$lead, [bool]$matchesHistory) {
    $status = if ($matchesHistory) { 'historical pattern present' } else { 'historical pattern changed or missing' }
    Write-Warning "Deck review: $lead ($status)"
}
function Read-DeckReviewSource([string]$file) {
    try { Read-DeckSource $file }
    catch { Write-Warning "Deck review source unavailable: $file"; '' }
}
$ship = Read-DeckReviewSource 'd/actor/d_a_obj_pirateship.cpp'
$door = Read-DeckReviewSource 'd/actor/d_a_knob00.cpp'
$placement = ''
try {
    $placement = Get-DeckFunction (Read-DeckReviewSource 'd/d_door_info.cpp') 'dDoor_info_c::setPosAndAngle'
} catch { Write-Warning 'Deck review could not isolate dDoor_info_c::setPosAndAngle' }
Write-DeckReview 'd_a_obj_pirateship.cpp::pirateshipDoorSetPos' ($ship -match '0252A7E8 void pirateshipDoorSetPos')
Write-DeckReview 'd_door_info.cpp::dDoor_info_c::setPosAndAngle placement-only path' `
    ($placement -and $placement -notmatch 'calcMtx|Move\(')
Write-DeckReview 'd_a_knob00.cpp::daKnob00_c::execute guard, matrix and BG movement' `
    ($door -match '(?s)daKnob00_c::execute\(\).*?t60w::Guard.*?if \(t60g.skip\).*?return TRUE;.*?calcMtx\(\);.*?bg->Move\(\);')
$profiles = [regex]::Match((Read-DeckReviewSource 'include/true60.h'),'(?s)short kT60Converted\[\]\s*=\s*\{(.*?)\};').Groups[1].Value
foreach ($p in '0039','0044') {
    Write-DeckReview "true60.h::kT60Converted profile 0x$p" ($profiles -match "(?m)^\s*0x$p,")
}
$shipHeader = Read-DeckReviewSource 'include/d/actor/d_a_obj_pirateship.h'
Write-DeckReview 'd_a_obj_pirateship.cpp::pirateshipMoveBGCreate call site and d_a_obj_pirateship.h::FN_MOVE_BG_TYPICAL_ROT_Y' `
    ($ship -match 'pirateshipMoveBGCreate\([^;]+FN_MOVE_BG_TYPICAL_ROT_Y' -and $shipHeader -match 'FN_MOVE_BG_TYPICAL_ROT_Y = 0x024EE708')
Write-DeckReview 'd_a_obj_ikada.cpp::daObj_Ikada_c::createInit and ::_execute type-1 callback and BG move' `
    ($raft -match 'mType == 1 \? 0x024EE708 : 0x024EE658' -and $raft -match 'ikadaApi_dBgW_Move\(\(u32\)mpBgW.v\)')
$world = Read-DeckReviewSource 'include/d/d_s_play_t60.h'
Write-DeckReview 'd_s_play_t60.h::kT60WorldConverted BG yaw scheduling' `
    ($world -and $world -notmatch 'kT60WorldConverted = [^;]*kT60W_BgMove')
$riders = [ordered]@{
    d_a_npc_p1 = 'daNpc_P1_c::_execute'
    d_a_npc_sv = 'daNpcSv_c::_execute'
    d_a_item = 'daItem_c::_daItem_execute and movement actions'
}
foreach ($rider in $riders.Keys) {
    $code = Read-DeckReviewSource "d/actor/$rider.cpp"
    Write-DeckReview "$rider.cpp::$($riders[$rider]) guard and CrrPos call site" `
        ($code -match 't60w::(Guard|begin)' -and $code -match '\.CrrPos\(')
}
@(
    foreach ($name in 'GlobalVtx','CopyOldMtx','Move') {
        Get-DeckFunction $mesh "cBgWMesh::$name"
    }
    foreach ($name in 'BgSystemHD::dBgS::Move','dBgS_MoveBGProc_Typical','dBgS_MoveBGProc_RotY','dBgS_MoveBGProc_TypicalRotY') {
        Get-DeckFunction $bg $name
    }
) | Set-Content -LiteralPath "$out/cases.inc" -Encoding utf8
function Export-DeckActor([string]$code, [string[]]$functions) {
    foreach ($fn in $functions) {
        $found = [regex]::Matches($code,"(?ms)^(?:static )?\w+ $fn\([^;\r\n]*\) \{.*?^\}")
        if ($found.Count -ne 1) { throw "Cannot isolate $fn" }
        $found[0].Value
    }
}
Export-DeckActor $ship 'pirateChase','path_move_call_back' | Set-Content "$out/chase.inc"
@(
    Export-DeckActor (Read-DeckSource 'd/d_door_checks.cpp') 'dDoor_info_c::checkArea'
    Export-DeckActor $door 'daKnob00_c::setEventPrm','sampleShipDoor','daKnob00_c::execute'
) | Set-Content "$out/door.inc"
Set-Content "$out/knob.cpp" ($door.Replace('static void* sMessageManager;', 'static gptr<void> sMessageManager;'))
Export-DeckActor $ship 'executeShip','daObjPirateship::Act_c::set_mtx','daObjPirateship::Act_c::setDeckMtx','daObjPirateship::Act_c::_execute' | Set-Content "$out/ship.inc"
Export-DeckActor $raft 'searchPlayerDistance','daObj_Ikada_c::_ride','daObj_Ikada_c::_execute','daObj_Ikada_c::_pathMove','daObj_Ikada_c::pathMove','daObj_Ikada_c::modePathMoveTerryInit','daObj_Ikada_c::modePathMoveTerry','daObj_Ikada_c::modeStopTerry','daObj_Ikada_c::modeStopTerryInit','daObj_Ikada_c::modeStopBombTerry','daObj_Ikada_c::setCollision','daObj_Ikada_c::checkTgHit','daObj_Ikada_c::setMtx','daObj_Ikada_c::setDeckMtx' | Set-Content "$out/raft.inc"
# Syntax check with real actor headers. The offline compiler has no guest
# data image, so declare Ikada's glue-initialized tables without initializers.
$tables = $raft -replace '(?m)^(static \w+ \w+) = \{.*\};','$1;' -replace '(?ms)static ModeFuncs mode_tbl\[\] = \{.*?^    \};','static ModeFuncs mode_tbl[13];'
Set-Content "$out/raft.cpp" $tables
& $Compiler -std=c++20 -ffp-contract=off -DGABI_GAME_BUILD=1 -DGABI_T60=1 -isystem "$src/include" `
    -isystem "$src/../tools/verify/include" -isystem "$src/../../runtime/include" -fsyntax-only `
    "$src/d/actor/d_a_obj_pirateship.cpp" "$out/raft.cpp" "$out/knob.cpp"
if ($LASTEXITCODE) { throw 'Deck actor syntax check failed' }
$exe = "$out/verify.exe"
& $Compiler -std=c++17 -Wall -Wextra -Wno-unused-parameter -static -ffp-contract=off "-I$out" `
    -DGABI_GAME_BUILD=1 -DGABI_T60=1 -isystem "$src/include" -isystem "$src/../tools/verify/include" `
    "$PSScriptRoot/hybrid_decks.cpp" -o $exe
if ($LASTEXITCODE) { throw 'Standalone test compilation failed' }
& $exe
if ($LASTEXITCODE) { throw 'Deck fixture failed' }

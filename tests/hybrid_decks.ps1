# FORK: offline phase 6 deck counterexamples. No game build or game data.
param([string]$Compiler='F:/DevelopmentProjects/wwhd-toolchain/llvm-mingw-20260922-ucrt-x86_64/bin/clang++.exe')
$ErrorActionPreference = 'Stop'
$out = Join-Path $PSScriptRoot '../build/hybrid-decks'
New-Item -ItemType Directory -Force $out | Out-Null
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
$ship = Read-DeckSource 'd/actor/d_a_obj_pirateship.cpp'
$raft = Read-DeckSource 'd/actor/d_a_obj_ikada.cpp'
$door = Read-DeckSource 'd/actor/d_a_knob00.cpp'
$placement = Get-DeckFunction (Read-DeckSource 'd/d_door_info.cpp') 'dDoor_info_c::setPosAndAngle'
if ($ship -notmatch '0252A7E8 void pirateshipDoorSetPos' -or
    $placement -match 'calcMtx|Move\(' -or
    $door -notmatch '(?s)daKnob00_c::execute\(\).*?t60w::Guard.*?if \(t60g.skip\).*?return TRUE;.*?calcMtx\(\);.*?bg->Move\(\);') {
    throw 'Recheck ship door collision timing'
}
$profiles = [regex]::Match((Read-DeckSource 'include/true60.h'),'(?s)short kT60Converted\[\]\s*=\s*\{(.*?)\};').Groups[1].Value
foreach ($p in '0039','0044') {
    if ($profiles -notmatch "(?m)^\s*0x$p,") { throw "Profile $p is not admitted" }
}
if ($ship -notmatch 'pirateshipMoveBGCreate\([^;]+FN_MOVE_BG_TYPICAL_ROT_Y' -or
    (Read-DeckSource 'include/d/actor/d_a_obj_pirateship.h') -notmatch 'FN_MOVE_BG_TYPICAL_ROT_Y = 0x024EE708' -or
    $raft -notmatch 'mType == 1 \? 0x024EE708 : 0x024EE658' -or
    $raft -notmatch 'ikadaApi_dBgW_Move\(\(u32\)mpBgW.v\)' -or
    (Read-DeckSource 'include/d/d_s_play_t60.h') -match 'kT60WorldConverted = [^;]*kT60W_BgMove') {
    throw 'Recheck actor callbacks and world yaw scheduling'
}
foreach ($rider in 'd_a_npc_p1','d_a_npc_sv','d_a_item') {
    $code = Read-DeckSource "d/actor/$rider.cpp"
    if ($code -notmatch 't60w::(Guard|begin)' -or $code -notmatch '\.CrrPos\(') {
        throw "Recheck rider $rider"
    }
}
@(
    foreach ($name in 'GlobalVtx','CopyOldMtx','Move') {
        Get-DeckFunction $mesh "cBgWMesh::$name"
    }
    foreach ($name in 'BgSystemHD::dBgS::Move','dBgS_MoveBGProc_Typical','dBgS_MoveBGProc_RotY','dBgS_MoveBGProc_TypicalRotY') {
        Get-DeckFunction $bg $name
    }
    Get-DeckFunction $raft 'daObj_Ikada_c::_ride'
) | Set-Content -LiteralPath "$out/cases.inc" -Encoding utf8
$exe = "$out/verify.exe"
& $Compiler -std=c++17 -Wall -Wextra -Wno-unused-parameter -static "-I$out" "$PSScriptRoot/hybrid_decks.cpp" -o $exe
if ($LASTEXITCODE) { throw 'Standalone test compilation failed' }
& $exe
if ($LASTEXITCODE) { throw 'Deck assumptions changed' }

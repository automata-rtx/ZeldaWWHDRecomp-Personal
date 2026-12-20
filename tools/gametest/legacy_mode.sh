# Shared guard for legacy parity verdicts.
legacy_mode_args() {
  local arg cap=${WWHD_FORK_HYBRID_FPS:-}
  local switch=${WWHD_TEST_HYBRID_SWITCH+x}
  local positive_cap='^[[:space:]]*[+]?0*[1-9]'
  for arg in "$@"; do
    case $arg in
      WWHD_FORK_HYBRID_FPS=*) cap=${arg#*=} ;;
      WWHD_TEST_HYBRID_SWITCH=*) switch=x ;;
    esac
  done
  # The runtime uses atoi for the cap and tests the switch's presence.
  if [[ -n $switch || $cap =~ $positive_cap ]]; then
    echo 'HYBRID: use tools/fork/hybrid-scenario.ps1 for Hybrid 60 evidence' >&2
    return 5
  fi
}

legacy_mode_log() {
  if grep -Fq '[hybrid] fixed 60,' "$1" 2>/dev/null; then
    echo "HYBRID: $1 records Hybrid 60 activation. Use the experimental Hybrid checks." >&2
    return 5
  fi
}

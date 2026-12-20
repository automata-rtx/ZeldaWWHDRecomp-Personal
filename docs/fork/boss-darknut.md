# Darknut and Mighty Darknut, CE

Follow-up to the Darknut row in boss-mini.md. All variants use
`d_a_tn.cpp::daTn_Execute`. Behavior 13 selects the miniboss. Equipment
4 and 5 create a separate mantle. Neither selects a different body solver.

- `updateDamageAnimation` invokes damage reaction, whose XZ writer already
  consumes `contact::extra` in `c/c_damagereaction.cpp` around 1767.
  `updateCollisionShapes` now gives `tn_midBody` the corrected cylinder.
  Hybrid omits native midpoint Co Set for that cylinder, retains mass Set
  and keeps its enabled bit live through `tn_t60_co_mask`. The shared
  `Darknut` kind handles plants and ranked separation. Native closing
  Set still handles mixed-speed actors. No inferred push or extra callback.
- The server requires two participating writers, valid owners and compatible
  groups. Held actors, impacts, disabled shapes and unknown push debt can
  exclude a midpoint. Scripts, freeze, airborne knockdown and recovery holds
  cannot safely promise the second displacement. Check a wall, moving floor,
  simultaneous blade hit and a slow NPC for lost or repeated separation.
- `prepareDamage` allows a fresh exposed body hit after a guard. A repeated
  guard remains limited to one per interval. `tn_guardSample` keeps the
  native previous-model timing using successive joint samples. Check guard
  entry, cut cancellation and simultaneous head and guard hits.
  `Tn_move` applies stun velocity even during an AI hold and permits
  airborne hit response. The airborne attack uses the shared strike filter.
- AI decisions, armor removal, animation requests and demo sequencing keep
  existing gates. Check shield deflection into stun, helmet cut, mantle
  interference during a rear hit, detach and one reward. The shared
  reaction writer, cape actor, scripts and Link were unchanged here.

Run `tests/hybrid_darknut.ps1` with the pinned compiler. It extracts actor
branches and exercises the production contact server with synthetic guest
layouts, ranks, flags and axis-aligned transforms. The independent eight-unit
overlap gives +1 and −3 per installment. Normalization measured one float
step toward zero, and closing residuals were at most 1.79e−7. Misses and
repeat reads require zero. The fixture substitutes engine services and
calls the two writers' contact interface directly. It cannot establish
live rank data, joint calculation, terrain response or encounter timing.

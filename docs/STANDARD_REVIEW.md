# Standard developer review

Build quality and runtime purpose are independent. For an optimized private
review, use the shared title driver with `--quality optimized --purpose developer`.
`--allow-different-engine` permits the existing developer candidate workflow;
it never changes a title's committed engine pin. Player packaging remains tied
to the committed default-branch source and excludes both review interfaces.
Private packages use `--review`, which selects developer purpose.

Developer desktop builds use `recomp-diagnostics-core::review`. Set
RECOMP_REVIEW_ENDPOINT_FILE and RECOMP_REVIEW_SESSION when launching the normal
launcher; the runtime publishes the standard endpoint after Play. With those
variables absent, ordinary startup does not create a standard endpoint or pause.
The listener, JSON parser and PNG writer are shared component code, not title
code. Player purpose cannot enable the endpoint, regardless of optimization.

Single-console review supports in-process prepare with an optional `state`
path in the case's prepare object, pause/resume, presented PNG capture and quit.
State restoration uses the machine's existing input/build guards. Missing state
is reported as cold_start; failed restore remains paused and reports failed.
Restart relaunches through normal launcher Play, so a case without a checkpoint
actually returns to a cold start rather than merely pausing its current scene.
Resume releases script overrides before live input. Closing the panel does not
close the game. Linked sessions remain manual in protocol v1: no remote pause,
paired-state claim or second peer is inferred from a single endpoint.

Optimized developer review does not enable cost counters unless explicitly
requested. Normal recording and player mod choices retain their existing policy.

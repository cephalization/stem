# PsychoScript (vendored)

The pure-Blood PsychoScript VM: a confined JavaScript-subset runtime with no capabilities
and no FFI. `stem.script` runs scripts with it (`docs/SCRIPT.md`).

- Upstream: https://github.com/anomalyco/psychoscript, directory `blood/psychoscript/`
  (`package.blood` and `src/`). Package `psychoscript`, namespace `ps`.
- Commit: `430022e57b26604c9ea329e3c05abd0f8b3e83ba` (2026-12-22).
- Licence: MIT, copyright 2026 Anomaly. The text is in `LICENSE`, copied from the upstream root.
- Upstream is written for Blood 0.0.19. It typechecks, builds and runs unchanged on 0.0.20.

## Why it is vendored

Blood can take a package from a Git repository
(`Dep { name: "psychoscript", source: .Git { url, rev, path: "blood/psychoscript" } }`), and
that was tried first. `blood pkg lock` refuses it:

    pkg: workspace dependency 'regex' requires workspace.blood at the fetched repository root

Upstream's manifest names `regex` with no source, to be found in its own workspace, and that
workspace is in `blood/`, not at the repository root. A manifest in a fetched package cannot
be overridden from here, so the sources are copied instead.

## Changes from upstream

1. `package.blood`: `Dep { name: "regex", caps: [] }` became
   `Dep { name: "regex", source: .Blood, caps: [] }`, so `regex` is Blood's own package at
   the version of the compiler in `.blood-version` (upstream stages the 0.0.19 one by script).
2. The twelve `src/*_tests.blood` files are left out. They are upstream's tests of the VM
   (5,800 lines) and would run on every `scripts/check`. The 23 small tests written inside
   `strings.blood`, `perf/simd.blood`, `perf/json.blood` and `builtin/string.blood` are
   still there and do run.

Nothing else differs: every other file under `src/` is byte for byte upstream's. Not copied:
`psychoscript/host`, `psychoscript/ffi` and `psychoscript-cli`, which give scripts files,
processes and the network and are not wanted here.

## Updating

Clone upstream at the new commit, replace `src/` with `blood/psychoscript/src/`, delete
`src/*_tests.blood`, reapply change 1 if `package.blood` changed, record the commit above,
run `blood pkg lock` and `scripts/check`. To check nothing else drifted:

    diff -r -x '*_tests.blood' UPSTREAM/blood/psychoscript/src third_party/psychoscript/src

# Modifications

## Unreleased - surface midpoint regression

Run the native CTest case `segment_midpoint` to check a thick-wing
edge in both orientations. It checks zero self-induced velocity,
finite-difference target derivatives and rigid translation. The
production solver and reference data are unchanged.

## Unreleased - experimental yaw benchmarks

[Compare steady yaw with NACA TN 1669 and TN 2483](parity_tests/independent/README.md#naca-curved-flow-comparisons).

## Unreleased - extended rates

[Run combined rate and pitching-airfoil checks](parity_tests/independent/README.md#extended-body-rates).

## Unreleased - supplementary AVL validation

[Compare steady rate derivatives and rectangular-wing loads](parity_tests/independent/README.md)
without changing the solver or official parity gates.

This fork is derived from NASA's OpenVSP project.

## Unreleased - selected fixes through OpenVSP 3.57.1

The fork keeps its 3.52.2 API base and VDS extensions. The
[official reference](reference_builds/README.md) advances to 3.57.1.
[Parity](parity_tests/README.md) reuses verified official results and
always runs the candidate. The obsolete 3.51.2 waiver remains inactive.

- Backport upstream bbaf2095, d21da89e and 145b93cb for additive control
  deflections, adjoint side-force derivatives and leading-edge selection.
  Start new State Sweeps. The physics identifier rejects pre-update resumes.
- Apply dcc6129a0 for the native GUI launch race. Adapt 22c6b54b to filter
  control names and gains by mesh set and symmetry while retaining the
  model's group membership across set changes.
- Apply 273dddf9 and b8ec7e05 for empty slice centers and section thickness.
  Adapt 7777767d and 74d54e11 for wing MAC and area-weighted thickness in
  Parasite Drag. Match surface numbers to the exported component rows.
- Local comparison with 3.57.1 passed all nine geometry analyses, four
  solver cases, optimized modes, selected controls and State Sweep checks.
  The three offset slice tests and a full/half/full control-group test passed.
  These checks do not certify every upstream feature or native GUI timing.

## Earlier changes on the OpenVSP 3.52.2 base

- Split State Sweep circulation/wake warm starts (`-state-warm-start`) and
  tolerance-controlled early wake convergence (`-state-early-convergence`).
  Preserve the combined legacy alias, both-off/combined checkpoint identities,
  ordinary stopping rules and existing steady/stability optimization behavior.
  Profile total wake iterations for every solve; record the independent mode
  in manifests. See [contract and validation](parity_tests/CONTINUATION_VALIDATION.md).

- Own the standalone VSPAERO native validation entry point, its harness tests,
  and the official reference manifest in this repository. VDS retains application
  boundary checks. Reference bytes, numerical comparisons and tolerances are
  unchanged. See [standalone validation](parity_tests/native/README.md).

- Embed the Windows long-path opt-in in MSVC `vspaero` and `vspaero_opt`
  executables, allowing nested worker wake recordings beyond 260 characters
  when Windows long paths are enabled. No solver equations or archive formats
  change. See [requirements and validation](parity_tests/WAKE_ARCHIVE.md).

- Extend optional wake journals to v2 with per-triangle Cp (thick) or ΔCp (thin),
  preserving native pressure signs and independent payload deduplication.
  Recording-enabled checkpoints reject v1 resumes; CSV-only identity is unchanged.
  See [format and validation](parity_tests/WAKE_ARCHIVE.md).

- Add optional `-state-save-wakes` final visualization journals without altering
  the solve. See [format and lifecycle](parity_tests/WAKE_ARCHIVE.md).

- Include both manifest-pinned official Python extensions in Git. The general
  Python-cache ignore pattern had omitted `.pyd` files from fresh checkouts;
  explicit reference-only exceptions preserve all 491 original distribution
  files. These are immutable reference artifacts, not rebuilt runtime binaries;
  the existing official archive and file hashes are unchanged.
- Remove the three added rotational-flow refresh operations with explicit user
  approval; retain upstream refresh behavior and the separate wake-setup fixes.
  Advance the State Sweep physics epoch to reject mixed-physics resumes.
  Record the inconclusive physical benchmark and conditions for a possible
  future feature in [the removal decision](parity_tests/ROTATIONAL_REFRESH_REMOVAL.md).
- Post-removal full build/package and unchanged official geometry/base/stability
  parity pass with zero failures, together with all nine bounded lookup checks.
  Hosted status and integration are recorded in PR #7 and the parent VDS PR #55;
  merging does not install the runtime.
- Integrate upstream geometry, inertia, tessellation and Reynolds fixes while
  retaining custom solver features. Resolve overlapping Reynolds corrections
  with one equivalent formula and unchanged numerical tolerances.
- Migrate active parity to the official 3.52.2 Python 3.13 distribution;
  preserve 3.51.2 as historical evidence and retire its active shell exception.
- Reject silent solver-path fallback during parity. See
  [provenance, conflict review and validation](parity_tests/UPSTREAM_3_52_2.md).

## Unreleased - aerodynamic lookup integrity

- Reject degenerate input cells and nonfinite solutions before successful State
  Sweep checkpoints; preserve control geometry and per-attempt resources on a
  failed continuation retry. No convergence threshold or negative-drag clipping
  is introduced.
- Correct wake-owned metadata grid references, dimensional empirical Reynolds
  scaling and its affected derivatives. The additional rotational wake refresh
  was subsequently removed as documented above.
  Rebuild wake-dependent setup in fast-order mode; preserve traversal and
  continuation features and the existing force/moment convention.
- Reject ambiguous physical/aggregate wing names, keep internal `_copy_` labels,
  and avoid partial rows when optional load validation fails. A new physics hash
  prevents resuming checkpoints produced before these corrections.
- Hosted Windows/Linux solver builds and bounded native regressions pass.
  Full OpenVSP/optimizer/reference gates and installation remain pending.
  See [scope and validation](parity_tests/LOOKUP_INTEGRITY.md).

## Unreleased - polar lift sign

- Align profile CD(CL) queries with ordered wake-strip circulation, matching
  mapped polars and stall limits. Correct the query shown in clipping diagnostics.
- Native unit tests and default/asymmetric force checks pass. The isolated MSVC
  solver executes successfully on Windows. Not installed; see
  [evidence and limitations](parity_tests/POLAR_LIFT_SIGN.md).

## Unreleased - Windows checkpoint replacement

- Use ReplaceFile for existing State Sweep checkpoints and a non-overwriting
  MoveFileEx for initial publication. Compatible readers must share deletion.
  Retain the bounded retry policy and report the actual saved Windows error.
- Aerodynamic equations and checkpoint format/hash remain unchanged. See
  [paired deployment and validation](parity_tests/CHECKPOINT_SHARING.md).

## Unreleased - polar lookup overhead

- Reuse the same stall-limit result within residual/derivative expressions.
- Report the first profile-drag clipping occurrence per process and suppress
  repeats. Clipping and all aerodynamic equations remain unchanged.
- See [performance validation](parity_tests/POLAR_PERFORMANCE.md).

## Unreleased - XFOIL stall polar workflow

- Add approved section/Reynolds/flap stall tables, signed interpolation,
  Reynolds-dependent circulation solves and checkpoint provenance.
- Preserve scalar/fixed strip behavior when the new option is absent.
- See [workflow and validation](parity_tests/STALL_POLARS.md).

## Unreleased — recorded 2026-09-11

- Added optional XFOIL section profile drag with signed-CL/Reynolds/control
  interpolation and endpoint clipping. It replaces wing empirical viscous drag
  while preserving the original default and induced/body contributions.
- Added native interpolation and force-integration regressions, missing-polar
  checks, and table-aware State Sweep checkpoint hashes. See
  [profile drag](parity_tests/PROFILE_DRAG.md) for scope and validation.

## 2026-08-30 - XFOIL-derived strip stall limits

- Added `-stall-strip-template <csv>` to expose the vortex-sheet/strip mapping,
  local chord, span station, and trailing-edge position without running a solve.
- Added `-stall-strip-table <csv>` to load approved positive and negative 2-D
  lift limits for every physical strip.
- The original scalar `CLMax2D` path is retained whenever no table is supplied.
  A uniform symmetric table can therefore be checked against the original model.
- This optional extension does not model cavitation, ventilation, or free-surface
  effects.

## 2026-08-30 - Clemens Schmid

Historical rationale below is superseded for wake node/edge ownership by the
Unreleased lookup-integrity correction. The separate finest-grid centroid policy
is retained; see [current behavior](parity_tests/LOOKUP_INTEGRITY.md).

- Corrected State Sweep physical-wing planform geometry to dereference
  vortex-trail leading/trailing-edge indices on finest grid level 0, where
  those indices are defined. Reading the same numeric indices from level 1
  selected unrelated edges, merging symmetry sides and shifting later wing
  centres/frames. Planform centres are now accumulated from finest-grid panels
  by physical `SurfaceID`, so geometries without usable wake strips (such as a
  vertical mast) still receive valid centres and areas; wake strips are used
  only to determine chord/span orientation. Physical geometry metadata now
  retains distinct `ypos`/`yneg` (or equivalent) instances.

## 2026-08-29 - Clemens Schmid

- Fixed physical-side wing geometry, viscous-load, and stall-load partitioning
  for symmetric wings. `VortexSheet::WingSurface()` identifies a continuous
  wake sheet and can span both mirrored physical surfaces; State Sweep now
  assigns every strip by its trailing-edge `SurfaceID`. This prevents one side
  from receiving the complete wing area/load while the other reports zero,
  without changing whole-vehicle force or moment accumulation.
- Hardened the mandatory official-reference parity gate. It now parses the
  explicit `.stab` Forward/Backward/Central tables directly, rejects all
  non-finite operands, requires the central identity, cross-checks positive and
  negative P/Q/R/control raw Stability Map cases against State Sweep, and
  validates finite physical-wing geometry/load/center-translation and mirrored
  pressure-hinge identities. Added focused solver-independent harness tests for
  missing negative cases and NaN/Inf rejection.
- Fixed physical `-stab-step-p/q/r` raw Stability Map metadata. Physical mode
  is represented internally by `-1`; CSV output now tests explicitly for the
  reduced-mode value `1` instead of treating both nonzero modes as reduced.
  Physical perturbations are therefore labelled `*_rad_per_tunit` and record
  their actual nonzero signed coordinates. Aerodynamic solves and legacy
  `.stab` calculations are unchanged.
- Added optional `-stab-map-csv` raw perturbation output. It records the same
  whole-vehicle, physical-wing, wing-center, symmetry-side, and pressure-hinge
  columns as State Sweep after each already-required base/positive/negative
  stability solve. This is an output extension; it does not alter the solved
  aerodynamic state or the established `.stab` derivative calculations.
- Added selectable Reynolds sensitivity to `-stab-select` and
  `-stab-step-reynolds <fraction>`. Reynolds samples use `Re*(1+epsilon)` and
  `Re*(1-epsilon)` and call the existing force recalculation on the solved
  circulation field; they do not launch additional aerodynamic solves.
- Extended custom State Sweep component metadata with area-weighted physical
  wing chord/span/normal frames and physical hinge ownership, origins, and
  axes. Aerodynamic solutions and standard VSPAERO output are unchanged.
- Added `CM_x_center_<wing>`, `CM_y_center_<wing>`, and
  `CM_z_center_<wing>` State Sweep columns. Each physical symmetry side uses
  its own geometric planform-area centroid; combined parents use the
  area-weighted centroid of all physical sides. The translation uses the
  near-field total force `CFo+CFi`, consistent with `CM=CMo+CMi`.
- Added physical-wing `planform_area` and `planform_center` metadata to the
  State Sweep manifest, bumped the optional wing-load checkpoint schema, and
  extended official-reference parity tests with center-translation identities.

## 2026-08-28 - Clemens Schmid

- Updated State Sweep output columns to use real control-group names plus
  `_deg`; externally supplied design names are used directly so automation
  aliases and unit suffixes survive.
  Optional hinge columns use physical control-surface names, the `Cm_hinge`
  quantity, and compact symmetry-side suffixes such as `ypos/yneg`.
  Whole-vehicle coefficients retain standard unprefixed VSPAERO names.
  Per-wing `CFxyz/CMxyz` integration remains
  about the caller-supplied physical rotation center. This development-stage
  format intentionally has no schema-version compatibility layer.
  Updated official-reference State Sweep parity checks to discover the control
  column through the manifest instead of assuming the retired numbered name.

- Added `-stab-control-select <csv>` for selecting one-based VSPAERO control
  groups during `-stab`. Only selected groups receive positive and negative
  perturbation solves and appear as control columns in the explicit Forward,
  Backward, and Central derivative tables. Per-group metadata records
  `selected=yes/no`; omitting the option retains the official all-groups
  behavior.
- Added official-reference-anchored parity coverage for the selective-control
  path. The selected group's three derivative tables must match the all-control
  baseline that has already passed the packaged official build, and a
  one-operating-point/one-group run must execute exactly base, positive, and
  negative solver cases.

## 2026-08-27 - Clemens Schmid

- Added opt-in `-steady-optimize` and `-stab-optimize` modes using the validated
  State Sweep early-convergence criteria. Regular sweep cases and stability
  perturbations remain entirely independent because tested cross-case and cross-perturbation
  interaction-list/preconditioner reuse amplified small coefficient changes in
  the finite-difference derivatives. An experimental regular-sweep wake warm
  start was likewise rejected after showing incidence-traversal dependence at
  low wake-iteration counts. Strict optimized-mode tests against baselines
  already passing the packaged official build enforce this decision.
- Added `-solver-opt-profile` timing output for optimized regular and stability
  runs. Default steady and `-stab` execution remains unchanged.
- Added optimized-mode parity checks to the mandatory official-reference suite.
  Thin/thick steady and stability reruns pass exactly when early termination
  does not trigger. A thin 12-iteration smoke case stopped after 7 iterations
  with the documented default tolerances and reduced reported solve time from
  0.334 s to 0.239 s on the test machine; this early-exit result is intentionally
  tolerance-controlled rather than strict full-iteration parity.
- Added opt-in `-state-fast-order` execution for native State Sweep. It makes
  P/Q/R the innermost axes and keeps Mach/control combinations contiguous, then
  reuses the initial surface interaction list and matrix preconditioner while
  those invariant inputs are unchanged. Alpha, beta, and rates remain fully
  solved states; wake initialization, wake relaxation, and force integration
  still run independently for every case.
- Retained the fixed-surface interaction list through steady wake-relaxation
  iterations in fast-order State Sweep. The list is a function of surface
  geometry, Mach, and `FarAway`; wake-node locations are not inputs to its
  construction. Wake geometry, induced velocities, circulation, and loads are
  still updated and solved on every iteration.
- Added regression coverage comparing fast-order results by physical state
  against canonical traversal, in addition to official-reference parity and
  the existing batching/range invariance checks. Numerical parity is defined
  exclusively against the packaged official OpenVSP 3.51.2 reference build;
  frozen custom binaries are retained only for optional historical regression.
- Added a pre-implementation continuation validation harness and acceptance
  specification covering traversal dependence, repetition, process boundaries,
  forced interruption/resume, difficult states, incompatible-state fallback,
  optional physical-side loads, and profiling/iteration accounting.
- Added opt-in State Sweep continuation: compatible adjacent cases warm-start
  both circulation and relaxed wake geometry, while refreshing the free stream
  for each alpha/beta/rate state. Added a three-part early wake-convergence gate
  with configurable minimum iterations and circulation, wake-residual, and
  integrated-load tolerances, plus non-finite warm-state cold fallback and
  profiling counters. A validated 10-degree alpha/beta proximity guard starts
  large flow-direction transitions cold to avoid wake path dependence within a
  finite iteration cap.
- Defined compatibility conservatively: Mach and every control-state index must
  match, alpha and beta may each move by at most 10 degrees, and P/Q/R may vary
  because physical local velocities are refreshed. Every process/range/resume
  boundary starts cold because continuation cache state is intentionally not
  serialized.
- Added configurable continuation defaults of four minimum wake iterations,
  `0.005` relative circulation change, `0.2` maximum wake residual, and
  `0.0005` maximum absolute integrated CF/CM change. `WakeIters` remains the
  maximum, and final velocities/forces are recalculated before an early exit.
- Added continuation settings to the State Sweep configuration hash and
  manifest, plus profile counters for attempts, accepted warm starts, cold
  starts, fallbacks, and total wake iterations.
- Validated continuation with forward/reverse traversal, repeated execution,
  process batching/resume, ranged workers, forced interruption, difficult
  thin/thick states, incompatible-state handling, and optional wing/hinge load
  columns. The 16-state acceptance case reduced wake iterations from 192 to 70
  and ran about 2.4x faster on the test machine.

## 2026-08-26 — Clemens Schmid

- Added opt-in `-state-profile` aggregated native phase timing for State Sweep.
  The JSON report separates solver setup, wake iterations, force work, and
  streamed-output costs without changing case execution or numerical results.
- Corrected State Sweep total body-axis `CFy` and `CFz` output to use the
  wake-induced force components (`CFiwy`, `CFiwz`), matching the official
  normal sweep. The previous implementation used surface-inviscid components
  and produced a visible `CFz` discrepancy for thick/panel geometry.
- Expanded official-build parity to cover State Sweep in thin and thick modes
  and added mass-property parity. Separately added an optional historical
  stable-main State Sweep regression for operating axes, physical/reduced
  rates, controls, batching/resume, and ranged execution.

## 2026-08-25 — Clemens Schmid

- Added isolated `-state-range <start> <count>` execution for parallel State
  Sweep workers. Ranged workers retain global case IDs, use independent output
  directories/checkpoints, and record both their range hash and the compatible
  unranged configuration hash. Existing sequential sweeps and checkpoints are
  unchanged.

## 2026-08-24 — Clemens Schmid

- Added an isolated native VSPAERO `-state-sweep` mode in
  `src/vsp_aero/Solver/vspaero.C`. It lazily evaluates the Cartesian product of
  the existing Mach/Reynolds/alpha/beta axes with physical or reduced P/Q/R
  axes and control-group deflections. Integrated results stream to bounded CSV
  chunks with a manifest and resumable 64-bit checkpoint; the mode does not
  retain the expanded grid in memory or emit per-case ADB solution records.
  Existing steady and `-stab` paths are unchanged. See `STATE_SWEEP.md`.
- Added repeatable `-state-design <name> <value>` metadata to State Sweep. The
  values are included in its configuration hash, manifest, and CSV rows so
  externally regenerated OpenVSP design states remain self-describing.
- Added `-state-process-cases <count>` to stop a State Sweep cleanly after a
  bounded number of aerodynamic solves. The checkpoint remains resumable and
  the execution-only batch size does not alter the aerodynamic configuration
  hash, allowing automation to relaunch VSPAERO periodically and release all
  process-owned solver memory.
- Made Windows checkpoint publication use an atomic replace with retries, so a
  transient indexer or antivirus file lock does not terminate a long sweep.
- Added optional per-physical-wing pressure/viscous `CFxyz` and `CMxyz` output
  about caller-supplied OpenVSP rotation centers, plus pressure hinge-moment
  coefficients for every physical control surface. Symmetry copies use their
  own surface loops and hinge definitions and are never inferred by mirroring
  another copy's loads.
- Extended the black-box parity suite with cross-mode State Sweep checks:
  zero-rate output is compared with the official steady sweep, and positive
  P/Q/R and control states with official `-stab` perturbation cases.
- Changed native `vspaero -stab` output generation in
  `src/vsp_aero/Solver/vspaero.C`, inside `CalculateStabilityDerivatives()`.
  Replaced the legacy forward-only derivative matrix and vertical explicit
  derivative list with three aligned, complete matrices for forward, backward,
  and central finite differences. Each matrix repeats the unperturbed total
  coefficient so it can be read independently.

## 2026-08-23 — Clemens Schmid

- Made the bundled CMinpack configuration work with multi-configuration CMake
  generators by defaulting its otherwise-empty `CMAKE_BUILD_TYPE` to `Release`.
- Replaced Code-Eli's locale-sensitive Windows date parsing during its dependency
  patch step with CMake's portable timestamp function.
- Escaped libxml's native Windows configuration path in its generated CMake
  script, preserving the backslashes required by its legacy batch installer.
- Pointed OpenABF at Eigen's installed CMake package directory.
- Generated OpenVSP's build date with CMake instead of parsing localized shell
  output, preventing malformed version headers on non-English Windows systems.
- Propagated the active configuration to the superproject's install and package
  steps so Visual Studio Release builds do not fall back to Debug.
- Forwarded an explicitly selected SWIG executable from the superproject to the
  OpenVSP build so API wrappers are not silently skipped.
- Ignored the local `build-msvc` and `build-msvc-full` output directories.
- Added the unmodified official OpenVSP 3.51.2 Windows/Python 3.13 distribution
  under `reference_builds` as a behavioral parity baseline.
- Added `build_openvsp.py` and its batch launcher for a reproducible full
  Visual Studio 2022 x64 build, including the GUI, VSPAERO, tools, docs, and
  Python API wrapper. Limited the default parallel build to four jobs to reduce
  peak RAM use; `--jobs` remains available for explicit tuning.
- Added black-box parity tests comparing official and local VSPAERO thin/thick
  base and stability results with configurable floating-point tolerances.
- Extended `vspaero -stab` with symmetric positive/negative perturbations and
  forward, backward, and central derivative output. Added `-stab-select` for
  choosing any combination of alpha, beta, Mach, P, Q, R, and all control
  groups, with symmetric nonnegative Mach-step handling. Reynolds derivatives
  remain intentionally unsupported. Added configurable alpha, beta, Mach,
  control, physical-rate, and reduced-rate perturbation steps. The `.stab`
  output records the resolved operating point, references, and physical and
  reduced rate steps. See `STABILITY_DERIVATIVES.md`.
# 2026-08-29: Decomposed physical and symmetric-parent wing loads

- Expanded optional State Sweep wing output into separate empirical viscous,
  surface-integrated inviscid, total, and diagnostic Trefftz/wake force
  components.
- Referenced every wing moment to the common vehicle aerodynamic reference
  point supplied by the automation.
- Added parent-wing columns that exactly sum physical symmetry instances while
  retaining independent `ypos`/`yneg` (and other symmetry-axis) columns.
- Matched VSPAERO's native vehicle convention: total wing forces use empirical
  viscous plus Trefftz/wake inviscid force, while total wing moments use
  empirical viscous plus near-field inviscid moment.
- Integrated near-field and Trefftz forces on the solver's active multigrid
  level so physical-wing sums reconcile with the native vehicle totals.
- Standardized optional output on quantity-first column names:
  `CFo_x_<wing>`, `CFi_x_<wing>`, `CFiw_x_<wing>`, `CF_x_<wing>`, equivalent
  moment forms, and `Cm_hinge_<control>`.

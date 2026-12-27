# OpenVSP/VSPAERO validation

See [independent AVL checks](independent/README.md) for body rates and spanwise lift.

For bounded, isolated-point regressions covering geometry validity, dimensional
Reynolds scaling, metadata and State Sweep lookup integrity, see
[lookup integrity](LOOKUP_INTEGRITY.md). These additional checks do not replace
the official-reference gates below.

## Official-reference parity policy

Every test described as **parity** compares the custom build with the official
OpenVSP 3.57.1 distribution under
`reference_builds/OpenVSP-3.57.1-win64`. A binary copied from `main`, another
branch, or a previous custom build is never a parity reference. The parity
runner intentionally provides no command-line option for replacing the
official reference path.

Normal parity runs calculate only the candidate. The pinned
[results](official-3.57.1.json) contain nine geometry cases, four solver
cases and the generated thin and thick inputs for the split-control checks.
The report records the results SHA-256. The runner verifies the Git inventory,
the official file hashes, the results checksum and the worker fingerprints.
A failed check stops the run. No local candidate can populate the reference.
The separate lookup regression still uses the official API to prepare its
geometry with solver execution disabled.

For a reviewed reference or fixture change, use Windows x64 and CPython 3.13
from this directory. Run `python official_results.py <new-output.json>` in an
environment with NumPy, Matplotlib and six. This creates a separate file and
refuses to overwrite existing data. Verify the archive and manifest, review
the numerical changes, update the versioned JSON and EXPECTED_SHA256 in
[official_results.py](official_results.py) together, then rerun the full gate.
Raw output can contain timing fields and generated geometry IDs. Compare the
numerical fields with the existing tolerances. Never edit expected values to
match a candidate. The archive identity and backports are in the
[reference notes](../reference_builds/README.md).

This suite creates a deterministic NACA 0012-style wing and compares the
official OpenVSP 3.57.1 distribution with the local full build. It runs thin
and thick geometry modes, each with a base alpha sweep and a default stability
analysis. Each generated model also runs `MassProp` with 81 slices and compares
mass, center of gravity, and inertia results. VSPAERO is restricted to one
OpenMP thread for repeatability.
Runtime fields such as `Analysis_Duration_Sec` are excluded from numerical
comparison.

The main runner also includes `run_geometry_parity.py`: dedicated solid/shell
and selected-set mass properties, CompGeom, PlanarSlice, Projection, DegenGeom,
and ParasiteDrag. Numerical vectors and matrices are included. A separate
tetrahedral-shell analytical check verifies the custom shell-inertia correction.
The 3.57.1 baseline retains upstream shell and solid inertia fixes. Strict
parity is required; the historical 3.51.2 shell exception is no longer applied.
The independent analytical shell check remains mandatory.

Run only these analyses with
`python run_geometry_parity.py --output <new-work-directory>`.
The main runner accepts `--work-dir <new-directory>` and `--report <file>`;
its default work directory is unique per invocation.

After every thin/thick official-reference steady and stability comparison,
the suite reruns the identical generated case with `-steady-optimize` or
`-stab-optimize`. Numeric `.polar`/`.stab` values are compared with the custom
baseline that just passed the official check. Optimization parity is therefore
anchored transitively to the packaged official build while also exercising the
new command-line path.

Each thin/thick stability case also reruns only control group 1 through
`-stab-control-select 1`. Its Forward, Backward, and Central control derivative
columns must match the all-control baseline already validated against the
packaged official build, and the log must contain exactly three aerodynamic
solves: base, positive control, and negative control.

The explicit Forward, Backward, and Central tables in every custom `.stab`
file are mandatory test inputs. Every table entry must be finite, and every
Central entry must equal `(Forward + Backward) / 2` within the printed-output
tolerance. This check reads the solver file directly; OpenVSP 3.57.1 result
objects expose only the legacy forward fields and cannot prove that the new
tables exist.

Run from a Python 3.13 environment compatible with the packaged OpenVSP API:

```bat
run_parity_tests.bat
```

The default comparison accepts a value when:

```text
abs(custom - official) <= 1e-8 + 1e-6 * abs(official)
```

Use `--rtol` and `--atol` to change the tolerances. The detailed result is
written to `parity_report.json`. Pass `--keep-work` to retain solver inputs,
outputs, and logs under `_work` for diagnosis.
Use `--custom-vspaero <path-to-vspaero.exe>` to test an incrementally built
solver without replacing a currently running or locked installed executable;
the custom distribution still supplies the matching OpenVSP Python package.

The report, `_work` directory, and generated parity-wing solver files are
ignored by Git. They are reproducible test artifacts and must not be committed.
Cp slicing is explicitly disabled because it is unrelated to coefficient
parity and would otherwise launch the separate `vsploads` postprocessor.

These are build-parity tests, not validation against experimental or
analytical aerodynamic data.

The suite also runs the custom `-state-sweep` mode in both thin and thick modes
and performs cross-mode checks against official-build results. Zero-rate states
are compared with the official normal sweep, while positive P/Q/R and control
states are compared with the corresponding official `-stab` perturbation cases.
The custom solver is also rerun with `-stab-map-csv`: its base and both positive
and negative P/Q/R/control raw solutions must match State Sweep across every
shared vehicle, physical-wing, wing-center, and pressure-hinge output column.
This makes missing or stale negative perturbations a mandatory failure while
retaining the packaged official build as the authority for the established
positive solutions.

State Sweep output contracts additionally require finite values, positive and
mirror-consistent physical-side geometry, orthonormal wing frames, exact
viscous/inviscid/total and side-to-parent identities, correct moment translation
to each planform center, parent-to-vehicle totals, and one finite mirrored hinge
coefficient per physical control surface. The symmetric zero-rate/control row
must obey the expected polar-vector force and axial-vector moment reflection
relations. These checks use
`--state-atol` (default `5e-4`) and `--state-rtol` (default `1e-4`) because a
different case order can produce small wake-convergence differences even when
the solver implementation is equivalent.

The small, solver-independent harness checks can be run with:

```bat
python -m unittest discover -s parity_tests -p "test_*harness.py" -v
```

## Optional historical State Sweep regression

The official executable predates the custom `-state-sweep` CLI. Consequently,
the separate State Sweep regression can optionally compare custom-only CSV
behavior with a frozen, previously tested executable. This is a historical
regression—not parity, not an authoritative numerical reference, and not a
mandatory acceptance gate.

To use it, snapshot the chosen historical executable. The snapshot and its
SHA-256 metadata are local ignored artifacts:

```bat
python snapshot_stable_vspaero.py
```

Run this additional diagnostic when a comparison with historical custom
behavior is useful:

```bat
run_state_sweep_regression.bat
```

The regression generates deterministic thin and thick wing inputs and compares
every CSV value from the candidate solver with stable main. Separate scenarios
cover Alpha/Beta/Mach/Reynolds, negative/zero/positive physical P/Q/R, reduced
P/Q/R, negative/zero/positive control deflection, and a coupled rate/control
grid. Candidate-only checks verify that bounded process batches plus resume and
two disjoint global case ranges reproduce the canonical single-process output.
Stable-versus-candidate defaults are `atol=1e-8` and `rtol=1e-6`. Process and
range invariance use `atol=5e-4` and `rtol=1e-4`, matching the existing measured
wake-convergence sensitivity when a case begins in a fresh solver process.
Override them explicitly only when a documented numerical change requires it.
`--smoke` runs a smaller thin-wing
subset, and `--keep-work` retains all inputs, CSV files, checkpoints, and logs.
The detailed result is written to `state_sweep_regression_report.json`.

The historical snapshot can reveal accidental changes in custom-only output,
but it never replaces or qualifies official-reference parity.

Stable main's State Sweep used surface-inviscid rather than wake-induced
components for total `CFy/CFz`. Those two columns are therefore excluded only
from stable-snapshot comparison and are instead checked against the official
normal sweep and `-stab` results in both thin and thick modes. Candidate-only
batch/resume/range invariance continues to compare `CFy/CFz` normally.

`run_native_regression.bat` is the mandatory combined gate. It runs official
3.57.1 parity first and continuation correctness second; it does not invoke the
historical stable-main regression. With no argument it uses the installed custom
distribution. To validate an incremental executable without installing it,
pass its path as the sole argument:

```bat
run_native_regression.bat C:\path\to\vspaero.exe
```

The batch launchers prefer the active Conda environment's Python executable
when available.

## Experimental continuation regression

The geometry suite applies the explicitly approved 30-field shell-inertia
exception described in [SHELL_INERTIA_POLICY.md](SHELL_INERTIA_POLICY.md).
Strict differences remain reported. Both builds must reproduce the reviewed
baseline, and the custom analytical shell check must pass. All other differences
remain failures. The policy document tracks the TODO to retire the exception.

`run_state_continuation_regression.py` is the dedicated acceptance harness for
circulation warm starts, wake warm starts, and convergence-based early wake
termination. Its test rationale, proposed CLI contract, tolerances, profiling
requirements, and merge gates are defined in
[`CONTINUATION_VALIDATION.md`](CONTINUATION_VALIDATION.md).

Before the native feature is implemented, run `--plan-only` to emit and inspect
the test matrix. Once implementation begins, `--require-feature` makes missing
CLI support or profiling fields a test failure. This suite compares the
candidate's continuation results with cold results from the same candidate, so
it is a correctness test rather than parity. It supplements—but never
replaces—the official-reference parity suite.

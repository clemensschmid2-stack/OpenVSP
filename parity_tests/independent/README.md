# Independent aerodynamic checks

Run from the OpenVSP repository with the matching candidate Python package active.
Supply a complete solver installation and a new output directory. The geometry
worker runs two steady sweeps and the driver runs three concurrent two-thread
State Sweep processes. No reference executable is required.

~~~powershell
python parity_tests/independent/test_rates.py
python parity_tests/independent/run.py C:/path/to/vspaero.exe C:/scratch/rate-test
~~~

Keep report.json and the solver hashes with the revision tested. Inspect the
case folders for raw loads and logs. A missing or malformed result, nonzero
process exit or screening failure fails the command. These are supplementary
cross-model screens. They never update or relax official parity baselines.

## Steady body rates

The untwisted rectangular wing has span 10 and chord 1. Its horizontal tail
and vertical fin provide pitch and yaw response. See rates.avl for the geometry.
The two solvers use different meshes. At Mach 0.1 and zero incidence and
sideslip, AVL stability axes coincide with the flight body axes. The rotation
origin is (0.25, 0, 0). Compare AVL CL, CY, Cl, Cm, Cn against VSPAERO CL,
CFy, CMl, CMm, CMn. The latter three are flight-axis moments.

For each of p, q and r use minus, zero and plus 0.005 reduced rate and all
27 combinations. Repeat at half step and with physical rates from
2 V times reduced rate divided by span (p,r) or chord (q). At V=34 these
physical magnitudes are 0.034, 0.34 and 0.034 rad per time unit. Check each
row's units and state identity. Differentiate the isolated positive and negative
states at both steps. Mirror p and r together at fixed q. Mixed-load departures
from linear superposition are reported as diagnostics because coupling is physical.

Reference generation used [MIT AVL 3.52](https://web.mit.edu/drela/Public/web/avl/)
Windows executable SHA-256
443520d255408491222a8df9060bd000f78da95a68845a2f6efdbc67e203f07a.
Load rates.avl, enter OPER, execute X at the default zero state, then ST and
save the derivative table. The three reference vectors in run.py are the
printed reduced-rate columns. No candidate output is used to set those values.

## Hershey wing

Use the repository's examples/airfoil/Hershey_AR10.avl and its stored AVL
strip output for the rectangular wing alone at one degree and Mach 0.1.
The archived surface forces use full reference area on a half wing. Double
them for the full-wing comparison. Mirror the 20 stored strip centers and
compare all 40 inviscid sectional lift values. Do not mix in profile drag.
The archive rounds surface coefficients to five decimal places.

## Interpretation

These initial diagnostic thresholds screen for gross differences, not physical
accuracy. The two meshes and wake models differ. Use 10% relative for integrated
wing coefficients and nonzero rate slopes, 0.01 absolute for sectional lift,
and 1% step sensitivity. The absolute slope floor of 0.0001 avoids dividing
by symmetry zeros. Physical equivalence uses 1e-10 absolute and reflection
uses 1e-5 to allow iterative asymmetry. These are provisional engineering
screens chosen after initial characterization. No unsteady damping, frequency
response, stall or flight-test validation is implied.

## Extended body rates

Run with the same environment and a fresh output directory.

~~~powershell
python parity_tests/independent/test_extended.py
python parity_tests/independent/extended.py C:/path/to/vspaero.exe C:/scratch/extended
~~~

At Mach 0.1, test all 27 combinations of zero and both signs of
pb/(2V) = 0.03, qc/(2V) = 0.01 and rb/(2V) = 0.03.
CASES in extended.py specifies nine configurations. Start at zero angles,
add 5 degrees incidence, then sideslip of either sign (3 degrees).
At positive sideslip also test an aft rotation and moment origin (x/c = 0.60),
a 20 degree swept wing with root/tip chords 1.4/0.6, and a full-span
25% chord elevator at -5, 0 and +5 degrees. Opposite hinge gains give
symmetric elevator motion in the generated VSPAERO input. All cases retain
the original reference area, span and chord.

The cached AVL 3.52 FT rows follow POINTS order (r varies fastest) and
FIELDS order. Only maintainers regenerating the reference need to run
`python parity_tests/independent/generate_avl.py avl352.exe new.json`.
This utility switches AVL rates to body axes and verifies the reported
conditions. Review any geometry, grid, file and checksum changes together.

In report.json each case records static bias and the largest discrepancy
in increments from its own zero-rate state. Divide by the largest absolute
AVL increment for that coefficient across the case. The provisional screens
flag fractions above 30%, relative errors above 25% in centered principal
damping slopes, and above 30% in static pitching moment changes for CG and
elevator. Reflect sideslip, roll and yaw rates together and reverse lateral
load signs. Maximum absolute reflection residual must be at most 0.001.
These broad limits detect gross discrepancies across different meshes and
models. They do not define accuracy requirements for aircraft design.

### Experimental pitch diagnostic

Compare with [NASA CFL3D Case 3](https://nasa.github.io/CFL3D/Cfl3dv6/cfl3dv6_testcases.html#pitch)
using the archived [eight measured points](https://nasa.github.io/CFL3D/Cfl3dv6/2DTestcases/Pitch/alphaclcm_exp.dat).
For Mach 0.6 and Reynolds number 4.8 million, assume sinusoidal quarter-chord
pitch about 4.86 degrees with amplitude 2.44 degrees and reduced frequency
0.081. The rate magnitude is 0.081 times the square root of amplitude squared
minus angular excursion squared, using radians. Infer increasing incidence
for rows 1, 2, 7 and 8 from cycle order. Run both signs and zero at each
angle. loads.json stores negative, zero and positive rates in that order.
Compare the selected branch and zero-rate predictions with the measurements
using RMS errors for lift and pitching moment.

This diagnostic uses integrated steady thin-wing loads at aspect ratio 40
as a proxy for a two-dimensional oscillating NACA 0012. Finite span and
missing flow history limit agreement. Experimental errors are reported
without pass criteria. Roll and yaw have numerical comparisons only.

## NACA curved-flow comparisons

Run from the OpenVSP repository using the same Python environment as above.
Use a new directory. No network connection or AVL installation is needed.

~~~powershell
python parity_tests/independent/test_naca.py
python parity_tests/independent/naca.py C:/path/to/vspaero.exe C:/scratch/naca-yaw
~~~

Each mesh has 156 independently started states. The output contains model
definitions, raw solver files, base and fine loads.json and a report.json.
Each report row gives the experimental estimate, both predictions at both
resolutions, signed fine minus experiment and fine minus base differences.
Summary values are means of absolute differences within each metric.
A successful command confirms data processing, not physical agreement.

### Experimental inputs

- [TN 1669](https://ntrs.nasa.gov/api/citations/19930082295/downloads/19930082295.pdf)
  uses the nine untapered wings in Figure 2 and the four curvatures and
  conventional Reynolds numbers per wing in Table I. MEASURED in naca.py
  records the first experimental marker in each panel of Figure 11 and
  the low-lift slope in Figure 13. Match the first marker by interpolating
  yaw damping against zero-rate lift. Estimate the rolling derivative
  slope against lift by a straight-line fit using 0, 2 and 4 degrees.
  The original low-lift fit interval is not reproduced exactly.
- [TN 2483](https://ntrs.nasa.gov/api/citations/19930083055/downloads/19930083055.pdf)
  uses Figure 5 and the curved-flow series in Figure 8. TAIL records
  wing yaw and roll derivatives and the three body-inclusive yaw series
  at 0, 2, 4 and 8 degrees. Read the curves at nominal angles. The four
  reduced yaw rates are 0, -0.032, -0.067 and -0.088. Only the wing
  comparison is direct. For the fin, subtract wing plus body from wing
  plus body plus fin. For the horizontal tail, subtract that last
  configuration from the complete aircraft. Both numerical differences
  omit the fuselage. Body interference and exposed span therefore differ.
  The 21-inch tail arm is interpreted as the distance to the horizontal
  tail mean quarter chord. The fin shares its root station. The wing
  reference station uses TN 1669 wing 5 as an approximation.

The original plots were read manually. Allow roughly 0.005 to 0.01 in
moment derivatives and 0.02 in the Figure 13 slope for graph reading,
and up to twice the single-reading allowance for differences. These are
engineering estimates of reading resolution, not statistical confidence
bounds or tunnel uncertainty. The results are diagnostics without pass
limits. Preserve original scans as external sources and review any
transcription changes against the plotted markers.

### Numerical method

Use Mach 0.13, zero sideslip, symmetric thin lifting surfaces and straight
tips of constant chord S/b. This approximates the rounded tips and normal
NACA 0012 sections. The two solvers use the same nominal geometry. State
Sweep uses the specified Mach and Reynolds inputs independently of its
reference speed of 34. AVL has no profile drag input here.

For stability yaw k = rb/(2V), command body reduced rates
(-k sin alpha, 0, k cos alpha). Rotate body roll and yaw moments back
to stability axes. The AVL generator verifies body rates and transformed
moments against the solver's printed stability axes. Fit each derivative
with a free intercept over all four curvatures. Both models approximate
tunnel curvature by steady rotation. These comparisons do not validate
simultaneous roll, pitch and yaw or time-dependent motion.

VSPAERO uses six wake iterations and 16 nodes. Base and fine settings
are Tess_W 17 and 25, SectTess_U 21 and 31 for wings, 13 and 19 for tails.
AVL uses 12 by 24 and 16 by 36 panels per half surface. Two resolutions
show sensitivity only. They do not establish numerical convergence.

Maintainers can regenerate naca_avl.json outside the repository with
`python parity_tests/independent/naca.py avl352.exe C:/scratch/new-avl --generate-avl`.
Review the model inputs, reference changes and checksum together. The
routine command checks the stored model definitions and SHA-256 digest.

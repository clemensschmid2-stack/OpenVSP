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

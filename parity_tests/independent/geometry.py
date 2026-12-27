import os
import sys
from pathlib import Path

solver = Path(sys.argv[1]).resolve()
os.add_dll_directory(str(solver.parent))
import openvsp as v

hershey = sys.argv[2] == "wing"
v.VSPRenew()
v.SetVSPAEROPath(str(solver.parent))
if Path(v.GetVSPAEROPath()).resolve() != solver.parent:
    raise RuntimeError("Unexpected VSPAERO path")
for name, x, z, span, c, vert in [
    ("Wing", 0, 0, 5, 1, 0),
    ("Tail", 4, 0.4, 2, 0.8, 0),
    ("Fin", 4, 0.6, 2, 1, 1),
]:
    if hershey and name != "Wing":
        continue
    w = v.AddGeom("WING", "")
    v.SetGeomName(w, name)
    v.SetDriverGroup(
        w, 1, v.SPAN_WSECT_DRIVER, v.ROOTC_WSECT_DRIVER, v.TIPC_WSECT_DRIVER
    )
    for k, val in [
        ("Span", span),
        ("Root_Chord", c),
        ("Tip_Chord", c),
        ("Sweep", 0),
        ("Twist", 0),
        ("Dihedral", 0),
    ]:
        v.SetParmVal(w, k, "XSec_1", val)
    for k, val in [
        ("X_Rel_Location", x),
        ("Z_Rel_Location", z),
        ("X_Rel_Rotation", 90 * vert),
    ]:
        v.SetParmVal(w, k, "XForm", val)
    if vert:
        v.SetParmVal(w, "Sym_Planar_Flag", "Sym", 0)
    v.SetParmVal(w, "Tess_W", "Shape", 17)
    v.SetParmVal(w, "SectTess_U", "XSec_1", 21 if name == "Wing" else 13)
    v.Update()
    if (
        abs(v.GetParmVal(w, "TotalArea", "WingGeom") - span * c * (1 if vert else 2))
        > 1e-6
    ):
        raise ValueError(f"Incorrect planform for {name}")
v.SetParmVal(
    v.FindParm(v.FindContainer("VSPAEROSettings", 0), "CpSliceFlag", "VSPAERO"), 0
)
v.Update()
v.WriteVSPFile("rates.vsp3", v.SET_ALL)
for a in ["VSPAEROComputeGeometry", "VSPAEROSweep"]:
    v.SetAnalysisInputDefaults(a)
    for k, val in {"GeomSet": v.SET_NONE, "ThinGeomSet": v.SET_ALL}.items():
        v.SetIntAnalysisInput(a, k, [val], 0)
    if a == "VSPAEROSweep":
        for k, val in {
            "RefFlag": 0,
            "MachNpts": 1,
            "AlphaNpts": 1,
            "BetaNpts": 1,
            "WakeNumIter": 4,
            "NCPU": 2,
        }.items():
            v.SetIntAnalysisInput(a, k, [val], 0)
        for k, val in {
            "Sref": 10,
            "bref": 10,
            "cref": 1,
            "Xcg": 0 if hershey else 0.25,
            "MachStart": 0.1,
            "MachEnd": 0.1,
            "AlphaStart": int(hershey),
            "AlphaEnd": int(hershey),
            "BetaStart": 0,
            "BetaEnd": 0,
            "Vinf": 34,
        }.items():
            v.SetDoubleAnalysisInput(a, k, [float(val)], 0)
    if not v.ExecAnalysis(a):
        raise RuntimeError(a)

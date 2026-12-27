import json
import os
import sys
from pathlib import Path

solver = Path(sys.argv[1]).resolve()
os.add_dll_directory(str(solver.parent))
import openvsp as v

mode = sys.argv[2]
hershey = mode == "wing"
pitching = mode == "pitching"
v.VSPRenew()
v.SetVSPAEROPath(str(solver.parent))
if Path(v.GetVSPAEROPath()).resolve() != solver.parent:
    raise RuntimeError("Unexpected VSPAERO path")
surfaces = [
    ("Wing", 0, 0, 5, 1, 0),
    ("Tail", 4, 0.4, 2, 0.8, 0),
    ("Fin", 4, 0.6, 2, 1, 1),
]
model = json.loads(Path("model.json").read_text()) if mode == "naca" else None
if model:
    surfaces = [(n, x, 0, b, c, vrt) for n, x, b, c, sw, vrt in model["surfaces"]]
for index, (name, x, z, span, c, vert) in enumerate(surfaces):
    if (hershey or pitching) and name != "Wing":
        continue
    if pitching:
        span = 20
    tapered = name == "Wing" and mode == "swept"
    w = v.AddGeom("WING", "")
    v.SetGeomName(w, name)
    if pitching or model:
        surf = v.GetXSecSurf(w, 0)
        for i in range(v.GetNumXSec(surf)):
            param = v.GetXSecParm(v.GetXSec(surf, i), "ThickChord")
            if not param or abs(v.SetParmVal(param, 0.12) - 0.12) > 1e-8:
                raise ValueError("Airfoil thickness")
    v.SetDriverGroup(
        w, 1, v.SPAN_WSECT_DRIVER, v.ROOTC_WSECT_DRIVER, v.TIPC_WSECT_DRIVER
    )
    for k, val in [
        ("Span", span),
        ("Root_Chord", 1.4 if tapered else c),
        ("Tip_Chord", 0.6 if tapered else c),
        ("Sweep", model["surfaces"][index][4] if model else (20 if tapered else 0)),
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
    v.SetParmVal(
        w, "SectTess_U", "XSec_1", 41 if pitching else (21 if name == "Wing" else 13)
    )
    if model and model["fine"]:
        v.SetParmVal(w, "Tess_W", "Shape", 25)
        v.SetParmVal(w, "SectTess_U", "XSec_1", 31 if name == "Wing" else 19)
    if mode == "control" and name == "Tail":
        sub = v.AddSubSurf(w, v.SS_CONTROL, 0)
        for key, value in (
            ("UStart", 0),
            ("UEnd", 1),
            ("Length_C_Start", 0.25),
            ("Length_C_End", 0.25),
        ):
            v.SetParmVal(sub, key, "SS_Control", value)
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
if mode == "control":
    settings = v.FindContainer("VSPAEROSettings", 0)
    for key, value in (("GeomSet", v.SET_NONE), ("ThinGeomSet", v.SET_ALL)):
        v.SetParmVal(v.FindParm(settings, key, "VSPAERO"), value)
    v.Update()
    v.AutoGroupVSPAEROControlSurfaces()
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
            "Sref": 40 if pitching else 10,
            "bref": 40 if pitching else 10,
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

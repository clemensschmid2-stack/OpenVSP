# VSPAERO stops with "Could not find control surface" when the case file names a control
# surface that is not in the mesh.  A control surface group can hold surfaces that a run does
# not mesh: the reflected copy when X-Z Symmetry meshes half the model, or any surface of a Geom
# outside the run's sets.  The run should still solve.

import os


import openvsp as vsp


def setup( out, second_wing ):
    vsp.VSPRenew()
    w = vsp.AddGeom( "WING" )
    vsp.AddSubSurf( w, vsp.SS_CONTROL, 0 )
    other = ""
    if second_wing:
        other = vsp.AddGeom( "WING" )
        vsp.SetGeomName( other, "Tail" )
        vsp.SetParmVal( other, "X_Rel_Location", "XForm", 10.0 )
        vsp.AddSubSurf( other, vsp.SS_CONTROL, 0 )
    vsp.Update()

    # One group holding both sides of every control surface.
    k = vsp.CreateVSPAEROControlSurfaceGroup()
    n = len( vsp.GetAvailableCSNameVec( k ) )
    vsp.AddSelectedToCSGroup( list( range( 1, n + 1 ) ), k )
    vsp.Update()

    path = os.path.join( out, "wings.vsp3" )
    vsp.WriteVSPFile( path )
    vsp.SetVSP3FileName( path )
    return w, other


def run( out, thin_set, symmetry ):
    # Control surfaces work with a specific Set, chosen in VSPAERO's own settings as well as for
    # the run.
    settings = vsp.FindContainer( "VSPAEROSettings", 0 )
    vsp.SetParmVal( vsp.FindParm( settings, "GeomSet", "VSPAERO" ), vsp.SET_NONE )
    vsp.SetParmVal( vsp.FindParm( settings, "ThinGeomSet", "VSPAERO" ), thin_set )
    vsp.SetParmVal( vsp.FindParm( settings, "Symmetry", "VSPAERO" ), symmetry )
    vsp.Update()

    for a in ( "VSPAEROComputeGeometry", "VSPAEROSweep" ):
        vsp.SetAnalysisInputDefaults( a )
        vsp.SetIntAnalysisInput( a, "GeomSet", [ vsp.SET_NONE ] )
        vsp.SetIntAnalysisInput( a, "ThinGeomSet", [ thin_set ] )
        vsp.SetIntAnalysisInput( a, "Symmetry", [ symmetry ] )
    vsp.ExecAnalysis( "VSPAEROComputeGeometry" )

    a = "VSPAEROSweep"
    vsp.SetIntAnalysisInput( a, "AlphaNpts", [ 1 ] )
    vsp.SetIntAnalysisInput( a, "WakeNumIter", [ 1 ] )
    vsp.SetIntAnalysisInput( a, "NCPU", [ 2 ] )
    vsp.SetStringAnalysisInput( a, "RedirectFile", [ os.path.join( out, "vspaero.log" ) ] )
    vsp.DeleteAllResults()
    vsp.ExecAnalysis( a )
    return vsp.GetNumResults( "VSPAERO_History" )


def case_file_surfaces( out ):
    # The surface names of the control groups the last run wrote to its case file.
    lines = open( os.path.join( out, "wings.vspaero" ) ).read().splitlines()
    names = []
    for i, line in enumerate( lines ):
        if line.startswith( "NumberOfControlGroups" ):
            for g in range( int( line.split( "=" )[1] ) ):
                names += lines[ i + 2 + 4 * g ].split( "," )
    return names


def test_mesh_filters_without_losing_saved_group_members(tmp_path, monkeypatch):
    monkeypatch.chdir(tmp_path)
    out = str(tmp_path)
    wing, _ = setup(out, True)
    vsp.SetSetFlag(wing, vsp.SET_FIRST_USER, True)
    assert len(vsp.GetActiveCSNameVec(0)) == 4
    for symmetry, count in ((0, 2), (1, 1), (0, 2)):
        assert run(out, vsp.SET_FIRST_USER, symmetry) == 1
        names = case_file_surfaces(out)
        assert len(names) == count
        assert all(name.startswith("WingGeom_") for name in names)
        if symmetry:
            assert "_Surf0_" in names[0]
        assert len(vsp.GetActiveCSNameVec(0)) == 4

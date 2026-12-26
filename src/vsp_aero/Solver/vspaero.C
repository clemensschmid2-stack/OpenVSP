//
// This file is released under the terms of the NASA Open Source Agreement (NOSA)
// version 1.3 as detailed in the LICENSE file which accompanies this software.
//
//////////////////////////////////////////////////////////////////////

#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <iostream>
#include <vector>
#include <string>
#include <stdint.h>
#include <limits.h>
#include <errno.h>
#include <chrono>
#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>

#ifdef WIN32
#include <direct.h>
#include <windows.h>
#else
#include <sys/stat.h>
#endif

#ifndef WIN32
#include <sys/wait.h>
#include <unistd.h>
#endif

#include "VSP_Solver.H"
#include "StateSweepCheckpoint.H"
#include "WakeArchive.H"
#include "CaseValidity.H"
#include "ControlSurfaceGroup.H"
#include "OptimizationParameterData.H"
#include "OptimizationGradientData.H"

#define INTEGER_VALUE 0
#define double_VALUE  1

using namespace VSPAERO_SOLVER;

#define VER_MAJOR 7
#define VER_MINOR 2
#define VER_PATCH 2

#define OPT_CGS   1
#define OPT_BFGS  2

// OpenVSP headers

#ifdef VSPAERO_OPT
#include "APIDefines.h"
#include "APIErrorMgr.h"
#include "APIUpdateCountMgr.h"
#include "GuiInterface.h"
#include "Matrix4d.h"
#include "MessageMgr.h"
#include "Vec2d.h"
#include "Vec3d.h"
#include "VSP_Geom_API.h"
#endif

char *FileName;

double Sref_;
double Cref_;
double Bref_;
double Xcg_;
double Ycg_;
double Zcg_;
double Cl_;
double Cd_;
double Cm_;
double Mach_;
double AoA_;
double Beta_;
double Rho_;
double Vinf_;
double Vref_;
double Machref_;
double ReCref_;
double Clo2D_;
double CLMax2D_;
double FarDist_;
double TimeStep_;
double ReducedFrequency_;
double UnsteadyAngleMax_;
double UnsteadyHMax_;     
double HeightAboveGround_;
double BladeRPM_;
double WakeRelax_;
double FarAway_;
double ForwardGMRESConvergenceFactor_;
double AdjointGMRESConvergenceFactor_;
double NonLinearConvergenceFactor_;
double CoreSizeFactor_;
double UserSpecifiedCutOffFactor_;

int AdjointSolutionForceType_ = ADJOINT_WAKE_AND_VISCOUS_FORCES;

int NumberOfAdjointForceAndMomentCases_;
int AdjointSolveForThisForceMomentCase_[7];
int NumberOfAdjointComponentListSettings_;
int UserAdjointComponentList_[10000];

#define MAXRUNCASES 100000

// Number of Machs, AoAs, and Betas

int NumberOfMachs_;
int NumberOfAoAs_;
int NumberOfBetas_;
int NumberOfReCrefs_;

// Mach, AoA, and Beta Lists

double   MachList_[MAXRUNCASES];
double    AoAList_[MAXRUNCASES];
double   BetaList_[MAXRUNCASES];
double ReCrefList_[MAXRUNCASES];

// Control surfaces

int NumberOfControlGroups_;
CONTROL_SURFACE_GROUP *ControlSurfaceGroup_;

// Stability and control Mach, AoA, and Beta Lists

double Stab_MachList_[MAXRUNCASES];
double  Stab_AoAList_[MAXRUNCASES];
double Stab_BetaList_[MAXRUNCASES];

// Stability Rotational rates list

double RotationalRate_pList_[MAXRUNCASES];
double RotationalRate_qList_[MAXRUNCASES];
double RotationalRate_rList_[MAXRUNCASES];

// Deltas for calculating derivaties

double Delta_AoA_;
double Delta_Beta_;
double Delta_Mach_;
double Delta_P_;
double Delta_Q_;
double Delta_R_;
double Delta_Control_;

// KJ forces and moments

double CFixForCase[MAXRUNCASES];
double CFiyForCase[MAXRUNCASES];
double CFizForCase[MAXRUNCASES];
       
double CMixForCase[MAXRUNCASES];
double CMiyForCase[MAXRUNCASES];
double CMizForCase[MAXRUNCASES];
        
double CLiForCase[MAXRUNCASES];
double CDiForCase[MAXRUNCASES];
double CSiForCase[MAXRUNCASES];
        
double CMilForCase[MAXRUNCASES];
double CMimForCase[MAXRUNCASES];
double CMinForCase[MAXRUNCASES];

// Wake forces

double CFwxForCase[MAXRUNCASES];
double CFwyForCase[MAXRUNCASES];
double CFwzForCase[MAXRUNCASES];

double CLwForCase[MAXRUNCASES];
double CDwForCase[MAXRUNCASES];
double CSwForCase[MAXRUNCASES];

// Viscous forces and moments

double CFoxForCase[MAXRUNCASES];
double CFoyForCase[MAXRUNCASES];
double CFozForCase[MAXRUNCASES];
       
double CMoxForCase[MAXRUNCASES];
double CMoyForCase[MAXRUNCASES];
double CMozForCase[MAXRUNCASES];
        
double CLoForCase[MAXRUNCASES];
double CDoForCase[MAXRUNCASES];
double CSoForCase[MAXRUNCASES];
         
double CMolForCase[MAXRUNCASES];
double CMomForCase[MAXRUNCASES];
double CMonForCase[MAXRUNCASES];

// Total forces and moments

double CFtxForCase[MAXRUNCASES];
double CFtyForCase[MAXRUNCASES];
double CFtzForCase[MAXRUNCASES];
        
double CMtxForCase[MAXRUNCASES];
double CMtyForCase[MAXRUNCASES];
double CMtzForCase[MAXRUNCASES];
        
double CLtForCase[MAXRUNCASES];
double CDtForCase[MAXRUNCASES];
double CStForCase[MAXRUNCASES];
        
double CMtlForCase[MAXRUNCASES];
double CMtmForCase[MAXRUNCASES];
double CMtnForCase[MAXRUNCASES];

// Stall factor

double MinStallFactor[MAXRUNCASES];

// Optimization function for case

double OptimizationFunctionForCase[MAXRUNCASES];

// Stability derivatives

double dCFx_wrt[MAXRUNCASES];
double dCFy_wrt[MAXRUNCASES];
double dCFz_wrt[MAXRUNCASES];

double dCMx_wrt[MAXRUNCASES];
double dCMy_wrt[MAXRUNCASES];
double dCMz_wrt[MAXRUNCASES];

double dCL_wrt[MAXRUNCASES];
double dCD_wrt[MAXRUNCASES];
double dCS_wrt[MAXRUNCASES];

double dCMl_wrt[MAXRUNCASES];
double dCMm_wrt[MAXRUNCASES];
double dCMn_wrt[MAXRUNCASES];

double dCFx_wrt_Backward[MAXRUNCASES], dCFx_wrt_Central[MAXRUNCASES];
double dCFy_wrt_Backward[MAXRUNCASES], dCFy_wrt_Central[MAXRUNCASES];
double dCFz_wrt_Backward[MAXRUNCASES], dCFz_wrt_Central[MAXRUNCASES];
double dCMx_wrt_Backward[MAXRUNCASES], dCMx_wrt_Central[MAXRUNCASES];
double dCMy_wrt_Backward[MAXRUNCASES], dCMy_wrt_Central[MAXRUNCASES];
double dCMz_wrt_Backward[MAXRUNCASES], dCMz_wrt_Central[MAXRUNCASES];
double dCL_wrt_Backward[MAXRUNCASES],  dCL_wrt_Central[MAXRUNCASES];
double dCD_wrt_Backward[MAXRUNCASES],  dCD_wrt_Central[MAXRUNCASES];
double dCS_wrt_Backward[MAXRUNCASES],  dCS_wrt_Central[MAXRUNCASES];
double dCMl_wrt_Backward[MAXRUNCASES], dCMl_wrt_Central[MAXRUNCASES];
double dCMm_wrt_Backward[MAXRUNCASES], dCMm_wrt_Central[MAXRUNCASES];
double dCMn_wrt_Backward[MAXRUNCASES], dCMn_wrt_Central[MAXRUNCASES];

FILE *StabFile;
FILE *VorviewFlt;

int WakeIterations_                  = 0;
int NumberOfRotors_                  = 0;
int NumStabCases_                    = 7;
int NumberOfThreads_                 = 1;
int StabControlRun_                  = 0;
enum STAB_DERIVATIVE_FLAG {
    STAB_DERIV_ALPHA    = 1 << 0,
    STAB_DERIV_BETA     = 1 << 1,
    STAB_DERIV_MACH     = 1 << 2,
    STAB_DERIV_P        = 1 << 3,
    STAB_DERIV_Q        = 1 << 4,
    STAB_DERIV_R        = 1 << 5,
    STAB_DERIV_CONTROLS = 1 << 6,
    STAB_DERIV_REYNOLDS = 1 << 7,
    STAB_DERIV_ALL      = (1 << 8) - 1
};
int StabDerivativeFlags_             = STAB_DERIV_ALL;
double StabStepAlpha_                = 0.01;
double StabStepBeta_                 = 0.01;
double StabStepMach_                 = 0.1;
double StabStepControl_              = 0.10;
double StabStepP_                    = 0.01;
double StabStepQ_                    = 0.01;
double StabStepR_                    = 0.01;
double StabStepPHat_                 = 0.;
double StabStepQHat_                 = 0.;
double StabStepRHat_                 = 0.;
double StabStepReynoldsFraction_     = 0.05;
int StabStepPIsReduced_              = 0;
int StabStepQIsReduced_              = 0;
int StabStepRIsReduced_              = 0;
int SetFreeStream_                   = 0;
int SaveRestartFile_                 = 0;
int DoRestartRun_                    = 0;
int SetFarDist_                      = 0;
int Symmetry_                        = 0;
int NumberOfWakeNodes_               = 0;
int DumpGeom_                        = 0;
int ImplicitWake_                    = 0;
int ImplicitWakeStartIteration_      = 0;
int NumberofSurveyPoints_            = 0;
int NumberOfSurveyTimeSteps_         = 0;
int LoadFEMDeformation_              = 0;
int DoGroundEffectsAnalysis_         = 0;
int Write2DFEMFile_                  = 0;
int WriteTecplotFile_                = 0;
int DoUnsteadyAnalysis_              = 0;
int StartFromSteadyState_            = 0;
int UnsteadyAnalysisType_            = 0;
int NumberOfTimeSteps_               = 0;
int StartAveragingTimeStep_          = 1;
int CreateNoiseFiles_                = 0;
int NoPanelSpanWiseLoading_          = 0;
int DoAdjointSolve_                  = 0;
int OptimizationSolve_               = 0;
int OptimizationFunction_            = 0;
int SetupHighLiftFile_               = 0;
int RestartAndInterrogateSolution_   = 0;
int NumberOfQuadTrees_               = 0;
int NumberOfInlets_                  = 0;
int NumberOfNozzles_                 = 0;
int DoFiniteDiffTest_                = 0;
int FiniteDiffTestStartNode_         = 1;
int FiniteDiffTestStepSize_          = 1;
int FiniteDiffTestLoadGroup_         = 0;
int StallModelIsOn_                  = 0;
int SolveOnMGLevel_                  = 0;
int UpdateMatrixPreconditioner_      = 0;
int UseWakeNodeMatrixPreconditioner_ = 0;
int FreezeMultiPoleAtIteration_      = 100000;
int FreezeWakeAtIteration_           = 100000;
int FreezeWakeRootVortices_          = 0;
int QuadTreeBufferLevels_            = 0;
int VSPAERO_InputFileFormatOutput_   = 0;
int RestartFromPreviousSolve_        = 0;
int TrimVehicle_                     = 0;
int TrimNumberOfIterations_          = 10;

// Native finite-state sweep. These axes are decoded lazily; their Cartesian
// product is never materialized in memory.
int StateSweep_                      = 0;
int StateSweepResume_                = 0;
int StateSweepProfile_               = 0;
int StateSweepSaveWakes_             = 0;
int StateSweepFastOrder_             = 0;
int StateSweepContinuation_          = 0;
int StateSweepEarlyConvergence_      = 0;
int SteadyOptimization_              = 0;
int StabilityOptimization_           = 0;
int StabilityMapCsv_                 = 0;
int SolverOptimizationProfile_       = 0;
std::vector<int> StabSelectedControlGroups_;
int StateSweepContinuationMinWakeIterations_ = 4;
double StateSweepContinuationCirculationTolerance_ = 5.e-3;
double StateSweepContinuationWakeTolerance_ = 2.e-1;
double StateSweepContinuationLoadTolerance_ = 5.e-4;
uint64_t StateSweepChunkSize_        = 25000;
uint64_t StateSweepProcessCases_     = 0;
uint64_t StateSweepRangeStart_       = 0;
uint64_t StateSweepRangeCount_       = 0;
std::string StateSweepOutputDirectory_;
std::vector<double> StateSweepP_(1,0.);
std::vector<double> StateSweepQ_(1,0.);
std::vector<double> StateSweepR_(1,0.);
int StateSweepPIsReduced_            = -1;
int StateSweepQIsReduced_            = -1;
int StateSweepRIsReduced_            = -1;
std::vector< std::vector<double> > StateSweepControls_;
std::vector<std::string> StateSweepDesignNames_;
std::vector<double> StateSweepDesignValues_;
int StateSweepHingeLoads_              = 0;
struct STATE_SWEEP_WING_LOAD {
    int Surface;
    std::string Name;
    double Center[3];
};
std::vector<STATE_SWEEP_WING_LOAD> StateSweepWingLoads_;
std::string StallStripTemplatePath_;
std::string StallStripTablePath_;
std::string ProfileDragTablePath_;
std::string StallPolarTablePath_;

double TrimTolerance_                = 0.01;
double TrimCLRequired_               = 0.0;

// Optimization variables

int OptimizationNumberOfIterations_      = 10;
int OptimizationNumber1DSearchSteps_     = 10;
int OptimizationUsingWakeForces_         =  0;
int OptimizationUpdateGeometryGradients_ =  0;
int OptimizationMethod_                  = OPT_BFGS;

double Optimization_CL_Weight_       = 0.;
double Optimization_CD_Weight_       = 0.;
double Optimization_CS_Weight_       = 0.;

double Optimization_CML_Weight_      = 0.;
double Optimization_CMM_Weight_      = 0.;
double Optimization_CMN_Weight_      = 0.;

double Optimization_CL_Required_     = 0.;
double Optimization_CD_Required_     = 0.;
double Optimization_CS_Required_     = 0.;

double Optimization_CML_Required_    = 0.;
double Optimization_CMM_Required_    = 0.;
double Optimization_CMN_Required_    = 0.;

double Optimization_Lambda_1_        = 1.;
double Optimization_Lambda_2_        = 1.;
double Optimization_Lambda_3_        = 1.;
double Optimization_Lambda_4_        = 1.;
double Optimization_Lambda_5_        = 1.;
double Optimization_Lambda_6_        = 1.;
                      
double OptimizationGradientReduction_ = 0.001;
double OptimizationFunctionReduction_ = 0.01;

// Prototypes

int main(int argc, char **argv);
void PrintUsageHelp();
void ParseInput(int argc, char *argv[]);
void LoadCaseFile(int ReadFlag);
void ApplyControlDeflections(void);
void Solve(void);
void StateSweepSolve(void);
void FiniteDifference_StabilityAndControlSolve(void);
void CalculateStabilityDerivatives(void);
void WriteOutVorviewFLTFile(void);
void UnsteadyStabilityAndControlSolve(void);
void Noise(void);
void CalculateAerodynamicCenter(void);
void TrimVehicle(void);
void FiniteDiffTestSolve(void);
void PRINT_STAB_LINE(double F1,
                     double F2,
                     double F3,
                     double F4,
                     double F5,
                     double F6,
                     double F7,
                     double F8);
void CalculateAdjointControlDerivatives(void);                     
void WriteOutAdjointStabilityDerivatives(void);
void WriteStallStripTemplate(const std::string &Path);
void LoadStallStripTable(const std::string &Path);
                     
int SearchForIntegerVariable(FILE *File, const char *VariableName, int &Value);
int SearchForCharacterVariable(FILE *File, const char *VariableName, char *Variable);
int SearchForFloatVariable(FILE *File, const char *VariableName, double &Value);
int SearchForFloatVariableList(FILE *File, const char *VariableName, double *Value, int &NumberOfEntries);
int SearchForIntVariableList(FILE *File, const char *VariableName, int *Value, int &NumberOfEntries);
std::vector<double> ParseStateSweepList(const char *Text, const char *Option);

static int StabControlGroupSelected(int Group)
{
    if ( StabSelectedControlGroups_.empty() ) return 1;
    return std::find(StabSelectedControlGroups_.begin(),StabSelectedControlGroups_.end(),Group)
           != StabSelectedControlGroups_.end();
}

VSP_SOLVER VSPAERO_;
VSP_SOLVER &VSPAERO(void) { return VSPAERO_; };

// Optimization code

#ifdef VSPAERO_OPT

//class PARAMETER_DATA {
//   
//public:
//   
//   // OpenVSP parameters
//   
//   int NumberOfOpenVSP_Parameters;
//   
//   char **OpenVSP_ParameterNames;
//
//   char **OpenVSP_ParameterFullNamePath;
// 
//   // VSPAERO parameters
//   
//   int NumberOfVSPAERO_Parameters;
//   
//   char **VSPAERO_ParameterNames;   
//
//   // Parameter values for both OpenVSP and VSPAERO design variables
//   
//   int NumberOfParameters;
//   
//   double *ParameterValues;   
//
//};

// OpenVSP/VSPAERO parameter data
      
OPTIMIZATION_PARAMETERS ParameterData_;

// Partial of mesh wrt OpenVSP parameters

double **dMesh_dOpenVSP_Parameter_;

// Optimization solver
  
void VSPAERO_Optimize(void);

OPTIMIZATION_PARAMETERS *VSPAERO_Optimize_Setup(void);

GRADIENT_DATA *VSPAERO_Optimize_Gradients(OPTIMIZATION_PARAMETERS *ParameterData, int Iter, bool CalculateGradients);

void SetParameterValue(OPTIMIZATION_PARAMETERS *ParameterData, int index, double value);

double *CreateVSPGeometry(char *FileName, OPTIMIZATION_PARAMETERS &ParameterData_, double *ParameterValues);

void SaveVSPGeomFile(char *FileName, OPTIMIZATION_PARAMETERS &ParameterData_);

//void WriteVSPDesFile(char *FileName, int Iter, int NumberOfDesignVariables, char **OpenVSP_ParameterNames, double *ParameterValues);

double **CalculateOpenVSPGeometryGradients(char *FileName, OPTIMIZATION_PARAMETERS &ParameterData_);

void DeleteMeshGradients(void);

double Normalize(double *Vector, int Length);

void CGState(int Iter, int NumberOfParameters, double *GradientOld, double *GradientNew, double *SearchDirectionNew);

void BFGSState(int Iter, 
               int NumberOfParameters,
               double *GradientOld,
               double *GradientNew,
               double *ParameterOld,
               double *ParameterNew,
               double *SearchDirectionOld,
               double *SearchDirectionNew,
               MATRIX &Hessian);
               
int Do1DFunctionMinimization(int NumberOfParameterValues, 
                             OPTIMIZATION_PARAMETERS &ParameterData_,
                             double *ParameterValues,
                             double *SearchDirection,                            
                             double &StepSize,
                             double &F,
                             double &CL,
                             double &CD,
                             double &CS,
                             double &CML,
                             double &CMM,
                             double &CMN,
                             double &GeometryUpdateTime,
                             double &ForwardSolveTime,
                             double &AdjointSolveTime,                            
                             int &NumberOfGeometryUpdates,
                             int &NumberOfForwardSolves,
                             int &NumberOfAdjointSolves);
                            
                            
double DoForwardSolve(int NumberOfParameterValues, 
                      OPTIMIZATION_PARAMETERS &ParameterData_,
                      double *ParameterValues,
                      double &CL,
                      double &CD,
                      double &CS,
                      double &CML,
                      double &CMM,
                      double &CMN,
                      double &GeometryUpdateTime,
                      double &ForwardSolveTime,
                      double &AdjointSolveTime,
                      int &NumberOfGeometryUpdates,
                      int &NumberOfForwardSolves,
                      int &NumberOfAdjointSolves,                     
                      int DoAdjointSolve);
                      
#endif

// The code...

/*##############################################################################
#                                                                              #
#                                 main                                         #
#                                                                              #
##############################################################################*/

int main(int argc, char **argv)
{

    int i;
    double TotalTime;
    
    TotalTime = myclock();
    
    // Check for help case

    if ( argc < 2 ) {

       PrintUsageHelp();
 
       exit(1);

    }
    
    else if ( strcmp(argv[1],"-v") == 0 || strcmp(argv[1],"-version") == 0 ) {
    
       printf( "VSPAERO %d.%d.%d\n", VER_MAJOR, VER_MINOR, VER_PATCH );
    
       exit(1);
    
    }
    
    // Grab the file name
    
    FileName = argv[argc-1];         
             
    // Load in the case file
    
    LoadCaseFile(1);
        
    // Parse the input

    ParseInput(argc,argv);

    // Loop over input file reads and echo to user what we look for...

    if ( VSPAERO_InputFileFormatOutput_ ) { LoadCaseFile(0); fflush(NULL) ; exit(1) ; };

    // Output a header

#ifndef VSPAERO_OPT

    printf("VSPAERO v.%d.%d.%d --- Compiled on: %s at %s PST \n", VER_MAJOR, VER_MINOR, VER_PATCH, __DATE__, __TIME__);
    printf("\n\n\n\n");

#endif

#ifdef VSPAERO_OPT

    printf("VSPAERO_OPT v.%d.%d.%d --- Compiled on: %s at %s PST \n", VER_MAJOR, VER_MINOR, VER_PATCH, __DATE__, __TIME__);
    printf("\n\n\n\n");

#endif

    // Jump into optimization routines
    
#ifdef VSPAERO_OPT

    VSPAERO_Optimize();
    
#endif
    
    // Normal forward/adjoint solver
    
#ifdef VSPAERO_OPENMP
    printf("Initializing OPENMP for %d threads \n",NumberOfThreads_);
   
    omp_set_num_threads(NumberOfThreads_);
    
    NumberOfThreads_ = omp_get_max_threads();

    printf("NumberOfThreads_: %d \n",NumberOfThreads_);

#ifdef _OPENMP
    printf("_OPENMP Version string: %d\n", _OPENMP);
#endif

#else
    NumberOfThreads_ = 1;
    printf("Single threaded build.\n");
#endif

    // Read in FEM deformation file
    
//broken    if ( LoadFEMDeformation_ ) VSPAERO().LoadFEMDeformation() = 1;
    
    // Do ground effects analysis
    
    if ( DoGroundEffectsAnalysis_ ) {
       
       VSPAERO().DoGroundEffectsAnalysis() = 1;
       
       VSPAERO().VehicleRotationAngleVector(0) = 0.;
       VSPAERO().VehicleRotationAngleVector(1) = -AoAList_[1];
       VSPAERO().VehicleRotationAngleVector(2) = 0.;
       
       VSPAERO().VehicleRotationAxisLocation(0) = Xcg_;
       VSPAERO().VehicleRotationAxisLocation(1) = Ycg_;
       VSPAERO().VehicleRotationAxisLocation(2) = Zcg_;  
       
       VSPAERO().HeightAboveGround() = HeightAboveGround_;
       
       NumberOfAoAs_ = 1;
       
       AoAList_[1] = 0.;
       
       Zcg_ += HeightAboveGround_ - Zcg_;
          
       VSPAERO().Xcg() = Xcg_;
       VSPAERO().Ycg() = Ycg_;
       VSPAERO().Zcg() = Zcg_;       

    }
    
    // Write out 2D FEM file
    
    if ( Write2DFEMFile_ ) VSPAERO().Write2DFEMFile() = 1;
    
    // Write out Tecplot file
    
    if ( WriteTecplotFile_ ) VSPAERO().WriteTecplotFile() = 1;
        
    // Save optimization data
    
    if ( OptimizationSolve_ ) VSPAERO().OptimizationSolve() = 1;
            
    // Solve the adjoint problem
    
    if ( DoAdjointSolve_ ) VSPAERO().DoAdjointSolve() = 1;
      
    // User choosing specific grid level to set as finest level
    
    if ( SolveOnMGLevel_ > 0 ) VSPAERO().SolveOnMGLevel(SolveOnMGLevel_);
           
    // Set number of farfield wake nodes

    if ( NumberOfWakeNodes_ > 0 ) VSPAERO().SetNumberOfWakeTrailingNodes(NumberOfWakeNodes_);       
               
    // Force farfield distance for wake adaption
    
    if ( SetFarDist_ ) VSPAERO().SetFarFieldDist(FarDist_);
                    
    // Load in the VSPgeom geometry file
 
    VSPAERO().ReadFile(FileName);
    
    // Check adjoint component group settings
        
    if ( NumberOfAdjointComponentListSettings_ != 0 ) {
       
       if ( NumberOfAdjointComponentListSettings_ != VSPAERO().VSPGeom().NumberOfComponentGroups() ) {
       
          printf("Number of adjoint component groups listed in .vspaero file does not match actual number of component groups defined in .groups file! \n");
          fflush(NULL);exit(1);
          
       }
       
       for ( i = 1 ; i <= VSPAERO().VSPGeom().NumberOfComponentGroups() ; i++ ) {
    
          VSPAERO().UserAdjointComponentList(i) = UserAdjointComponentList_[i];

       }
       
    }    
    
    // Geometry dump, no solver
    
    if ( DumpGeom_ ) VSPAERO().DumpGeom() = 1;
    
    // Setup high lift file
    
    if ( SetupHighLiftFile_ ) VSPAERO().CreateHighLiftFile() = 1;

    // Turn off spanwise loading calculations for Panel solves
    
    if ( NoPanelSpanWiseLoading_ )  VSPAERO().PanelSpanWiseLoading() = 0;

    // We are doing an interrogation of a previous solution
    
    if ( RestartAndInterrogateSolution_ ) VSPAERO().DoSolutionInterrogation() = 1;

    // Setup

    VSPAERO().Setup();

    if ( !StallStripTemplatePath_.empty() ) {
       WriteStallStripTemplate(StallStripTemplatePath_);
       printf("Wrote stall-strip template: %s\n",StallStripTemplatePath_.c_str());
       exit(0);
    }

    if ( !StallStripTablePath_.empty() ) LoadStallStripTable(StallStripTablePath_);
    if ( !StallPolarTablePath_.empty() ) {
       if ( DoAdjointSolve_ || OptimizationSolve_ || !StallStripTablePath_.empty() ) {
          printf("XFOIL stall polars cannot be combined with adjoint optimization or a fixed strip table.\n"); exit(1);
       }
       try {
          VSPAERO().SectionStallPolars().load(StallPolarTablePath_,NumberOfControlGroups_);
          int expected=0;
          for (int s=1;s<=VSPAERO().VSPGeom().NumberOfVortexSheets();++s)
             for (int t=1;t<VSPAERO().VSPGeom().VortexSheet(s).NumberOfTrailingVortices();++t) {
                ++expected;
                if (!VSPAERO().SectionStallPolars().strips.count({s,t}))
                   throw std::runtime_error("Stall polar table does not cover every strip");
             }
          if (expected != (int)VSPAERO().SectionStallPolars().strips.size())
             throw std::runtime_error("Stall polar table contains unknown strips");
       } catch (const std::exception &e) { printf("XFOIL stall polars: %s\n",e.what()); exit(1); }
    }
    if ( !ProfileDragTablePath_.empty() ) {
       if ( DoAdjointSolve_ || OptimizationSolve_ ) {
          printf("XFOIL profile drag does not support adjoint optimization.\n"); exit(1);
       }
       try {
          VSPAERO().SectionProfileDrag().load(ProfileDragTablePath_,NumberOfControlGroups_);
          int expected=0;
          for (int s=1;s<=VSPAERO().VSPGeom().NumberOfVortexSheets();++s)
             for (int t=1;t<VSPAERO().VSPGeom().VortexSheet(s).NumberOfTrailingVortices();++t) {
                ++expected;
                if (!VSPAERO().SectionProfileDrag().strips.count({s,t}))
                   throw std::runtime_error("Profile drag table does not cover every strip");
             }
          if (expected != (int)VSPAERO().SectionProfileDrag().strips.size())
             throw std::runtime_error("Profile drag table contains unknown strips");
       } catch (const std::exception &e) { printf("Profile drag: %s\n",e.what()); exit(1); }
    }

    // Wake options

    if ( ImplicitWake_ > 0 ) VSPAERO().ImplicitWake() = 1;
    
    if ( ImplicitWakeStartIteration_ > 0 ) VSPAERO().ImplicitWakeStartIteration() = ImplicitWakeStartIteration_;

    // Inform solver of Control Surface Groups ( this information is used in VSP_SOLVER::WriteCaseHeader(FILE *fid) )

    VSPAERO().SetControlSurfaceGroup( ControlSurfaceGroup_, NumberOfControlGroups_ );

    // Streaming finite-state sweep. This is intentionally independent of the
    // legacy Solve() and stability-derivative paths.

    if ( StateSweep_ ) {

       StateSweepSolve();

    }

    // Stability and control run
    
    else if ( StabControlRun_ == 1 ) {

       FiniteDifference_StabilityAndControlSolve();
 
    }
    
    // Unsteady stability and control run (pqr)
    
    else if ( StabControlRun_ == 2 ||
              StabControlRun_ == 3 ||
              StabControlRun_ == 4 ) {
     
       UnsteadyStabilityAndControlSolve();
       
    }
    
    else if ( StabControlRun_ == 5 ) {
    
       CalculateAerodynamicCenter();
    
    }

    // Create noise files
    
    else if ( CreateNoiseFiles_ == 1 ) {
       
     // borked  Noise();
       
    }
    
    else if ( DoFiniteDiffTest_ ) {
       
       FiniteDiffTestSolve();
       
    }
    
    // Trim solve
    
    else if ( TrimVehicle_ ) {
 
       TrimVehicle();
       
    }
    
    // Just a normal solve

    else {

       Solve();
       
       if ( DoAdjointSolve_ ) WriteOutAdjointStabilityDerivatives();

    }
    
    TotalTime = myclock() - TotalTime;
    
    printf("Total setup and solve time: %f seconds \n",TotalTime);

}

/*##############################################################################
#                                                                              #
#                              UsageHelp                                       #
#                                                                              #
##############################################################################*/

void PrintUsageHelp()
{
       printf("VSPAERO v.%d.%d.%d --- Compiled on: %s at %s PST \n", VER_MAJOR, VER_MINOR, VER_PATCH, __DATE__, __TIME__);
       printf("\n\n\n\n");

       printf("Usage: vspaero [options] <FileName>\n");
       printf("\n\n");
       printf("Options: \n");                  
       printf(" -omp <N>                           Use 'N' processes.\n");
       printf(" -stab                              Calculate stability derivatives.\n");
       printf(" -stab-select <csv>                 Select alpha,beta,mach,reynolds,p,q,r,controls, or all.\n");
       printf(" -stab-map-csv                     Write raw per-perturbation CSV rows for Stability Map assembly.\n");
       printf(" -stab-control-select <csv>         Calculate only listed one-based control groups.\n");
       printf(" -steady-optimize                   Enable tolerance-controlled early convergence for steady cases.\n");
       printf(" -stab-optimize                     Enable tolerance-controlled early convergence for -stab cases.\n");
       printf(" -solver-opt-profile                Print native phase timings for optimized steady/-stab runs.\n");
       printf(" -stab-step-alpha <deg>             Set the alpha perturbation.\n");
       printf(" -stab-step-beta <deg>              Set the beta perturbation.\n");
       printf(" -stab-step-mach <value>            Set the requested symmetric Mach perturbation.\n");
       printf(" -stab-step-reynolds <fraction>     Set the symmetric relative Reynolds perturbation (default 0.05).\n");
       printf(" -state-sweep                       Stream a finite P/Q/R/control Cartesian state sweep.\n");
       printf(" -state-p|-state-phat <csv>         Set physical [rad/Tunit] or reduced roll-rate states.\n");
       printf(" -state-q|-state-qhat <csv>         Set physical [rad/Tunit] or reduced pitch-rate states.\n");
       printf(" -state-r|-state-rhat <csv>         Set physical [rad/Tunit] or reduced yaw-rate states.\n");
       printf(" -state-control <index> <csv>       Set one control-group deflection axis [deg].\n");
       printf(" -state-design <name> <value>       Record one externally applied design state.\n");
       printf(" -state-wing-load <surface> <name> <x> <y> <z>  Output decomposed CF/CM for one wing instance about the vehicle reference point.\n");
       printf(" -state-hinge-loads                Output pressure hinge-moment coefficients per physical control surface.\n");
       printf(" -stall-strip-template <path>       Write physical vortex-sheet/strip metadata and exit.\n");
       printf(" -stall-strip-table <path>          Use approved signed CL limits per vortex-sheet strip.\n");
       printf(" -stall-polar-table <path>          Approved section stall limits over Reynolds/flap grids.\n");
       printf(" -profile-drag-table <path>         Replace wing viscous drag with section polar CD.\n");
       printf(" -state-chunk-size <rows>           Set rows per output CSV part (default 25000).\n");
       printf(" -state-range <start> <count>       Solve a bounded global aerodynamic-case range.\n");
       printf(" -state-output-dir <path>           Write State Sweep files to an isolated directory.\n");
       printf(" -state-resume                      Continue from the state-sweep checkpoint.\n");
       printf(" -state-save-wakes                  Archive final vehicle/wake snapshots for accepted rows.\n");
       printf(" -state-profile                     Write aggregated State Sweep phase timings.\n");
       printf(" -state-fast-order                  Group Mach/control states and reuse invariant setup.\n");
       printf(" -state-continuation                Legacy: enable warm starts and early convergence together.\n");
       printf(" -state-warm-start                  Warm-start compatible circulation/wake only.\n");
       printf(" -state-early-convergence           Enable tolerance-controlled early wake convergence.\n");
       printf(" -state-continuation-min-wake-iters <N>  Require at least N wake iterations.\n");
       printf(" -state-continuation-circulation-tol <value>  Relative circulation-change tolerance.\n");
       printf(" -state-continuation-wake-tol <value>  Wake-displacement tolerance.\n");
       printf(" -state-continuation-load-tol <value>  Absolute CF/CM-change tolerance.\n");
       printf(" -stab-step-phat <value>            Set the reduced roll-rate perturbation.\n");
       printf(" -stab-step-qhat <value>            Set the reduced pitch-rate perturbation.\n");
       printf(" -stab-step-rhat <value>            Set the reduced yaw-rate perturbation.\n");
       printf(" -stab-step-p <rad/Tunit>           Set the physical roll-rate perturbation.\n");
       printf(" -stab-step-q <rad/Tunit>           Set the physical pitch-rate perturbation.\n");
       printf(" -stab-step-r <rad/Tunit>           Set the physical yaw-rate perturbation.\n");
       printf(" -stab-step-control <deg>           Set every control-group perturbation.\n");
       printf("\n");                                                   
       printf(" -pstab                             Calculate unsteady roll  rate stability derivative analysis.\n");
       printf(" -qstab                             Calculate unsteady pitch rate stability derivative analysis.\n");
       printf(" -rstab                             Calculate unsteady yaw   rate stability derivative analysis.\n");
       printf("\n");                                                   
       printf(" -fs <M> END <A> END <B> END        Set/Override freestream Mach, Alpha, and Beta. note: M, A, and B are space delimited lists.\n");
       printf(" -save                              Save restart file.\n");
       printf(" -restart                           Restart analysis.\n");
       printf(" -geom                              Process and write geometry without solving.\n");
       printf(" -fem                               Load in FEM deformation file.\n");
       printf(" -write2dfem                        Write out 2D FEM load file.\n");
       printf(" -groundheight <H>                  Do ground effects analysis with cg set to <H> height above the ground. \n");
       printf(" -rotor <RPM>                       Do a rotor analysis, with specified rotor RPM. \n");
       printf(" -unsteady                          Run an unsteady analysis, assumes .groups file is setup! \n");
       printf("\n");                                                   
       printf("\n");                                                   
       printf("\n");                                                   
       printf(" -interrogate                       Reload an existing solution, and interrogate the data using survey points list. \n");
       printf(" -interrogate -unsteady             Reload an existing unsteady solution, and interrogate the data using survey points list. \n");
       printf("\n");                                                   
       printf("\n");
       printf("\n");
}

/*##############################################################################
#                                                                              #
#                              ParseInput                                      #
#                                                                              #
##############################################################################*/

std::vector<double> ParseStateSweepList(const char *Text, const char *Option)
{
    std::vector<double> Values;
    char Buffer[MAX_CHAR_SIZE];
    char *Token;
    char *End;

    snprintf(Buffer,sizeof(Buffer),"%s",Text);
    Token = strtok(Buffer,",");
    while ( Token != NULL ) {
       double Value = strtod(Token,&End);
       while ( *End == ' ' || *End == '\t' ) End++;
       if ( End == Token || *End != '\0' ) {
          printf("%s contains an invalid number: %s\n",Option,Token);
          exit(1);
       }
       Values.push_back(Value);
       Token = strtok(NULL,",");
    }
    if ( Values.empty() ) {
       printf("%s requires a comma-separated list.\n",Option);
       exit(1);
    }
    return Values;
}

void ParseInput(int argc, char *argv[])
{

    int i, iter;

    //NumberOfMachs_     = 0;
    //NumberOfAoAs_      = 0;
    //NumberOfBetas_     = 0;
    //NumberOfReCrefs_   = 0;    

    StateSweepControls_.resize(NumberOfControlGroups_ + 1);
    for ( int Control = 1 ; Control <= NumberOfControlGroups_ ; Control++ ) {
       StateSweepControls_[Control].push_back(
           ControlSurfaceGroup_[Control].ControlSurface_DeflectionAngle());
    }

    i = 1;

    while ( i <= argc - 2 ) {

       if ( strcmp(argv[i],"-wtf") == 0 ) {

         printf("wtf back at you!  \n");   

       }

       else if ( strcmp(argv[i],"-h") == 0 || strcmp(argv[i],"-help") == 0 ) {
        
          PrintUsageHelp();
 
          exit(1);
          
       }
       
       else if ( strcmp(argv[i],"-omp") == 0 ) {
        
          NumberOfThreads_ = atoi(argv[++i]);
          
       }

       else if ( strcmp(argv[i],"-stab") == 0 ) {
        
          StabControlRun_ = 1;
          
       }

       else if ( strcmp(argv[i],"-stab-map-csv") == 0 ) {

          StabilityMapCsv_ = 1;

       }

       else if ( strcmp(argv[i],"-state-sweep") == 0 || strcmp(argv[i],"-states") == 0 ) {

          StateSweep_ = 1;

       }

       else if ( strcmp(argv[i],"-state-resume") == 0 ) {

          StateSweepResume_ = 1;

       }

       else if ( strcmp(argv[i],"-state-save-wakes") == 0 ) {
          StateSweepSaveWakes_ = 1;
       }

       else if ( strcmp(argv[i],"-state-profile") == 0 ) {

          StateSweepProfile_ = 1;

       }

       else if ( strcmp(argv[i],"-state-fast-order") == 0 ) {

          StateSweepFastOrder_ = 1;

       }

       else if ( strcmp(argv[i],"-state-continuation") == 0 ) {

          StateSweepContinuation_ = 1;
          StateSweepEarlyConvergence_ = 1;

       }

       else if ( strcmp(argv[i],"-state-warm-start") == 0 ) {

          StateSweepContinuation_ = 1;

       }

       else if ( strcmp(argv[i],"-state-early-convergence") == 0 ) {

          StateSweepEarlyConvergence_ = 1;

       }

       else if ( strcmp(argv[i],"-steady-optimize") == 0 ) {

          SteadyOptimization_ = 1;

       }

       else if ( strcmp(argv[i],"-stab-optimize") == 0 ) {

          StabilityOptimization_ = 1;

       }

       else if ( strcmp(argv[i],"-solver-opt-profile") == 0 ) {

          SolverOptimizationProfile_ = 1;

       }

       else if ( strcmp(argv[i],"-state-continuation-min-wake-iters") == 0 ) {

          StateSweepContinuationMinWakeIterations_ = atoi(argv[++i]);
          if ( StateSweepContinuationMinWakeIterations_ < 1 ) {
             printf("-state-continuation-min-wake-iters requires a positive integer.\n");
             exit(1);
          }

       }

       else if ( strcmp(argv[i],"-state-continuation-circulation-tol") == 0 ) {

          StateSweepContinuationCirculationTolerance_ = atof(argv[++i]);
          if ( StateSweepContinuationCirculationTolerance_ <= 0. ) {
             printf("-state-continuation-circulation-tol requires a positive value.\n");
             exit(1);
          }

       }

       else if ( strcmp(argv[i],"-state-continuation-wake-tol") == 0 ) {

          StateSweepContinuationWakeTolerance_ = atof(argv[++i]);
          if ( StateSweepContinuationWakeTolerance_ <= 0. ) {
             printf("-state-continuation-wake-tol requires a positive value.\n");
             exit(1);
          }

       }

       else if ( strcmp(argv[i],"-state-continuation-load-tol") == 0 ) {

          StateSweepContinuationLoadTolerance_ = atof(argv[++i]);
          if ( StateSweepContinuationLoadTolerance_ <= 0. ) {
             printf("-state-continuation-load-tol requires a positive value.\n");
             exit(1);
          }

       }

       else if ( strcmp(argv[i],"-state-chunk-size") == 0 ) {

          char *End;
          unsigned long long Rows = strtoull(argv[++i],&End,10);
          if ( End == argv[i] || *End != '\0' || Rows == 0 ) {
             printf("-state-chunk-size requires a positive integer.\n");
             exit(1);
          }
          StateSweepChunkSize_ = (uint64_t)Rows;

       }

       else if ( strcmp(argv[i],"-state-process-cases") == 0 ) {

          char *End;
          unsigned long long Cases = strtoull(argv[++i],&End,10);
          if ( End == argv[i] || *End != '\0' || Cases == 0 ) {
             printf("-state-process-cases requires a positive integer.\n");
             exit(1);
          }
          StateSweepProcessCases_ = (uint64_t)Cases;

       }

       else if ( strcmp(argv[i],"-state-range") == 0 ) {

          char *EndStart, *EndCount;
          unsigned long long Start = strtoull(argv[++i],&EndStart,10);
          unsigned long long Count = strtoull(argv[++i],&EndCount,10);
          if ( EndStart == argv[i-1] || *EndStart != '\0' ||
               EndCount == argv[i] || *EndCount != '\0' || Count == 0 ) {
             printf("-state-range requires a nonnegative start and positive count.\n"); exit(1);
          }
          StateSweepRangeStart_ = (uint64_t)Start;
          StateSweepRangeCount_ = (uint64_t)Count;

       }

       else if ( strcmp(argv[i],"-state-output-dir") == 0 ) {

          StateSweepOutputDirectory_ = argv[++i];
          if ( StateSweepOutputDirectory_.empty() ) {
             printf("-state-output-dir requires a path.\n"); exit(1);
          }

       }

#define PARSE_STATE_RATE(PHYSICAL, REDUCED, VALUES, MODE) \
       else if ( strcmp(argv[i],PHYSICAL) == 0 ) { \
          if ( MODE == 1 ) { printf("Do not combine %s and %s.\n",PHYSICAL,REDUCED); exit(1); } \
          VALUES = ParseStateSweepList(argv[++i],PHYSICAL); MODE = 0; \
       } \
       else if ( strcmp(argv[i],REDUCED) == 0 ) { \
          if ( MODE == 0 ) { printf("Do not combine %s and %s.\n",PHYSICAL,REDUCED); exit(1); } \
          VALUES = ParseStateSweepList(argv[++i],REDUCED); MODE = 1; \
       }

       PARSE_STATE_RATE("-state-p","-state-phat",StateSweepP_,StateSweepPIsReduced_)
       PARSE_STATE_RATE("-state-q","-state-qhat",StateSweepQ_,StateSweepQIsReduced_)
       PARSE_STATE_RATE("-state-r","-state-rhat",StateSweepR_,StateSweepRIsReduced_)

#undef PARSE_STATE_RATE

       else if ( strcmp(argv[i],"-state-control") == 0 ) {

          int Control = atoi(argv[++i]);
          if ( Control < 1 || Control > NumberOfControlGroups_ ) {
             printf("-state-control index must be between 1 and %d.\n",NumberOfControlGroups_);
             exit(1);
          }
          StateSweepControls_[Control] = ParseStateSweepList(argv[++i],"-state-control");

       }

       else if ( strcmp(argv[i],"-state-design") == 0 ) {

          std::string Name(argv[++i]);
          if ( Name.empty() || Name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-") != std::string::npos ) {
             printf("-state-design name may contain only letters, numbers, '_' and '-'.\n"); exit(1);
          }
          char *End;
          double Value = strtod(argv[++i],&End);
          if ( End == argv[i] || *End != '\0' || !isfinite(Value) ) {
             printf("-state-design requires a finite value.\n"); exit(1);
          }
          StateSweepDesignNames_.push_back(Name);
          StateSweepDesignValues_.push_back(Value);

       }

       else if ( strcmp(argv[i],"-state-wing-load") == 0 ) {

          STATE_SWEEP_WING_LOAD Wing;
          Wing.Surface = atoi(argv[++i]);
          Wing.Name = argv[++i];
          if ( Wing.Surface < 1 || Wing.Name.empty() ||
               Wing.Name.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-") != std::string::npos ) {
             printf("-state-wing-load requires a positive surface and a safe output name.\n"); exit(1);
          }
          for ( int Axis = 0 ; Axis < 3 ; Axis++ ) {
             char *End;
             Wing.Center[Axis] = strtod(argv[++i],&End);
             if ( End == argv[i] || *End != '\0' || !isfinite(Wing.Center[Axis]) ) {
                printf("-state-wing-load center coordinates must be finite.\n"); exit(1);
             }
          }
          StateSweepWingLoads_.push_back(Wing);

       }

       else if ( strcmp(argv[i],"-state-hinge-loads") == 0 ) {

          StateSweepHingeLoads_ = 1;

       }

       else if ( strcmp(argv[i],"-stall-strip-template") == 0 ) {

          StallStripTemplatePath_ = argv[++i];
          if ( StallStripTemplatePath_.empty() ) {
             printf("-stall-strip-template requires a path.\n"); exit(1);
          }

       }

       else if ( strcmp(argv[i],"-stall-polar-table") == 0 ) {
          if (i+1>=argc) { printf("-stall-polar-table requires a path.\n"); exit(1); }
          StallPolarTablePath_=argv[++i];
       }
       else if ( strcmp(argv[i],"-profile-drag-table") == 0 ) {
          if (i+1>=argc) { printf("-profile-drag-table requires a path.\n"); exit(1); }
          ProfileDragTablePath_=argv[++i];
       }
       else if ( strcmp(argv[i],"-stall-strip-table") == 0 ) {

          StallStripTablePath_ = argv[++i];
          if ( StallStripTablePath_.empty() ) {
             printf("-stall-strip-table requires a path.\n"); exit(1);
          }

       }

       else if ( strcmp(argv[i],"-stab-select") == 0 ) {

          char Selection[MAX_CHAR_SIZE];
          char *Token;

          StabDerivativeFlags_ = 0;
          snprintf(Selection, sizeof(Selection), "%s", argv[++i]);
          Token = strtok(Selection, ",");

          while ( Token != NULL ) {

             if      ( strcmp(Token,"alpha")    == 0 ) StabDerivativeFlags_ |= STAB_DERIV_ALPHA;
             else if ( strcmp(Token,"beta")     == 0 ) StabDerivativeFlags_ |= STAB_DERIV_BETA;
             else if ( strcmp(Token,"mach")     == 0 ) StabDerivativeFlags_ |= STAB_DERIV_MACH;
             else if ( strcmp(Token,"p")        == 0 ) StabDerivativeFlags_ |= STAB_DERIV_P;
             else if ( strcmp(Token,"q")        == 0 ) StabDerivativeFlags_ |= STAB_DERIV_Q;
             else if ( strcmp(Token,"r")        == 0 ) StabDerivativeFlags_ |= STAB_DERIV_R;
             else if ( strcmp(Token,"controls") == 0 ) StabDerivativeFlags_ |= STAB_DERIV_CONTROLS;
             else if ( strcmp(Token,"reynolds") == 0 ) StabDerivativeFlags_ |= STAB_DERIV_REYNOLDS;
             else if ( strcmp(Token,"all")      == 0 ) StabDerivativeFlags_ |= STAB_DERIV_ALL;
             else {
                printf("Unknown -stab-select derivative: %s\n", Token);
                exit(1);
             }

             Token = strtok(NULL, ",");

          }

          if ( StabDerivativeFlags_ == 0 ) {
             printf("-stab-select requires at least one derivative.\n");
             exit(1);
          }

       }

       else if ( strcmp(argv[i],"-stab-step-reynolds") == 0 ) {

          StabStepReynoldsFraction_ = atof(argv[++i]);
          if ( StabStepReynoldsFraction_ <= 0. || StabStepReynoldsFraction_ >= 1. ) {
             printf("-stab-step-reynolds requires a fraction greater than zero and less than one.\n");
             exit(1);
          }

       }

       else if ( strcmp(argv[i],"-stab-control-select") == 0 ) {

          char Selection[MAX_CHAR_SIZE];
          char *Token;
          StabSelectedControlGroups_.clear();
          snprintf(Selection,sizeof(Selection),"%s",argv[++i]);
          Token = strtok(Selection,",");
          while ( Token != NULL ) {
             char *End;
             long Group = strtol(Token,&End,10);
             if ( End == Token || *End != '\0' || Group < 1 || Group > INT_MAX ) {
                printf("-stab-control-select requires comma-separated positive group indices.\n");
                exit(1);
             }
             if ( std::find(StabSelectedControlGroups_.begin(),StabSelectedControlGroups_.end(),(int)Group)
                  == StabSelectedControlGroups_.end() ) StabSelectedControlGroups_.push_back((int)Group);
             Token = strtok(NULL,",");
          }
          if ( StabSelectedControlGroups_.empty() ) {
             printf("-stab-control-select requires at least one group index.\n");
             exit(1);
          }

       }

#define PARSE_POSITIVE_STAB_STEP(OPTION, TARGET) \
       else if ( strcmp(argv[i],OPTION) == 0 ) { \
          if ( sscanf(argv[++i],"%lf",&(TARGET)) != 1 || !((TARGET) > 0.) ) { \
             printf("%s requires a positive number.\n",OPTION); \
             exit(1); \
          } \
       }

       PARSE_POSITIVE_STAB_STEP("-stab-step-alpha", StabStepAlpha_)
       PARSE_POSITIVE_STAB_STEP("-stab-step-beta", StabStepBeta_)
       PARSE_POSITIVE_STAB_STEP("-stab-step-mach", StabStepMach_)
       PARSE_POSITIVE_STAB_STEP("-stab-step-control", StabStepControl_)

       else if ( strcmp(argv[i],"-stab-step-phat") == 0 ) {
          if ( StabStepPIsReduced_ == -1 ) { printf("Do not combine -stab-step-phat and -stab-step-p.\n"); exit(1); }
          if ( sscanf(argv[++i],"%lf",&StabStepPHat_) != 1 || !(StabStepPHat_ > 0.) ) { printf("-stab-step-phat requires a positive number.\n"); exit(1); }
          StabStepPIsReduced_ = 1;
       }
       else if ( strcmp(argv[i],"-stab-step-qhat") == 0 ) {
          if ( StabStepQIsReduced_ == -1 ) { printf("Do not combine -stab-step-qhat and -stab-step-q.\n"); exit(1); }
          if ( sscanf(argv[++i],"%lf",&StabStepQHat_) != 1 || !(StabStepQHat_ > 0.) ) { printf("-stab-step-qhat requires a positive number.\n"); exit(1); }
          StabStepQIsReduced_ = 1;
       }
       else if ( strcmp(argv[i],"-stab-step-rhat") == 0 ) {
          if ( StabStepRIsReduced_ == -1 ) { printf("Do not combine -stab-step-rhat and -stab-step-r.\n"); exit(1); }
          if ( sscanf(argv[++i],"%lf",&StabStepRHat_) != 1 || !(StabStepRHat_ > 0.) ) { printf("-stab-step-rhat requires a positive number.\n"); exit(1); }
          StabStepRIsReduced_ = 1;
       }
       else if ( strcmp(argv[i],"-stab-step-p") == 0 ) {
          if ( StabStepPIsReduced_ == 1 ) { printf("Do not combine -stab-step-p and -stab-step-phat.\n"); exit(1); }
          if ( sscanf(argv[++i],"%lf",&StabStepP_) != 1 || !(StabStepP_ > 0.) ) { printf("-stab-step-p requires a positive number.\n"); exit(1); }
          StabStepPIsReduced_ = -1;
       }
       else if ( strcmp(argv[i],"-stab-step-q") == 0 ) {
          if ( StabStepQIsReduced_ == 1 ) { printf("Do not combine -stab-step-q and -stab-step-qhat.\n"); exit(1); }
          if ( sscanf(argv[++i],"%lf",&StabStepQ_) != 1 || !(StabStepQ_ > 0.) ) { printf("-stab-step-q requires a positive number.\n"); exit(1); }
          StabStepQIsReduced_ = -1;
       }
       else if ( strcmp(argv[i],"-stab-step-r") == 0 ) {
          if ( StabStepRIsReduced_ == 1 ) { printf("Do not combine -stab-step-r and -stab-step-rhat.\n"); exit(1); }
          if ( sscanf(argv[++i],"%lf",&StabStepR_) != 1 || !(StabStepR_ > 0.) ) { printf("-stab-step-r requires a positive number.\n"); exit(1); }
          StabStepRIsReduced_ = -1;
       }

#undef PARSE_POSITIVE_STAB_STEP
       
       else if ( strcmp(argv[i],"-pstab") == 0 ) {
        
          StabControlRun_ = 2;
          
          VSPAERO().TimeAccurate() = DoUnsteadyAnalysis_ = 1;
          VSPAERO().TimeAnalysisType() = P_ANALYSIS;
          
          VSPAERO().NumberOfTimeSteps()             = 128;
          VSPAERO().Unsteady_AngleMax()             = 5.;
          VSPAERO().Unsteady_HMax()                 = 0.;    
          VSPAERO().CoreSizeFactor()                = 1.;    
          VSPAERO().ForwardGMRESConvergenceFactor() = 1.;   
          VSPAERO().WakeIterations()                = 25;
          
          NumberOfWakeNodes_ = 32;
          
          VSPAERO().SetNumberOfWakeTrailingNodes(NumberOfWakeNodes_);

       }      
       
       else if ( strcmp(argv[i],"-qstab") == 0 ) {
        
          StabControlRun_ = 3;
          
          VSPAERO().TimeAccurate() = DoUnsteadyAnalysis_ = 1;
          VSPAERO().TimeAnalysisType() = Q_ANALYSIS;
          
          VSPAERO().NumberOfTimeSteps()             = 128;
          VSPAERO().Unsteady_AngleMax()             = 5.;
          VSPAERO().Unsteady_HMax()                 = 0.;    
          VSPAERO().CoreSizeFactor()                = 1.;    
          VSPAERO().ForwardGMRESConvergenceFactor() = 1.;
          VSPAERO().WakeIterations()                = 25;
          
          NumberOfWakeNodes_ = 32;
          
          VSPAERO().SetNumberOfWakeTrailingNodes(NumberOfWakeNodes_);
                    
       }      
                     
       else if ( strcmp(argv[i],"-rstab") == 0 ) {
        
          StabControlRun_ = 4;
          
          VSPAERO().TimeAccurate() = DoUnsteadyAnalysis_ = 1;
          VSPAERO().TimeAnalysisType() = R_ANALYSIS;
          
          VSPAERO().NumberOfTimeSteps()             = 128;
          VSPAERO().Unsteady_AngleMax()             = 5.;
          VSPAERO().Unsteady_HMax()                 = 0.;    
          VSPAERO().CoreSizeFactor()                = 1.;    
          VSPAERO().ForwardGMRESConvergenceFactor() = 1.;   
          VSPAERO().WakeIterations()                = 25;
          
          NumberOfWakeNodes_ = 32;
          
          VSPAERO().SetNumberOfWakeTrailingNodes(NumberOfWakeNodes_);
                    
       }              

       else if ( strcmp(argv[i],"-acstab") == 0 ) {
        
          StabControlRun_ = 5;
          
       }
       
       else if ( strcmp(argv[i],"-trim") == 0 ) {
        
          TrimVehicle_ = 1;
          
          DoAdjointSolve_ = 1;
                    
       }
          
       else if ( strcmp(argv[i],"-unsteady") == 0 ) {

          VSPAERO().TimeAccurate() = DoUnsteadyAnalysis_ = 1;

          VSPAERO().TimeAnalysisType() = 0;

       }
       
       else if ( strcmp(argv[i],"-fs") == 0 ) {
        
          SetFreeStream_ = 1;
          
          // Read in Mach number list
          
          while ( strcmp(argv[i+1],"END") != 0 ) {
          
             MachList_[++NumberOfMachs_] = atof(argv[++i]);
             
             printf("NumberOfMachs_: %d ---> %s \n",NumberOfMachs_,argv[i]);
             
          }
          
          i++;
          
          // Read in AoA list
          
          while ( strcmp(argv[i+1],"END") != 0 ) {
          
             AoAList_[++NumberOfAoAs_] = atof(argv[++i]);
             
             printf("NumberOfAoAs_: %d ---> %s \n",NumberOfAoAs_,argv[i]);

          }
          
          i++;
          
          // Read in the Beta list                    
          
          while ( strcmp(argv[i+1],"END") != 0 ) {
          
             BetaList_[++NumberOfBetas_] = atof(argv[++i]);
             
             printf("NumberOfBetas_: %d ---> %s \n",NumberOfBetas_,argv[i]);

          }    
          
          i++;

       }

       else if ( strcmp(argv[i],"-restart") == 0 ) {
        
          DoRestartRun_ = 1;
          
       }    
       
       else if ( strcmp(argv[i],"-geom") == 0 ) {
        
          DumpGeom_ = 1;
          
       }           

       else if ( strcmp(argv[i],"-implicit") == 0 ) {

          ImplicitWake_ = 1;
          
       }         
       
       else if ( strcmp(argv[i],"-fem") == 0 ) {

          LoadFEMDeformation_ = 1;
          
       }
       
       else if ( strcmp(argv[i],"-groundheight") == 0 ) {
       
          DoGroundEffectsAnalysis_ = 1;
          
          HeightAboveGround_ = atof(argv[++i]);
          
       }   
       
       else if ( strcmp(argv[i],"-write2dfem") == 0 ) {
          
          Write2DFEMFile_ = 1;
          
       }

       else if ( strcmp(argv[i],"-writetecplot") == 0 ) {
          
          WriteTecplotFile_ = 1;
          
       }

       else if ( strcmp(argv[i],"-adjoint") == 0 ) {
          
          DoAdjointSolve_ = 1;
 
       }
    
       else if ( strcmp(argv[i],"-interrogate") == 0 ) {
                    
          RestartAndInterrogateSolution_ = 1;

       } 

       else if ( strcmp(argv[i],"-fdtest") == 0 ) {
                    
          DoFiniteDiffTest_ = 1;
          
          FiniteDiffTestStartNode_ = atoi(argv[++i]);
          
          FiniteDiffTestStepSize_  = atoi(argv[++i]);
          
          FiniteDiffTestLoadGroup_ = atoi(argv[++i]);
          
          printf("Doing finite difference gradient test with start grid node: %d and grid node step size of: %d and reporting out load group: %d \n",
          FiniteDiffTestStartNode_,FiniteDiffTestStepSize_,FiniteDiffTestLoadGroup_);

       }          
       
       else if ( strcmp(argv[i],"-fileinputs") == 0 ) {
          
          VSPAERO_InputFileFormatOutput_ = 1;
    
       }

       else if ( strcmp(argv[i],"END") == 0 ) {

          // Do nothing... we assume this was the marker to the end of a list
          
       }                   
       
       // Unreconizable option

       else {

          printf("Unknown option argv[%d]: %s \n",i,argv[i]);
          
          PrintUsageHelp();

          exit(1);

       }

       i++;

    }

    if ( StateSweep_ && StabControlRun_ != 0 ) {
       printf("-state-sweep cannot be combined with stability-analysis modes.\n");
       exit(1);
    }

    if ( StateSweep_ && ( DoUnsteadyAnalysis_ || TrimVehicle_ || DoAdjointSolve_ ) ) {
       printf("-state-sweep currently supports steady forward solutions only.\n");
       exit(1);
    }

}

void WriteStallStripTemplate(const std::string &Path)
{
    const int Level = VSPAERO().VSPGeom().SolveOnMGLevel();
    std::ofstream Output(Path.c_str(),std::ios::out | std::ios::trunc);
    if ( !Output ) { printf("Could not create stall-strip template: %s\n",Path.c_str()); exit(1); }
    Output.precision(17);
    Output << "vortex_sheet,strip,surface_id,wing_surface,component_id,s_over_b,local_chord,te_x,te_y,te_z\n";
    for ( int Sheet = 1 ; Sheet <= VSPAERO().VSPGeom().NumberOfVortexSheets() ; Sheet++ ) {
       VORTEX_SHEET &Wake = VSPAERO().VSPGeom().VortexSheet(Sheet);
       for ( int Strip = 1 ; Strip < Wake.NumberOfTrailingVortices() ; Strip++ ) {
          VORTEX_TRAIL &Trail = Wake.TrailingVortex(Strip);
          VSP_NODE &Node = VSPAERO().VSPGeom().Grid(Level).NodeList(Trail.TE_Node());
          VSP_EDGE &Edge = VSPAERO().VSPGeom().Grid(Level).EdgeList(ABS(Trail.TE_Edge()));
          Output << Sheet << ',' << Strip << ',' << Edge.SurfaceID() << ',' << Wake.WingSurface() << ','
                 << Wake.ComponentID() << ',' << Trail.SoverB() << ','
                 << Trail.LocalChord() << ',' << Node.x() << ',' << Node.y() << ','
                 << Node.z() << '\n';
       }
    }
    if ( !Output ) { printf("Failed while writing stall-strip template: %s\n",Path.c_str()); exit(1); }
}

void LoadStallStripTable(const std::string &Path)
{
    std::ifstream Input(Path.c_str());
    if ( !Input ) { printf("Could not open stall-strip table: %s\n",Path.c_str()); exit(1); }
    int Expected = 0;
    for ( int Sheet = 1 ; Sheet <= VSPAERO().VSPGeom().NumberOfVortexSheets() ; Sheet++ )
       Expected += VSPAERO().VSPGeom().VortexSheet(Sheet).NumberOfTrailingVortices() - 1;
    int Loaded = 0;
    std::string Line;
    while ( std::getline(Input,Line) ) {
       if ( Line.empty() || Line[0] == '#' || Line.find("vortex_sheet") == 0 ) continue;
       std::replace(Line.begin(),Line.end(),',',' ');
       std::istringstream Row(Line);
       int Sheet, Strip;
       double Positive, Negative;
       if ( !(Row >> Sheet >> Strip >> Positive >> Negative) ) {
          printf("Malformed stall-strip row: %s\n",Line.c_str()); exit(1);
       }
       if ( Sheet < 1 || Sheet > VSPAERO().VSPGeom().NumberOfVortexSheets() ) {
          printf("Stall-strip table has invalid vortex sheet %d.\n",Sheet); exit(1);
       }
       VORTEX_SHEET &Wake = VSPAERO().VSPGeom().VortexSheet(Sheet);
       if ( Strip < 1 || Strip >= Wake.NumberOfTrailingVortices() ||
            !(Positive > 0.) || !(Negative < 0.) ) {
          printf("Stall-strip table has invalid limits for sheet %d strip %d.\n",Sheet,Strip); exit(1);
       }
       VORTEX_TRAIL &Trail = Wake.TrailingVortex(Strip);
       if ( Trail.HasSectionStallLimits() ) {
          printf("Duplicate stall-strip row for sheet %d strip %d.\n",Sheet,Strip); exit(1);
       }
       Trail.HasSectionStallLimits() = 1;
       Trail.ClMaxPositive() = Positive;
       Trail.ClMinNegative() = Negative;
       Loaded++;
    }
    if ( Loaded != Expected ) {
       printf("Stall-strip table covers %d of %d required strips.\n",Loaded,Expected); exit(1);
    }
    printf("Loaded signed CL limits for %d physical strips from: %s\n",Loaded,Path.c_str());
}

/*##############################################################################
#                                                                              #
#                                      LoadCaseFile                            #
#                                                                              #
##############################################################################*/

void LoadCaseFile(int ReadFlag)
{

    int i, j, k, NumberOfControlSurfaces, Done, Dir, Surface;
    double x,y,z, DumDouble, HingeVec[3], RotAngle, DeltaHeight;
    double Value, MassFlow, Velocity, DeltaCp;
    FILE *case_file;
    char file_name_w_ext[MAX_CHAR_SIZE], DumChar[MAX_CHAR_SIZE], DumChar2[MAX_CHAR_SIZE], Comma[MAX_CHAR_SIZE], *Next;
    QUAT Quat, InvQuat, Vec;

    // Delimiters
    
    snprintf(Comma,sizeof(Comma)*sizeof(char),",");

    // Open the case file

    if ( ReadFlag ) {
       
       snprintf(file_name_w_ext,sizeof(file_name_w_ext)*sizeof(char),"%s.vspaero",FileName);
   
       if ( (case_file = fopen(file_name_w_ext,"r")) == NULL ) {
   
          printf("Could not open the file: %s for input! \n",file_name_w_ext);
   
          exit(1);
   
       }
       
    }
    
    else {
              
       case_file = NULL;

    }
    
    Sref_                          = 1.0;
    Cref_                          = 1.0;  
    Bref_                          = 1.0; 
    Xcg_                           = 0.0;
    Ycg_                           = 0.0;
    Zcg_                           = 0.0;
    Mach_                          = 0.3;
    AoA_                           = 5.0;
    Beta_                          = 0.0;
    Vinf_                          = 100.;
    Vref_                          = 100.;
    Machref_                       = 0.3;
    Rho_                           = 0.002377;
    ReCref_                        = 10000000.;
    Clo2D_                         = 0.;    
    CLMax2D_                       = 1.;
    FarDist_                       = -1.;
    NumberOfWakeNodes_             = -1;
    WakeIterations_                = 3;
    ForwardGMRESConvergenceFactor_ = 1.;
    NonLinearConvergenceFactor_    = 1.;

    if ( SearchForFloatVariable(case_file, "Sref", Sref_) ) printf("Setting Sref to: %f \n",Sref_);
    if ( SearchForFloatVariable(case_file, "Cref", Cref_) ) printf("Setting Cref to: %f \n",Cref_);
    if ( SearchForFloatVariable(case_file, "Bref", Bref_) ) printf("Setting Bref to: %f \n",Bref_);
    if ( SearchForFloatVariable(case_file, "X_cg", Xcg_ ) ) printf("Setting X_cg to: %f \n",Xcg_);
    if ( SearchForFloatVariable(case_file, "Y_cg", Ycg_ ) ) printf("Setting Y_cg to: %f \n",Ycg_);
    if ( SearchForFloatVariable(case_file, "Z_cg", Zcg_ ) ) printf("Setting Z_cg to: %f \n",Zcg_);

    // Load in Mach list

    if ( !SearchForFloatVariableList(case_file, "Mach", MachList_, NumberOfMachs_) ) { if ( case_file != NULL ) { printf("Did not find an Mach list! \n");fflush(NULL); }; };
       
    if ( case_file != NULL ) { printf("Number of Machs: %d \n",NumberOfMachs_); };
    
    for ( i = 1 ; i <= NumberOfMachs_ ; i++ ) {
       
       if ( case_file != NULL ) { printf("Mach: %lf \n",MachList_[i]); };
       
    }
    
    Mach_ = MachList_[1];

    // Load in AoA list

    if ( !SearchForFloatVariableList(case_file, "AoA", AoAList_, NumberOfAoAs_) ) { if ( case_file != NULL ) printf("Did not find an AoA list! \n");fflush(NULL); };
       
    if ( case_file != NULL ) { printf("Number of AoAs: %d \n",NumberOfAoAs_); }
    
    for ( i = 1 ; i <= NumberOfAoAs_ ; i++ ) {
       
       if ( case_file != NULL ) printf("AoA: %lf \n",AoAList_[i]);
       
    }
    
    AoA_ = AoAList_[1];
 
    // Load in Beta list

    if ( !SearchForFloatVariableList(case_file, "Beta", BetaList_, NumberOfBetas_) ) { if ( case_file != NULL ) printf("Did not find an Beta list! \n");fflush(NULL); };
       
    if ( case_file != NULL ) { printf("Number of Betas: %d \n",NumberOfBetas_); };
    
    for ( i = 1 ; i <= NumberOfBetas_ ; i++ ) {
       
       if ( case_file != NULL ) printf("Beta: %lf \n",BetaList_[i]);
       
    }
    
    Beta_ = BetaList_[1];

    // Load in ReCref list

    if ( !SearchForFloatVariableList(case_file, "ReCref", ReCrefList_, NumberOfReCrefs_) ) { if ( case_file != NULL ) printf("Did not find an ReCref list! \n");fflush(NULL); };
       
    if ( case_file != NULL ) { printf("Number of ReCs: %d \n",NumberOfReCrefs_); };
    
    for ( i = 1 ; i <= NumberOfReCrefs_ ; i++ ) {
       
       if ( case_file != NULL )  printf("ReC: %lf \n",ReCrefList_[i]); 
       
    }
    
    ReCref_ = ReCrefList_[1];
                 
    // Search for Vinf
    
    if ( SearchForFloatVariable(case_file, "Vinf", Vinf_) ) { if ( case_file != NULL )  printf("Setting Vinf to: %f \n",Vinf_); };
    
    Vref_ = Vinf_;
 
    // Search for Vref and Machref
    
    if ( SearchForFloatVariable(case_file, "Vref", Vref_) ) {
       
       if ( case_file != NULL ) printf("Setting Vref to: %f \n",Vref_);
       
       if ( SearchForFloatVariable(case_file, "Mref", Machref_) ) {
          
          if ( case_file != NULL ) printf("Setting Mref to: %f \n",Machref_);
          
       }
       
       else if ( case_file != NULL ) {
 
          printf("Mref must be defined if Vref is defined \n");
          fflush(NULL);
          exit(1);
          
       }
       
    }
    
    // Search for Rho
    
    if ( SearchForFloatVariable(case_file, "Rho", Rho_) ) if ( case_file != NULL ) { printf("Setting Rho to: %f \n",Rho_); };

    // Search for stall model setting
    
    if ( SearchForIntegerVariable(case_file, "StallModel", StallModelIsOn_) ) if ( case_file != NULL ) { printf("Setting StallModel to: %d \n",StallModelIsOn_); };
    
    // Search for Clo2D
    
    if ( SearchForFloatVariable(case_file, "Clo2D", Clo2D_) ) if ( case_file != NULL ) {  printf("Setting Clo2D to: %f \n",Clo2D_); };
    
    // Search for CLMax2D_
    
    if ( SearchForFloatVariable(case_file, "CLMax2D", CLMax2D_) ) if ( case_file != NULL ) {  printf("Setting CLMax2D to: %f \n",CLMax2D_); };
        
    // Search for Symmetry setting
    
    if ( SearchForIntegerVariable(case_file, "Symmetry", Symmetry_) ) if ( case_file != NULL ) { printf("Setting Symmetry to: %d \n",Symmetry_); };

    // Search for freeze multipole setting
    
    if ( SearchForIntegerVariable(case_file, "FreezeMultiPoleAtIteration", FreezeMultiPoleAtIteration_) ) if ( case_file != NULL ) { printf("Setting FreezeMultiPoleAtIteration to: %d \n",FreezeMultiPoleAtIteration_); };
         
    if ( FreezeMultiPoleAtIteration_ >= 0 ) VSPAERO().FreezeMultiPoleAtIteration() = FreezeMultiPoleAtIteration_;

    // Search for freeze wake setting
    
    if ( SearchForIntegerVariable(case_file, "FreezeWakeAtIteration", FreezeWakeAtIteration_) ) if ( case_file != NULL ) { printf("Setting FreezeWakeAtIteration to: %d \n",FreezeWakeAtIteration_); };
         
    if ( FreezeWakeAtIteration_ >= 0 ) VSPAERO().FreezeWakeAtIteration() = FreezeWakeAtIteration_;
    
    // Search for freeze wake root vortices setting
    
    if ( SearchForIntegerVariable(case_file, "FreezeWakeRootVortices", FreezeWakeRootVortices_) ) if ( case_file != NULL ) { printf("Setting FreezeWakeRootVortices to: %d \n",FreezeWakeRootVortices_); };
    
    if ( FreezeWakeRootVortices_ >= 0 ) VSPAERO().FreezeWakeRootVortices() = FreezeWakeRootVortices_;

    // Search for implicit solve
    
    if ( SearchForIntegerVariable(case_file, "ImplicitWake", ImplicitWake_) ) if ( case_file != NULL ) { printf("Setting ImplicitWake to: %d \n",ImplicitWake_); }

    // Search for implicit solve
    
    if ( SearchForIntegerVariable(case_file, "ImplicitWakeStartIteration", ImplicitWakeStartIteration_) ) if ( case_file != NULL ) { printf("Setting ImplicitWakeStartIteration_ to: %d \n",ImplicitWake_); };


    // Search for FarDist
    
    FarDist_ = 0.;
    
    if ( SearchForFloatVariable(case_file, "FarDist", FarDist_) ) printf("Setting FarDist to: %f \n",FarDist_);
    
    if ( FarDist_ > 0. ) SetFarDist_ = 1;
    
    // Search for NumWakeNodes
    
    if ( SearchForIntegerVariable(case_file, "NumWakeNodes", NumberOfWakeNodes_) ) if ( case_file != NULL ) { printf("Setting NumWakeNodes to: %d \n",NumberOfWakeNodes_); };
    
    // Search for WakeIters
    
    if ( SearchForIntegerVariable(case_file, "WakeIters", WakeIterations_) ) if ( case_file != NULL ) { printf("Setting WakeIters to: %d \n",WakeIterations_); };
            
    // Search for wake relaxation factor
    
    WakeRelax_ = -1.;
    
    if ( SearchForFloatVariable(case_file, "WakeRelax", WakeRelax_) ) if ( case_file != NULL ) { printf("Setting WakeRelax to: %f \n",WakeRelax_); };
  
    if ( WakeRelax_ >= 0. ) VSPAERO().WakeRelax() = WakeRelax_;
   
    // Search for Forward GMRES residual scale factor
    
    ForwardGMRESConvergenceFactor_ = 1.;
    
    if ( SearchForFloatVariable(case_file, "ForwardGMRESConvergenceFactor", ForwardGMRESConvergenceFactor_) ) if ( case_file != NULL ) { printf("Setting ForwardGMRESConvergenceFactor to: %e \n",ForwardGMRESConvergenceFactor_); };
              
    VSPAERO().ForwardGMRESConvergenceFactor() = ForwardGMRESConvergenceFactor_;

    // Search for Adjoint GMRES residual scale factor
    
    AdjointGMRESConvergenceFactor_ = 1.;
    
    if ( SearchForFloatVariable(case_file, "AdjointGMRESConvergenceFactor", AdjointGMRESConvergenceFactor_) ) if ( case_file != NULL ) { printf("Setting AdjointGMRESConvergenceFactor_ to: %e \n",AdjointGMRESConvergenceFactor_); };
              
    VSPAERO().AdjointGMRESConvergenceFactor() = AdjointGMRESConvergenceFactor_;
    
    // Search for Solver residual scale factor
    
    NonLinearConvergenceFactor_ = 1.;
    
    if ( SearchForFloatVariable(case_file, "NonLinearConvergenceFactor", NonLinearConvergenceFactor_) ) if ( case_file != NULL ) { printf("Setting NonLinearConvergenceFactor to: %e \n",NonLinearConvergenceFactor_); };
              
    VSPAERO().NonLinearConvergenceFactor() = NonLinearConvergenceFactor_;
         
    // Search for coresize factor
    
    CoreSizeFactor_ = -1.;
    
    if ( SearchForFloatVariable(case_file, "CoreSizeFactor", CoreSizeFactor_) ) if ( case_file != NULL ) { printf("Setting CoreSizeFactor to: %f \n",CoreSizeFactor_); };
    
    if ( CoreSizeFactor_ > 0. ) VSPAERO().CoreSizeFactor() = CoreSizeFactor_;
    
    // Search for user specified cut off factor
    
    UserSpecifiedCutOffFactor_ = -1.;
    
    if ( SearchForFloatVariable(case_file, "CutOffFactor", UserSpecifiedCutOffFactor_) ) if ( case_file != NULL ) { printf("Setting CutOffFactor to: %f \n",UserSpecifiedCutOffFactor_); };
    
    if ( UserSpecifiedCutOffFactor_ > 0. ) VSPAERO().UserSpecifiedCutOffFactor() = UserSpecifiedCutOffFactor_;
    
    // Search for Faraway factor
    
    FarAway_ = -1.;
    
    if ( SearchForFloatVariable(case_file, "FarAway", FarAway_) ) if ( case_file != NULL ) { printf("Setting multipole FarAway factor to: %f \n",FarAway_); };
    
    if ( FarAway_ > 0. ) VSPAERO().FarAway() = FarAway_;
    
    // Search for preconditioner update flag
    
    UpdateMatrixPreconditioner_ = 0;
    
    if ( SearchForIntegerVariable(case_file, "UpdateMatrixPreconditioner", UpdateMatrixPreconditioner_) ) if ( case_file != NULL ) { printf("Setting UpdateMatrixPreconditioner flag to: %d \n",UpdateMatrixPreconditioner_); };

    VSPAERO().UpdateMatrixPreconditioner() = UpdateMatrixPreconditioner_;
        
    // Search for wake node preconditioner flag
    
    UseWakeNodeMatrixPreconditioner_ = 0;
    
    if ( SearchForIntegerVariable(case_file, "UseWakeNodeMatrixPreconditioner", UseWakeNodeMatrixPreconditioner_) ) if ( case_file != NULL ) { printf("Setting UseWakeNodeMatrixPreconditioner flag to: %d \n",UseWakeNodeMatrixPreconditioner_); };
    
    VSPAERO().UseWakeNodeMatrixPreconditioner() = UseWakeNodeMatrixPreconditioner_;

    // Search for quad tree buffer levels
        
    if ( SearchForIntegerVariable(case_file, "QuadTreeBufferLevels", QuadTreeBufferLevels_) ) if ( case_file != NULL ) { printf("Setting QuadTreeBufferLevels_ flag to: %d \n",QuadTreeBufferLevels_); };
    
    VSPAERO().QuadTreeBufferLevels() = QuadTreeBufferLevels_;
    
    // Search for restart from previous solve option
    
    if ( SearchForIntegerVariable(case_file, "RestartFromPreviousSolve", RestartFromPreviousSolve_) ) if ( case_file != NULL ) { printf("Setting RestartFromPreviousSolve flag to: %d \n",RestartFromPreviousSolve_); };
            
    // Search for adjoint force type
    
    if ( SearchForIntegerVariable(case_file, "AdjointSolutionForceType", AdjointSolutionForceType_) ) if ( case_file != NULL ) { printf("Setting AdjointSolutionForceType to: %d \n",AdjointSolutionForceType_); };
       
    VSPAERO().AdjointSolutionForceType() = AdjointSolutionForceType_;
         
    // Search fir adjoint force and moment case list

    NumberOfAdjointForceAndMomentCases_ = 0;
    
    if ( SearchForIntVariableList(case_file, "AdjointSolveForThisForceMomentCase", AdjointSolveForThisForceMomentCase_, NumberOfAdjointForceAndMomentCases_) ) if ( case_file != NULL ) { printf("Found AdjointSolveForThisForceMomentCase list... \n");fflush(NULL); };
       
    if ( case_file != NULL ) printf("Number of NumberOfAdjointForceAndMomentCases_: %d \n",NumberOfAdjointForceAndMomentCases_);
    
    if ( NumberOfAdjointForceAndMomentCases_ != 0 && NumberOfAdjointForceAndMomentCases_ != 6 && case_file != NULL ) {
       
       printf("Error! User must supply full list of adjoint cases to perform! \n");
       fflush(NULL);exit(1);
       
    }
    
    for ( i = 1 ; i <= NumberOfAdjointForceAndMomentCases_ ; i++ ) {
       
       if ( case_file != NULL ) { printf("AdjointSolveForThisForceMomentCase_[%d]: %d \n",i,AdjointSolveForThisForceMomentCase_[i]); };
       
    }
    
    if ( NumberOfAdjointForceAndMomentCases_ == 6 ) {
       
       for ( i = 1 ; i <= NumberOfAdjointForceAndMomentCases_ ; i++ ) {
          
          VSPAERO().DoAdjointSolveForThisForceMomentCase(i) = AdjointSolveForThisForceMomentCase_[i];
          
       }
       
    }
    
    // Search for adjoint component settings
    
    NumberOfAdjointComponentListSettings_ = 0;
    
    if ( SearchForIntVariableList(case_file, "AdjointComponentList", UserAdjointComponentList_, NumberOfAdjointComponentListSettings_) ) if ( case_file != NULL ) { printf("Found UserAdjointComponentList list... \n");fflush(NULL); };
       
    if ( case_file != NULL ) { printf("Number of NumberOfAdjointComponentListSettings_: %d \n",NumberOfAdjointComponentListSettings_); };
           
    if ( NumberOfAdjointComponentListSettings_ != 0 ) {

       for ( i = 1 ; i <= NumberOfAdjointComponentListSettings_ ; i++ ) {
          
          if ( case_file != NULL ) printf("UserAdjointComponentList(%d): %d \n",i,UserAdjointComponentList_[i]);
          
       }
       
    }   
     
    // Search for FEM 2D file output flag
    
    Write2DFEMFile_ = 0;
    
    if ( SearchForIntegerVariable(case_file, "Write2DFEMFile", Write2DFEMFile_) ) if ( case_file != NULL ) { printf("Setting Write2DFEMFile to: %d \n",Write2DFEMFile_); };
    
    VSPAERO().Write2DFEMFile() = Write2DFEMFile_;
        
    // Search for Tecplot file output flag
    
    WriteTecplotFile_ = 0;
    
    if ( SearchForIntegerVariable(case_file, "WriteTecplotFile", WriteTecplotFile_) ) if ( case_file != NULL ) {  printf("Setting WriteTecplotFile to: %d \n",WriteTecplotFile_); };
    
    VSPAERO().WriteTecplotFile() = WriteTecplotFile_;    
    
    // Check for zero wake iteration case... so just frozen wake

    if ( WakeIterations_ == 0 ) {

       VSPAERO().GMRESTightConvergence() = 1;
       
       FreezeWakeAtIteration_ = 0;
       
       ForwardGMRESConvergenceFactor_ = MIN(1., ForwardGMRESConvergenceFactor_);

       VSPAERO().ForwardGMRESConvergenceFactor() = ForwardGMRESConvergenceFactor_;
       
       VSPAERO().FreezeWakeAtIteration() = FreezeWakeAtIteration_;
    
       
    }
    
    // Optimization flags

    if ( SearchForIntegerVariable(case_file, "OptimizationNumberOfIterations", OptimizationNumberOfIterations_) ) if ( case_file != NULL ) { printf("Setting OptimizationNumberOfIterations to: %d \n",OptimizationNumberOfIterations_); };

    if ( SearchForIntegerVariable(case_file, "OptimizationNumber1DSearchSteps", OptimizationNumber1DSearchSteps_) ) if ( case_file != NULL ) { printf("Setting OptimizationNumber1DSearchSteps to: %d \n",OptimizationNumber1DSearchSteps_); };


    if ( SearchForIntegerVariable(case_file, "OptimizationUsingWakeForces", OptimizationUsingWakeForces_) ) if ( case_file != NULL ) { printf("Setting OptimizationUsingWakeForces flag to: %d \n",OptimizationUsingWakeForces_); };

    if ( SearchForIntegerVariable(case_file, "OptimizationUpdateGeometryGradients", OptimizationUpdateGeometryGradients_) ) if ( case_file != NULL ) { printf("Setting OptimizationUpdateGeometryGradients flag to: %d \n",OptimizationUpdateGeometryGradients_); };
            
    if ( SearchForFloatVariable(case_file, "OptimizationGradientReduction", OptimizationGradientReduction_) ) if ( case_file != NULL ) { printf("Setting OptimizationGradientReduction to: %f \n",OptimizationGradientReduction_); };

    if ( SearchForFloatVariable(case_file, "OptimizationFunctionReduction", OptimizationFunctionReduction_) ) if ( case_file != NULL ) { printf("Setting OptimizationFunctionReduction to: %f \n",OptimizationFunctionReduction_); };

    if ( SearchForIntegerVariable(case_file, "OptimizationMethod", OptimizationMethod_) ) if ( case_file != NULL ) { printf("Setting OptimizationMethod flag to: %d \n",OptimizationMethod_); };

    if ( SearchForFloatVariable(case_file, "Optimization_CL_Weight", Optimization_CL_Weight_) ) if ( case_file != NULL ) { printf("Setting Optimization_CL_Weight to: %f \n",Optimization_CL_Weight_); };
    if ( SearchForFloatVariable(case_file, "Optimization_CD_Weight", Optimization_CD_Weight_) ) if ( case_file != NULL ) { printf("Setting Optimization_CD_Weight to: %f \n",Optimization_CD_Weight_); };
    if ( SearchForFloatVariable(case_file, "Optimization_CS_Weight", Optimization_CS_Weight_) ) if ( case_file != NULL ) { printf("Setting Optimization_CS_Weight to: %f \n",Optimization_CS_Weight_); };
   
    if ( SearchForFloatVariable(case_file, "Optimization_CML_Weight", Optimization_CML_Weight_) ) if ( case_file != NULL ) { printf("Setting Optimization_CML_Weight to: %f \n",Optimization_CML_Weight_); };
    if ( SearchForFloatVariable(case_file, "Optimization_CMM_Weight", Optimization_CMM_Weight_) ) if ( case_file != NULL ) { printf("Setting Optimization_CMM_Weight to: %f \n",Optimization_CMM_Weight_); };
    if ( SearchForFloatVariable(case_file, "Optimization_CMN_Weight", Optimization_CMN_Weight_) ) if ( case_file != NULL ) { printf("Setting Optimization_CMN_Weight to: %f \n",Optimization_CMN_Weight_); };


    if ( SearchForFloatVariable(case_file, "Optimization_CL_Required", Optimization_CL_Required_) ) if ( case_file != NULL ) { printf("Setting Optimization_CL_Required to: %f \n",Optimization_CL_Required_); };
    if ( SearchForFloatVariable(case_file, "Optimization_CD_Required", Optimization_CD_Required_) ) if ( case_file != NULL ) { printf("Setting Optimization_CD_Required to: %f \n",Optimization_CD_Required_); };
    if ( SearchForFloatVariable(case_file, "Optimization_CS_Required", Optimization_CS_Required_) ) if ( case_file != NULL ) { printf("Setting Optimization_CS_Required to: %f \n",Optimization_CS_Required_); };

    if ( SearchForFloatVariable(case_file, "Optimization_CML_Required", Optimization_CML_Required_) ) if ( case_file != NULL ) { printf("Setting Optimization_CML_Required to: %f \n",Optimization_CML_Required_); };
    if ( SearchForFloatVariable(case_file, "Optimization_CMM_Required", Optimization_CMM_Required_) ) if ( case_file != NULL ) { printf("Setting Optimization_CMM_Required to: %f \n",Optimization_CMM_Required_); };
    if ( SearchForFloatVariable(case_file, "Optimization_CMN_Required", Optimization_CMN_Required_) ) if ( case_file != NULL ) { printf("Setting Optimization_CMN_Required to: %f \n",Optimization_CMN_Required_); };

    // Search for trim flags

    if ( SearchForIntegerVariable(case_file, "TrimNumberOfIterations", TrimNumberOfIterations_) ) if ( case_file != NULL ) { printf("Setting TrimNumberOfIterations flag to: %d \n",TrimNumberOfIterations_); };

    if ( SearchForFloatVariable(case_file, "TrimCLRequired", TrimCLRequired_) ) if ( case_file != NULL ) { printf("Setting TrimCLRequired to: %f \n",TrimCLRequired_); };
    if ( SearchForFloatVariable(case_file, "TrimTolerance", TrimTolerance_) ) if ( case_file != NULL ) { printf("Setting TrimTolerance to: %f \n",TrimTolerance_); };
    
    // We were just creating an input list of variables ... so quit
        
    if ( case_file == NULL ) { fflush(NULL); exit(1); };
     
    printf("Sref            = %lf \n",Sref_);
    printf("Cref            = %lf \n",Cref_);
    printf("Bref            = %lf \n",Bref_);
    printf("X_cg            = %lf \n",Xcg_);
    printf("Y_cg            = %lf \n",Ycg_);
    printf("Z_cg            = %lf \n",Zcg_);
    printf("Mach            = "); { for ( i = 1 ; i < NumberOfMachs_ ; i++ ) { printf("%f, ",MachList_[i]); }; printf("%f \n",MachList_[NumberOfMachs_]); };
    printf("AoA             = "); { for ( i = 1 ; i < NumberOfAoAs_  ; i++ ) { printf("%f, ", AoAList_[i]); }; printf("%f \n", AoAList_[NumberOfAoAs_ ]); };
    printf("Beta            = "); { for ( i = 1 ; i < NumberOfBetas_ ; i++ ) { printf("%f, ",BetaList_[i]); }; printf("%f \n",BetaList_[NumberOfBetas_]); };
    printf("Vinf            = %lf \n",Vinf_);
    printf("Vref            = %lf \n",Vref_);
    printf("Rho             = %lf \n",Rho_);
    printf("ReCref          = "); { for ( i = 1 ; i < NumberOfReCrefs_ ; i++ ) { printf("%f, ",ReCrefList_[i]); }; printf("%f \n",ReCrefList_[NumberOfReCrefs_]); };
    
    printf("StallModel      = %d  \n",StallModelIsOn_);
    printf("Clo2D           = %lf \n",Clo2D_);    
    printf("CLMax2D_        = %lf \n",CLMax2D_);    
    
    printf("Symmetry        = %d  \n",Symmetry_);
    printf("FarDist         = %lf \n",FarDist_);
    printf("NumWakeNodes    = %d  \n",NumberOfWakeNodes_);
    printf("WakeIters       = %d  \n",WakeIterations_);

    VSPAERO().Sref() = Sref_;
    VSPAERO().Cref() = Cref_;
    VSPAERO().Bref() = Bref_;

    VSPAERO().Xcg() = Xcg_;
    VSPAERO().Ycg() = Ycg_;
    VSPAERO().Zcg() = Zcg_;
    
    VSPAERO().Mach() = Mach_;
    VSPAERO().AngleOfAttack() = AoA_ * TORAD;
    VSPAERO().AngleOfBeta() = Beta_ * TORAD;
    
    VSPAERO().Vinf() = Vinf_;
    
    VSPAERO().Vref() = Vref_;
    
    VSPAERO().Machref() = Machref_;
    
    VSPAERO().Density() = Rho_;
    
    VSPAERO().ReCref() = ReCref_;
    
    VSPAERO().Clo2D() = Clo2D_;
        
    VSPAERO().Clmax_2d() = CLMax2D_;
    
    VSPAERO().StallModelIsOn() = StallModelIsOn_;

    VSPAERO().WakeIterations() = WakeIterations_;
    
    VSPAERO().RotationalRate_p() = 0.0;
    VSPAERO().RotationalRate_q() = 0.0;
    VSPAERO().RotationalRate_r() = 0.0;    

    VSPAERO().DoSymmetryPlaneSolve() = Symmetry_;
        
    // Load in the control surface data
    
    rewind(case_file);
    
    NumberOfControlGroups_ = 0;

    while ( fgets(DumChar,MAX_CHAR_SIZE,case_file) != NULL ) {

       if ( strstr(DumChar,"NumberOfControlGroups") != NULL ) {
          
          sscanf(DumChar,"NumberOfControlGroups = %d \n",&NumberOfControlGroups_);

          printf( "NumberOfControlGroups = %d \n", NumberOfControlGroups_ );

          if ( NumberOfControlGroups_ < 0 ) {

              printf( "INVALID NumberOfControlGroups: %d\n", NumberOfControlGroups_ );

              exit( 1 );

          }

          ControlSurfaceGroup_ = new CONTROL_SURFACE_GROUP[NumberOfControlGroups_ + 1];
          
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) {
             
             // Control groupname
             
             fgets( ControlSurfaceGroup_[i].Name(), 200, case_file );
             
             ControlSurfaceGroup_[i].Name()[strcspn(ControlSurfaceGroup_[i].Name(), "\n")] = 0;
             
             printf("ControlSurfaceGroup_[%d].Name(): %s \n",i,ControlSurfaceGroup_[i].Name());
             
             // List of control surfaces in this group
             
             fgets(DumChar,300,case_file);
        
             // Determine the number of control surfaces in the group
         
             if ( strstr(DumChar,Comma) == NULL ) {
         
                NumberOfControlSurfaces = 1;
                
                ControlSurfaceGroup_[i].SizeList(NumberOfControlSurfaces);

                printf( "There is %d control surface in group: %d \n", NumberOfControlSurfaces, i );
                
                DumChar[strcspn(DumChar, "\n")] = 0;
                
                snprintf(ControlSurfaceGroup_[i].ControlSurface_Name(1),MAX_CHAR_SIZE*sizeof(char),"%s",DumChar);
                
                printf("Control Surface(1): %s___ \n",ControlSurfaceGroup_[i].ControlSurface_Name(1));
                
                // Read in the control surface direction
                
                fgets(DumChar,MAX_CHAR_SIZE,case_file);
                
                ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(1) = atof(DumChar);
                                                
                printf("Control surface(%d) direction: %f \n",NumberOfControlSurfaces,ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(1));
   
                //// Read in the control surface deflection
                //
                //fgets(DumChar,MAX_CHAR_SIZE,case_file);
                //
                //ControlSurfaceGroup_[i].ControlSurface_DeflectionAngle() = atof(DumChar);
                //
                //printf("Control surface(%d) deflection %f \n",NumberOfControlSurfaces,ControlSurfaceGroup_[i].ControlSurface_DeflectionAngle());
                // 
             }
             
             else {
                
                // Save a copy of Dumchar
                
                snprintf(DumChar2,sizeof(DumChar2)*sizeof(char),"%s",DumChar);
            
                // Figure out how many control surfaces are in the list
                
                Next = strtok(DumChar,Comma);
         
                NumberOfControlSurfaces = 1;
   
                while ( Next != NULL ) {
                   
                    Next = strtok(NULL,Comma);
                    
                    if ( Next != NULL ) {
                       
                       NumberOfControlSurfaces++;
                       
                    }
                    
                }
                
                // Size the control surface list
                
                ControlSurfaceGroup_[i].SizeList(NumberOfControlSurfaces);
                
                printf("There are %d control surfaces in group: %d \n",NumberOfControlSurfaces,i);
         
                // Reparse the list to get the actual control surface names
                
                snprintf(DumChar,sizeof(DumChar)*sizeof(char),"%s",DumChar2);
                
                Next = strtok(DumChar,Comma);
  
                NumberOfControlSurfaces = 1;
                
                snprintf(ControlSurfaceGroup_[i].ControlSurface_Name(NumberOfControlSurfaces),MAX_CHAR_SIZE*sizeof(char),"%s",Next);
                
                ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(NumberOfControlSurfaces) = 1;
                
                printf("Control surface(%d): %s \n",NumberOfControlSurfaces,ControlSurfaceGroup_[i].ControlSurface_Name(NumberOfControlSurfaces));
   
                while ( Next != NULL ) {
                   
                    Next = strtok(NULL,",\n");
         
                    if ( Next != NULL ) {
                       
                       NumberOfControlSurfaces++;

                       snprintf(ControlSurfaceGroup_[i].ControlSurface_Name(NumberOfControlSurfaces),MAX_CHAR_SIZE*sizeof(char),"%s", Next );
                
                       printf("Control surface(%d): %s \n",NumberOfControlSurfaces,ControlSurfaceGroup_[i].ControlSurface_Name(NumberOfControlSurfaces));
   
                    }
                    
                }
                
                // Now read in the control surface directions
                
                fgets(DumChar,MAX_CHAR_SIZE,case_file);
                
                Next = strtok(DumChar,Comma);
  
                NumberOfControlSurfaces = 1;
        
                ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(NumberOfControlSurfaces) = atof(Next);
                
                printf("Control surface(%d) direction: %f \n",NumberOfControlSurfaces,ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(NumberOfControlSurfaces));
   
                while ( Next != NULL ) {
                   
                    Next = strtok(NULL,Comma);
         
                    if ( Next != NULL ) {
                       
                       NumberOfControlSurfaces++;
                       
                       ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(NumberOfControlSurfaces) = atof(Next);
                
                       printf("Control surface(%d) direction %f \n",NumberOfControlSurfaces,ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(NumberOfControlSurfaces));
   
                    }
                    
                } 

             }

             // Finally, read in the control group deflection

             fscanf( case_file, "%lf\n", &(ControlSurfaceGroup_[i].ControlSurface_DeflectionAngle()) );

             printf( "Control group deflection angle: %f \n", ControlSurfaceGroup_[i].ControlSurface_DeflectionAngle() );

          }
          
       }
    
    }
          
    // Load in the rotor data
    
    rewind(case_file);
    
    NumberOfRotors_ = 0;
    
    Done = 0;
    
    while ( !Done && fgets(DumChar,MAX_CHAR_SIZE,case_file) != NULL ) {

       if ( strstr(DumChar,"NumberOfRotors") != NULL ) {
          
          sscanf(DumChar,"NumberOfRotors = %d \n",&NumberOfRotors_);
          
          printf("NumberOfRotors: %d \n",NumberOfRotors_);
          
          VSPAERO().SetNumberOfRotors(NumberOfRotors_);
          
          for ( i = 1 ; i <= NumberOfRotors_ ; i++ ) {
           
             fgets(DumChar,MAX_CHAR_SIZE,case_file); printf("%s",DumChar);
             fgets(DumChar,MAX_CHAR_SIZE,case_file); printf("%s",DumChar);
             
             printf("\nLoading data for rotor: %5d \n",i);
             
             VSPAERO().RotorDisk(i).Load_STP_Data(case_file);
             
          }
          
          Done = 1;
          
       }
       
    }
    
    // Adjust rotors for ground effects calculation

    if ( DoGroundEffectsAnalysis_ ) {
           
       RotAngle = AoAList_[1] * TORAD;
       
       DeltaHeight = HeightAboveGround_ - Zcg_;
       
       HingeVec[0] = 0.;
       HingeVec[1] = 1.;
       HingeVec[2] = 0.;
           
       Quat.FormRotationQuat(HingeVec,RotAngle);
   
       InvQuat = Quat;
      
       InvQuat.FormInverse();   

       for ( i = 1 ; i <= NumberOfRotors_ ; i++ ) {
          
          // Rotate rotors and shift in z
          
          x = VSPAERO().RotorDisk(i).XYZ(0);
          y = VSPAERO().RotorDisk(i).XYZ(1);
          z = VSPAERO().RotorDisk(i).XYZ(2);

          VSPAERO().RotorDisk(i).XYZ(0) = (x - Xcg_)*cos(RotAngle) - (z - Zcg_)*sin(RotAngle) + Xcg_;
          VSPAERO().RotorDisk(i).XYZ(1) = y;
          VSPAERO().RotorDisk(i).XYZ(2) = (x - Xcg_)*sin(RotAngle) + (z - Zcg_)*cos(RotAngle) + Zcg_ + DeltaHeight;    
     
          // Rotate rotors to align with free stream
          
          Vec(0) = VSPAERO().RotorDisk(i).Normal(0);
          Vec(1) = VSPAERO().RotorDisk(i).Normal(1);
          Vec(2) = VSPAERO().RotorDisk(i).Normal(2);
       
          Vec = Quat * Vec * InvQuat;
       
          VSPAERO().RotorDisk(i).Normal(0) = Vec(0);
          VSPAERO().RotorDisk(i).Normal(1) = Vec(1); 
          VSPAERO().RotorDisk(i).Normal(2) = Vec(2); 
          
       }
                    
    }
        
    // Load in the velocity survey data
    
    rewind(case_file);
    
    NumberofSurveyPoints_ = 0;
    
    Done = 0;
        
    while ( !Done && fgets(DumChar,MAX_CHAR_SIZE,case_file) != NULL ) {

       if ( strstr(DumChar,"NumberofSurveyPoints") != NULL ) {

          sscanf(DumChar,"NumberofSurveyPoints = %d \n",&NumberofSurveyPoints_);
          
          printf("NumberofSurveyPoints: %d \n",NumberofSurveyPoints_);
          
          VSPAERO().SetNumberOfSurveyPoints(NumberofSurveyPoints_);
          
          for ( i = 1 ; i <= NumberofSurveyPoints_ ; i++ ) {
             
             fscanf(case_file,"%d %lf %lf %lf \n",&j,&x,&y,&z);
             
             printf("Survey Point: %10d: %10.5f %10.5f %10.5f \n",i,x,y,z);
             
             VSPAERO().SurveyPointList(i).x() = x;
             VSPAERO().SurveyPointList(i).y() = y;
             VSPAERO().SurveyPointList(i).z() = z;
             
          }
       
       }
       
    }
    
    // Load in the quad tree survey planes
    
    rewind(case_file);
    
    NumberOfQuadTrees_ = 0;
    
    Done = 0;
        
    while ( !Done && fgets(DumChar,MAX_CHAR_SIZE,case_file) != NULL ) {

       if ( strstr(DumChar,"NumberOfQuadTrees") != NULL ) {

          sscanf(DumChar,"NumberOfQuadTrees = %d \n",&NumberOfQuadTrees_);
          
          printf("NumberOfQuadTrees: %d \n",NumberOfQuadTrees_);
          
          VSPAERO().SetNumberOfQuadTrees(NumberOfQuadTrees_);
          
          for ( i = 1 ; i <= NumberOfQuadTrees_ ; i++ ) {
             
             fscanf(case_file,"%d %d %lf \n",&j,&Dir,&Value);
             
             printf("QuadTree(%d): %10d: %10.5f \n",j,Dir,Value);
             
             VSPAERO().QuadTreeDirection(i) = Dir;
             VSPAERO().QuadTreeValue(i) = Value;
             
          }
       
       }
       
    }

    // Determine the number of inlets and nozzles
    
    rewind(case_file);
    
    NumberOfInlets_ = NumberOfNozzles_ = 0;

    Done = 0;
        
    while ( !Done && fgets(DumChar,MAX_CHAR_SIZE,case_file) != NULL ) {

       if ( strstr(DumChar,"NumberOfInlets") != NULL ) {

          sscanf(DumChar,"NumberOfInlets = %d \n",&NumberOfInlets_);
          
          printf("NumberOfInlets: %d \n",NumberOfInlets_);
	  
       }
       
    }
    
    rewind(case_file);
	  
    Done = 0;
        
    while ( !Done && fgets(DumChar,MAX_CHAR_SIZE,case_file) != NULL ) {

       if ( strstr(DumChar,"NumberOfNozzles") != NULL ) {

          sscanf(DumChar,"NumberOfNozzles = %d \n",&NumberOfNozzles_);
          
          printf("NumberOfNozzles: %d \n",NumberOfNozzles_);
	  
       }
       
    }
    
    VSPAERO().SetNumberOfEngineFaces(NumberOfInlets_ + NumberOfNozzles_);
    
    // Read in inlet data
    
    rewind(case_file);
    	      
    Done = 0;
        
    while ( !Done && fgets(DumChar,MAX_CHAR_SIZE,case_file) != NULL ) {

       if ( strstr(DumChar,"NumberOfInlets") != NULL ) {

          sscanf(DumChar,"NumberOfInlets = %d \n",&NumberOfInlets_);
          
          printf("NumberOfInlets: %d \n",NumberOfInlets_);
          
          for ( i = 1 ; i <= NumberOfInlets_ ; i++ ) {
             
             fscanf(case_file,"%d %d %lf \n",&j,&Surface,&MassFlow);

             printf("EngineFace(%d) with surface %10d and massflow of %10.5f is an inlet \n",j,Surface,-MassFlow);
                 
             VSPAERO().EngineFace(i).SurfaceType() = INLET_FACE;
             VSPAERO().EngineFace(i).SurfaceID() = Surface;
             VSPAERO().EngineFace(i).MassFlow() = MassFlow;
             
          }
       
       }
       
    }
      
    // Read in nozzle data
    
    rewind(case_file);
    	      
    Done = 0;
        
    while ( !Done && fgets(DumChar,MAX_CHAR_SIZE,case_file) != NULL ) {

       if ( strstr(DumChar,"NumberOfNozzles") != NULL ) {

          sscanf(DumChar,"NumberOfNozzles = %d \n",&NumberOfInlets_);
          
          printf("NumberOfNozzles: %d \n",NumberOfNozzles_);
          
          for ( i = 1 ; i <= NumberOfNozzles_ ; i++ ) {
	     
	          k = NumberOfInlets_ + i;
             
             fscanf(case_file,"%d %d %lf %lf \n",&j,&Surface,&Velocity,&DeltaCp);

	          fscanf(case_file,"%lf %lf %lf \n",&(VSPAERO().EngineFace(k).NozzleXYZ(0)),&(VSPAERO().EngineFace(k).NozzleXYZ(1)),&(VSPAERO().EngineFace(k).NozzleXYZ(2)));
	          fscanf(case_file,"%lf %lf %lf \n",&(VSPAERO().EngineFace(k).NozzleNormal(0)),&(VSPAERO().EngineFace(k).NozzleNormal(1)),&(VSPAERO().EngineFace(k).NozzleNormal(2)));	     
	          fscanf(case_file,"%lf \n",&(VSPAERO().EngineFace(i).NozzleRadius()));
                      
             printf("EngineFace(%d) with surface %10d and velocity of %10.5f is a nozzle \n",j,Surface,Velocity);
	          printf("Nozzle xyz: %f %f %f \n",VSPAERO().EngineFace(k).NozzleXYZ(0),VSPAERO().EngineFace(k).NozzleXYZ(1),VSPAERO().EngineFace(k).NozzleXYZ(2));
 	          printf("Nozzle normal: %f %f %f \n",VSPAERO().EngineFace(k).NozzleNormal(0),VSPAERO().EngineFace(k).NozzleNormal(1),VSPAERO().EngineFace(k).NozzleNormal(2));
	          printf("Nozzle radius: %f \n",VSPAERO().EngineFace(k).NozzleRadius());
         
             VSPAERO().EngineFace(k).SurfaceType() = NOZZLE_FACE;                
             VSPAERO().EngineFace(k).SurfaceID() = Surface;
             VSPAERO().EngineFace(k).NozzleVelocity() = Velocity;
             VSPAERO().EngineFace(k).NozzleDeltaCp() = DeltaCp;
             
          }
       
       }
       
    }
                
    // Look for number of output time steps for survey points
    
    rewind(case_file);
        
    Done = 0;
        
    while ( !Done && fgets(DumChar,MAX_CHAR_SIZE,case_file) != NULL ) {

       if ( strstr(DumChar,"NumberOfSurveyTimeSteps") != NULL ) {

          sscanf(DumChar,"NumberOfSurveyTimeSteps = %d \n",&NumberOfSurveyTimeSteps_);
          
          printf("NumberOfSurveyTimeSteps: %d \n",NumberOfSurveyTimeSteps_);
          
          VSPAERO().NumberOfSurveyTimeSteps() = NumberOfSurveyTimeSteps_;
          
          Done = 1;

       }
       
    }
        
    // Load in unsteady aero data
    
    rewind(case_file);
    
    Done = 0;

    if ( VSPAERO().TimeAnalysisType() == 0 ) {

        // Search for the number of time steps
            
        if ( SearchForIntegerVariable(case_file, "NumberOfTimeSteps", NumberOfTimeSteps_) ) printf("Setting NumberOfTimeSteps to: %d \n",NumberOfTimeSteps_);
        
        VSPAERO().NumberOfTimeSteps() = NumberOfTimeSteps_;
    
        // Search for the start of the time averaging time step
            
        if ( SearchForIntegerVariable(case_file, "StartAveragingTimeStep", StartAveragingTimeStep_) ) printf("Setting StartAveragingTimeStep to: %d \n",StartAveragingTimeStep_);
        
        VSPAERO().StartAveragingTimeStep() = StartAveragingTimeStep_;
    
        // Search for time step
            
        if ( SearchForFloatVariable(case_file, "TimeStep", TimeStep_) ) printf("Setting TimeStep_ to: %f \n",TimeStep_);
        
        VSPAERO().DeltaTime() = TimeStep_;

    }
        
    fclose(case_file);
    
}

/*##############################################################################
#                                                                              #
#                           SearchForIntegerVariable                           #
#                                                                              #
##############################################################################*/

int SearchForIntegerVariable(FILE *File, const char *VariableName, int &Value)
{
   
    int Found;
    char DumChar1[MAX_CHAR_SIZE], DumChar2[MAX_CHAR_SIZE], DumChar3[MAX_CHAR_SIZE], Space[MAX_CHAR_SIZE], *Next;
    
    if ( File == NULL ) {
       
       printf("%s ... Integer \n",VariableName);
    
       return 0;
          
    }
        
    snprintf(Space,sizeof(Space)*sizeof(char)," ");
    
    // Search file from the begining
    
    Found = 0;
    
    rewind(File);
        
    while ( fgets(DumChar1,MAX_CHAR_SIZE,File) != NULL && !Found ) {

       snprintf(DumChar2,sizeof(DumChar2)*sizeof(char),"%s",DumChar1);
   
       Next = strtok(DumChar1,Space); 

       if ( strcmp(Next,VariableName) == 0 ) {
          
          Found = 1;
 
          sscanf(DumChar2,"%s = %d \n",DumChar3,&Value);

       }
      
    }
        
    return Found; 

}

/*##############################################################################
#                                                                              #
#                           SearchForCharacterVariable                         #
#                                                                              #
##############################################################################*/

int SearchForCharacterVariable(FILE *File, const char *VariableName, char *Variable)
{

    int Found;
    char DumChar1[MAX_CHAR_SIZE], DumChar2[MAX_CHAR_SIZE], DumChar3[MAX_CHAR_SIZE], Space[MAX_CHAR_SIZE], *Next;
    
    if ( File == NULL ) {
       
       printf("%s ... character string\n",VariableName);
    
       return 0;
          
    }
        
    snprintf(Space,sizeof(Space)*sizeof(char)," ");
    
    // Search file from the begining
    
    Found = 0;
    
    rewind(File);
        
    while ( fgets(DumChar1,MAX_CHAR_SIZE,File) != NULL && !Found ) {

       snprintf(DumChar2,sizeof(DumChar2)*sizeof(char),"%s",DumChar1);
   
       Next = strtok(DumChar1,Space); 

       if ( strcmp(Next,VariableName) == 0 ) {
          
          Found = 1;
 
          sscanf(DumChar2,"%s = %s \n",DumChar3,Variable);

       }
      
    }
        
    return Found; 

}

/*##############################################################################
#                                                                              #
#                           SearchForFloatVariable                             #
#                                                                              #
##############################################################################*/

int SearchForFloatVariable(FILE *File, const char *VariableName, double &Value)
{

    int Found;
    char DumChar1[MAX_CHAR_SIZE], DumChar2[MAX_CHAR_SIZE], DumChar3[MAX_CHAR_SIZE], Space[MAX_CHAR_SIZE], *Next;
    
    if ( File == NULL ) {
       
       printf("%s ... Float \n",VariableName);
    
       return 0;
          
    }
        
    snprintf(Space,sizeof(Space)*sizeof(char)," ");
    
    // Search file from the begining
    
    Found = 0;
    
    rewind(File);
        
    while ( fgets(DumChar1,MAX_CHAR_SIZE,File) != NULL && !Found ) {

       snprintf(DumChar2,sizeof(DumChar2)*sizeof(char),"%s",DumChar1);
   
       Next = strtok(DumChar1,Space); 

       if ( strcmp(Next,VariableName) == 0 ) {
          
          Found = 1;
 
          sscanf(DumChar2,"%s = %lf \n",DumChar3,&Value);

       }
      
    }
        
    return Found; 

}

/*##############################################################################
#                                                                              #
#                           SearchForFloatVariableList                         #
#                                                                              #
##############################################################################*/

int SearchForFloatVariableList(FILE *File, const char *VariableName, double *Value, int &NumberOfEntries)
{
   
    int Found;
    double DumDouble;
    char DumChar1[MAX_CHAR_SIZE], DumChar2[MAX_CHAR_SIZE], Space[MAX_CHAR_SIZE], Comma[MAX_CHAR_SIZE], *Next;

    if ( File == NULL ) {
       
       printf("%s ... Float list \n",VariableName);
    
       return 0;
          
    }
    
    // Delimiters

    snprintf(Space,sizeof(Space)*sizeof(char)," ");
   
    snprintf(Comma,sizeof(Comma)*sizeof(char),",");
    
    // Search file from the begining
    
    Found = 0;
    
    rewind(File);
        
    while ( fgets(DumChar2,MAX_CHAR_SIZE,File) != NULL && !Found ) {

       snprintf(DumChar1,sizeof(DumChar1)*sizeof(char),"%s",DumChar2);

       Next = strtok(DumChar2,Space); 

       if ( strcmp(Next,VariableName) == 0 ) {
          
          Found = 1;
 
       }
      
    }

    // If we found it, then we need to parse the line

    if ( Found ) {

       // There's just one entry
       
       if ( strstr(DumChar1,Comma) == NULL ) {
   
          sscanf(DumChar1,"%s = %lf \n",DumChar2,&DumDouble);
          
          NumberOfEntries = 1;

          Value[1] = DumDouble; 

       }
       
       // There's a list
       
       else {
   
          Next = strtok(DumChar1,Comma);
          
          sscanf(DumChar1,"%s = %lf \n",DumChar2,&DumDouble);

          Value[1] = DumDouble;
          
          NumberOfEntries = 1;

          while ( Next != NULL ) {
             
              Next = strtok(NULL,Comma);
              
              if ( Next != NULL ) {
                 
                 DumDouble = atof(Next);

                 Value[++NumberOfEntries] = DumDouble;
       
              }
              
          }

       }  
       
    }

    return Found; 

}

/*##############################################################################
#                                                                              #
#                           SearchForIntVariableList                           #
#                                                                              #
##############################################################################*/

int SearchForIntVariableList(FILE *File, const char *VariableName, int *Value, int &NumberOfEntries)
{
   
    int Found, DumInt;
    char DumChar1[MAX_CHAR_SIZE], DumChar2[MAX_CHAR_SIZE], Space[MAX_CHAR_SIZE], Comma[MAX_CHAR_SIZE], *Next;

    if ( File == NULL ) {
       
       printf("%s ... Integer list \n",VariableName);
    
       return 0;
          
    }
    
    // Delimiters

    snprintf(Space,sizeof(Space)*sizeof(char)," ");
   
    snprintf(Comma,sizeof(Comma)*sizeof(char),",");
    
    // Search file from the begining
    
    Found = 0;
    
    rewind(File);
        
    while ( fgets(DumChar2,MAX_CHAR_SIZE,File) != NULL && !Found ) {

       snprintf(DumChar1,sizeof(DumChar1)*sizeof(char),"%s",DumChar2);

       Next = strtok(DumChar2,Space); 

       if ( strcmp(Next,VariableName) == 0 ) {
          
          Found = 1;
 
       }
      
    }

    // If we found it, then we need to parse the line

    if ( Found ) {

       // There's just one entry
       
       if ( strstr(DumChar1,Comma) == NULL ) {
   
          sscanf(DumChar1,"%s = %d \n",DumChar2,&DumInt);
          
          NumberOfEntries = 1;

          Value[1] = DumInt; 

       }
       
       // There's a list
       
       else {
   
          Next = strtok(DumChar1,Comma);
          
          sscanf(DumChar1,"%s = %d \n",DumChar2,&DumInt);

          Value[1] = DumInt;
          
          NumberOfEntries = 1;

          while ( Next != NULL ) {
             
              Next = strtok(NULL,Comma);
              
              if ( Next != NULL ) {
                 
                 DumInt = atoi(Next);

                 Value[++NumberOfEntries] = DumInt;
       
              }
              
          }

       }  
       
    }

    return Found; 

}

/*##############################################################################
#                                                                              #
#                           ApplyControlDeflections                            #
#                                                                              #
##############################################################################*/

void ApplyControlDeflections()
{
    int i, j, k, Found;

    // Set control surface deflections
 
    Found = 0;
 
    // Start from zero so a surface in several groups gets the sum of their deflections

    for ( k = 1 ; k <= VSPAERO().VSPGeom().NumberOfControlSurfaces() ; k++ ) VSPAERO().VSPGeom().ControlSurface(k).DeflectionAngle() = 0.;

    for ( i = 1; i <= NumberOfControlGroups_; i++ ) {

       for ( j = 1 ; j <= ControlSurfaceGroup_[i].NumberOfControlSurfaces(); j++ ) {

          Found = 0;
          
          for ( k = 1 ; k <= VSPAERO().VSPGeom().NumberOfControlSurfaces() ; k++ ) {

             if ( strstr( VSPAERO().VSPGeom().ControlSurface(k).Name(), ControlSurfaceGroup_[i].ControlSurface_Name(j) ) != NULL ) {

                 Found = 1;
            
                 VSPAERO().VSPGeom().ControlSurface(k).DeflectionAngle() += ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j) * ControlSurfaceGroup_[i].ControlSurface_DeflectionAngle() * TORAD;

             }
 
          }
          
          // Print out error report
          
          if ( !Found ) {
             
              printf("Could not find control surface: %s in control surface group: %s \n",
                     ControlSurfaceGroup_[i].ControlSurface_Name(j),
                     ControlSurfaceGroup_[i].Name() );
    
              // print out names of all known surfaces
              
              printf( "Known control surfaces:\n" );
              
              for ( k = 1 ; k <= VSPAERO().VSPGeom().NumberOfControlSurfaces() ; k++ ) {
                 
                 printf( "\t%20s\n", VSPAERO().VSPGeom().ControlSurface(k).Name() );
              
              }
              
              fflush(NULL);exit(1);
         
          }
       
       }

    }

}

/*##############################################################################
#                                                                              #
#                              StateSweepSolve                                 #
#                                                                              #
##############################################################################*/

static double StateSweepProfileClock(void)
{
    using Clock = std::chrono::steady_clock;
    return std::chrono::duration<double>(Clock::now().time_since_epoch()).count();
}

static uint64_t StateSweepMultiply(uint64_t Left, uint64_t Right, const char *Axis)
{
    if ( Right != 0 && Left > UINT64_MAX / Right ) {
       printf("State-sweep case count overflows 64 bits at axis %s.\n",Axis);
       exit(1);
    }
    return Left * Right;
}

static uint64_t StateSweepHashBytes(uint64_t Hash, const void *Data, size_t Size)
{
    const unsigned char *Bytes = (const unsigned char *)Data;
    for ( size_t i = 0 ; i < Size ; i++ ) {
       Hash ^= (uint64_t)Bytes[i];
       Hash *= UINT64_C(1099511628211);
    }
    return Hash;
}

static uint64_t StateSweepHashFile(uint64_t Hash, const char *Path)
{
    FILE *File = fopen(Path,"rb");
    if ( File == NULL ) return StateSweepHashBytes(Hash,Path,strlen(Path));
    unsigned char Buffer[65536];
    size_t BytesRead;
    while ( (BytesRead = fread(Buffer,1,sizeof(Buffer),File)) > 0 ) {
       Hash = StateSweepHashBytes(Hash,Buffer,BytesRead);
    }
    fclose(File);
    return Hash;
}

static uint64_t StateSweepConfigurationHash(void)
{
    uint64_t Hash = UINT64_C(1469598103934665603);
    // Do not append corrected physics/metadata to checkpoints from older builds.
    const char *PhysicsVersion = "lookup-integrity-v3-control-sum-strip-chord";
    Hash = StateSweepHashBytes(Hash,PhysicsVersion,strlen(PhysicsVersion));
#define HASH_VALUE(VALUE) Hash = StateSweepHashBytes(Hash,&(VALUE),sizeof(VALUE))
    HASH_VALUE(Sref_); HASH_VALUE(Cref_); HASH_VALUE(Bref_);
    HASH_VALUE(Xcg_); HASH_VALUE(Ycg_); HASH_VALUE(Zcg_); HASH_VALUE(Vinf_);
    HASH_VALUE(StateSweepChunkSize_);
    if (StateSweepSaveWakes_) Hash = StateSweepHashBytes(Hash,"wake-archive-v2",15);
    // Within this physics version, omitted optional modes add no hash fields.
    if ( StateSweepFastOrder_ ) HASH_VALUE(StateSweepFastOrder_);
    if ( StateSweepContinuation_ && StateSweepEarlyConvergence_ ) {
       HASH_VALUE(StateSweepContinuation_);
       HASH_VALUE(StateSweepContinuationMinWakeIterations_);
       HASH_VALUE(StateSweepContinuationCirculationTolerance_);
       HASH_VALUE(StateSweepContinuationWakeTolerance_);
       HASH_VALUE(StateSweepContinuationLoadTolerance_);
    }
    else if ( StateSweepContinuation_ || StateSweepEarlyConvergence_ ) {
       const char *SplitControls = "split-state-controls-v1";
       Hash = StateSweepHashBytes(Hash,SplitControls,strlen(SplitControls));
       HASH_VALUE(StateSweepContinuation_);
       HASH_VALUE(StateSweepEarlyConvergence_);
       if ( StateSweepEarlyConvergence_ ) {
          HASH_VALUE(StateSweepContinuationMinWakeIterations_);
          HASH_VALUE(StateSweepContinuationCirculationTolerance_);
          HASH_VALUE(StateSweepContinuationWakeTolerance_);
          HASH_VALUE(StateSweepContinuationLoadTolerance_);
       }
    }
    HASH_VALUE(NumberOfMachs_); HASH_VALUE(NumberOfAoAs_);
    HASH_VALUE(NumberOfBetas_); HASH_VALUE(NumberOfReCrefs_);
    HASH_VALUE(NumberOfControlGroups_);
    for ( int i = 1 ; i <= NumberOfMachs_ ; i++ ) HASH_VALUE(MachList_[i]);
    for ( int i = 1 ; i <= NumberOfAoAs_ ; i++ ) HASH_VALUE(AoAList_[i]);
    for ( int i = 1 ; i <= NumberOfBetas_ ; i++ ) HASH_VALUE(BetaList_[i]);
    for ( int i = 1 ; i <= NumberOfReCrefs_ ; i++ ) HASH_VALUE(ReCrefList_[i]);
    for ( size_t i = 0 ; i < StateSweepP_.size() ; i++ ) HASH_VALUE(StateSweepP_[i]);
    for ( size_t i = 0 ; i < StateSweepQ_.size() ; i++ ) HASH_VALUE(StateSweepQ_[i]);
    for ( size_t i = 0 ; i < StateSweepR_.size() ; i++ ) HASH_VALUE(StateSweepR_[i]);
    HASH_VALUE(StateSweepPIsReduced_); HASH_VALUE(StateSweepQIsReduced_); HASH_VALUE(StateSweepRIsReduced_);
    for ( int Control = 1 ; Control <= NumberOfControlGroups_ ; Control++ ) {
       for ( size_t i = 0 ; i < StateSweepControls_[Control].size() ; i++ ) HASH_VALUE(StateSweepControls_[Control][i]);
    }
    for ( size_t i = 0 ; i < StateSweepDesignNames_.size() ; i++ ) {
       Hash = StateSweepHashBytes(Hash,StateSweepDesignNames_[i].c_str(),StateSweepDesignNames_[i].size());
       HASH_VALUE(StateSweepDesignValues_[i]);
    }
    // Omitted optional outputs add no hash fields within this physics version.
    if ( StateSweepHingeLoads_ || !StateSweepWingLoads_.empty() ) {
       HASH_VALUE(StateSweepHingeLoads_);
       const uint64_t WingLoadSchema = UINT64_C(5);
       if ( !StateSweepWingLoads_.empty() ) HASH_VALUE(WingLoadSchema);
       for ( size_t i = 0 ; i < StateSweepWingLoads_.size() ; i++ ) {
          HASH_VALUE(StateSweepWingLoads_[i].Surface);
          Hash = StateSweepHashBytes(Hash,StateSweepWingLoads_[i].Name.c_str(),StateSweepWingLoads_[i].Name.size());
          for ( int Axis = 0 ; Axis < 3 ; Axis++ ) HASH_VALUE(StateSweepWingLoads_[i].Center[Axis]);
       }
    }
    if ( StateSweepRangeCount_ > 0 ) {
       HASH_VALUE(StateSweepRangeStart_); HASH_VALUE(StateSweepRangeCount_);
    }
    char InputPath[MAX_CHAR_SIZE];
    snprintf(InputPath,sizeof(InputPath),"%s.vspaero",FileName); Hash = StateSweepHashFile(Hash,InputPath);
    snprintf(InputPath,sizeof(InputPath),"%s.vspgeom",FileName); Hash = StateSweepHashFile(Hash,InputPath);
    snprintf(InputPath,sizeof(InputPath),"%s.vsptri",FileName); Hash = StateSweepHashFile(Hash,InputPath);
    // Strip limits change the physics. Hash contents, not the machine-local
    // path, while preserving existing scalar-limit checkpoint hashes.
    if ( !StallPolarTablePath_.empty() ) {
       const char *Tag = "xfoil-stall-polars-v1";
       Hash = StateSweepHashBytes(Hash,Tag,strlen(Tag));
       Hash = StateSweepHashFile(Hash,StallPolarTablePath_.c_str());
    }
    if ( !ProfileDragTablePath_.empty() ) {
       const char *Tag = "xfoil-profile-drag-v1";
       Hash = StateSweepHashBytes(Hash,Tag,strlen(Tag));
       Hash = StateSweepHashFile(Hash,ProfileDragTablePath_.c_str());
    }
    if ( !StallStripTablePath_.empty() ) {
       const char *Tag = "signed-stall-strip-table-v1";
       Hash = StateSweepHashBytes(Hash,Tag,strlen(Tag));
       Hash = StateSweepHashFile(Hash,StallStripTablePath_.c_str());
    }
#undef HASH_VALUE
    return Hash;
}

static std::string StateSweepSafeColumnToken(const char *Name)
{
    std::string Token;
    for ( const unsigned char *p = (const unsigned char *)Name ; *p ; p++ ) {
       char Character = (char)tolower(*p);
       Token.push_back(isalnum(*p) || Character == '-' ? Character : '_');
    }
    while ( !Token.empty() && Token[Token.size()-1] == '_' ) Token.erase(Token.size()-1);
    return Token.empty() ? "unnamed" : Token;
}

static std::string StateSweepControlColumn(int Control)
{
    return StateSweepSafeColumnToken(ControlSurfaceGroup_[Control].Name()) + "_deflection_deg";
}

static std::string StateSweepWingParentName(const std::string &Name);

static std::vector<std::string> StateSweepHingeColumns(void)
{
    std::vector<std::string> Columns(1);
    for ( int i = 1 ; i <= VSPAERO().VSPGeom().NumberOfControlSurfaces() ; i++ ) {
       CONTROL_SURFACE &Control = VSPAERO().VSPGeom().ControlSurface(i);
       std::string Raw(Control.Name());
       size_t Separator = Raw.find_last_of('_');
       std::string Name = StateSweepSafeColumnToken(
          Separator == std::string::npos ? Raw.c_str() : Raw.substr(Separator + 1).c_str());
       int Surface = Control.NumberOfLoops() > 0
                   ? VSPAERO().VSPGeom().Grid(0).LoopList(Control.LoopList(1)).SurfaceID() : 0;
       for ( size_t Wing = 0 ; Wing < StateSweepWingLoads_.size() ; Wing++ ) {
          if ( StateSweepWingLoads_[Wing].Surface != Surface ) continue;
          const std::string &WingName = StateSweepWingLoads_[Wing].Name;
          const char *Sides[] = { "_ypos", "_yneg", "_xpos", "_xneg", "_zpos", "_zneg" };
          bool HasSide = false;
          for ( int Side = 0 ; Side < 6 ; Side++ ) {
             size_t Length = strlen(Sides[Side]);
             if ( WingName.size() >= Length && WingName.compare(WingName.size()-Length,Length,Sides[Side]) == 0 ) {
                Name += Sides[Side]; HasSide = true; break;
             }
          }
          if ( !HasSide ) {
             std::string Parent = StateSweepWingParentName(WingName);
             Name = Parent + "_" + Name;
          }
          break;
       }
       std::string Candidate = "Cm_hinge_" + Name;
       int Duplicate = 1;
       while ( std::find(Columns.begin() + 1,Columns.end(),Candidate) != Columns.end() ) {
          char Suffix[24]; snprintf(Suffix,sizeof(Suffix),"_%03d",++Duplicate);
          Candidate = "Cm_hinge_" + Name + Suffix;
       }
       Columns.push_back(Candidate);
    }
    return Columns;
}

static std::string StateSweepWingParentName(const std::string &Name)
{
    const char *Sides[] = { "_ypos", "_yneg", "_xpos", "_xneg", "_zpos", "_zneg" };
    for ( int Side = 0 ; Side < 6 ; Side++ ) {
       size_t Length = strlen(Sides[Side]);
       if ( Name.size() >= Length && Name.compare(Name.size()-Length,Length,Sides[Side]) == 0 ) {
          return Name.substr(0,Name.size()-Length);
       }
    }
    size_t Copy = Name.rfind("_copy_");
    if ( Copy != std::string::npos && Copy + 6 < Name.size() &&
         Name.find_first_not_of("0123456789",Copy + 6) == std::string::npos ) return Name.substr(0,Copy);
    return Name;
}

static std::vector<std::string> StateSweepWingOutputNames(void)
{
    std::vector<std::string> Names;
    for ( size_t Wing = 0 ; Wing < StateSweepWingLoads_.size() ; Wing++ ) {
       const std::string &Name = StateSweepWingLoads_[Wing].Name;
       if ( std::find(Names.begin(),Names.end(),Name) != Names.end() ) {
          printf("Duplicate State Sweep physical wing name: %s. Use unique geometry/copy identifiers.\n",Name.c_str());
          exit(1);
       }
       Names.push_back(Name);
    }
    const size_t PhysicalCount = Names.size();
    for ( size_t Wing = 0 ; Wing < StateSweepWingLoads_.size() ; Wing++ ) {
       std::string Parent = StateSweepWingParentName(StateSweepWingLoads_[Wing].Name);
       int Count = 0;
       for ( size_t Other = 0 ; Other < StateSweepWingLoads_.size() ; Other++ ) {
          if ( StateSweepWingParentName(StateSweepWingLoads_[Other].Name) == Parent ) Count++;
       }
       if ( Count < 2 ) continue;
       if ( std::find(Names.begin(),Names.begin() + PhysicalCount,Parent) != Names.begin() + PhysicalCount ) {
          printf("State Sweep aggregate wing name collides with a physical wing: %s.\n",Parent.c_str());
          exit(1);
       }
       if ( std::find(Names.begin(),Names.end(),Parent) == Names.end() ) Names.push_back(Parent);
    }
    return Names;
}

static void StateSweepWriteWingLoadHeader(FILE *File, const std::string &Name)
{
    const char *Columns[] = {
       "CFo_x", "CFo_y", "CFo_z", "CFi_x", "CFi_y", "CFi_z", "CF_x", "CF_y", "CF_z",
       "CMo_x", "CMo_y", "CMo_z", "CMi_x", "CMi_y", "CMi_z", "CM_x", "CM_y", "CM_z",
       "CFiw_x", "CFiw_y", "CFiw_z", "CM_x_center", "CM_y_center", "CM_z_center"
    };
    for ( int i = 0 ; i < 24 ; i++ ) fprintf(File,",%s_%s",Columns[i],Name.c_str());
}

static void StateSweepWriteCsvHeaderFields(FILE *File)
{
    fprintf(File,"case_id,mach,reynolds,vinf_m_per_s,alpha_deg,beta_deg,p_hat,q_hat,r_hat,p_rad_per_tunit,q_rad_per_tunit,r_rad_per_tunit");
    for ( int Control = 1 ; Control <= NumberOfControlGroups_ ; Control++ ) fprintf(File,",%s",StateSweepControlColumn(Control).c_str());
    for ( size_t i = 0 ; i < StateSweepDesignNames_.size() ; i++ ) fprintf(File,",%s",StateSweepDesignNames_[i].c_str());
    fprintf(File,",CFx,CFy,CFz,CMx,CMy,CMz,CL,CD,CS,CMl,CMm,CMn,stall_factor");
    std::vector<std::string> WingNames = StateSweepWingOutputNames();
    for ( size_t i = 0 ; i < WingNames.size() ; i++ ) StateSweepWriteWingLoadHeader(File,WingNames[i]);
    if ( StateSweepHingeLoads_ ) {
       std::vector<std::string> HingeColumns = StateSweepHingeColumns();
       for ( int i = 1 ; i <= VSPAERO().VSPGeom().NumberOfControlSurfaces() ; i++ ) {
          fprintf(File,",%s",HingeColumns[i].c_str());
       }
    }
}

static void StateSweepWriteCsvHeader(FILE *File)
{
    StateSweepWriteCsvHeaderFields(File);
    fprintf(File,"\n");
}

static void StateSweepPressureLoadForLoops(const std::vector<int> &Loops, const double Center[3], double Load[6])
{
    for ( int i = 0 ; i < 6 ; i++ ) Load[i] = 0.;
    for ( size_t j = 0 ; j < Loops.size() ; j++ ) {
       int i = Loops[j];
       // Control-surface loop lists and the final prolonged pressure field use
       // the finest geometry grid (level zero).
       VSP_LOOP &Loop = VSPAERO().VSPGeom().Grid(0).LoopList(i);
       double Scale = -Loop.dCp() * Loop.Area() / Sref_;
       double Fx = Scale * Loop.Nx(), Fy = Scale * Loop.Ny(), Fz = Scale * Loop.Nz();
       double X = Loop.Xc() - Center[0], Y = Loop.Yc() - Center[1], Z = Loop.Zc() - Center[2];
       Load[0] += Fx; Load[1] += Fy; Load[2] += Fz;
       Load[3] += (Y*Fz - Z*Fy) / Bref_;
       Load[4] += (Z*Fx - X*Fz) / Cref_;
       Load[5] += (X*Fy - Y*Fx) / Bref_;
    }
}

static void StateSweepWingPlanformGeometry(
    std::vector<double> &Areas, std::vector< std::vector<double> > &Centers,
    std::vector< std::vector<double> > &Frames)
{
    Areas.assign(StateSweepWingLoads_.size(),0.);
    Centers.assign(StateSweepWingLoads_.size(),std::vector<double>(3,0.));
    Frames.assign(StateSweepWingLoads_.size(),std::vector<double>(9,0.));
    // Wake LE/TE indices are owned by StoreWakeKuttaEdges' solve grid.
    // Integrate centroids on grid zero separately to retain the existing
    // physical surface-area/center definition.
    const int Level = VSPAERO().VSPGeom().SolveOnMGLevel();
    for ( size_t Wing = 0 ; Wing < StateSweepWingLoads_.size() ; Wing++ ) {
       // Surface-panel centroids cover every physical .vkey part, including
       // lifting surfaces for which no usable wake strip was generated.  Wake
       // strips remain the better source for chord/span directions below.
       for ( int Loop = 1 ; Loop <= VSPAERO().VSPGeom().Grid(0).NumberOfLoops() ; Loop++ ) {
          VSP_LOOP &SurfaceLoop = VSPAERO().VSPGeom().Grid(0).LoopList(Loop);
          if ( SurfaceLoop.SurfaceID() != StateSweepWingLoads_[Wing].Surface ) continue;
          double PanelArea = SurfaceLoop.Area();
          Areas[Wing] += PanelArea;
          Centers[Wing][0] += PanelArea*SurfaceLoop.Xc();
          Centers[Wing][1] += PanelArea*SurfaceLoop.Yc();
          Centers[Wing][2] += PanelArea*SurfaceLoop.Zc();
       }
       for ( int Sheet = 1 ; Sheet <= VSPAERO().VSPGeom().NumberOfVortexSheets() ; Sheet++ ) {
          for ( int Strip = 1 ; Strip < VSPAERO().VSPGeom().VortexSheet(Sheet).NumberOfTrailingVortices() ; Strip++ ) {
             VORTEX_TRAIL &Trail = VSPAERO().VSPGeom().VortexSheet(Sheet).TrailingVortex(Strip);
             int LE = ABS(Trail.LE_Edge()), TE = ABS(Trail.TE_Edge());
             VSP_EDGE &LeadingEdge = VSPAERO().VSPGeom().Grid(Level).EdgeList(LE);
             VSP_EDGE &TrailingEdge = VSPAERO().VSPGeom().Grid(Level).EdgeList(TE);
             // WingSurface() and ComponentID identify the parent aerodynamic
             // component and can span several planar-symmetry copies. SurfaceID
             // is the physical .vkey part requested by -state-wing-load.
             if ( TrailingEdge.SurfaceID() != StateSweepWingLoads_[Wing].Surface ) continue;
             int Node1 = TrailingEdge.Node1(), Node2 = TrailingEdge.Node2();
             double ChordVector[3] = {
                TrailingEdge.Xc()-LeadingEdge.Xc(),
                TrailingEdge.Yc()-LeadingEdge.Yc(),
                TrailingEdge.Zc()-LeadingEdge.Zc()
             };
             double SpanVector[3] = {
                VSPAERO().VSPGeom().Grid(Level).NodeList(Node2).x()-VSPAERO().VSPGeom().Grid(Level).NodeList(Node1).x(),
                VSPAERO().VSPGeom().Grid(Level).NodeList(Node2).y()-VSPAERO().VSPGeom().Grid(Level).NodeList(Node1).y(),
                VSPAERO().VSPGeom().Grid(Level).NodeList(Node2).z()-VSPAERO().VSPGeom().Grid(Level).NodeList(Node1).z()
             };
             double AreaVector[3]; vector_cross(ChordVector,SpanVector,AreaVector);
             double StripArea = sqrt(vector_dot(AreaVector,AreaVector));
             double ChordMagnitude = sqrt(vector_dot(ChordVector,ChordVector));
             double SpanMagnitude = sqrt(vector_dot(SpanVector,SpanVector));
             if ( ChordMagnitude > 0. && SpanMagnitude > 0. ) {
                for ( int Axis = 0 ; Axis < 3 ; Axis++ ) {
                   Frames[Wing][Axis] += StripArea*ChordVector[Axis]/ChordMagnitude;
                   Frames[Wing][3+Axis] += StripArea*SpanVector[Axis]/SpanMagnitude;
                }
             }
          }
       }
       if ( Areas[Wing] > 0. ) {
          for ( int Axis = 0 ; Axis < 3 ; Axis++ ) Centers[Wing][Axis] /= Areas[Wing];
       }
       else {
          for ( int Axis = 0 ; Axis < 3 ; Axis++ ) Centers[Wing][Axis] = StateSweepWingLoads_[Wing].Center[Axis];
       }
       double *Chord = &Frames[Wing][0], *Span = &Frames[Wing][3], *Normal = &Frames[Wing][6];
       double ChordMagnitude = sqrt(vector_dot(Chord,Chord));
       if ( ChordMagnitude > 0. ) for ( int Axis = 0 ; Axis < 3 ; Axis++ ) Chord[Axis] /= ChordMagnitude;
       double Projection = vector_dot(Span,Chord);
       for ( int Axis = 0 ; Axis < 3 ; Axis++ ) Span[Axis] -= Projection*Chord[Axis];
       double SpanMagnitude = sqrt(vector_dot(Span,Span));
       if ( SpanMagnitude > 0. ) for ( int Axis = 0 ; Axis < 3 ; Axis++ ) Span[Axis] /= SpanMagnitude;
       vector_cross(Chord,Span,Normal);
    }
}

static void StateSweepRequireFinite(const double *Values, size_t Count, const char *Quantity)
{
    if ( vspaero_validity::finiteValues(Values, Count) ) return;
    printf("Nonfinite State Sweep %s at Mach=%.17g alpha=%.17g beta=%.17g p=%.17g q=%.17g r=%.17g; case will not be checkpointed.\n",
           Quantity,VSPAERO().Mach(),VSPAERO().AngleOfAttack()/TORAD,VSPAERO().AngleOfBeta()/TORAD,
           VSPAERO().RotationalRate_p(),VSPAERO().RotationalRate_q(),VSPAERO().RotationalRate_r());
    fflush(NULL); exit(1);
}

static void StateSweepValidateVehicleResults(void)
{
    // Check component values as well as totals: MAX operations must not hide
    // NaNs behind a surviving finite viscous coefficient.
    const double Values[] = {
       VSPAERO().Mach(),VSPAERO().ReCref(),Vinf_,VSPAERO().AngleOfAttack(),VSPAERO().AngleOfBeta(),
       VSPAERO().RotationalRate_p(),VSPAERO().RotationalRate_q(),VSPAERO().RotationalRate_r(),
       VSPAERO().CFox(),VSPAERO().CFoy(),VSPAERO().CFoz(),
       VSPAERO().CFix(),VSPAERO().CFiy(),VSPAERO().CFiz(),
       VSPAERO().CFiwx(),VSPAERO().CFiwy(),VSPAERO().CFiwz(),
       VSPAERO().CMox(),VSPAERO().CMoy(),VSPAERO().CMoz(),
       VSPAERO().CMix(),VSPAERO().CMiy(),VSPAERO().CMiz(),
       VSPAERO().CLo(),VSPAERO().CDo(),VSPAERO().CSo(),
       VSPAERO().CLi(),VSPAERO().CDi(),VSPAERO().CSi(),
       VSPAERO().CLiw(),VSPAERO().CDiw(),VSPAERO().CSiw(),VSPAERO().MinStallFactor(),
       VSPAERO().CFox()+VSPAERO().CFiwx(),VSPAERO().CFoy()+VSPAERO().CFiwy(),VSPAERO().CFoz()+VSPAERO().CFiwz(),
       VSPAERO().CMox()+VSPAERO().CMix(),VSPAERO().CMoy()+VSPAERO().CMiy(),VSPAERO().CMoz()+VSPAERO().CMiz(),
       VSPAERO().CLo()+VSPAERO().CLiw(),VSPAERO().CDo()+VSPAERO().CDiw(),VSPAERO().CSo()+VSPAERO().CSiw()
    };
    StateSweepRequireFinite(Values,sizeof(Values)/sizeof(Values[0]),"vehicle result");
}

static std::vector<double> StateSweepValidatedOptionalLoads(void)
{
    std::vector<double> Values;
    std::vector< std::vector<double> > PhysicalLoads(StateSweepWingLoads_.size(),std::vector<double>(24,0.));
    std::vector<double> PhysicalAreas;
    std::vector< std::vector<double> > PhysicalCenters;
    std::vector< std::vector<double> > PhysicalFrames;
    StateSweepWingPlanformGeometry(PhysicalAreas,PhysicalCenters,PhysicalFrames);
    int Level = VSPAERO().VSPGeom().SolveOnMGLevel();
    double ForceScale = 0.5*Sref_*Vref_*Vref_;
    for ( size_t Wing = 0 ; Wing < StateSweepWingLoads_.size() ; Wing++ ) {
       double Inviscid[6] = { 0., 0., 0., 0., 0., 0. };
       double Viscous[6] = { 0., 0., 0., 0., 0., 0. };
       double Wake[3] = { 0., 0., 0. };
       // Use the same active-grid edge forces as VSP_Solver::CalculateForces.
       // This preserves native near-field accounting and its moment reference.
       for ( int Edge = 1 ; Edge <= VSPAERO().VSPGeom().Grid(Level).NumberOfSurfaceEdges() ; Edge++ ) {
          VSP_EDGE &SurfaceEdge = VSPAERO().VSPGeom().Grid(Level).EdgeList(Edge);
          if ( SurfaceEdge.SurfaceID() != StateSweepWingLoads_[Wing].Surface ) continue;
          if ( SurfaceEdge.IsTrailingEdge() ) {
             Wake[0] += SurfaceEdge.Trefftz_Fx()/ForceScale;
             Wake[1] += SurfaceEdge.Trefftz_Fy()/ForceScale;
             Wake[2] += SurfaceEdge.Trefftz_Fz()/ForceScale;
             continue;
          }
          double Fx = SurfaceEdge.Fx()/ForceScale;
          double Fy = SurfaceEdge.Fy()/ForceScale;
          double Fz = SurfaceEdge.Fz()/ForceScale;
          double X = SurfaceEdge.Xc()-StateSweepWingLoads_[Wing].Center[0];
          double Y = SurfaceEdge.Yc()-StateSweepWingLoads_[Wing].Center[1];
          double Z = SurfaceEdge.Zc()-StateSweepWingLoads_[Wing].Center[2];
          Inviscid[0] += Fx; Inviscid[1] += Fy; Inviscid[2] += Fz;
          Inviscid[3] += (Y*Fz-Z*Fy)/Bref_;
          Inviscid[4] += (Z*Fx-X*Fz)/Cref_;
          Inviscid[5] += (X*Fy-Y*Fx)/Bref_;
       }
       // Match the native post-stall additions, which are applied after the
       // ordinary non-trailing-edge force accumulation.
       if ( VSPAERO().StallModelIsOn() ) {
          for ( int Sheet = 1 ; Sheet <= VSPAERO().VSPGeom().NumberOfVortexSheets() ; Sheet++ ) {
             for ( int Strip = 1 ; Strip < VSPAERO().VSPGeom().VortexSheet(Sheet).NumberOfTrailingVortices() ; Strip++ ) {
                VORTEX_TRAIL &Trail = VSPAERO().VSPGeom().VortexSheet(Sheet).TrailingVortex(Strip);
                VSP_EDGE &TrailingEdge = VSPAERO().VSPGeom().Grid(Level).EdgeList(ABS(Trail.TE_Edge()));
                if ( TrailingEdge.SurfaceID() != StateSweepWingLoads_[Wing].Surface ) continue;
                double StallFactor = 1.-Trail.StallFactor();
                double Fx = StallFactor*TrailingEdge.Fx()/ForceScale;
                double Fy = StallFactor*TrailingEdge.Fy()/ForceScale;
                double Fz = StallFactor*TrailingEdge.Fz()/ForceScale;
                double X = TrailingEdge.Xc()-StateSweepWingLoads_[Wing].Center[0];
                double Y = TrailingEdge.Yc()-StateSweepWingLoads_[Wing].Center[1];
                double Z = TrailingEdge.Zc()-StateSweepWingLoads_[Wing].Center[2];
                Inviscid[0] += Fx; Inviscid[1] += Fy; Inviscid[2] += Fz;
                Inviscid[3] += (Y*Fz-Z*Fy)/Bref_;
                Inviscid[4] += (Z*Fx-X*Fz)/Cref_;
                Inviscid[5] += (X*Fy-Y*Fx)/Bref_;
             }
          }
       }
       // Add VSPAERO's strip-wise viscous force for this physical lifting
       // surface. All moments use the common vehicle reference supplied by
       // the automation. Hinge moments intentionally remain pressure-only.
       for ( int Sheet = 1 ; Sheet <= VSPAERO().VSPGeom().NumberOfVortexSheets() ; Sheet++ ) {
          for ( int Strip = 1 ; Strip < VSPAERO().VSPGeom().VortexSheet(Sheet).NumberOfTrailingVortices() ; Strip++ ) {
             VORTEX_TRAIL &Trail = VSPAERO().VSPGeom().VortexSheet(Sheet).TrailingVortex(Strip);
             VSP_EDGE &TrailingEdge = VSPAERO().VSPGeom().Grid(Level).EdgeList(ABS(Trail.TE_Edge()));
             if ( TrailingEdge.SurfaceID() != StateSweepWingLoads_[Wing].Surface ) continue;
             double AreaScale = Trail.LocalSpan()*Trail.LocalChord()/Sref_;
             double Fx = Trail.CFox()*AreaScale, Fy = Trail.CFoy()*AreaScale, Fz = Trail.CFoz()*AreaScale;
             int LE = ABS(Trail.LE_Edge()), TE = ABS(Trail.TE_Edge());
             double StripCenter[3] = {
                0.5*(VSPAERO().VSPGeom().Grid(Level).EdgeList(LE).Xc()+VSPAERO().VSPGeom().Grid(Level).EdgeList(TE).Xc()),
                0.5*(VSPAERO().VSPGeom().Grid(Level).EdgeList(LE).Yc()+VSPAERO().VSPGeom().Grid(Level).EdgeList(TE).Yc()),
                0.5*(VSPAERO().VSPGeom().Grid(Level).EdgeList(LE).Zc()+VSPAERO().VSPGeom().Grid(Level).EdgeList(TE).Zc())
             };
             double X = StripCenter[0]-StateSweepWingLoads_[Wing].Center[0];
             double Y = StripCenter[1]-StateSweepWingLoads_[Wing].Center[1];
             double Z = StripCenter[2]-StateSweepWingLoads_[Wing].Center[2];
             Viscous[0] += Fx; Viscous[1] += Fy; Viscous[2] += Fz;
             Viscous[3] += (Y*Fz-Z*Fy)/Bref_; Viscous[4] += (Z*Fx-X*Fz)/Cref_; Viscous[5] += (X*Fy-Y*Fx)/Bref_;
          }
       }
       std::vector<double> &Load = PhysicalLoads[Wing];
       for ( int i = 0 ; i < 3 ; i++ ) {
          // Match the vehicle CSV convention: force totals use the far-field
          // wake evaluation, while moment totals use near-field moments.
          Load[i] = Viscous[i]; Load[3+i] = Inviscid[i]; Load[6+i] = Viscous[i] + Wake[i];
          Load[9+i] = Viscous[3+i]; Load[12+i] = Inviscid[3+i]; Load[15+i] = Viscous[3+i] + Inviscid[3+i];
          Load[18+i] = Wake[i];
       }
    }
    std::vector<std::string> OutputNames = StateSweepWingOutputNames();
    for ( size_t Output = 0 ; Output < OutputNames.size() ; Output++ ) {
       std::vector<double> Load(24,0.);
       double Area = 0.;
       double Center[3] = { 0., 0., 0. };
       double Reference[3] = { 0., 0., 0. };
       bool HaveReference = false;
       for ( size_t Wing = 0 ; Wing < StateSweepWingLoads_.size() ; Wing++ ) {
          bool Physical = OutputNames[Output] == StateSweepWingLoads_[Wing].Name;
          bool Parent = OutputNames[Output] == StateSweepWingParentName(StateSweepWingLoads_[Wing].Name)
                     && OutputNames[Output] != StateSweepWingLoads_[Wing].Name;
          if ( !Physical && !Parent ) continue;
          if ( !HaveReference ) {
             for ( int Axis = 0 ; Axis < 3 ; Axis++ ) Reference[Axis] = StateSweepWingLoads_[Wing].Center[Axis];
             HaveReference = true;
          }
          for ( int i = 0 ; i < 21 ; i++ ) Load[i] += PhysicalLoads[Wing][i];
          Area += PhysicalAreas[Wing];
          for ( int Axis = 0 ; Axis < 3 ; Axis++ ) Center[Axis] += PhysicalAreas[Wing]*PhysicalCenters[Wing][Axis];
       }
       if ( Area > 0. ) {
          for ( int Axis = 0 ; Axis < 3 ; Axis++ ) Center[Axis] /= Area;
       }
       else {
          for ( int Axis = 0 ; Axis < 3 ; Axis++ ) Center[Axis] = Reference[Axis];
       }
       // Translate the near-field total moment from the common vehicle
       // reference to the physical wing's planform-area centroid.  Moment
       // totals use CFo+CFi for translation because CM=CMo+CMi; CFiw is a
       // far-field force evaluation and has no corresponding moment.
       double Dx = Center[0]-Reference[0];
       double Dy = Center[1]-Reference[1];
       double Dz = Center[2]-Reference[2];
       double Fx = Load[0]+Load[3], Fy = Load[1]+Load[4], Fz = Load[2]+Load[5];
       Load[21] = Load[15]-(Dy*Fz-Dz*Fy)/Bref_;
       Load[22] = Load[16]-(Dz*Fx-Dx*Fz)/Cref_;
       Load[23] = Load[17]-(Dx*Fy-Dy*Fx)/Bref_;
       StateSweepRequireFinite(Load.data(),Load.size(),OutputNames[Output].c_str());
       Values.insert(Values.end(),Load.begin(),Load.end());
    }
    if ( StateSweepHingeLoads_ ) {
       for ( int Control = 1 ; Control <= VSPAERO().VSPGeom().NumberOfControlSurfaces() ; Control++ ) {
          CONTROL_SURFACE &Surface = VSPAERO().VSPGeom().ControlSurface(Control);
          std::vector<int> Loops;
          for ( int i = 1 ; i <= Surface.NumberOfLoops() ; i++ ) Loops.push_back(Surface.LoopList(i));
          double Center[3] = { Surface.HingeNode_1(0), Surface.HingeNode_1(1), Surface.HingeNode_1(2) };
          double Load[6]; StateSweepPressureLoadForLoops(Loops,Center,Load);
          double Hinge = Load[3]*Bref_*Surface.HingeVec(0)/Cref_
                       + Load[4]*Surface.HingeVec(1)
                       + Load[5]*Bref_*Surface.HingeVec(2)/Cref_;
          StateSweepRequireFinite(&Hinge,1,Surface.Name());
          Values.push_back(Hinge);
       }
    }
    return Values;
}

static void StateSweepWriteOptionalLoads(FILE *File, const std::vector<double> &Values)
{
    for ( size_t i = 0 ; i < Values.size() ; i++ ) fprintf(File,",%.17g",Values[i]);
}

static void StabilityMapWriteRawHeader(FILE *File)
{
    fprintf(File,"map_point_id,derivative,direction,coordinate,");
    StateSweepWriteCsvHeaderFields(File);
    fprintf(File,"\n");
}

static void StabilityMapWriteRawRow(
    FILE *File, uint64_t Point, const char *Derivative, const char *Direction,
    double Coordinate, int PerturbedControl, double ControlDelta)
{
    StateSweepValidateVehicleResults();
    double P = VSPAERO().RotationalRate_p();
    double Q = VSPAERO().RotationalRate_q();
    double R = VSPAERO().RotationalRate_r();
    double PHat = Vinf_ > 0. ? P * Bref_ / (2. * Vinf_) : NAN;
    double QHat = Vinf_ > 0. ? Q * Cref_ / (2. * Vinf_) : NAN;
    double RHat = Vinf_ > 0. ? R * Bref_ / (2. * Vinf_) : NAN;
    const double Coordinates[] = {Coordinate,PHat,QHat,RHat};
    StateSweepRequireFinite(Coordinates,4,"stability-map coordinate");
    const std::vector<double> OptionalLoads = StateSweepValidatedOptionalLoads();
    fprintf(File,"%llu,%s,%s,%.17g,%llu,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g",
            (unsigned long long)Point,Derivative,Direction,Coordinate,
            (unsigned long long)Point,VSPAERO().Mach(),VSPAERO().ReCref(),Vinf_,
            VSPAERO().AngleOfAttack()/TORAD,VSPAERO().AngleOfBeta()/TORAD,
            PHat,QHat,RHat,P,Q,R);
    for ( int Control = 1 ; Control <= NumberOfControlGroups_ ; Control++ ) {
       double Deflection = ControlSurfaceGroup_[Control].ControlSurface_DeflectionAngle();
       if ( Control == PerturbedControl ) Deflection += ControlDelta;
       fprintf(File,",%.17g",Deflection);
    }
    for ( size_t i = 0 ; i < StateSweepDesignValues_.size() ; i++ ) {
       fprintf(File,",%.17g",StateSweepDesignValues_[i]);
    }
    double CFx = VSPAERO().CFox() + VSPAERO().CFiwx();
    double CFy = VSPAERO().CFoy() + VSPAERO().CFiwy();
    double CFz = VSPAERO().CFoz() + VSPAERO().CFiwz();
    double CMx = VSPAERO().CMox() + VSPAERO().CMix();
    double CMy = VSPAERO().CMoy() + VSPAERO().CMiy();
    double CMz = VSPAERO().CMoz() + VSPAERO().CMiz();
    double CL = VSPAERO().CLo() + VSPAERO().CLiw();
    double CD = VSPAERO().CDo() + VSPAERO().CDiw();
    double CS = VSPAERO().CSo() + VSPAERO().CSiw();
    fprintf(File,",%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g",
            CFx,CFy,CFz,CMx,CMy,CMz,CL,CD,CS,-CMx,CMy,-CMz,VSPAERO().MinStallFactor());
    StateSweepWriteOptionalLoads(File,OptionalLoads);
    fprintf(File,"\n");
    fflush(File);
}

void StateSweepSolve(void)
{
    if ( NumberOfMachs_ < 1 || NumberOfAoAs_ < 1 || NumberOfBetas_ < 1 || NumberOfReCrefs_ < 1 ) {
       printf("State Sweep requires nonempty Mach, AoA, Beta, and ReCref lists.\n"); exit(1);
    }
    uint64_t AerodynamicCases = 1;
    AerodynamicCases = StateSweepMultiply(AerodynamicCases,(uint64_t)NumberOfBetas_,"Beta");
    AerodynamicCases = StateSweepMultiply(AerodynamicCases,(uint64_t)NumberOfMachs_,"Mach");
    AerodynamicCases = StateSweepMultiply(AerodynamicCases,(uint64_t)NumberOfAoAs_,"AoA");
    AerodynamicCases = StateSweepMultiply(AerodynamicCases,(uint64_t)StateSweepP_.size(),"P");
    AerodynamicCases = StateSweepMultiply(AerodynamicCases,(uint64_t)StateSweepQ_.size(),"Q");
    AerodynamicCases = StateSweepMultiply(AerodynamicCases,(uint64_t)StateSweepR_.size(),"R");
    for ( int Control = 1 ; Control <= NumberOfControlGroups_ ; Control++ ) {
       AerodynamicCases = StateSweepMultiply(AerodynamicCases,(uint64_t)StateSweepControls_[Control].size(),"control");
    }
    uint64_t TotalRows = StateSweepMultiply(AerodynamicCases,(uint64_t)NumberOfReCrefs_,"Reynolds");

    if ( Vinf_ <= 0. && ( StateSweepPIsReduced_ == 1 || StateSweepQIsReduced_ == 1 || StateSweepRIsReduced_ == 1 ) ) {
       printf("Reduced-rate State Sweep axes require Vinf > 0.\n"); exit(1);
    }
    if ( Bref_ <= 0. && ( StateSweepPIsReduced_ == 1 || StateSweepRIsReduced_ == 1 ) ) {
       printf("Reduced P/R State Sweep axes require Bref > 0.\n"); exit(1);
    }
    if ( Cref_ <= 0. && StateSweepQIsReduced_ == 1 ) {
       printf("Reduced Q State Sweep axes require Cref > 0.\n"); exit(1);
    }

    uint64_t RangeStart = StateSweepRangeCount_ > 0 ? StateSweepRangeStart_ : 0;
    uint64_t RangeEnd = AerodynamicCases;
    if ( StateSweepRangeCount_ > 0 ) {
       if ( RangeStart >= AerodynamicCases ) {
          printf("State Sweep range starts beyond the aerodynamic case count.\n"); exit(1);
       }
       RangeEnd = StateSweepRangeCount_ > AerodynamicCases - RangeStart
                ? AerodynamicCases : RangeStart + StateSweepRangeCount_;
    }
    uint64_t RangeStartRow = StateSweepMultiply(RangeStart,(uint64_t)NumberOfReCrefs_,"range start");
    uint64_t RangeEndRow = StateSweepMultiply(RangeEnd,(uint64_t)NumberOfReCrefs_,"range end");

    char Directory[MAX_CHAR_SIZE], ManifestPath[MAX_CHAR_SIZE], CheckpointPath[MAX_CHAR_SIZE];
    if ( StateSweepOutputDirectory_.empty() ) snprintf(Directory,sizeof(Directory),"%s.state_sweep",FileName);
    else snprintf(Directory,sizeof(Directory),"%s",StateSweepOutputDirectory_.c_str());
    snprintf(ManifestPath,sizeof(ManifestPath),"%s/manifest.json",Directory);
    snprintf(CheckpointPath,sizeof(CheckpointPath),"%s/checkpoint.txt",Directory);
#ifdef WIN32
    int DirectoryResult = _mkdir(Directory);
#else
    int DirectoryResult = mkdir(Directory,0777);
#endif
    if ( DirectoryResult != 0 && errno != EEXIST ) { printf("Could not create State Sweep directory: %s\n",Directory); exit(1); }

    uint64_t Hash = StateSweepConfigurationHash(), BaseHash = Hash, NextRow = RangeStartRow;
    if ( StateSweepRangeCount_ > 0 ) {
       uint64_t SavedRangeStart = StateSweepRangeStart_, SavedRangeCount = StateSweepRangeCount_;
       StateSweepRangeStart_ = StateSweepRangeCount_ = 0;
       BaseHash = StateSweepConfigurationHash();
       StateSweepRangeStart_ = SavedRangeStart; StateSweepRangeCount_ = SavedRangeCount;
    }
    FILE *Checkpoint = fopen(CheckpointPath,"r");
    if ( StateSweepResume_ ) {
       unsigned long long SavedHash, SavedNext, SavedTotal;
       if ( Checkpoint == NULL || fscanf(Checkpoint,"%llx %llu %llu",&SavedHash,&SavedNext,&SavedTotal) != 3 ) {
          if ( Checkpoint != NULL ) fclose(Checkpoint);
          printf("Cannot resume: no valid State Sweep checkpoint exists.\n"); exit(1);
       }
       fclose(Checkpoint);
       if ( (uint64_t)SavedHash != Hash || (uint64_t)SavedTotal != TotalRows ) {
          printf("Cannot resume: State Sweep configuration does not match the checkpoint.\n"); exit(1);
       }
       NextRow = (uint64_t)SavedNext;
       if ( NextRow < RangeStartRow || NextRow > RangeEndRow ) {
          printf("Cannot resume: checkpoint row is outside the requested range.\n"); exit(1);
       }
    }
    else {
       if ( Checkpoint != NULL ) {
          fclose(Checkpoint);
          printf("State Sweep output exists. Use -state-resume or a new output path.\n"); exit(1);
       }
       char FirstPart[MAX_CHAR_SIZE];
       snprintf(FirstPart,sizeof(FirstPart),"%s/part-000000.csv",Directory);
       FILE *ExistingPart = fopen(FirstPart,"r");
       if ( ExistingPart != NULL ) {
          fclose(ExistingPart);
          printf("State Sweep output exists without a checkpoint. Move or remove %s before starting a new run.\n",Directory);
          exit(1);
       }
       StateSweepWriteCheckpoint(CheckpointPath,Hash,RangeStartRow,TotalRows);
    }

    FILE *Manifest = fopen(ManifestPath,"w");
    if ( Manifest == NULL ) { printf("Could not write State Sweep manifest: %s\n",ManifestPath); exit(1); }
    fprintf(Manifest,"{\n  \"format\": \"vspaero-state-sweep\",\n");
    fprintf(Manifest,"  \"configuration_hash\": \"%016llx\",\n",(unsigned long long)Hash);
    fprintf(Manifest,"  \"base_configuration_hash\": \"%016llx\",\n",(unsigned long long)BaseHash);
    fprintf(Manifest,"  \"case_order\": \"%s\",\n",StateSweepFastOrder_ ? "mach_control_grouped" : "canonical");
    fprintf(Manifest,"  \"early_wake_convergence\": %s,\n",StateSweepEarlyConvergence_ ? "true" : "false");
    fprintf(Manifest,"  \"continuation\": {\"enabled\": %s, \"minimum_wake_iterations\": %d, "
                     "\"circulation_tolerance\": %.17g, \"wake_tolerance\": %.17g, \"load_tolerance\": %.17g},\n",
            StateSweepContinuation_ ? "true" : "false",StateSweepContinuationMinWakeIterations_,
            StateSweepContinuationCirculationTolerance_,StateSweepContinuationWakeTolerance_,
            StateSweepContinuationLoadTolerance_);
    fprintf(Manifest,"  \"total_rows\": %llu,\n  \"aerodynamic_solves\": %llu,\n  \"chunk_size\": %llu,\n  \"process_cases\": %llu,\n  \"range_start\": %llu,\n  \"range_count\": %llu,\n",
            (unsigned long long)TotalRows,(unsigned long long)AerodynamicCases,
            (unsigned long long)StateSweepChunkSize_,(unsigned long long)StateSweepProcessCases_,
            (unsigned long long)RangeStart,(unsigned long long)(RangeEnd - RangeStart));
    fprintf(Manifest,"  \"rate_axes\": {\"p\": \"%s\", \"q\": \"%s\", \"r\": \"%s\"},\n",
            StateSweepPIsReduced_ == 1 ? "reduced" : "physical",
            StateSweepQIsReduced_ == 1 ? "reduced" : "physical",
            StateSweepRIsReduced_ == 1 ? "reduced" : "physical");
    fprintf(Manifest,"  \"control_groups\": [");
    for ( int Control = 1 ; Control <= NumberOfControlGroups_ ; Control++ ) {
       fprintf(Manifest,"%s{\"index\": %d, \"name\": \"%s\", \"column\": \"%s\"}",Control == 1 ? "" : ", ",
               Control,StateSweepSafeColumnToken(ControlSurfaceGroup_[Control].Name()).c_str(),StateSweepControlColumn(Control).c_str());
    }
    fprintf(Manifest,"],\n  \"design_states\": [");
    for ( size_t i = 0 ; i < StateSweepDesignNames_.size() ; i++ ) {
       fprintf(Manifest,"%s{\"name\": \"%s\", \"column\": \"%s\", \"value\": %.17g}",
               i == 0 ? "" : ", ",StateSweepDesignNames_[i].c_str(),StateSweepDesignNames_[i].c_str(),StateSweepDesignValues_[i]);
    }
    fprintf(Manifest,"],\n  \"wing_loads\": [");
    std::vector<double> ManifestWingAreas;
    std::vector< std::vector<double> > ManifestWingCenters;
    std::vector< std::vector<double> > ManifestWingFrames;
    StateSweepWingPlanformGeometry(ManifestWingAreas,ManifestWingCenters,ManifestWingFrames);
    for ( size_t i = 0 ; i < StateSweepWingLoads_.size() ; i++ ) {
       fprintf(Manifest,"%s{\"name\": \"%s\", \"surface\": %d, \"reference_point\": [%.17g, %.17g, %.17g], \"planform_area\": %.17g, \"planform_center\": [%.17g, %.17g, %.17g], \"frame\": {\"chord\": [%.17g, %.17g, %.17g], \"span\": [%.17g, %.17g, %.17g], \"normal\": [%.17g, %.17g, %.17g]}, \"components\": [\"viscous\", \"surface_inviscid\", \"total\", \"wake_inviscid\", \"moment_about_planform_center\"]}",
               i == 0 ? "" : ", ",StateSweepWingLoads_[i].Name.c_str(),StateSweepWingLoads_[i].Surface,
               StateSweepWingLoads_[i].Center[0],StateSweepWingLoads_[i].Center[1],StateSweepWingLoads_[i].Center[2],
               ManifestWingAreas[i],ManifestWingCenters[i][0],ManifestWingCenters[i][1],ManifestWingCenters[i][2],
               ManifestWingFrames[i][0],ManifestWingFrames[i][1],ManifestWingFrames[i][2],
               ManifestWingFrames[i][3],ManifestWingFrames[i][4],ManifestWingFrames[i][5],
               ManifestWingFrames[i][6],ManifestWingFrames[i][7],ManifestWingFrames[i][8]);
    }
    fprintf(Manifest,"],\n  \"combined_wings\": [");
    std::vector<std::string> ManifestWingNames = StateSweepWingOutputNames();
    for ( size_t i = StateSweepWingLoads_.size() ; i < ManifestWingNames.size() ; i++ ) {
       fprintf(Manifest,"%s\"%s\"",i == StateSweepWingLoads_.size() ? "" : ", ",ManifestWingNames[i].c_str());
    }
    fprintf(Manifest,"],\n  \"hinge_pressure_loads\": [");
    if ( StateSweepHingeLoads_ ) {
       std::vector<std::string> HingeColumns = StateSweepHingeColumns();
       for ( int i = 1 ; i <= VSPAERO().VSPGeom().NumberOfControlSurfaces() ; i++ ) {
          CONTROL_SURFACE &Surface = VSPAERO().VSPGeom().ControlSurface(i);
          int SurfaceID = Surface.NumberOfLoops() > 0
                        ? VSPAERO().VSPGeom().Grid(0).LoopList(Surface.LoopList(1)).SurfaceID() : 0;
          const char *WingName = "";
          for ( size_t Wing = 0 ; Wing < StateSweepWingLoads_.size() ; Wing++ ) {
             if ( StateSweepWingLoads_[Wing].Surface == SurfaceID ) { WingName = StateSweepWingLoads_[Wing].Name.c_str(); break; }
          }
          fprintf(Manifest,"%s{\"index\": %d, \"name\": \"%s\", \"column\": \"%s\", \"wing\": \"%s\", \"origin\": [%.17g, %.17g, %.17g], \"direction\": [%.17g, %.17g, %.17g]}",
                  i == 1 ? "" : ", ",i,Surface.Name(),HingeColumns[i].c_str(),WingName,
                  Surface.HingeNode_1(0),Surface.HingeNode_1(1),Surface.HingeNode_1(2),
                  Surface.HingeVec(0),Surface.HingeVec(1),Surface.HingeVec(2));
       }
    }
    fprintf(Manifest,"]\n}\n");
    fclose(Manifest);

    printf("State Sweep: %llu aerodynamic solves, %llu output rows, chunk size %llu.\n",
           (unsigned long long)AerodynamicCases,(unsigned long long)TotalRows,(unsigned long long)StateSweepChunkSize_);
    if ( NextRow == RangeEndRow ) { printf("State Sweep range is already complete.\n"); return; }

    // State Sweep owns the compact CSV output. Avoid a potentially enormous ADB
    // solution stream while preserving the legacy output behavior of other modes.
    VSPAERO().NoADBFile() = 1;

    WakeArchive WakeOutput(NextRow);
    FILE *Csv = NULL;
    uint64_t OpenChunk = UINT64_MAX;
    uint64_t StartAerodynamicCase = NextRow / (uint64_t)NumberOfReCrefs_;
    uint64_t EndAerodynamicCase = RangeEnd;
    if ( StateSweepProcessCases_ > 0 && StateSweepProcessCases_ < RangeEnd - StartAerodynamicCase ) {
       EndAerodynamicCase = StartAerodynamicCase + StateSweepProcessCases_;
    }
    printf("State Sweep process batch: aerodynamic cases %llu through %llu.\n",
           (unsigned long long)StartAerodynamicCase,
           (unsigned long long)(EndAerodynamicCase > 0 ? EndAerodynamicCase - 1 : 0));
    double ProfileProcessStart = StateSweepProfile_ ? StateSweepProfileClock() : 0.;
    double ProfileSolveSeconds = 0.;
    double ProfileReynoldsSeconds = 0.;
    double ProfileOutputSeconds = 0.;
    uint64_t ReusedInvariantCases = 0;
    uint64_t ContinuationAttempts = 0;
    uint64_t ContinuationAccepted = 0;
    uint64_t ContinuationColdStarts = 0;
    uint64_t ContinuationFallbacks = 0;
    uint64_t ContinuationWakeIterations = 0;
    VSPAERO().StateSweepProfiling() = StateSweepProfile_;
    if ( StateSweepProfile_ ) VSPAERO().ResetStateSweepProfile();
    const bool PolarReSolves = !StallPolarTablePath_.empty() && NumberOfReCrefs_ > 1;
    const int UseContinuation = StateSweepContinuation_ && !PolarReSolves;
    if (PolarReSolves) printf("XFOIL stall polars: solve circulation at every Reynolds value; cold starts across Reynolds.\n");
    int PreviousMachIndex = -1;
    int PreviousAlphaIndex = -1;
    int PreviousBetaIndex = -1;
    std::vector<size_t> PreviousControlIndex;
    for ( uint64_t AeroCase = StartAerodynamicCase ; AeroCase < EndAerodynamicCase ; AeroCase++ ) {
       uint64_t Decoder = AeroCase;
       std::vector<size_t> ControlIndex(NumberOfControlGroups_ + 1,0);
       size_t RIndex, QIndex, PIndex;
       int AlphaIndex, MachIndex, BetaIndex;
       if ( StateSweepFastOrder_ ) {
          // Keep the aerodynamic matrix invariants together: rates vary fastest,
          // followed by incidence, while Mach and control state vary slowest.
          RIndex = (size_t)(Decoder % StateSweepR_.size()); Decoder /= (uint64_t)StateSweepR_.size();
          QIndex = (size_t)(Decoder % StateSweepQ_.size()); Decoder /= (uint64_t)StateSweepQ_.size();
          PIndex = (size_t)(Decoder % StateSweepP_.size()); Decoder /= (uint64_t)StateSweepP_.size();
          AlphaIndex = (int)(Decoder % (uint64_t)NumberOfAoAs_) + 1; Decoder /= (uint64_t)NumberOfAoAs_;
          BetaIndex = (int)(Decoder % (uint64_t)NumberOfBetas_) + 1; Decoder /= (uint64_t)NumberOfBetas_;
          MachIndex = (int)(Decoder % (uint64_t)NumberOfMachs_) + 1; Decoder /= (uint64_t)NumberOfMachs_;
          for ( int Control = NumberOfControlGroups_ ; Control >= 1 ; Control-- ) {
             ControlIndex[Control] = (size_t)(Decoder % StateSweepControls_[Control].size());
             Decoder /= (uint64_t)StateSweepControls_[Control].size();
          }
       }

       else {
          for ( int Control = NumberOfControlGroups_ ; Control >= 1 ; Control-- ) {
             ControlIndex[Control] = (size_t)(Decoder % StateSweepControls_[Control].size());
             Decoder /= (uint64_t)StateSweepControls_[Control].size();
          }
          RIndex = (size_t)(Decoder % StateSweepR_.size()); Decoder /= (uint64_t)StateSweepR_.size();
          QIndex = (size_t)(Decoder % StateSweepQ_.size()); Decoder /= (uint64_t)StateSweepQ_.size();
          PIndex = (size_t)(Decoder % StateSweepP_.size()); Decoder /= (uint64_t)StateSweepP_.size();
          AlphaIndex = (int)(Decoder % (uint64_t)NumberOfAoAs_) + 1; Decoder /= (uint64_t)NumberOfAoAs_;
          MachIndex = (int)(Decoder % (uint64_t)NumberOfMachs_) + 1; Decoder /= (uint64_t)NumberOfMachs_;
          BetaIndex = (int)(Decoder % (uint64_t)NumberOfBetas_) + 1;
       }

       double PInput = StateSweepP_[PIndex], QInput = StateSweepQ_[QIndex], RInput = StateSweepR_[RIndex];
       double P = StateSweepPIsReduced_ == 1 ? 2. * Vinf_ * PInput / Bref_ : PInput;
       double Q = StateSweepQIsReduced_ == 1 ? 2. * Vinf_ * QInput / Cref_ : QInput;
       double R = StateSweepRIsReduced_ == 1 ? 2. * Vinf_ * RInput / Bref_ : RInput;
       double PHat = StateSweepPIsReduced_ == 1 ? PInput : ( Vinf_ > 0. ? P * Bref_ / (2. * Vinf_) : NAN );
       double QHat = StateSweepQIsReduced_ == 1 ? QInput : ( Vinf_ > 0. ? Q * Cref_ / (2. * Vinf_) : NAN );
       double RHat = StateSweepRIsReduced_ == 1 ? RInput : ( Vinf_ > 0. ? R * Bref_ / (2. * Vinf_) : NAN );

       VSPAERO().Mach() = MachList_[MachIndex];
       VSPAERO().AngleOfAttack() = AoAList_[AlphaIndex] * TORAD;
       VSPAERO().AngleOfBeta() = BetaList_[BetaIndex] * TORAD;
       VSPAERO().RotationalRate_p() = P; VSPAERO().RotationalRate_q() = Q; VSPAERO().RotationalRate_r() = R;
       for ( int Control = 1 ; Control <= NumberOfControlGroups_ ; Control++ ) {
          ControlSurfaceGroup_[Control].ControlSurface_DeflectionAngle() = StateSweepControls_[Control][ControlIndex[Control]];
       }
       ApplyControlDeflections();
       // These interaction lists and preconditioners include wake geometry.
       // Equal Mach/control indices do not make spatial selections invariant.
       // Retain fast traversal/continuation, but rebuild each case's setup.
       int ReuseInvariantSetup = 0;
       VSPAERO().StateSweepReuseInitialInteractionList() = ReuseInvariantSetup;
       VSPAERO().StateSweepReusePreconditioner() = ReuseInvariantSetup;
       VSPAERO().StateSweepReuseWakeInteractionLists() = 0;
       // A relaxed wake is only a useful initial condition for a nearby flow
       // direction. Large incidence jumps can converge to a path-dependent
       // wake within the configured iteration cap, so start those blocks cold.
       int NearbyFlowDirection = PreviousAlphaIndex > 0 && PreviousBetaIndex > 0 &&
                                 fabs(AoAList_[AlphaIndex] - AoAList_[PreviousAlphaIndex]) <= 10. &&
                                 fabs(BetaList_[BetaIndex] - BetaList_[PreviousBetaIndex]) <= 10.;
       int ContinuePreviousState = UseContinuation &&
                                   PreviousMachIndex == MachIndex &&
                                   PreviousControlIndex == ControlIndex &&
                                   NearbyFlowDirection;
       VSPAERO().StateSweepContinuationEnabled() = UseContinuation;
       VSPAERO().StateSweepEarlyConvergenceEnabled() = StateSweepEarlyConvergence_;
       VSPAERO().StateSweepContinuationMinWakeIterations() = StateSweepContinuationMinWakeIterations_;
       VSPAERO().StateSweepContinuationCirculationTolerance() = StateSweepContinuationCirculationTolerance_;
       VSPAERO().StateSweepContinuationWakeTolerance() = StateSweepContinuationWakeTolerance_;
       VSPAERO().StateSweepContinuationLoadTolerance() = StateSweepContinuationLoadTolerance_;
       VSPAERO().RestartFromPreviousSolve() = ContinuePreviousState;
       if ( UseContinuation ) {
          if ( ContinuePreviousState ) {
             ContinuationAttempts++;
             ContinuationAccepted++;
          }
          else {
             ContinuationColdStarts++;
          }
       }
       if ( ReuseInvariantSetup ) ReusedInvariantCases++;
       PreviousMachIndex = MachIndex;
       PreviousAlphaIndex = AlphaIndex;
       PreviousBetaIndex = BetaIndex;
       PreviousControlIndex = ControlIndex;
       VSPAERO().ReCref() = ReCrefList_[1];
       VSPAERO().SaveRestartFile() = VSPAERO().DoRestart() = 0;
       snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE,"State Sweep: %llu",(unsigned long long)AeroCase);
       // Native solver output files must be opened on the first solve of this
       // process, including when a sweep resumes in the middle of its grid.
       uint64_t RunCase = (AeroCase - StartAerodynamicCase) * (PolarReSolves ? NumberOfReCrefs_ : 1) + 1;
       int SolverCase = (int)((RunCase - 1) % (uint64_t)(INT_MAX - 1)) + 1;
       // A negative case closes files that were opened by case 1.  A singleton
       // process must therefore remain case +1; process exit flushes/closes it.
       if ( !UseContinuation && !PolarReSolves && AeroCase + 1 == EndAerodynamicCase && RunCase > 1 ) SolverCase = -SolverCase;
       double ProfileStart = StateSweepProfile_ ? StateSweepProfileClock() : 0.;
       VSPAERO().Solve(SolverCase);
       ContinuationWakeIterations += (uint64_t)VSPAERO().StateSweepContinuationWakeIterationsThisSolve();
       if ( UseContinuation ) {
          if ( ContinuePreviousState && VSPAERO().StateSweepContinuationFailedThisSolve() ) {
             printf("State Sweep continuation failed for case %llu; retrying cold.\n",
                    (unsigned long long)AeroCase);
             ContinuationFallbacks++;
             ContinuationAccepted--;
             ContinuationColdStarts++;
             VSPAERO().RestartFromPreviousSolve() = 0;
             VSPAERO().Solve(SolverCase);
             ContinuationWakeIterations += (uint64_t)VSPAERO().StateSweepContinuationWakeIterationsThisSolve();
          }
       }
       if ( StateSweepProfile_ ) ProfileSolveSeconds += StateSweepProfileClock() - ProfileStart;

       for ( int ReynoldsIndex = 1 ; ReynoldsIndex <= NumberOfReCrefs_ ; ReynoldsIndex++ ) {
          uint64_t Row = AeroCase * (uint64_t)NumberOfReCrefs_ + (uint64_t)(ReynoldsIndex - 1);
          VSPAERO().ReCref() = ReCrefList_[ReynoldsIndex];
          if ( ReynoldsIndex > 1 ) {
             if ( StateSweepProfile_ ) ProfileStart = StateSweepProfileClock();
             if (PolarReSolves) {
                VSPAERO().RestartFromPreviousSolve() = 0;
                uint64_t ReRunCase = RunCase + ReynoldsIndex - 1;
                int ReSolverCase = (int)((ReRunCase - 1) % (uint64_t)(INT_MAX - 1)) + 1;
                if (AeroCase + 1 == EndAerodynamicCase && ReynoldsIndex == NumberOfReCrefs_)
                   ReSolverCase = -ReSolverCase;
                VSPAERO().Solve(ReSolverCase);
                ContinuationWakeIterations += (uint64_t)VSPAERO().StateSweepContinuationWakeIterationsThisSolve();
             } else VSPAERO().ReCalculateForces();
             if ( StateSweepProfile_ ) ProfileReynoldsSeconds += StateSweepProfileClock() - ProfileStart;
          }
          if ( Row < NextRow ) continue;
          StateSweepValidateVehicleResults();
          const double RateCoordinates[] = {PHat,QHat,RHat};
          StateSweepRequireFinite(RateCoordinates,3,"reduced rate coordinate (requires positive Vinf)");
          // Validate all optional data before emitting even the row prefix. A
          // rejected case must not leave an appendable partial CSV row.
          const std::vector<double> OptionalLoads = StateSweepValidatedOptionalLoads();
          if ( StateSweepProfile_ ) ProfileStart = StateSweepProfileClock();
          if (StateSweepSaveWakes_) WakeOutput.save(VSPAERO(),Directory,Row,StateSweepChunkSize_);
          uint64_t Chunk = Row / StateSweepChunkSize_;
          if ( Csv == NULL || Chunk != OpenChunk ) {
             if ( Csv != NULL ) fclose(Csv);
             char CsvPath[MAX_CHAR_SIZE];
             snprintf(CsvPath,sizeof(CsvPath),"%s/part-%06llu.csv",Directory,(unsigned long long)Chunk);
             Csv = fopen(CsvPath,"a+");
             if ( Csv == NULL ) { printf("Could not open State Sweep output: %s\n",CsvPath); exit(1); }
             fseek(Csv,0,SEEK_END);
             if ( ftell(Csv) == 0 ) StateSweepWriteCsvHeader(Csv);
             OpenChunk = Chunk;
          }
          fprintf(Csv,"%llu,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g",
                  (unsigned long long)Row,MachList_[MachIndex],ReCrefList_[ReynoldsIndex],Vinf_,
                  AoAList_[AlphaIndex],BetaList_[BetaIndex],PHat,QHat,RHat,P,Q,R);
          for ( int Control = 1 ; Control <= NumberOfControlGroups_ ; Control++ ) {
             fprintf(Csv,",%.17g",StateSweepControls_[Control][ControlIndex[Control]]);
          }
          for ( size_t i = 0 ; i < StateSweepDesignValues_.size() ; i++ ) fprintf(Csv,",%.17g",StateSweepDesignValues_[i]);
          double CFx = VSPAERO().CFox() + VSPAERO().CFiwx();
          double CFy = VSPAERO().CFoy() + VSPAERO().CFiwy();
          double CFz = VSPAERO().CFoz() + VSPAERO().CFiwz();
          double CMx = VSPAERO().CMox() + VSPAERO().CMix();
          double CMy = VSPAERO().CMoy() + VSPAERO().CMiy();
          double CMz = VSPAERO().CMoz() + VSPAERO().CMiz();
          double CL = VSPAERO().CLo() + VSPAERO().CLiw();
          double CD = VSPAERO().CDo() + VSPAERO().CDiw();
          double CS = VSPAERO().CSo() + VSPAERO().CSiw();
          fprintf(Csv,",%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g,%.17g",
                  CFx,CFy,CFz,CMx,CMy,CMz,CL,CD,CS,-CMx,CMy,-CMz,VSPAERO().MinStallFactor());
          StateSweepWriteOptionalLoads(Csv,OptionalLoads);
          fprintf(Csv,"\n");
          fflush(Csv);
          NextRow = Row + 1;
          StateSweepWriteCheckpoint(CheckpointPath,Hash,NextRow,TotalRows);
          if ( StateSweepProfile_ ) ProfileOutputSeconds += StateSweepProfileClock() - ProfileStart;
          if ( NextRow % 100 == 0 || NextRow == TotalRows ) {
             printf("State Sweep progress: %llu / %llu rows.\n",(unsigned long long)NextRow,(unsigned long long)TotalRows);
          }
       }
    }
    if ( Csv != NULL ) fclose(Csv);
    if ( StateSweepProfile_ ) {
       double ProfileProcessSeconds = StateSweepProfileClock() - ProfileProcessStart;
       char ProfilePath[MAX_CHAR_SIZE];
       snprintf(ProfilePath,sizeof(ProfilePath),"%s/profile.json",Directory);
       FILE *Profile = fopen(ProfilePath,"w");
       if ( Profile == NULL ) { printf("Could not write State Sweep profile: %s\n",ProfilePath); exit(1); }
       fprintf(Profile,"{\n");
       fprintf(Profile,"  \"format\": \"vspaero-state-sweep-profile\",\n  \"format_version\": 1,\n");
       fprintf(Profile,"  \"aerodynamic_cases\": %llu,\n",
               (unsigned long long)(EndAerodynamicCase - StartAerodynamicCase));
       fprintf(Profile,"  \"output_rows\": %llu,\n",
               (unsigned long long)((EndAerodynamicCase - StartAerodynamicCase) * (uint64_t)NumberOfReCrefs_));
       fprintf(Profile,"  \"threads\": %d,\n",NumberOfThreads_);
       fprintf(Profile,"  \"reused_invariant_setup_cases\": %llu,\n",(unsigned long long)ReusedInvariantCases);
       fprintf(Profile,"  \"continuation_attempts\": %llu,\n",(unsigned long long)ContinuationAttempts);
       fprintf(Profile,"  \"continuation_accepted\": %llu,\n",(unsigned long long)ContinuationAccepted);
       fprintf(Profile,"  \"continuation_cold_starts\": %llu,\n",(unsigned long long)ContinuationColdStarts);
       fprintf(Profile,"  \"continuation_fallbacks\": %llu,\n",(unsigned long long)ContinuationFallbacks);
       fprintf(Profile,"  \"total_wake_iterations\": %llu,\n",(unsigned long long)ContinuationWakeIterations);
       fprintf(Profile,"  \"seconds\": {\n");
       fprintf(Profile,"    \"process_total\": %.17g,\n",ProfileProcessSeconds);
       fprintf(Profile,"    \"solver_calls\": %.17g,\n",ProfileSolveSeconds);
       fprintf(Profile,"    \"wake_initialization\": %.17g,\n",VSPAERO().StateSweepProfileWakeInitialization());
       fprintf(Profile,"    \"interaction_lists\": %.17g,\n",VSPAERO().StateSweepProfileInteractionLists());
       fprintf(Profile,"    \"preconditioner\": %.17g,\n",VSPAERO().StateSweepProfilePreconditioner());
       fprintf(Profile,"    \"wake_iterations\": %.17g,\n",VSPAERO().StateSweepProfileIterations());
       fprintf(Profile,"    \"linear_solve_with_wake_update\": %.17g,\n",VSPAERO().StateSweepProfileLinearSolve());
       fprintf(Profile,"    \"force_integration\": %.17g,\n",VSPAERO().StateSweepProfileForces());
       fprintf(Profile,"    \"additional_reynolds_force_recalculation\": %.17g,\n",ProfileReynoldsSeconds);
       fprintf(Profile,"    \"csv_and_checkpoint_output\": %.17g\n",ProfileOutputSeconds);
       fprintf(Profile,"  }\n}\n");
       fclose(Profile);
       printf("State Sweep profile: %s\n",ProfilePath);
    }
    if ( NextRow < RangeEndRow ) {
       printf("State Sweep process batch complete at row %llu / %llu for this range; resume to continue.\n",
              (unsigned long long)NextRow,(unsigned long long)RangeEndRow);
    }
}

/*##############################################################################
#                                                                              #
#                                   Solve                                      #
#                                                                              #
##############################################################################*/

void Solve(void)
{

    int i, j, k, p, Case, NumCases, ****CaseList;
    double AR, E, Ewake, LoD, LoDwake, CL, CLwake;
    char PolarFileName[MAX_CHAR_SIZE];
    FILE *PolarFile;

    if ( SteadyOptimization_ ) {
       VSPAERO().ResetStateSweepProfile();
       VSPAERO().StateSweepProfiling() = SolverOptimizationProfile_;
       VSPAERO().StateSweepContinuationEnabled() = 1;
       VSPAERO().StateSweepEarlyConvergenceEnabled() = 1;
       VSPAERO().StateSweepContinuationMinWakeIterations() = StateSweepContinuationMinWakeIterations_;
       VSPAERO().StateSweepContinuationCirculationTolerance() = StateSweepContinuationCirculationTolerance_;
       VSPAERO().StateSweepContinuationWakeTolerance() = StateSweepContinuationWakeTolerance_;
       VSPAERO().StateSweepContinuationLoadTolerance() = StateSweepContinuationLoadTolerance_;
    }

    ApplyControlDeflections();
    
    NumCases = NumberOfBetas_ * NumberOfMachs_ * NumberOfAoAs_ * NumberOfReCrefs_;
    
    CaseList = new int***[NumberOfBetas_ + 1];
    
    for ( i = 1 ; i <= NumberOfBetas_ ; i++ ) {
       
       CaseList[i] = new int**[NumberOfMachs_ + 1];
       
       for ( j = 1 ; j <= NumberOfMachs_; j++ ) {
          
          CaseList[i][j] = new int*[NumberOfAoAs_ + 1];
             
          for ( k = 1 ; k <= NumberOfAoAs_ ; k++ ) {
             
             CaseList[i][j][k] = new int[NumberOfReCrefs_ + 1];
             
          }
          
       }
       
    }
    
    Case = 0;

    for ( i = 1 ; i <= NumberOfBetas_ ; i++ ) {
       
       for ( j = 1 ; j <= NumberOfMachs_; j++ ) {
          
          VSPAERO().RestartFromPreviousSolve() = 0;
             
          for ( k = 1 ; k <= NumberOfAoAs_ ; k++ ) {
             
             Case++;
             
             CaseList[i][j][k][1] = Case;
             
             // Set free stream conditions
             
             VSPAERO().AngleOfBeta()   = BetaList_[i] * TORAD;
             VSPAERO().Mach()          = MachList_[j];  
             VSPAERO().AngleOfAttack() =  AoAList_[k] * TORAD;
     
             VSPAERO().RotationalRate_p() = 0.;
             VSPAERO().RotationalRate_q() = 0.;
             VSPAERO().RotationalRate_r() = 0.;

             if ( SteadyOptimization_ ) {
                // Keep each public steady-sweep state cold. Carrying a relaxed wake
                // between incidence points introduces measurable path dependence when
                // WakeIters is small. Cross-case setup caches are also disabled because
                // their small coefficient changes failed strict official-reference parity.
                VSPAERO().RestartFromPreviousSolve() = 0;
                VSPAERO().StateSweepReuseInitialInteractionList() = 0;
                VSPAERO().StateSweepReusePreconditioner() = 0;
                VSPAERO().StateSweepReuseWakeInteractionLists() = 0;
             }

             // Set a comment line
             
             snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Case: %-d ...",Case);
             
             if ( DoGroundEffectsAnalysis_ ) snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"AoA: %7.3f ... H: %8.3f",-VSPAERO().VehicleRotationAngleVector(1),HeightAboveGround_);

             // Solve this case
             
             if ( SaveRestartFile_ ) VSPAERO().SaveRestartFile() = 1;
   
             if ( DoRestartRun_    ) VSPAERO().DoRestart() = 1;
             
             if ( Case == 1 || Case < NumCases ) {
                
                if ( RestartAndInterrogateSolution_ ) {
                   
                   VSPAERO().RestartAndInterrogateSolution(Case);
                   
                }
                
                else {
          
                   VSPAERO().Solve(Case);
                   
                }
                
             }
             
             else {
               
                if ( RestartAndInterrogateSolution_ ) {
                   
                   VSPAERO().RestartAndInterrogateSolution(-Case);
                   
                }
                                
                else {
                                   
                   VSPAERO().Solve(-Case);
                   
                }
                
             }

             // KJ inviscid forces
             
             CLiForCase[Case]  =  VSPAERO().CLi(); 
             CDiForCase[Case]  =  VSPAERO().CDi();       
             CSiForCase[Case]  =  VSPAERO().CSi();        
                                  
             CFixForCase[Case] =  VSPAERO().CFix();
             CFiyForCase[Case] =  VSPAERO().CFiy();       
             CFizForCase[Case] =  VSPAERO().CFiz();       
                                  
             CMixForCase[Case] =  VSPAERO().CMix();      
             CMiyForCase[Case] =  VSPAERO().CMiy();      
             CMizForCase[Case] =  VSPAERO().CMiz();    
              
             CMilForCase[Case] = -VSPAERO().CMix();      
             CMimForCase[Case] =  VSPAERO().CMiy();      
             CMinForCase[Case] = -VSPAERO().CMiz();  

             // Wake inviscid forces
             
             CLwForCase[Case]  =  VSPAERO().CLiw(); 
             CDwForCase[Case]  =  VSPAERO().CDiw();       
             CSwForCase[Case]  =  VSPAERO().CSiw();        
                                             
             CFwxForCase[Case] =  VSPAERO().CFiwx();
             CFwyForCase[Case] =  VSPAERO().CFiwy();       
             CFwzForCase[Case] =  VSPAERO().CFiwz();       

             // Viscous forces and moments

             CLoForCase[Case]  =  VSPAERO().CLo(); 
             CDoForCase[Case]  =  VSPAERO().CDo();       
             CSoForCase[Case]  =  VSPAERO().CSo();        
                                  
             CFoxForCase[Case] =  VSPAERO().CFox();
             CFoyForCase[Case] =  VSPAERO().CFoy();       
             CFozForCase[Case] =  VSPAERO().CFoz();       
                                  
             CMoxForCase[Case] =  VSPAERO().CMox();      
             CMoyForCase[Case] =  VSPAERO().CMoy();      
             CMozForCase[Case] =  VSPAERO().CMoz();    
             
             CMolForCase[Case] = -VSPAERO().CMox();      
             CMomForCase[Case] =  VSPAERO().CMoy();      
             CMonForCase[Case] = -VSPAERO().CMoz();       
          
             // Total forces and moments, based on wake forces
             
             CLtForCase[Case]  =  VSPAERO().CLo() + VSPAERO().CLiw(); 
             CDtForCase[Case]  =  VSPAERO().CDo() + VSPAERO().CDiw();         
             CStForCase[Case]  =  VSPAERO().CSo() + VSPAERO().CSiw();         
                             
             CFtxForCase[Case] =  VSPAERO().CFox() + VSPAERO().CFiwx();
             CFtyForCase[Case] =  VSPAERO().CFoy() + VSPAERO().CFiwy();      
             CFtzForCase[Case] =  VSPAERO().CFoz() + VSPAERO().CFiwz();       
                              
             CMtxForCase[Case] =  VSPAERO().CMox() + VSPAERO().CMix();           
             CMtyForCase[Case] =  VSPAERO().CMoy() + VSPAERO().CMiy();         
             CMtzForCase[Case] =  VSPAERO().CMoz() + VSPAERO().CMiz(); 
             
             CMtlForCase[Case] = -VSPAERO().CMox() - VSPAERO().CMix();           
             CMtmForCase[Case] =  VSPAERO().CMoy() + VSPAERO().CMiy();           
             CMtnForCase[Case] = -VSPAERO().CMoz() - VSPAERO().CMiz();         
             
             // Stall factor
             
             MinStallFactor[Case] = VSPAERO().MinStallFactor();
                          
             // Loop over any ReCref cases
             
             for ( p = 2 ; p <= NumberOfReCrefs_ ; p++ ) {
                
                Case++;
                
                CaseList[i][j][k][p] = Case;
                
                ReCref_ = ReCrefList_[p];
     
                VSPAERO().ReCref() = ReCref_;
                
                if (!StallPolarTablePath_.empty()) {
                   VSPAERO().RestartFromPreviousSolve() = 0;
                   VSPAERO().Solve(Case < NumCases ? Case : -Case);
                } else VSPAERO().ReCalculateForces();
                
                // KJ inviscid forces
                
                CLiForCase[Case]  =  VSPAERO().CLi(); 
                CDiForCase[Case]  =  VSPAERO().CDi();       
                CSiForCase[Case]  =  VSPAERO().CSi();        
                                     
                CFixForCase[Case] =  VSPAERO().CFix();
                CFiyForCase[Case] =  VSPAERO().CFiy();       
                CFizForCase[Case] =  VSPAERO().CFiz();       
                                     
                CMixForCase[Case] =  VSPAERO().CMix();      
                CMiyForCase[Case] =  VSPAERO().CMiy();      
                CMizForCase[Case] =  VSPAERO().CMiz();    
                 
                CMilForCase[Case] = -VSPAERO().CMix();      
                CMimForCase[Case] =  VSPAERO().CMiy();      
                CMinForCase[Case] = -VSPAERO().CMiz();  
                
                // Wake inviscid forces
                
                CLwForCase[Case]  =  VSPAERO().CLiw(); 
                CDwForCase[Case]  =  VSPAERO().CDiw();       
                CSwForCase[Case]  =  VSPAERO().CSiw();        
                                              
                CFwxForCase[Case] =  VSPAERO().CFiwx();
                CFwyForCase[Case] =  VSPAERO().CFiwy();       
                CFwzForCase[Case] =  VSPAERO().CFiwz();       

                // Viscous forces
                
                CLoForCase[Case]  =  VSPAERO().CLo(); 
                CDoForCase[Case]  =  VSPAERO().CDo();       
                CSoForCase[Case]  =  VSPAERO().CSo();        
                                     
                CFoxForCase[Case] =  VSPAERO().CFox();
                CFoyForCase[Case] =  VSPAERO().CFoy();       
                CFozForCase[Case] =  VSPAERO().CFoz();       
                                     
                CMoxForCase[Case] =  VSPAERO().CMox();      
                CMoyForCase[Case] =  VSPAERO().CMoy();      
                CMozForCase[Case] =  VSPAERO().CMoz();    
                
                CMolForCase[Case] = -VSPAERO().CMox();      
                CMomForCase[Case] =  VSPAERO().CMoy();      
                CMonForCase[Case] = -VSPAERO().CMoz();     

                // Total forces and moments, based on wake forces
                
                CLtForCase[Case]  =  VSPAERO().CLo() + VSPAERO().CLiw(); 
                CDtForCase[Case]  =  VSPAERO().CDo() + VSPAERO().CDiw();         
                CStForCase[Case]  =  VSPAERO().CSo() + VSPAERO().CSiw();         
                                
                CFtxForCase[Case] =  VSPAERO().CFox() + VSPAERO().CFiwx();
                CFtyForCase[Case] =  VSPAERO().CFoy() + VSPAERO().CFiwy();      
                CFtzForCase[Case] =  VSPAERO().CFoz() + VSPAERO().CFiwz();       
                                 
                CMtxForCase[Case] =  VSPAERO().CMox() + VSPAERO().CMix();           
                CMtyForCase[Case] =  VSPAERO().CMoy() + VSPAERO().CMiy();         
                CMtzForCase[Case] =  VSPAERO().CMoz() + VSPAERO().CMiz(); 
                
                CMtlForCase[Case] = -VSPAERO().CMox() - VSPAERO().CMix();           
                CMtmForCase[Case] =  VSPAERO().CMoy() + VSPAERO().CMiy();           
                CMtnForCase[Case] = -VSPAERO().CMoz() - VSPAERO().CMiz();      
                
                // Stall factor
                
                MinStallFactor[Case] = VSPAERO().MinStallFactor();                
                             
             } 
             
             ReCref_ = ReCrefList_[1];
  
             VSPAERO().ReCref() = ReCref_;             
                
             printf("\n");
             
             if ( RestartFromPreviousSolve_ ) VSPAERO().RestartFromPreviousSolve() = 1;

          }
          
       }
       
    }

    // Write out final integrated force data
    
    snprintf(PolarFileName,sizeof(PolarFileName)*sizeof(char),"%s.polar",FileName);

    if ( (PolarFile = fopen(PolarFileName,"w")) == NULL ) {

       printf("Could not open the polar file output! \n");

       exit(1);

    }    
   
                     //1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456 1234567890123456            
   
    fprintf(PolarFile,"                                                                    Surface Integration Forces and Moments -->                                                                                                                                                                                                                                                                                                                                                                                                                                                                   Wake Induced Forces -->  \n");                
    fprintf(PolarFile,"                                                                    Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Surf-Su Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake-Wake \n");
    fprintf(PolarFile,"      Beta             Mach             AoA             Re/1e6             CLo             CLi            CLtot              CDo              CDi             CDtot              CSo              CSi            CStot               L/D              E               CMox             CMoy             CMoz             CMix             CMiy             CMiz             CMxtot           CMytot           CMztot           CFox             CFoy             CFoz             CFix             CFiy             CFiz             CFxtot           CFytot           CFztot           CLwtot           CDwtot           CSwtot           CLiw             CDiw             CSiw             CFwxtot          CFwytot          CFwztot         CFiwx            CFiwy            CFiwz           LoDw              Ew            StallFactor \n");

    // Write out polars, note these are written out in a different order than they were calculated above - we group them by Re number
    
    for ( p = 1 ; p <= NumberOfReCrefs_ ; p++ ) {

       for ( i = 1 ; i <= NumberOfBetas_ ; i++ ) {
          
          for ( j = 1 ; j <= NumberOfMachs_; j++ ) {
                
             for ( k = 1 ; k <= NumberOfAoAs_ ; k++ ) {
 
                Case = CaseList[i][j][k][p];
                   
                AR = Bref_ * Bref_ / Sref_;
                
                // Surface integration 
                
                CL =  CLiForCase[Case] +  CLoForCase[Case];
   
                E = ( CL * CL / ( PI * AR) ) / CDiForCase[Case];
                
                LoD = (CLiForCase[Case] +  CLoForCase[Case])/(CDiForCase[Case] + CDoForCase[Case]);
             
                // Wake integration 
                
                CLwake =  CLiForCase[Case] +  CLoForCase[Case];
   
                Ewake = ( CLwake * CLwake / ( PI * AR) ) / CDwForCase[Case];
                
                LoDwake = (CLwForCase[Case] +  CLoForCase[Case])/(CDwForCase[Case] + CDoForCase[Case]);
                
                fprintf(PolarFile,"%16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf \n",
                        BetaList_[i],
                        MachList_[j],
                        AoAList_[k],
                        ReCrefList_[p]/1.e6,   
                        
                              
                        CLoForCase[Case],               
                        CLiForCase[Case],
                        CLiForCase[Case] + CLoForCase[Case],
                        CDoForCase[Case],
                        CDiForCase[Case],
                        CDiForCase[Case] + CDoForCase[Case],
                        CSoForCase[Case],
                        CSiForCase[Case],
                        CSiForCase[Case] + CSoForCase[Case],            
                        LoD,
                        E,     
                        CMoxForCase[Case],
                        CMoyForCase[Case],
                        CMozForCase[Case],                             
                        CMixForCase[Case],
                        CMiyForCase[Case],
                        CMizForCase[Case],
                        CMixForCase[Case] + CMoxForCase[Case],
                        CMiyForCase[Case] + CMoyForCase[Case],            
                        CMizForCase[Case] + CMozForCase[Case],       
                        CFoxForCase[Case],            
                        CFoyForCase[Case],            
                        CFozForCase[Case],  
                        CFixForCase[Case],            
                        CFiyForCase[Case],            
                        CFizForCase[Case],   
                                                     
                        CFixForCase[Case] + CFoxForCase[Case],            
                        CFiyForCase[Case] + CFoyForCase[Case],            
                        CFizForCase[Case] + CFozForCase[Case],                     
                
                        CLwForCase[Case] + CLoForCase[Case],
                        CDwForCase[Case] + CDoForCase[Case],
                        CSwForCase[Case] + CSoForCase[Case],
                
                        CLwForCase[Case],
                        CDwForCase[Case],
                        CSwForCase[Case],
                        
                        CFwxForCase[Case] + CFoxForCase[Case],            
                        CFwyForCase[Case] + CFoyForCase[Case],            
                        CFwzForCase[Case] + CFozForCase[Case],    
                                      
                        CFwxForCase[Case],
                        CFwyForCase[Case],
                        CFwzForCase[Case],
                        
                        LoDwake,
                        Ewake,
                        
                        VSPAERO().MinStallFactor());
               
                            
             
             
             
             
             
             
             // fprintf(PolarFile,"%16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf %16.12lf\n",             
             //         double(BetaList_[i]),
             //         double(MachList_[j]),
             //         double(AoAList_[k]),
             //         double(ReCrefList_[p])/1.e6,
             //         double(CLForCase[Case]),
             //         double(CDoForCase[Case]),
             //         double(CDForCase[Case] - CDoForCase[Case]),
             //         double(CDForCase[Case]),
             //         double(CDtForCase[Case]),
             //         double(CDoForCase[Case] + CDtForCase[Case]),
             //         double(CSForCase[Case]),            
             //         double(CLForCase[Case]/(CDForCase[Case])),
             //         double(E),
             //         double(CFxForCase[Case]),
             //         double(CFyForCase[Case]),
             //         double(CFzForCase[Case]),
             //         double(CMxForCase[Case]),
             //         double(CMyForCase[Case]),
             //         double(CMzForCase[Case]),
             //         double(CMlForCase[Case]),       
             //         double(CMmForCase[Case]),       
             //         double(CMnForCase[Case]),
             //         double(OptimizationFunctionForCase[Case]));
                           
             }
             
          }
          
       }       
       
    }
    
    if ( SteadyOptimization_ && SolverOptimizationProfile_ ) {
       printf("VSPAERO_OPT_PROFILE mode=steady wake_init=%.6f interaction=%.6f preconditioner=%.6f iterations=%.6f linear=%.6f forces=%.6f\n",
              VSPAERO().StateSweepProfileWakeInitialization(), VSPAERO().StateSweepProfileInteractionLists(),
              VSPAERO().StateSweepProfilePreconditioner(), VSPAERO().StateSweepProfileIterations(),
              VSPAERO().StateSweepProfileLinearSolve(), VSPAERO().StateSweepProfileForces());
    }
    fclose(PolarFile);

}

/*##############################################################################
#                                                                              #
#                 FiniteDifference_StabilityAndControlSolve                    #
#                                                                              #
##############################################################################*/

void StoreStabilityCaseResults(int Case)
{
    CLtForCase[Case]  = VSPAERO().CLo() + VSPAERO().CLiw();
    CDtForCase[Case]  = VSPAERO().CDo() + VSPAERO().CDiw();
    CStForCase[Case]  = VSPAERO().CSo() + VSPAERO().CSiw();

    CFtxForCase[Case] = VSPAERO().CFox() + VSPAERO().CFiwx();
    CFtyForCase[Case] = VSPAERO().CFoy() + VSPAERO().CFiwy();
    CFtzForCase[Case] = VSPAERO().CFoz() + VSPAERO().CFiwz();

    CMtxForCase[Case] = VSPAERO().CMox() + VSPAERO().CMix();
    CMtyForCase[Case] = VSPAERO().CMoy() + VSPAERO().CMiy();
    CMtzForCase[Case] = VSPAERO().CMoz() + VSPAERO().CMiz();

    CMtlForCase[Case] = -VSPAERO().CMox() - VSPAERO().CMix();
    CMtmForCase[Case] =  VSPAERO().CMoy() + VSPAERO().CMiy();
    CMtnForCase[Case] = -VSPAERO().CMoz() - VSPAERO().CMiz();
}

void FiniteDifference_StabilityAndControlSolve(void)
{

    int i, j, k, p, ic, jc, kc, Found, Case, Case0, Deriv, TotalCases, CaseTotal;
    char StabFileName[MAX_CHAR_SIZE], VorviewFltFileName[MAX_CHAR_SIZE];
    FILE *StabilityMapFile = NULL;
    
    // Open the stability and control output file
    
    snprintf(StabFileName,sizeof(StabFileName)*sizeof(char),"%s.stab",FileName);

    if ( (StabFile = fopen(StabFileName,"w")) == NULL ) {

       printf("Could not open the stability and control file for output! \n");

       exit(1);

    }
    
    // Open the vorview flt
    
    snprintf(VorviewFltFileName,sizeof(VorviewFltFileName)*sizeof(char),"%s.flt",FileName);

    if ( (VorviewFlt = fopen(VorviewFltFileName,"w")) == NULL ) {

       printf("Could not open the vorview flt stability and control file for output! \n");

       exit(1);

    }

    if ( StabilityMapCsv_ ) {
       char StabilityMapFileName[MAX_CHAR_SIZE];
       snprintf(StabilityMapFileName,sizeof(StabilityMapFileName),"%s.stability_cases.csv",FileName);
       StabilityMapFile = fopen(StabilityMapFileName,"w");
       if ( StabilityMapFile == NULL ) {
          printf("Could not open the Stability Map case CSV for output!\n");
          exit(1);
       }
       StabilityMapWriteRawHeader(StabilityMapFile);
    }
   
    VSPAERO().ForwardGMRESConvergenceFactor() = ForwardGMRESConvergenceFactor_;

    if ( StabilityOptimization_ ) {
       VSPAERO().ResetStateSweepProfile();
       VSPAERO().StateSweepProfiling() = SolverOptimizationProfile_;
       VSPAERO().StateSweepContinuationEnabled() = 1;
       VSPAERO().StateSweepEarlyConvergenceEnabled() = 1;
       VSPAERO().StateSweepContinuationMinWakeIterations() = StateSweepContinuationMinWakeIterations_;
       VSPAERO().StateSweepContinuationCirculationTolerance() = StateSweepContinuationCirculationTolerance_;
       VSPAERO().StateSweepContinuationWakeTolerance() = StateSweepContinuationWakeTolerance_;
       VSPAERO().StateSweepContinuationLoadTolerance() = StateSweepContinuationLoadTolerance_;
    }
     
    int SelectedDerivativeCount = 0;
    int SelectedControlCount = 0;
    for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) if ( StabControlGroupSelected(i) ) SelectedControlCount++;
    for ( size_t Selected = 0 ; Selected < StabSelectedControlGroups_.size() ; Selected++ ) {
       if ( StabSelectedControlGroups_[Selected] > NumberOfControlGroups_ ) {
          printf("Selected stability control group %d is unavailable; model has %d groups.\n",
                 StabSelectedControlGroups_[Selected],NumberOfControlGroups_);
          exit(1);
       }
    }
    if ( StabDerivativeFlags_ & STAB_DERIV_ALPHA ) SelectedDerivativeCount++;
    if ( StabDerivativeFlags_ & STAB_DERIV_BETA  ) SelectedDerivativeCount++;
    if ( StabDerivativeFlags_ & STAB_DERIV_MACH  ) SelectedDerivativeCount++;
    if ( StabDerivativeFlags_ & STAB_DERIV_P     ) SelectedDerivativeCount++;
    if ( StabDerivativeFlags_ & STAB_DERIV_Q     ) SelectedDerivativeCount++;
    if ( StabDerivativeFlags_ & STAB_DERIV_R     ) SelectedDerivativeCount++;

    TotalCases = ( 1 + 2 * SelectedDerivativeCount
                     + ( ( StabDerivativeFlags_ & STAB_DERIV_CONTROLS ) ? 2 * SelectedControlCount : 0 ) )
                   * NumberOfMachs_ * NumberOfAoAs_ * NumberOfBetas_;
    
    Case = CaseTotal = 0;
    uint64_t StabilityMapPoint = 0;
    
    for ( ic = 1 ; ic <= NumberOfBetas_ ; ic++ ) {
       
       for ( jc = 1 ; jc <= NumberOfMachs_; jc++ ) {
             
          for ( kc = 1 ; kc <= NumberOfAoAs_ ; kc++ ) {
             
             Case++;
                          
             // Set free stream conditions
             
             Beta_ = BetaList_[ic];
             Mach_ = MachList_[jc];  
             AoA_  =  AoAList_[kc];
             uint64_t CurrentStabilityMapPoint = StabilityMapPoint++;

             // Set Control surface group deflection to un-perturbed control surface deflections

             ApplyControlDeflections();
             
             // Perform stability and control calculation for this Mach, Alpha, Beta condition
      
             Delta_AoA_     = StabStepAlpha_;
             Delta_Beta_    = StabStepBeta_;
             Delta_Mach_    = StabStepMach_;
             if ( StabDerivativeFlags_ & STAB_DERIV_MACH ) {
                if ( Mach_ <= 0. ) {
                   printf("Cannot calculate symmetric Mach derivatives at Mach <= 0.\n");
                   exit(1);
                }
                Delta_Mach_ = MIN(Delta_Mach_, Mach_);
                while ( ABS(Mach_ + Delta_Mach_ - 1.) <= 0.01 || ABS(Mach_ - Delta_Mach_ - 1.) <= 0.01 ) Delta_Mach_ *= 0.5;
             }
             if ( ( StabDerivativeFlags_ & ( STAB_DERIV_P | STAB_DERIV_Q | STAB_DERIV_R ) ) && Vinf_ <= 0. ) {
                printf("P/Q/R stability derivatives require Vinf > 0 for reduced-rate normalization.\n");
                exit(1);
             }
             if ( StabStepPIsReduced_ == 1 && Bref_ <= 0. ) { printf("-stab-step-phat requires Bref > 0.\n"); exit(1); }
             if ( StabStepQIsReduced_ == 1 && Cref_ <= 0. ) { printf("-stab-step-qhat requires Cref > 0.\n"); exit(1); }
             if ( StabStepRIsReduced_ == 1 && Bref_ <= 0. ) { printf("-stab-step-rhat requires Bref > 0.\n"); exit(1); }
             Delta_P_       = StabStepPIsReduced_ == 1 ? 2. * Vinf_ * StabStepPHat_ / Bref_ : StabStepP_;
             Delta_Q_       = StabStepQIsReduced_ == 1 ? 2. * Vinf_ * StabStepQHat_ / Cref_ : StabStepQ_;
             Delta_R_       = StabStepRIsReduced_ == 1 ? 2. * Vinf_ * StabStepRHat_ / Bref_ : StabStepR_;
             Delta_Control_ = StabStepControl_;
         
             Case = 1;
         
             Case0 = Case;
             
             // Stability derivative cases
         
             for ( Deriv = 1 ; Deriv <= 7 ; Deriv++ ) {
         
                 Stab_MachList_[Case] = Mach_;
                  Stab_AoAList_[Case] = AoA_;
                 Stab_BetaList_[Case] = Beta_;
         
                RotationalRate_pList_[Case] = 0.;
                RotationalRate_qList_[Case] = 0.;
                RotationalRate_rList_[Case] = 0.;
         
                Case++;
         
             }
         
             // Perturb in alpha
                          
             Stab_AoAList_[Case0 + 1] = AoA_ + Delta_AoA_;
              
             // Perturb in Beta
                 
             Stab_BetaList_[Case0 + 2] = Beta_ + Delta_Beta_;
             
             // Perturb roll rate
         
             RotationalRate_pList_[Case0 + 3] = Delta_P_;
             RotationalRate_qList_[Case0 + 3] = 0.;
             RotationalRate_rList_[Case0 + 3] = 0.;    
         
             // Perturb pitch rate
         
             RotationalRate_pList_[Case0 + 4] = 0.;
             RotationalRate_qList_[Case0 + 4] = Delta_Q_;
             RotationalRate_rList_[Case0 + 4] = 0.;    
             
             // Perturb yaw rate
         
             RotationalRate_pList_[Case0 + 5] = 0.;
             RotationalRate_qList_[Case0 + 5] = 0.;
             RotationalRate_rList_[Case0 + 5] = Delta_R_;  
             
             // Perturb Mach number
         
             Stab_MachList_[Case0 + 6] = Mach_ + Delta_Mach_;
          
             printf("Calculating Stability Derivatives... \n"); 
         
             for ( Case = 1 ; Case <= NumStabCases_ ; Case++ ) {

                if ( Case == 2 && !( StabDerivativeFlags_ & STAB_DERIV_ALPHA ) ) continue;
                if ( Case == 3 && !( StabDerivativeFlags_ & STAB_DERIV_BETA  ) ) continue;
                if ( Case == 4 && !( StabDerivativeFlags_ & STAB_DERIV_P     ) ) continue;
                if ( Case == 5 && !( StabDerivativeFlags_ & STAB_DERIV_Q     ) ) continue;
                if ( Case == 6 && !( StabDerivativeFlags_ & STAB_DERIV_R     ) ) continue;
                if ( Case == 7 && !( StabDerivativeFlags_ & STAB_DERIV_MACH  ) ) continue;
                
                CaseTotal++;

                printf("Calculating stability derivative solve: %d of %d \n",CaseTotal,TotalCases);
                
                // Set free stream conditions
                
                VSPAERO().Mach()          = Stab_MachList_[Case];
                VSPAERO().AngleOfAttack() =  Stab_AoAList_[Case] * TORAD;
                VSPAERO().AngleOfBeta()   = Stab_BetaList_[Case] * TORAD;
         
                VSPAERO().RotationalRate_p() = RotationalRate_pList_[Case];
                VSPAERO().RotationalRate_q() = RotationalRate_qList_[Case];
                VSPAERO().RotationalRate_r() = RotationalRate_rList_[Case];

                if ( StabilityOptimization_ ) {
                   // Stability perturbations remain cold and independent so positive and
                   // negative derivatives cannot depend on traversal order.  Alpha, beta,
                   // and rate cases may still reuse Mach/geometry-invariant setup.
                   VSPAERO().RestartFromPreviousSolve() = 0;
                   VSPAERO().StateSweepReuseInitialInteractionList() = 0;
                   VSPAERO().StateSweepReusePreconditioner() = 0;
                   VSPAERO().StateSweepReuseWakeInteractionLists() = 0;
                }
                
                // Set a comment line

                if ( Case == 1 ) snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Base Aero         ");
                if ( Case == 2 ) snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Alpha      +%5.3lf",Delta_AoA_);
                if ( Case == 3 ) snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Beta       +%5.3lf",Delta_Beta_);
                if ( Case == 4 ) snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Roll Rate  +%5.3lf",Delta_P_);
                if ( Case == 5 ) snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Pitch Rate +%5.3lf",Delta_Q_);
                if ( Case == 6 ) snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Yaw Rate   +%5.3lf",Delta_R_);
                if ( Case == 7 ) snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Mach       +%5.3lf",Delta_Mach_);         
                
                // Solve this case
                
                VSPAERO().SaveRestartFile() = VSPAERO().DoRestart() = 0;
         
                if ( CaseTotal < TotalCases ) {
                   
                   VSPAERO().Solve(CaseTotal);
                   
                }
                
                else {
                   
                   VSPAERO().Solve(-CaseTotal);
                   
                }         
                   
                // KJ inviscid forces
                
                CLiForCase[Case]  =  VSPAERO().CLi(); 
                CDiForCase[Case]  =  VSPAERO().CDi();       
                CSiForCase[Case]  =  VSPAERO().CSi();        
                                     
                CFixForCase[Case] =  VSPAERO().CFix();
                CFiyForCase[Case] =  VSPAERO().CFiy();       
                CFizForCase[Case] =  VSPAERO().CFiz();       
                                     
                CMixForCase[Case] =  VSPAERO().CMix();      
                CMiyForCase[Case] =  VSPAERO().CMiy();      
                CMizForCase[Case] =  VSPAERO().CMiz();    
                 
                CMilForCase[Case] = -VSPAERO().CMix();      
                CMimForCase[Case] =  VSPAERO().CMiy();      
                CMinForCase[Case] = -VSPAERO().CMiz();  
                
                // Wake inviscid forces
                
                CLwForCase[Case]  =  VSPAERO().CLiw(); 
                CDwForCase[Case]  =  VSPAERO().CDiw();       
                CSwForCase[Case]  =  VSPAERO().CSiw();        
                                              
                CFwxForCase[Case] =  VSPAERO().CFiwx();
                CFwyForCase[Case] =  VSPAERO().CFiwy();       
                CFwzForCase[Case] =  VSPAERO().CFiwz();       

                // Viscous forces
                
                CLoForCase[Case]  =  VSPAERO().CLo(); 
                CDoForCase[Case]  =  VSPAERO().CDo();       
                CSoForCase[Case]  =  VSPAERO().CSo();        
                                     
                CFoxForCase[Case] =  VSPAERO().CFox();
                CFoyForCase[Case] =  VSPAERO().CFoy();       
                CFozForCase[Case] =  VSPAERO().CFoz();       
                                     
                CMoxForCase[Case] =  VSPAERO().CMox();      
                CMoyForCase[Case] =  VSPAERO().CMoy();      
                CMozForCase[Case] =  VSPAERO().CMoz();    
                
                CMolForCase[Case] = -VSPAERO().CMox();      
                CMomForCase[Case] =  VSPAERO().CMoy();      
                CMonForCase[Case] = -VSPAERO().CMoz();                  

                // Total forces and moments, based on wake forces
                
                CLtForCase[Case]  =  VSPAERO().CLo() + VSPAERO().CLiw(); 
                CDtForCase[Case]  =  VSPAERO().CDo() + VSPAERO().CDiw();         
                CStForCase[Case]  =  VSPAERO().CSo() + VSPAERO().CSiw();         
                                
                CFtxForCase[Case] =  VSPAERO().CFox() + VSPAERO().CFiwx();
                CFtyForCase[Case] =  VSPAERO().CFoy() + VSPAERO().CFiwy();      
                CFtzForCase[Case] =  VSPAERO().CFoz() + VSPAERO().CFiwz();       
                                 
                CMtxForCase[Case] =  VSPAERO().CMox() + VSPAERO().CMix();           
                CMtyForCase[Case] =  VSPAERO().CMoy() + VSPAERO().CMiy();         
                CMtzForCase[Case] =  VSPAERO().CMoz() + VSPAERO().CMiz(); 
                
                CMtlForCase[Case] = -VSPAERO().CMox() - VSPAERO().CMix();           
                CMtmForCase[Case] =  VSPAERO().CMoy() + VSPAERO().CMiy();           
                CMtnForCase[Case] = -VSPAERO().CMoz() - VSPAERO().CMiz();         

                if ( StabilityMapFile != NULL ) {
                   const char *DerivativeName = "base";
                   double Coordinate = 0.;
                   if ( Case == 2 ) { DerivativeName = "alpha_rad"; Coordinate = Delta_AoA_ * TORAD; }
                   if ( Case == 3 ) { DerivativeName = "beta_rad"; Coordinate = Delta_Beta_ * TORAD; }
                   if ( Case == 4 ) {
                      DerivativeName = StabStepPIsReduced_ == 1 ? "p_hat" : "p_rad_per_tunit";
                      Coordinate = StabStepPIsReduced_ == 1 ? StabStepPHat_ : Delta_P_;
                   }
                   if ( Case == 5 ) {
                      DerivativeName = StabStepQIsReduced_ == 1 ? "q_hat" : "q_rad_per_tunit";
                      Coordinate = StabStepQIsReduced_ == 1 ? StabStepQHat_ : Delta_Q_;
                   }
                   if ( Case == 6 ) {
                      DerivativeName = StabStepRIsReduced_ == 1 ? "r_hat" : "r_rad_per_tunit";
                      Coordinate = StabStepRIsReduced_ == 1 ? StabStepRHat_ : Delta_R_;
                   }
                   if ( Case == 7 ) { DerivativeName = "mach"; Coordinate = Delta_Mach_; }
                   StabilityMapWriteRawRow(
                      StabilityMapFile,CurrentStabilityMapPoint,DerivativeName,
                      Case == 1 ? "base" : "positive",Coordinate,0,0.);

                   // Polar stall limits make circulation Reynolds-dependent.
                   // Re-solve perturbed and restored states when those limits are active.
                   if ( Case == 1 && ( StabDerivativeFlags_ & STAB_DERIV_REYNOLDS ) ) {
                      double BaseReynolds = VSPAERO().ReCref();
                      double PositiveReynolds = BaseReynolds * (1. + StabStepReynoldsFraction_);
                      double NegativeReynolds = BaseReynolds * (1. - StabStepReynoldsFraction_);
                      VSPAERO().ReCref() = PositiveReynolds;
                      if (!StallPolarTablePath_.empty()) {
                         VSPAERO().RestartFromPreviousSolve() = 0;
                         VSPAERO().Solve(2);
                      } else VSPAERO().ReCalculateForces();
                      StabilityMapWriteRawRow(
                         StabilityMapFile,CurrentStabilityMapPoint,"ln_reynolds","positive",
                         log(PositiveReynolds/BaseReynolds),0,0.);
                      VSPAERO().ReCref() = NegativeReynolds;
                      if (!StallPolarTablePath_.empty()) {
                         VSPAERO().RestartFromPreviousSolve() = 0;
                         VSPAERO().Solve(2);
                      } else VSPAERO().ReCalculateForces();
                      StabilityMapWriteRawRow(
                         StabilityMapFile,CurrentStabilityMapPoint,"ln_reynolds","negative",
                         log(NegativeReynolds/BaseReynolds),0,0.);
                      VSPAERO().ReCref() = BaseReynolds;
                      if (!StallPolarTablePath_.empty()) {
                         VSPAERO().RestartFromPreviousSolve() = 0;
                         VSPAERO().Solve(2);
                      } else VSPAERO().ReCalculateForces();
                   }
                }
             
                printf("\n");
         
             }
             
             Case--;
             
             // Now do the control derivatives
             
             printf("Calculating Control Derivatives... \n"); 
          
             for ( i = 1 ; i <= ( ( StabDerivativeFlags_ & STAB_DERIV_CONTROLS ) ? NumberOfControlGroups_ : 0 ) ; i++ ) {

                if ( !StabControlGroupSelected(i) ) continue;
                
                CaseTotal++;
                
                printf("Calculating control derivative solve: %d of %d (group %d) \n",
                       CaseTotal,TotalCases,i);
                
                // Initialize to unperturbed free stream conditions
                
                VSPAERO().Mach()          = Stab_MachList_[1];
                VSPAERO().AngleOfAttack() =  Stab_AoAList_[1] * TORAD;
                VSPAERO().AngleOfBeta()   = Stab_BetaList_[1] * TORAD;
             
                VSPAERO().RotationalRate_p() = RotationalRate_pList_[1];
                VSPAERO().RotationalRate_q() = RotationalRate_qList_[1];
                VSPAERO().RotationalRate_r() = RotationalRate_rList_[1];
             
                // Perturb controls
             
                Case = NumStabCases_ + i;
                
                k = 1;
                
                for ( j = 1 ; j <= ControlSurfaceGroup_[i].NumberOfControlSurfaces() ; j++ ) {
                  
                   printf("Looking for: %s \n",ControlSurfaceGroup_[i].ControlSurface_Name(j));fflush(NULL);
                   
                   Found = 0;
             
                   p = 1;
                   
                   while ( p <= VSPAERO().VSPGeom().NumberOfControlSurfaces() && !Found ) {
                      
                      printf("Checking: %s \n",VSPAERO().VSPGeom().ControlSurface(p).Name());fflush(NULL);
           
                      if ( strstr(VSPAERO().VSPGeom().ControlSurface(p).Name(), ControlSurfaceGroup_[i].ControlSurface_Name(j)) != NULL ) {
               
                         Found = 1;
                      
                         VSPAERO().VSPGeom().ControlSurface(p).DeflectionAngle() += ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j) * Delta_Control_ * TORAD;

                      }
                      
                      p++;
                     
                   }
                     
                   if ( !Found ) {
                      
                      printf("Could not find control surface: %s in control surface group: %s \n",
                              ControlSurfaceGroup_[i].ControlSurface_Name(j),
                              ControlSurfaceGroup_[i].Name()); fflush(NULL);
                              
                      exit(1);
                      
                   }
                  
                }
                
                // Set a comment line
             
                snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Deflecting Control Group: %-d",i);
               
                // Now solve

                if ( StabilityOptimization_ ) {
                   VSPAERO().RestartFromPreviousSolve() = 0;
                   VSPAERO().StateSweepReuseInitialInteractionList() = 0;
                   VSPAERO().StateSweepReusePreconditioner() = 0;
                   VSPAERO().StateSweepReuseWakeInteractionLists() = 0;
                }
               
                if ( CaseTotal < TotalCases ) {
                   
                   VSPAERO().Solve(CaseTotal);
                   
                }
                
                else {
                   
                   VSPAERO().Solve(-CaseTotal);
                   
                }         

                // KJ inviscid forces
                
                CLiForCase[Case]  =  VSPAERO().CLi(); 
                CDiForCase[Case]  =  VSPAERO().CDi();       
                CSiForCase[Case]  =  VSPAERO().CSi();        
                                     
                CFixForCase[Case] =  VSPAERO().CFix();
                CFiyForCase[Case] =  VSPAERO().CFiy();       
                CFizForCase[Case] =  VSPAERO().CFiz();       
                                     
                CMixForCase[Case] =  VSPAERO().CMix();      
                CMiyForCase[Case] =  VSPAERO().CMiy();      
                CMizForCase[Case] =  VSPAERO().CMiz();    
                 
                CMilForCase[Case] = -VSPAERO().CMix();      
                CMimForCase[Case] =  VSPAERO().CMiy();      
                CMinForCase[Case] = -VSPAERO().CMiz();  
                
                // Wake inviscid forces
                
                CLwForCase[Case]  =  VSPAERO().CLiw(); 
                CDwForCase[Case]  =  VSPAERO().CDiw();       
                CSwForCase[Case]  =  VSPAERO().CSiw();        
                                              
                CFwxForCase[Case] =  VSPAERO().CFiwx();
                CFwyForCase[Case] =  VSPAERO().CFiwy();       
                CFwzForCase[Case] =  VSPAERO().CFiwz();       

                // Viscous forces
                
                CLoForCase[Case]  =  VSPAERO().CLo(); 
                CDoForCase[Case]  =  VSPAERO().CDo();       
                CSoForCase[Case]  =  VSPAERO().CSo();        
                                     
                CFoxForCase[Case] =  VSPAERO().CFox();
                CFoyForCase[Case] =  VSPAERO().CFoy();       
                CFozForCase[Case] =  VSPAERO().CFoz();       
                                     
                CMoxForCase[Case] =  VSPAERO().CMox();      
                CMoyForCase[Case] =  VSPAERO().CMoy();      
                CMozForCase[Case] =  VSPAERO().CMoz();    
                
                CMolForCase[Case] = -VSPAERO().CMox();      
                CMomForCase[Case] =  VSPAERO().CMoy();      
                CMonForCase[Case] = -VSPAERO().CMoz();     
                
                // Total forces and moments, based on wake forces
                
                CLtForCase[Case]  =  VSPAERO().CLo() + VSPAERO().CLiw(); 
                CDtForCase[Case]  =  VSPAERO().CDo() + VSPAERO().CDiw();         
                CStForCase[Case]  =  VSPAERO().CSo() + VSPAERO().CSiw();         
                                
                CFtxForCase[Case] =  VSPAERO().CFox() + VSPAERO().CFiwx();
                CFtyForCase[Case] =  VSPAERO().CFoy() + VSPAERO().CFiwy();      
                CFtzForCase[Case] =  VSPAERO().CFoz() + VSPAERO().CFiwz();       
                                 
                CMtxForCase[Case] =  VSPAERO().CMox() + VSPAERO().CMix();           
                CMtyForCase[Case] =  VSPAERO().CMoy() + VSPAERO().CMiy();         
                CMtzForCase[Case] =  VSPAERO().CMoz() + VSPAERO().CMiz(); 
                
                CMtlForCase[Case] = -VSPAERO().CMox() - VSPAERO().CMix();           
                CMtmForCase[Case] =  VSPAERO().CMoy() + VSPAERO().CMiy();           
                CMtnForCase[Case] = -VSPAERO().CMoz() - VSPAERO().CMiz();                               

                if ( StabilityMapFile != NULL ) {
                   std::string DerivativeName = StateSweepSafeColumnToken(
                      ControlSurfaceGroup_[i].Name()) + "_per_deg";
                   StabilityMapWriteRawRow(
                      StabilityMapFile,CurrentStabilityMapPoint,DerivativeName.c_str(),
                      "positive",Delta_Control_,i,Delta_Control_);
                }

                // Reset Control surface group deflection to un-perturbed control surface deflections
             
                ApplyControlDeflections();
             
             }

             // Negative perturbations use indices after the legacy positive
             // cases and positive control cases. Keeping the original indices
             // preserves the established forward-derivative output.

             int NegativeCase = NumStabCases_ + NumberOfControlGroups_;

             for ( Deriv = 2 ; Deriv <= 7 ; Deriv++ ) {

                int Enabled = ( Deriv == 2 && ( StabDerivativeFlags_ & STAB_DERIV_ALPHA ) )
                           || ( Deriv == 3 && ( StabDerivativeFlags_ & STAB_DERIV_BETA  ) )
                           || ( Deriv == 4 && ( StabDerivativeFlags_ & STAB_DERIV_P     ) )
                           || ( Deriv == 5 && ( StabDerivativeFlags_ & STAB_DERIV_Q     ) )
                           || ( Deriv == 6 && ( StabDerivativeFlags_ & STAB_DERIV_R     ) )
                           || ( Deriv == 7 && ( StabDerivativeFlags_ & STAB_DERIV_MACH  ) );

                if ( !Enabled ) continue;

                NegativeCase++;
                CaseTotal++;

                VSPAERO().Mach()             = Mach_;
                VSPAERO().AngleOfAttack()    = AoA_ * TORAD;
                VSPAERO().AngleOfBeta()      = Beta_ * TORAD;
                VSPAERO().RotationalRate_p() = 0.;
                VSPAERO().RotationalRate_q() = 0.;
                VSPAERO().RotationalRate_r() = 0.;

                if ( Deriv == 2 ) VSPAERO().AngleOfAttack()    = ( AoA_  - Delta_AoA_  ) * TORAD;
                if ( Deriv == 3 ) VSPAERO().AngleOfBeta()      = ( Beta_ - Delta_Beta_ ) * TORAD;
                if ( Deriv == 4 ) VSPAERO().RotationalRate_p() = -Delta_P_;
                if ( Deriv == 5 ) VSPAERO().RotationalRate_q() = -Delta_Q_;
                if ( Deriv == 6 ) VSPAERO().RotationalRate_r() = -Delta_R_;
                if ( Deriv == 7 ) VSPAERO().Mach()             = Mach_ - Delta_Mach_;

                if ( StabilityOptimization_ ) {
                   VSPAERO().RestartFromPreviousSolve() = 0;
                   VSPAERO().StateSweepReuseInitialInteractionList() = 0;
                   VSPAERO().StateSweepReusePreconditioner() = 0;
                   VSPAERO().StateSweepReuseWakeInteractionLists() = 0;
                }

                if ( Deriv == 2 ) snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Alpha      -%5.3lf",Delta_AoA_);
                if ( Deriv == 3 ) snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Beta       -%5.3lf",Delta_Beta_);
                if ( Deriv == 4 ) snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Roll Rate  -%5.3lf",Delta_P_);
                if ( Deriv == 5 ) snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Pitch Rate -%5.3lf",Delta_Q_);
                if ( Deriv == 6 ) snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Yaw Rate   -%5.3lf",Delta_R_);
                if ( Deriv == 7 ) snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Mach       -%5.3lf",Delta_Mach_);

                VSPAERO().SaveRestartFile() = VSPAERO().DoRestart() = 0;
                VSPAERO().Solve(CaseTotal < TotalCases ? CaseTotal : -CaseTotal);
                StoreStabilityCaseResults(NegativeCase);

                if ( StabilityMapFile != NULL ) {
                   const char *DerivativeName = "unknown";
                   double Coordinate = 0.;
                   if ( Deriv == 2 ) { DerivativeName = "alpha_rad"; Coordinate = -Delta_AoA_ * TORAD; }
                   if ( Deriv == 3 ) { DerivativeName = "beta_rad"; Coordinate = -Delta_Beta_ * TORAD; }
                   if ( Deriv == 4 ) {
                      DerivativeName = StabStepPIsReduced_ == 1 ? "p_hat" : "p_rad_per_tunit";
                      Coordinate = -(StabStepPIsReduced_ == 1 ? StabStepPHat_ : Delta_P_);
                   }
                   if ( Deriv == 5 ) {
                      DerivativeName = StabStepQIsReduced_ == 1 ? "q_hat" : "q_rad_per_tunit";
                      Coordinate = -(StabStepQIsReduced_ == 1 ? StabStepQHat_ : Delta_Q_);
                   }
                   if ( Deriv == 6 ) {
                      DerivativeName = StabStepRIsReduced_ == 1 ? "r_hat" : "r_rad_per_tunit";
                      Coordinate = -(StabStepRIsReduced_ == 1 ? StabStepRHat_ : Delta_R_);
                   }
                   if ( Deriv == 7 ) { DerivativeName = "mach"; Coordinate = -Delta_Mach_; }
                   StabilityMapWriteRawRow(
                      StabilityMapFile,CurrentStabilityMapPoint,DerivativeName,
                      "negative",Coordinate,0,0.);
                }

             }

             if ( StabDerivativeFlags_ & STAB_DERIV_CONTROLS ) {

                for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) {

                   if ( !StabControlGroupSelected(i) ) continue;

                   NegativeCase++;
                   CaseTotal++;

                   VSPAERO().Mach()             = Mach_;
                   VSPAERO().AngleOfAttack()    = AoA_ * TORAD;
                   VSPAERO().AngleOfBeta()      = Beta_ * TORAD;
                   VSPAERO().RotationalRate_p() = 0.;
                   VSPAERO().RotationalRate_q() = 0.;
                   VSPAERO().RotationalRate_r() = 0.;

                   for ( j = 1 ; j <= ControlSurfaceGroup_[i].NumberOfControlSurfaces() ; j++ ) {
                      Found = 0;
                      p = 1;
                      while ( p <= VSPAERO().VSPGeom().NumberOfControlSurfaces() && !Found ) {
                         if ( strstr(VSPAERO().VSPGeom().ControlSurface(p).Name(), ControlSurfaceGroup_[i].ControlSurface_Name(j)) != NULL ) {
                            Found = 1;
                            VSPAERO().VSPGeom().ControlSurface(p).DeflectionAngle() =
                               ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j)
                               * ( ControlSurfaceGroup_[i].ControlSurface_DeflectionAngle() - Delta_Control_ ) * TORAD;
                         }
                         p++;
                      }
                      if ( !Found ) {
                         printf("Could not find control surface: %s in control surface group: %s\n",
                                ControlSurfaceGroup_[i].ControlSurface_Name(j), ControlSurfaceGroup_[i].Name());
                         exit(1);
                      }
                   }

                   snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Negative Control Group: %-d",i);
                   if ( StabilityOptimization_ ) {
                      VSPAERO().RestartFromPreviousSolve() = 0;
                      VSPAERO().StateSweepReuseInitialInteractionList() = 0;
                      VSPAERO().StateSweepReusePreconditioner() = 0;
                      VSPAERO().StateSweepReuseWakeInteractionLists() = 0;
                   }
                   VSPAERO().SaveRestartFile() = VSPAERO().DoRestart() = 0;
                   VSPAERO().Solve(CaseTotal < TotalCases ? CaseTotal : -CaseTotal);
                   StoreStabilityCaseResults(NegativeCase);
                   if ( StabilityMapFile != NULL ) {
                      std::string DerivativeName = StateSweepSafeColumnToken(
                         ControlSurfaceGroup_[i].Name()) + "_per_deg";
                      StabilityMapWriteRawRow(
                         StabilityMapFile,CurrentStabilityMapPoint,DerivativeName.c_str(),
                         "negative",-Delta_Control_,i,-Delta_Control_);
                   }
                   ApplyControlDeflections();

                }

             }
             
             // Now calculate actual stability derivatives 
             
             CalculateStabilityDerivatives();
             
             // Write them out in the old vorview format... sigh
             
             WriteOutVorviewFLTFile();
             
          }
          
       }
       
    }
                   
    if ( StabilityOptimization_ && SolverOptimizationProfile_ ) {
       printf("VSPAERO_OPT_PROFILE mode=stability wake_init=%.6f interaction=%.6f preconditioner=%.6f iterations=%.6f linear=%.6f forces=%.6f\n",
              VSPAERO().StateSweepProfileWakeInitialization(), VSPAERO().StateSweepProfileInteractionLists(),
              VSPAERO().StateSweepProfilePreconditioner(), VSPAERO().StateSweepProfileIterations(),
              VSPAERO().StateSweepProfileLinearSolve(), VSPAERO().StateSweepProfileForces());
    }
    fclose(StabFile);
    fclose(VorviewFlt);
    if ( StabilityMapFile != NULL ) fclose(StabilityMapFile);
    
}

/*##############################################################################
#                                                                              #
#                           CalculateStabilityDerivatives                      #
#                                                                              #
##############################################################################*/

void CalculateStabilityDerivatives(void)
{

    int n;
    double Delta, SM, X_np;
    char CaseType[MAX_CHAR_SIZE];
    char caseTypeFormatStr[] = "%-22s +%5.3lf %-9s";

    for ( n = 0 ; n < MAXRUNCASES ; n++ ) {
       dCFx_wrt[n] = dCFy_wrt[n] = dCFz_wrt[n] = NAN;
       dCMx_wrt[n] = dCMy_wrt[n] = dCMz_wrt[n] = NAN;
       dCL_wrt[n] = dCD_wrt[n] = dCS_wrt[n] = NAN;
       dCMl_wrt[n] = dCMm_wrt[n] = dCMn_wrt[n] = NAN;
       dCFx_wrt_Backward[n] = dCFx_wrt_Central[n] = NAN;
       dCFy_wrt_Backward[n] = dCFy_wrt_Central[n] = NAN;
       dCFz_wrt_Backward[n] = dCFz_wrt_Central[n] = NAN;
       dCMx_wrt_Backward[n] = dCMx_wrt_Central[n] = NAN;
       dCMy_wrt_Backward[n] = dCMy_wrt_Central[n] = NAN;
       dCMz_wrt_Backward[n] = dCMz_wrt_Central[n] = NAN;
       dCL_wrt_Backward[n] = dCL_wrt_Central[n] = NAN;
       dCD_wrt_Backward[n] = dCD_wrt_Central[n] = NAN;
       dCS_wrt_Backward[n] = dCS_wrt_Central[n] = NAN;
       dCMl_wrt_Backward[n] = dCMl_wrt_Central[n] = NAN;
       dCMm_wrt_Backward[n] = dCMm_wrt_Central[n] = NAN;
       dCMn_wrt_Backward[n] = dCMn_wrt_Central[n] = NAN;
    }

    // Set free stream conditions

    VSPAERO().Mach()          = Mach_;
    VSPAERO().AngleOfAttack() = AoA_  * TORAD;
    VSPAERO().AngleOfBeta()   = Beta_ * TORAD;

    VSPAERO().RotationalRate_p() = 0.;
    VSPAERO().RotationalRate_q() = 0.;
    VSPAERO().RotationalRate_r() = 0.;
        
    // Write out generic header file
        
    VSPAERO().WriteCaseHeader(StabFile);

    fprintf(StabFile,"#\n# Stability derivative configuration\n");
    fprintf(StabFile,"# Selected: alpha=%d beta=%d mach=%d p=%d q=%d r=%d controls=%d\n",
            !!(StabDerivativeFlags_ & STAB_DERIV_ALPHA), !!(StabDerivativeFlags_ & STAB_DERIV_BETA),
            !!(StabDerivativeFlags_ & STAB_DERIV_MACH), !!(StabDerivativeFlags_ & STAB_DERIV_P),
            !!(StabDerivativeFlags_ & STAB_DERIV_Q), !!(StabDerivativeFlags_ & STAB_DERIV_R),
            !!(StabDerivativeFlags_ & STAB_DERIV_CONTROLS));
    fprintf(StabFile,"# Operating point: Alpha=%0.12g deg Beta=%0.12g deg Mach=%0.12g Vinf=%0.12g Lunit/Tunit ReCref=%0.12g\n",
            AoA_, Beta_, Mach_, Vinf_, ReCref_);
    fprintf(StabFile,"# References: Sref=%0.12g Lunit^2 Cref=%0.12g Lunit Bref=%0.12g Lunit CG=(%0.12g,%0.12g,%0.12g) Lunit\n",
            Sref_, Cref_, Bref_, Xcg_, Ycg_, Zcg_);
    fprintf(StabFile,"# Requested steps: Alpha=%0.12g deg Beta=%0.12g deg Mach=%0.12g Control=%0.12g deg\n",
            StabStepAlpha_, StabStepBeta_, StabStepMach_, StabStepControl_);
    fprintf(StabFile,"# Resolved steps: Alpha=%0.12g deg Beta=%0.12g deg Mach=%0.12g Control=%0.12g deg\n",
            Delta_AoA_, Delta_Beta_, Delta_Mach_, Delta_Control_);
    fprintf(StabFile,"# Rate steps: p=%0.12g rad/Tunit phat=%0.12g q=%0.12g rad/Tunit qhat=%0.12g r=%0.12g rad/Tunit rhat=%0.12g\n",
            Delta_P_, Delta_P_ * Bref_ * 0.5 / Vinf_, Delta_Q_, Delta_Q_ * Cref_ * 0.5 / Vinf_,
            Delta_R_, Delta_R_ * Bref_ * 0.5 / Vinf_);
    fprintf(StabFile,"# Rate step sources: p=%s q=%s r=%s\n",
            StabStepPIsReduced_ == 1 ? "reduced" : (StabStepPIsReduced_ == -1 ? "physical" : "legacy_physical_default"),
            StabStepQIsReduced_ == 1 ? "reduced" : (StabStepQIsReduced_ == -1 ? "physical" : "legacy_physical_default"),
            StabStepRIsReduced_ == 1 ? "reduced" : (StabStepRIsReduced_ == -1 ? "physical" : "legacy_physical_default"));
    for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) {
       fprintf(StabFile,"# Control group %d: name=%s base_deflection=%0.12g deg selected=%s\n", n,
               ControlSurfaceGroup_[n].Name(), ControlSurfaceGroup_[n].ControlSurface_DeflectionAngle(),
               StabControlGroupSelected(n) ? "yes" : "no");
    }
    
    // Write out column labels
    
    fprintf(StabFile,"#\n");

    //                123456789012345678901234567890123456789 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012   
    fprintf(StabFile,"Case                   Delta    Units         CFx          CFy          CFz          CMx          CMy          CMz          CL           CD           CS           CMl          CMm          CMn\n");
       
    fprintf(StabFile,"#\n");

    for ( n = 1 ; n <= NumStabCases_ + NumberOfControlGroups_ ; n++ ) {

       if ( n == 2 && !( StabDerivativeFlags_ & STAB_DERIV_ALPHA ) ) continue;
       if ( n == 3 && !( StabDerivativeFlags_ & STAB_DERIV_BETA  ) ) continue;
       if ( n == 4 && !( StabDerivativeFlags_ & STAB_DERIV_P     ) ) continue;
       if ( n == 5 && !( StabDerivativeFlags_ & STAB_DERIV_Q     ) ) continue;
       if ( n == 6 && !( StabDerivativeFlags_ & STAB_DERIV_R     ) ) continue;
       if ( n == 7 && !( StabDerivativeFlags_ & STAB_DERIV_MACH  ) ) continue;
       if ( n  > 7 && !( StabDerivativeFlags_ & STAB_DERIV_CONTROLS ) ) continue;
       if ( n  > 7 && !StabControlGroupSelected(n - NumStabCases_) ) continue;
       
       // Stability derivative cases
                                     //12345678901234567890123456789
                                     
       if ( n == 1 ) snprintf(CaseType,sizeof(CaseType)*sizeof(char),caseTypeFormatStr,"Base_Aero", 0.0,        "n/a"); // note must print a "-" for the units column here or the parser in VSP has a hard time
       if ( n == 2 ) snprintf(CaseType,sizeof(CaseType)*sizeof(char),caseTypeFormatStr,"Alpha",     Delta_AoA_, "deg");
       if ( n == 3 ) snprintf(CaseType,sizeof(CaseType)*sizeof(char),caseTypeFormatStr,"Beta",      Delta_Beta_,"deg");
       if ( n == 4 ) snprintf(CaseType,sizeof(CaseType)*sizeof(char),caseTypeFormatStr,"Roll__Rate",Delta_P_,   "rad/Tunit");
       if ( n == 5 ) snprintf(CaseType,sizeof(CaseType)*sizeof(char),caseTypeFormatStr,"Pitch_Rate",Delta_Q_,   "rad/Tunit");
       if ( n == 6 ) snprintf(CaseType,sizeof(CaseType)*sizeof(char),caseTypeFormatStr,"Yaw___Rate",Delta_R_,   "rad/Tunit");
       if ( n == 7 ) snprintf(CaseType,sizeof(CaseType)*sizeof(char),caseTypeFormatStr,"Mach",      Delta_Mach_,"no_unit");

       if ( n  > 7 ) snprintf(CaseType,sizeof(CaseType)*sizeof(char),caseTypeFormatStr,ControlSurfaceGroup_[n - NumStabCases_].Name(), Delta_Control_, "deg" );
       
       fprintf(StabFile,"%-39s %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f \n",
               CaseType,
               
               CFtxForCase[n],
               CFtyForCase[n],    
               CFtzForCase[n], 
                   
               CMtxForCase[n],  
               CMtyForCase[n],  
               CMtzForCase[n],    
                   
               CLtForCase[n],
               CDtForCase[n],   
               CStForCase[n],
               
               CMtlForCase[n],
               CMtmForCase[n],   
               CMtnForCase[n]);                 
 
       printf("\n");

    }
    
    fprintf(StabFile,"#\n");
    
    // Calculate the stability derivatives and write them out

    for ( n = 2 ; n <= NumStabCases_ ; n++ ) {

       if ( n == 2 && !( StabDerivativeFlags_ & STAB_DERIV_ALPHA ) ) continue;
       if ( n == 3 && !( StabDerivativeFlags_ & STAB_DERIV_BETA  ) ) continue;
       if ( n == 4 && !( StabDerivativeFlags_ & STAB_DERIV_P     ) ) continue;
       if ( n == 5 && !( StabDerivativeFlags_ & STAB_DERIV_Q     ) ) continue;
       if ( n == 6 && !( StabDerivativeFlags_ & STAB_DERIV_R     ) ) continue;
       if ( n == 7 && !( StabDerivativeFlags_ & STAB_DERIV_MACH  ) ) continue;
    
       if ( n == 2  ) Delta =  Delta_AoA_  * TORAD;            // wrt Alpha
       if ( n == 3  ) Delta =  Delta_Beta_ * TORAD;            // wrt Beta
       if ( n == 4  ) Delta =  Delta_P_ * Bref_ * 0.5 / Vinf_; // wrt roll rate
       if ( n == 5  ) Delta =  Delta_Q_ * Cref_ * 0.5 / Vinf_; // wrt pitch rate
       if ( n == 6  ) Delta =  Delta_R_ * Bref_ * 0.5 / Vinf_; // wrt yaw rate
       if ( n == 7  ) Delta =  Delta_Mach_;                    // wrt Mach number

       dCFx_wrt[n] = ( CFtxForCase[n] - CFtxForCase[1] )/Delta;
       dCFy_wrt[n] = ( CFtyForCase[n] - CFtyForCase[1] )/Delta;
       dCFz_wrt[n] = ( CFtzForCase[n] - CFtzForCase[1] )/Delta;
                         
       dCMx_wrt[n] = ( CMtxForCase[n] - CMtxForCase[1] )/Delta;
       dCMy_wrt[n] = ( CMtyForCase[n] - CMtyForCase[1] )/Delta;
       dCMz_wrt[n] = ( CMtzForCase[n] - CMtzForCase[1] )/Delta;
        
       dCL_wrt[n]  = (  CLtForCase[n] -  CLtForCase[1] )/Delta;    
       dCD_wrt[n]  = (  CDtForCase[n] -  CDtForCase[1] )/Delta;    
       dCS_wrt[n]  = (  CStForCase[n] -  CStForCase[1] )/Delta;    
       
       dCMl_wrt[n] = ( CMtlForCase[n] - CMtlForCase[1] )/Delta;
       dCMm_wrt[n] = ( CMtmForCase[n] - CMtmForCase[1] )/Delta;
       dCMn_wrt[n] = ( CMtnForCase[n] - CMtnForCase[1] )/Delta;       

    }

    dCFx_wrt[8] = Mach_ * dCFx_wrt[7];
    dCFy_wrt[8] = Mach_ * dCFy_wrt[7];
    dCFz_wrt[8] = Mach_ * dCFz_wrt[7];

    dCMx_wrt[8] = Mach_ * dCMx_wrt[7];
    dCMy_wrt[8] = Mach_ * dCMy_wrt[7];
    dCMz_wrt[8] = Mach_ * dCMz_wrt[7];

    dCL_wrt[8]  = Mach_ * dCL_wrt[7];
    dCD_wrt[8]  = Mach_ * dCD_wrt[7];
    dCS_wrt[8]  = Mach_ * dCS_wrt[7];
    
    dCMl_wrt[8] = Mach_ * dCMl_wrt[7];
    dCMm_wrt[8] = Mach_ * dCMm_wrt[7];
    dCMn_wrt[8] = Mach_ * dCMn_wrt[7];
    
    // Calculate the control derivatives and write them out

    for ( n = 8 ; n <= ( ( StabDerivativeFlags_ & STAB_DERIV_CONTROLS ) ? NumStabCases_ + NumberOfControlGroups_ : 7 ) ; n++ ) {

       if ( !StabControlGroupSelected(n - NumStabCases_) ) continue;
    
       Delta = Delta_Control_ * TORAD; // wrt control group deflection

       dCFx_wrt[n+1] = ( CFtxForCase[n] - CFtxForCase[1] )/Delta;
       dCFy_wrt[n+1] = ( CFtyForCase[n] - CFtyForCase[1] )/Delta;
       dCFz_wrt[n+1] = ( CFtzForCase[n] - CFtzForCase[1] )/Delta;
                          
       dCMx_wrt[n+1] = ( CMtxForCase[n] - CMtxForCase[1] )/Delta;
       dCMy_wrt[n+1] = ( CMtyForCase[n] - CMtyForCase[1] )/Delta;
       dCMz_wrt[n+1] = ( CMtzForCase[n] - CMtzForCase[1] )/Delta;
        
       dCL_wrt[n+1]  = (  CLtForCase[n] -  CLtForCase[1] )/Delta;    
       dCD_wrt[n+1]  = (  CDtForCase[n] -  CDtForCase[1] )/Delta;    
       dCS_wrt[n+1]  = (  CStForCase[n] -  CStForCase[1] )/Delta;    
       
       dCMl_wrt[n+1] = ( CMtlForCase[n] - CMtlForCase[1] )/Delta;
       dCMm_wrt[n+1] = ( CMtmForCase[n] - CMtmForCase[1] )/Delta;
       dCMn_wrt[n+1] = ( CMtnForCase[n] - CMtnForCase[1] )/Delta;       

    }

    int NegativeOutputCase = NumStabCases_ + NumberOfControlGroups_;
    for ( n = 2 ; n <= 7 ; n++ ) {
       int Enabled = ( n == 2 && ( StabDerivativeFlags_ & STAB_DERIV_ALPHA ) )
                  || ( n == 3 && ( StabDerivativeFlags_ & STAB_DERIV_BETA  ) )
                  || ( n == 4 && ( StabDerivativeFlags_ & STAB_DERIV_P     ) )
                  || ( n == 5 && ( StabDerivativeFlags_ & STAB_DERIV_Q     ) )
                  || ( n == 6 && ( StabDerivativeFlags_ & STAB_DERIV_R     ) )
                  || ( n == 7 && ( StabDerivativeFlags_ & STAB_DERIV_MACH  ) );
       if ( !Enabled ) continue;
       NegativeOutputCase++;
       if ( n == 2 ) snprintf(CaseType,sizeof(CaseType),"%-22s -%5.3lf %-9s","Alpha",Delta_AoA_,"deg");
       if ( n == 3 ) snprintf(CaseType,sizeof(CaseType),"%-22s -%5.3lf %-9s","Beta",Delta_Beta_,"deg");
       if ( n == 4 ) snprintf(CaseType,sizeof(CaseType),"%-22s -%5.3lf %-9s","Roll__Rate",Delta_P_,"rad/Tunit");
       if ( n == 5 ) snprintf(CaseType,sizeof(CaseType),"%-22s -%5.3lf %-9s","Pitch_Rate",Delta_Q_,"rad/Tunit");
       if ( n == 6 ) snprintf(CaseType,sizeof(CaseType),"%-22s -%5.3lf %-9s","Yaw___Rate",Delta_R_,"rad/Tunit");
       if ( n == 7 ) snprintf(CaseType,sizeof(CaseType),"%-22s -%5.3lf %-9s","Mach",Delta_Mach_,"no_unit");
       fprintf(StabFile,"%-39s %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f \n",
               CaseType, CFtxForCase[NegativeOutputCase], CFtyForCase[NegativeOutputCase], CFtzForCase[NegativeOutputCase],
               CMtxForCase[NegativeOutputCase], CMtyForCase[NegativeOutputCase], CMtzForCase[NegativeOutputCase],
               CLtForCase[NegativeOutputCase], CDtForCase[NegativeOutputCase], CStForCase[NegativeOutputCase],
               CMtlForCase[NegativeOutputCase], CMtmForCase[NegativeOutputCase], CMtnForCase[NegativeOutputCase]);
    }
    if ( StabDerivativeFlags_ & STAB_DERIV_CONTROLS ) {
       for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) {
          if ( !StabControlGroupSelected(n) ) continue;
          NegativeOutputCase++;
          snprintf(CaseType,sizeof(CaseType),"%-22s -%5.3lf %-9s",ControlSurfaceGroup_[n].Name(),Delta_Control_,"deg");
          fprintf(StabFile,"%-39s %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f \n",
                  CaseType, CFtxForCase[NegativeOutputCase], CFtyForCase[NegativeOutputCase], CFtzForCase[NegativeOutputCase],
                  CMtxForCase[NegativeOutputCase], CMtyForCase[NegativeOutputCase], CMtzForCase[NegativeOutputCase],
                  CLtForCase[NegativeOutputCase], CDtForCase[NegativeOutputCase], CStForCase[NegativeOutputCase],
                  CMtlForCase[NegativeOutputCase], CMtmForCase[NegativeOutputCase], CMtnForCase[NegativeOutputCase]);
       }
    }

    // Backward and central differences. Negative cases were stored compactly
    // after the legacy positive cases and positive control cases.

    int NegativeCase = NumStabCases_ + NumberOfControlGroups_;

#define CALCULATE_SYMMETRIC_DERIVATIVES(POS, NEG, OUT, DELTA, VALUES, BACKWARD, CENTRAL) \
    BACKWARD[OUT] = ( VALUES[1] - VALUES[NEG] ) / (DELTA); \
    CENTRAL[OUT]  = ( VALUES[POS] - VALUES[NEG] ) / (2. * (DELTA))

#define CALCULATE_ALL_SYMMETRIC(POS, NEG, OUT, DELTA) \
    CALCULATE_SYMMETRIC_DERIVATIVES(POS,NEG,OUT,DELTA,CFtxForCase,dCFx_wrt_Backward,dCFx_wrt_Central); \
    CALCULATE_SYMMETRIC_DERIVATIVES(POS,NEG,OUT,DELTA,CFtyForCase,dCFy_wrt_Backward,dCFy_wrt_Central); \
    CALCULATE_SYMMETRIC_DERIVATIVES(POS,NEG,OUT,DELTA,CFtzForCase,dCFz_wrt_Backward,dCFz_wrt_Central); \
    CALCULATE_SYMMETRIC_DERIVATIVES(POS,NEG,OUT,DELTA,CMtxForCase,dCMx_wrt_Backward,dCMx_wrt_Central); \
    CALCULATE_SYMMETRIC_DERIVATIVES(POS,NEG,OUT,DELTA,CMtyForCase,dCMy_wrt_Backward,dCMy_wrt_Central); \
    CALCULATE_SYMMETRIC_DERIVATIVES(POS,NEG,OUT,DELTA,CMtzForCase,dCMz_wrt_Backward,dCMz_wrt_Central); \
    CALCULATE_SYMMETRIC_DERIVATIVES(POS,NEG,OUT,DELTA,CLtForCase,dCL_wrt_Backward,dCL_wrt_Central); \
    CALCULATE_SYMMETRIC_DERIVATIVES(POS,NEG,OUT,DELTA,CDtForCase,dCD_wrt_Backward,dCD_wrt_Central); \
    CALCULATE_SYMMETRIC_DERIVATIVES(POS,NEG,OUT,DELTA,CStForCase,dCS_wrt_Backward,dCS_wrt_Central); \
    CALCULATE_SYMMETRIC_DERIVATIVES(POS,NEG,OUT,DELTA,CMtlForCase,dCMl_wrt_Backward,dCMl_wrt_Central); \
    CALCULATE_SYMMETRIC_DERIVATIVES(POS,NEG,OUT,DELTA,CMtmForCase,dCMm_wrt_Backward,dCMm_wrt_Central); \
    CALCULATE_SYMMETRIC_DERIVATIVES(POS,NEG,OUT,DELTA,CMtnForCase,dCMn_wrt_Backward,dCMn_wrt_Central)

    for ( n = 2 ; n <= 7 ; n++ ) {
       int Enabled = ( n == 2 && ( StabDerivativeFlags_ & STAB_DERIV_ALPHA ) )
                  || ( n == 3 && ( StabDerivativeFlags_ & STAB_DERIV_BETA  ) )
                  || ( n == 4 && ( StabDerivativeFlags_ & STAB_DERIV_P     ) )
                  || ( n == 5 && ( StabDerivativeFlags_ & STAB_DERIV_Q     ) )
                  || ( n == 6 && ( StabDerivativeFlags_ & STAB_DERIV_R     ) )
                  || ( n == 7 && ( StabDerivativeFlags_ & STAB_DERIV_MACH  ) );
       if ( !Enabled ) continue;
       NegativeCase++;
       if ( n == 2 ) Delta = Delta_AoA_ * TORAD;
       if ( n == 3 ) Delta = Delta_Beta_ * TORAD;
       if ( n == 4 ) Delta = Delta_P_ * Bref_ * 0.5 / Vinf_;
       if ( n == 5 ) Delta = Delta_Q_ * Cref_ * 0.5 / Vinf_;
       if ( n == 6 ) Delta = Delta_R_ * Bref_ * 0.5 / Vinf_;
       if ( n == 7 ) Delta = Delta_Mach_;
       CALCULATE_ALL_SYMMETRIC(n, NegativeCase, n, Delta);
    }

    if ( StabDerivativeFlags_ & STAB_DERIV_MACH ) {
       dCFx_wrt_Backward[8] = Mach_ * dCFx_wrt_Backward[7]; dCFx_wrt_Central[8] = Mach_ * dCFx_wrt_Central[7];
       dCFy_wrt_Backward[8] = Mach_ * dCFy_wrt_Backward[7]; dCFy_wrt_Central[8] = Mach_ * dCFy_wrt_Central[7];
       dCFz_wrt_Backward[8] = Mach_ * dCFz_wrt_Backward[7]; dCFz_wrt_Central[8] = Mach_ * dCFz_wrt_Central[7];
       dCMx_wrt_Backward[8] = Mach_ * dCMx_wrt_Backward[7]; dCMx_wrt_Central[8] = Mach_ * dCMx_wrt_Central[7];
       dCMy_wrt_Backward[8] = Mach_ * dCMy_wrt_Backward[7]; dCMy_wrt_Central[8] = Mach_ * dCMy_wrt_Central[7];
       dCMz_wrt_Backward[8] = Mach_ * dCMz_wrt_Backward[7]; dCMz_wrt_Central[8] = Mach_ * dCMz_wrt_Central[7];
       dCL_wrt_Backward[8]  = Mach_ * dCL_wrt_Backward[7];  dCL_wrt_Central[8]  = Mach_ * dCL_wrt_Central[7];
       dCD_wrt_Backward[8]  = Mach_ * dCD_wrt_Backward[7];  dCD_wrt_Central[8]  = Mach_ * dCD_wrt_Central[7];
       dCS_wrt_Backward[8]  = Mach_ * dCS_wrt_Backward[7];  dCS_wrt_Central[8]  = Mach_ * dCS_wrt_Central[7];
       dCMl_wrt_Backward[8] = Mach_ * dCMl_wrt_Backward[7]; dCMl_wrt_Central[8] = Mach_ * dCMl_wrt_Central[7];
       dCMm_wrt_Backward[8] = Mach_ * dCMm_wrt_Backward[7]; dCMm_wrt_Central[8] = Mach_ * dCMm_wrt_Central[7];
       dCMn_wrt_Backward[8] = Mach_ * dCMn_wrt_Backward[7]; dCMn_wrt_Central[8] = Mach_ * dCMn_wrt_Central[7];
    }

    if ( StabDerivativeFlags_ & STAB_DERIV_CONTROLS ) {
       for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) {
          if ( !StabControlGroupSelected(n) ) continue;
          NegativeCase++;
          CALCULATE_ALL_SYMMETRIC(NumStabCases_ + n, NegativeCase, 8 + n, Delta_Control_ * TORAD);
       }
    }

#undef CALCULATE_ALL_SYMMETRIC
#undef CALCULATE_SYMMETRIC_DERIVATIVES

    // Present each finite-difference method as a complete, independently
    // readable table. The repeated Total column is the unperturbed base value.
#define WRITE_STABILITY_HEADER(METHOD) \
    fprintf(StabFile,"#\n# %s finite-difference derivatives\n",METHOD); \
    fprintf(StabFile,"Coef          Total        Alpha        Beta          p            q            r           Mach         U      "); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) if ( StabControlGroupSelected(n) ) fprintf(StabFile,"  ConGrp_%-3d ",n); fprintf(StabFile,"\n"); \
    fprintf(StabFile,"#              -           rad          rad   reduced_rate reduced_rate reduced_rate      Mach          u      "); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) if ( StabControlGroupSelected(n) ) fprintf(StabFile,"      rad    "); fprintf(StabFile,"\n"); \
    fprintf(StabFile,"#\n")

#define WRITE_STABILITY_ROW(NAME, TOTAL, VALUES) \
    fprintf(StabFile,"%-6s ",NAME); fprintf(StabFile,"%12.7f ",TOTAL); for ( n = 2 ; n <= 8 ; n++ ) fprintf(StabFile,"%12.7f ",VALUES[n]); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) if ( StabControlGroupSelected(n) ) fprintf(StabFile,"%12.7f ",VALUES[8+n]); fprintf(StabFile,"\n")

#define WRITE_STABILITY_TABLE(METHOD, X, Y, Z, MX, MY, MZ, L, D, S, ML, MM, MN) \
    WRITE_STABILITY_HEADER(METHOD); \
    WRITE_STABILITY_ROW("CFx",CFtxForCase[1],X); WRITE_STABILITY_ROW("CFy",CFtyForCase[1],Y); WRITE_STABILITY_ROW("CFz",CFtzForCase[1],Z); \
    WRITE_STABILITY_ROW("CMx",CMtxForCase[1],MX); WRITE_STABILITY_ROW("CMy",CMtyForCase[1],MY); WRITE_STABILITY_ROW("CMz",CMtzForCase[1],MZ); \
    WRITE_STABILITY_ROW("CL",CLtForCase[1],L); WRITE_STABILITY_ROW("CD",CDtForCase[1],D); WRITE_STABILITY_ROW("CS",CStForCase[1],S); \
    WRITE_STABILITY_ROW("CMl",CMtlForCase[1],ML); WRITE_STABILITY_ROW("CMm",CMtmForCase[1],MM); WRITE_STABILITY_ROW("CMn",CMtnForCase[1],MN)

    WRITE_STABILITY_TABLE("Forward",dCFx_wrt,dCFy_wrt,dCFz_wrt,dCMx_wrt,dCMy_wrt,dCMz_wrt,dCL_wrt,dCD_wrt,dCS_wrt,dCMl_wrt,dCMm_wrt,dCMn_wrt);
    WRITE_STABILITY_TABLE("Backward",dCFx_wrt_Backward,dCFy_wrt_Backward,dCFz_wrt_Backward,dCMx_wrt_Backward,dCMy_wrt_Backward,dCMz_wrt_Backward,dCL_wrt_Backward,dCD_wrt_Backward,dCS_wrt_Backward,dCMl_wrt_Backward,dCMm_wrt_Backward,dCMn_wrt_Backward);
    WRITE_STABILITY_TABLE("Central",dCFx_wrt_Central,dCFy_wrt_Central,dCFz_wrt_Central,dCMx_wrt_Central,dCMy_wrt_Central,dCMz_wrt_Central,dCL_wrt_Central,dCD_wrt_Central,dCS_wrt_Central,dCMl_wrt_Central,dCMm_wrt_Central,dCMn_wrt_Central);

#undef WRITE_STABILITY_TABLE
#undef WRITE_STABILITY_ROW
#undef WRITE_STABILITY_HEADER

    fprintf(StabFile,"#\n");
    fprintf(StabFile,"#\n");
    fprintf(StabFile,"#\n");

    // Calculate static margin and neutral point and write them out
    
    char headerFormatStr[] = "%-20s %12s %-20s\n";
    char dataFormatStr[] = "%-20s %12.7lf %-20s\n";

    fprintf( StabFile, headerFormatStr, "# Result", "Value   ", "  Units" );

    SM = -1.0 * dCMm_wrt[2] / dCL_wrt[2]; // -1 * CMm_alpha / CL_alpha
    X_np = SM * Cref_ + Xcg_;

    fprintf( StabFile, dataFormatStr, "SM", SM, "no_unit" );
    fprintf( StabFile, dataFormatStr, "X_np", X_np, "Lunit" );

    fprintf( StabFile, "#\n" );
    fprintf( StabFile, "#\n" );
    fprintf( StabFile, "#\n" );

}
   
/*##############################################################################
#                                                                              #
#                           WriteOutVorviewFLTFile                             #
#                                                                              #
##############################################################################*/

void WriteOutVorviewFLTFile(void)
{

    fprintf(VorviewFlt,"\n");
    fprintf(VorviewFlt," ##################\n");
    fprintf(VorviewFlt,"\n");

    fprintf(VorviewFlt," MACH_o:	      %15f \n",Mach_);
    fprintf(VorviewFlt," ALPHA_o:	   %15f \n",AoA_);
    fprintf(VorviewFlt," BETA_o:       %15f \n",Beta_);
    fprintf(VorviewFlt," U_o:	         %15f \n",Vinf_);

    // Base aero

    fprintf(VorviewFlt,"\n");    
    fprintf(VorviewFlt," CLo:          %15f \n",CLtForCase[1]);
    fprintf(VorviewFlt," CDo:          %15f \n",CDtForCase[1] + CDoForCase[1]);
    fprintf(VorviewFlt," CYo:          %15f \n",CFtyForCase[1]);
    fprintf(VorviewFlt," Clo:          %15f \n",CMtlForCase[1]);
    fprintf(VorviewFlt," Cmo:          %15f \n",CMtmForCase[1]);
    fprintf(VorviewFlt," Cno:          %15f \n",CMtnForCase[1]);
    fprintf(VorviewFlt,"\n");

    // CL derivatives
    
    fprintf(VorviewFlt," CL_alpha:     %15f \n",dCL_wrt[2]);
    fprintf(VorviewFlt," CL_beta:      %15f \n",dCL_wrt[3]);
    fprintf(VorviewFlt," CL_mach:      %15f \n",dCL_wrt[7]);
    fprintf(VorviewFlt," CL_p:         %15f \n",dCL_wrt[4]);
    fprintf(VorviewFlt," CL_q:         %15f \n",dCL_wrt[5]);
    fprintf(VorviewFlt," CL_r:         %15f \n",dCL_wrt[6]);
    fprintf(VorviewFlt," CL_u:         %15f \n",dCL_wrt[8]);
    fprintf(VorviewFlt," CL_alpha_2:   %15f \n",0.);
    fprintf(VorviewFlt," CL_alpha_dot: %15f \n",0.);

    // CD derivatives
    
    fprintf(VorviewFlt," CD_alpha:     %15f \n",dCD_wrt[2]);
    fprintf(VorviewFlt," CD_beta:      %15f \n",dCD_wrt[3]);
    fprintf(VorviewFlt," CD_mach:      %15f \n",dCD_wrt[7]);
    fprintf(VorviewFlt," CD_p:         %15f \n",dCD_wrt[4]);
    fprintf(VorviewFlt," CD_q:         %15f \n",dCD_wrt[5]);
    fprintf(VorviewFlt," CD_r:         %15f \n",dCD_wrt[6]);
    fprintf(VorviewFlt," CD_u:         %15f \n",dCD_wrt[8]);
    fprintf(VorviewFlt," CD_alpha_2:   %15f \n",0.);
    fprintf(VorviewFlt," CD_alpha_dot: %15f \n",0.);

    // CY derivatives
    
    fprintf(VorviewFlt," CY_alpha:     %15f \n",dCFy_wrt[2]);
    fprintf(VorviewFlt," CY_beta:      %15f \n",dCFy_wrt[3]);
    fprintf(VorviewFlt," CY_mach:      %15f \n",dCFy_wrt[7]);
    fprintf(VorviewFlt," CY_p:         %15f \n",dCFy_wrt[4]);
    fprintf(VorviewFlt," CY_q:         %15f \n",dCFy_wrt[5]);
    fprintf(VorviewFlt," CY_r:         %15f \n",dCFy_wrt[6]);
    fprintf(VorviewFlt," CY_u:         %15f \n",dCFy_wrt[8]);
    fprintf(VorviewFlt," CY_alpha_2:   %15f \n",0.);
    fprintf(VorviewFlt," CY_alpha_dot: %15f \n",0.);

    // Cl derivatives
    
    fprintf(VorviewFlt," Cl_alpha:     %15f \n",dCMl_wrt[2]);
    fprintf(VorviewFlt," Cl_beta:      %15f \n",dCMl_wrt[3]);
    fprintf(VorviewFlt," Cl_mach:      %15f \n",dCMl_wrt[7]);
    fprintf(VorviewFlt," Cl_p:         %15f \n",dCMl_wrt[4]);
    fprintf(VorviewFlt," Cl_q:         %15f \n",dCMl_wrt[5]);
    fprintf(VorviewFlt," Cl_r:         %15f \n",dCMl_wrt[6]);
    fprintf(VorviewFlt," Cl_u:         %15f \n",dCMl_wrt[8]);
    fprintf(VorviewFlt," Cl_alpha_2:   %15f \n",0.);
    fprintf(VorviewFlt," Cl_alpha_dot: %15f \n",0.);

    // Cm derivatives
    
    fprintf(VorviewFlt," Cm_alpha:     %15f \n",dCMm_wrt[2]);
    fprintf(VorviewFlt," Cm_beta:      %15f \n",dCMm_wrt[3]);
    fprintf(VorviewFlt," Cm_mach:      %15f \n",dCMm_wrt[7]);
    fprintf(VorviewFlt," Cm_p:         %15f \n",dCMm_wrt[4]);
    fprintf(VorviewFlt," Cm_q:         %15f \n",dCMm_wrt[5]);
    fprintf(VorviewFlt," Cm_r:         %15f \n",dCMm_wrt[6]);
    fprintf(VorviewFlt," Cm_u:         %15f \n",dCMm_wrt[8]);
    fprintf(VorviewFlt," Cm_alpha_2:   %15f \n",0.);
    fprintf(VorviewFlt," Cm_alpha_dot: %15f \n",0.);

    // Cn derivatives
    
    fprintf(VorviewFlt," Cn_alpha:     %15f \n",dCMn_wrt[2]);
    fprintf(VorviewFlt," Cn_beta:      %15f \n",dCMn_wrt[3]);
    fprintf(VorviewFlt," Cn_mach:      %15f \n",dCMn_wrt[7]);
    fprintf(VorviewFlt," Cn_p:         %15f \n",dCMn_wrt[4]);
    fprintf(VorviewFlt," Cn_q:         %15f \n",dCMn_wrt[5]);
    fprintf(VorviewFlt," Cn_r:         %15f \n",dCMn_wrt[6]);
    fprintf(VorviewFlt," Cn_u:         %15f \n",dCMn_wrt[8]);
    fprintf(VorviewFlt," Cn_alpha_2:   %15f \n",0.);
    fprintf(VorviewFlt," Cn_alpha_dot: %15f \n",0.);
 
    fprintf(VorviewFlt,"\n");
    fprintf(VorviewFlt,"\n");
 
}

/*##############################################################################
#                                                                              #
#                     CalculateAdjointControlDerivatives                        #
#                                                                              #
##############################################################################*/

void CalculateAdjointControlDerivatives(void)
{

    int i, j, p, n, Found, Case, NumberOfCases;
    double Delta, SM, X_np;

    // Calculate control group stability derivatives
    
   for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) {

       ControlSurfaceGroup_[i].pCFix_pDelta() = 0.;
       ControlSurfaceGroup_[i].pCFiy_pDelta() = 0.;
       ControlSurfaceGroup_[i].pCFiz_pDelta() = 0.;
                                         
       ControlSurfaceGroup_[i].pCMix_pDelta() = 0.;
       ControlSurfaceGroup_[i].pCMiy_pDelta() = 0.;
       ControlSurfaceGroup_[i].pCMiz_pDelta() = 0.;
                                            
       ControlSurfaceGroup_[i].pCFox_pDelta() = 0.;
       ControlSurfaceGroup_[i].pCFoy_pDelta() = 0.;
       ControlSurfaceGroup_[i].pCFoz_pDelta() = 0.;
                                             
       ControlSurfaceGroup_[i].pCMox_pDelta() = 0.;
       ControlSurfaceGroup_[i].pCMoy_pDelta() = 0.;
       ControlSurfaceGroup_[i].pCMoz_pDelta() = 0.;

       ControlSurfaceGroup_[i].pCLi_pDelta()  = 0.;
       ControlSurfaceGroup_[i].pCDi_pDelta()  = 0.;
       ControlSurfaceGroup_[i].pCSi_pDelta()  = 0.;
                                            
       ControlSurfaceGroup_[i].pCMli_pDelta() = 0.;
       ControlSurfaceGroup_[i].pCMmi_pDelta() = 0.; 
       ControlSurfaceGroup_[i].pCMni_pDelta() = 0.; 
                                           
       ControlSurfaceGroup_[i].pCLo_pDelta()  = 0.;
       ControlSurfaceGroup_[i].pCDo_pDelta()  = 0.;
       ControlSurfaceGroup_[i].pCSo_pDelta()  = 0.;
                                            
       ControlSurfaceGroup_[i].pCMlo_pDelta() = 0.;
       ControlSurfaceGroup_[i].pCMmo_pDelta() = 0.;
       ControlSurfaceGroup_[i].pCMno_pDelta() = 0.;
    
       for ( j = 1 ; j <= ControlSurfaceGroup_[i].NumberOfControlSurfaces() ; j++ ) {
         
          printf("Looking for: %s \n",ControlSurfaceGroup_[i].ControlSurface_Name(j));fflush(NULL);
          
          Found = 0;
    
          p = 1;
          
          while ( p <= VSPAERO().VSPGeom().NumberOfControlSurfaces() && !Found ) {
             
             printf("Checking: %s \n",VSPAERO().VSPGeom().ControlSurface(p).Name());fflush(NULL);
  
             if ( strstr(VSPAERO().VSPGeom().ControlSurface(p).Name(), ControlSurfaceGroup_[i].ControlSurface_Name(j)) != NULL ) {
      
                Found = 1;
               
                ControlSurfaceGroup_[i].pCFix_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCFix_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                ControlSurfaceGroup_[i].pCFiy_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCFiy_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                ControlSurfaceGroup_[i].pCFiz_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCFiz_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                                                  
                ControlSurfaceGroup_[i].pCMix_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCMix_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                ControlSurfaceGroup_[i].pCMiy_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCMiy_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                ControlSurfaceGroup_[i].pCMiz_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCMiz_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                                                  
                ControlSurfaceGroup_[i].pCFox_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCFox_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                ControlSurfaceGroup_[i].pCFoy_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCFoy_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                ControlSurfaceGroup_[i].pCFoz_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCFoz_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                                                  
                ControlSurfaceGroup_[i].pCMox_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCMox_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                ControlSurfaceGroup_[i].pCMoy_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCMoy_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                ControlSurfaceGroup_[i].pCMoz_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCMoz_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 


                ControlSurfaceGroup_[i].pCLi_pDelta()  += VSPAERO().VSPGeom().ControlSurface(p).pCLi_pDelta()  * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                ControlSurfaceGroup_[i].pCDi_pDelta()  += VSPAERO().VSPGeom().ControlSurface(p).pCDi_pDelta()  * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                ControlSurfaceGroup_[i].pCSi_pDelta()  += VSPAERO().VSPGeom().ControlSurface(p).pCSi_pDelta()  * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                                                  
                ControlSurfaceGroup_[i].pCMli_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCMli_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                ControlSurfaceGroup_[i].pCMmi_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCMmi_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                ControlSurfaceGroup_[i].pCMni_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCMni_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                                                  
                ControlSurfaceGroup_[i].pCLo_pDelta()  += VSPAERO().VSPGeom().ControlSurface(p).pCLo_pDelta()  * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                ControlSurfaceGroup_[i].pCDo_pDelta()  += VSPAERO().VSPGeom().ControlSurface(p).pCDo_pDelta()  * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                ControlSurfaceGroup_[i].pCSo_pDelta()  += VSPAERO().VSPGeom().ControlSurface(p).pCSo_pDelta()  * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                                                  
                ControlSurfaceGroup_[i].pCMlo_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCMlo_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                ControlSurfaceGroup_[i].pCMmo_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCMmo_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 
                ControlSurfaceGroup_[i].pCMno_pDelta() += VSPAERO().VSPGeom().ControlSurface(p).pCMno_pDelta() * ControlSurfaceGroup_[i].ControlSurface_DeflectionDirection(j); 

             }
             
             p++;
            
          }
            
          if ( !Found ) {
             
             printf("Could not find control surface: %s in control surface group: %s \n",
                     ControlSurfaceGroup_[i].ControlSurface_Name(j),
                     ControlSurfaceGroup_[i].Name()); fflush(NULL);
                     
             exit(1);
             
          }
         
       }

    }
        
}

/*##############################################################################
#                                                                              #
#                     WriteOutAdjointStabilityDerivatives                      #
#                                                                              #
##############################################################################*/

void WriteOutAdjointStabilityDerivatives(void)
{

    int i, j, p, n, Found, Case, NumberOfCases;
    double Delta, SM, X_np;
    char CaseType[MAX_CHAR_SIZE];
    char caseTypeFormatStr[] = "%-22s +%5.3lf %-9s";
    char StabFileName[MAX_CHAR_SIZE];

    // Calculate control group stability derivatives

    CalculateAdjointControlDerivatives();    
                       
    printf("Writing out adjoint stability derivatives... \n");fflush(NULL);
    
    // Open the stability and control output file
    
    snprintf(StabFileName,sizeof(StabFileName)*sizeof(char),"%s.adjoint.stab",FileName);

    if ( (StabFile = fopen(StabFileName,"w")) == NULL ) {

       printf("Could not open the adjoint stability and control file for output! \n");

       exit(1);

    }

    // Write out generic header file
        
    VSPAERO().WriteCaseHeader(StabFile);
    
    if ( VSPAERO().AdjointSolutionForceType() == ADJOINT_INVISCID_FORCES             ) NumberOfCases = 1;
    if ( VSPAERO().AdjointSolutionForceType() == ADJOINT_VISCOUS_FORCES              ) NumberOfCases = 1;
    if ( VSPAERO().AdjointSolutionForceType() == ADJOINT_TOTAL_FORCES                ) NumberOfCases = 1;
    if ( VSPAERO().AdjointSolutionForceType() == ADJOINT_INVISCID_AND_VISCOUS_FORCES ) NumberOfCases = 3;
    if ( VSPAERO().AdjointSolutionForceType() == ADJOINT_WAKE_AND_VISCOUS_FORCES     ) NumberOfCases = 3;
    
    for ( Case = 1 ; Case <= NumberOfCases ; Case++ ) {
           
       // Write out column labels
       
       fprintf(StabFile,"#\n");

       // Total forces header
        
       if ( VSPAERO().AdjointSolutionForceType() == ADJOINT_TOTAL_FORCES                               ||
          ( VSPAERO().AdjointSolutionForceType() == ADJOINT_INVISCID_AND_VISCOUS_FORCES && Case == 1 ) ||
          ( VSPAERO().AdjointSolutionForceType() == ADJOINT_WAKE_AND_VISCOUS_FORCES     && Case == 1 )    ) {
   
                         // 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012          
          fprintf(StabFile,"   Total        Total        Total        Total        Total        Total        Total        Total        Total        Total        Total        Total \n");    
          fprintf(StabFile,"    CFx          CFy          CFz          CMx          CMy          CMz          CL           CD           CS           CMl          CMm          CMn\n");
          fprintf(StabFile,"#\n");

          fprintf(StabFile,"%12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f \n",
                  VSPAERO().CFiwx() + VSPAERO().CFox(),
                  VSPAERO().CFiwy() + VSPAERO().CFoy(),
                  VSPAERO().CFiwz() + VSPAERO().CFoz(),
                         
                  VSPAERO().CMix() + VSPAERO().CMox(),
                  VSPAERO().CMiy() + VSPAERO().CMoy(),
                  VSPAERO().CMiz() + VSPAERO().CMoz(),
                         
                  VSPAERO().CLiw() + VSPAERO().CLo(),
                  VSPAERO().CDiw() + VSPAERO().CDo(),
                  VSPAERO().CSiw() + VSPAERO().CSo(),
                  
                  VSPAERO().CMli() + VSPAERO().CMlo(),
                  VSPAERO().CMmi() + VSPAERO().CMmo(),
                  VSPAERO().CMni() + VSPAERO().CMno());     

          printf("\n");
         
          fprintf(StabFile,"#\n");

          fprintf(StabFile,"#\n");
          
          //                        123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012           
          fprintf(StabFile,"#             Base    Derivative:                                                                               "); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) fprintf(StabFile,"             ");     fprintf(StabFile,"\n");
          fprintf(StabFile,"#             Aero         wrt          wrt          wrt          wrt          wrt          wrt          wrt    "); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) fprintf(StabFile,"      wrt    ");     fprintf(StabFile,"\n");
          fprintf(StabFile,"Coef          Total        Alpha        Beta          p            q            r           Mach         U      "); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) fprintf(StabFile,"  ConGrp_%-3d",n);   fprintf(StabFile,"\n");
          fprintf(StabFile,"#              -           per          per          per          per          per          per          per    "); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) fprintf(StabFile,"      per    ");     fprintf(StabFile,"\n");
          fprintf(StabFile,"#              -           rad          rad          rad          rad          rad          M            u      "); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) fprintf(StabFile,"      rad    ");     fprintf(StabFile,"\n");
         
          fprintf(StabFile,"#\n");
         
          fprintf(StabFile,"CFx    "); PRINT_STAB_LINE( VSPAERO().CFtwx(),
                                                       VSPAERO().pCFtx_pAlpha(),
                                                       VSPAERO().pCFtx_pBeta(),
                                                       VSPAERO().pCFtx_pP(),
                                                       VSPAERO().pCFtx_pQ(),
                                                       VSPAERO().pCFtx_pR(),
                                                       VSPAERO().pCFtx_pMach(),
                                                       VSPAERO().pCFtx_pMach()*VSPAERO().Mach());
          
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCFtx_pDelta()); }; fprintf(StabFile,"\n");
             
          fprintf(StabFile,"CFy    "); PRINT_STAB_LINE( VSPAERO().CFtwy(),
                                                       VSPAERO().pCFty_pAlpha(),
                                                       VSPAERO().pCFty_pBeta(),
                                                       VSPAERO().pCFty_pP(),
                                                       VSPAERO().pCFty_pQ(),
                                                       VSPAERO().pCFty_pR(),
                                                       VSPAERO().pCFty_pMach(),
                                                       VSPAERO().pCFty_pMach()*VSPAERO().Mach());
         

          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCFty_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CFz    "); PRINT_STAB_LINE( VSPAERO().CFtwz(),
                                                       VSPAERO().pCFtz_pAlpha(),
                                                       VSPAERO().pCFtz_pBeta(),
                                                       VSPAERO().pCFtz_pP(),
                                                       VSPAERO().pCFtz_pQ(),
                                                       VSPAERO().pCFtz_pR(),
                                                       VSPAERO().pCFtz_pMach(),
                                                       VSPAERO().pCFtz_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCFtz_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CMx    "); PRINT_STAB_LINE( VSPAERO().CMtx(),
                                                       VSPAERO().pCMtx_pAlpha(),
                                                       VSPAERO().pCMtx_pBeta(),
                                                       VSPAERO().pCMtx_pP(),
                                                       VSPAERO().pCMtx_pQ(),
                                                       VSPAERO().pCMtx_pR(),
                                                       VSPAERO().pCMtx_pMach(),
                                                       VSPAERO().pCMtx_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMtx_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CMy    "); PRINT_STAB_LINE( VSPAERO().CMty(),
                                                       VSPAERO().pCMty_pAlpha(),
                                                       VSPAERO().pCMty_pBeta(),
                                                       VSPAERO().pCMty_pP(),
                                                       VSPAERO().pCMty_pQ(),
                                                       VSPAERO().pCMty_pR(),
                                                       VSPAERO().pCMty_pMach(),
                                                       VSPAERO().pCMty_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMty_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CMz    "); PRINT_STAB_LINE( VSPAERO().CMtz(),
                                                       VSPAERO().pCMtz_pAlpha(),
                                                       VSPAERO().pCMtz_pBeta(),
                                                       VSPAERO().pCMtz_pP(),
                                                       VSPAERO().pCMtz_pQ(),
                                                       VSPAERO().pCMtz_pR(),
                                                       VSPAERO().pCMtz_pMach(),
                                                       VSPAERO().pCMtz_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMtz_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CL     "); PRINT_STAB_LINE( VSPAERO().CLtw(),
                                                       VSPAERO().pCLt_pAlpha(),
                                                       VSPAERO().pCLt_pBeta(),
                                                       VSPAERO().pCLt_pP(),
                                                       VSPAERO().pCLt_pQ(),
                                                       VSPAERO().pCLt_pR(),
                                                       VSPAERO().pCLt_pMach(),
                                                       VSPAERO().pCLt_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCLt_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CD     "); PRINT_STAB_LINE( VSPAERO().CDtw(),
                                                       VSPAERO().pCDt_pAlpha(),
                                                       VSPAERO().pCDt_pBeta(),
                                                       VSPAERO().pCDt_pP(),
                                                       VSPAERO().pCDt_pQ(),
                                                       VSPAERO().pCDt_pR(),
                                                       VSPAERO().pCDt_pMach(),
                                                       VSPAERO().pCDt_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCDt_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CS     "); PRINT_STAB_LINE( VSPAERO().CStw(),
                                                       VSPAERO().pCSt_pAlpha(),
                                                       VSPAERO().pCSt_pBeta(),
                                                       VSPAERO().pCSt_pP(),
                                                       VSPAERO().pCSt_pQ(),
                                                       VSPAERO().pCSt_pR(),
                                                       VSPAERO().pCSt_pMach(),
                                                       VSPAERO().pCSt_pMach()*VSPAERO().Mach());
         

          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCSt_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CML    "); PRINT_STAB_LINE( VSPAERO().CMlt(),
                                                       VSPAERO().pCMlt_pAlpha(),
                                                       VSPAERO().pCMlt_pBeta(),
                                                       VSPAERO().pCMlt_pP(),
                                                       VSPAERO().pCMlt_pQ(),
                                                       VSPAERO().pCMlt_pR(),
                                                       VSPAERO().pCMlt_pMach(),
                                                       VSPAERO().pCMlt_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMlt_pDelta()); }; fprintf(StabFile,"\n");
        
          fprintf(StabFile,"CMm    "); PRINT_STAB_LINE( VSPAERO().CMmt(),
                                                       VSPAERO().pCMmt_pAlpha(),
                                                       VSPAERO().pCMmt_pBeta(),
                                                       VSPAERO().pCMmt_pP(),
                                                       VSPAERO().pCMmt_pQ(),
                                                       VSPAERO().pCMmt_pR(),
                                                       VSPAERO().pCMmt_pMach(),
                                                       VSPAERO().pCMmt_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMmt_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CMn    "); PRINT_STAB_LINE( VSPAERO().CMnt(),
                                                       VSPAERO().pCMnt_pAlpha(),
                                                       VSPAERO().pCMnt_pBeta(),
                                                       VSPAERO().pCMnt_pP(),
                                                       VSPAERO().pCMnt_pQ(),
                                                       VSPAERO().pCMnt_pR(),
                                                       VSPAERO().pCMnt_pMach(),
                                                       VSPAERO().pCMnt_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMnt_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"#\n");
          fprintf(StabFile,"#\n");
          fprintf(StabFile,"#\n");
                                
       }
   
       // Inviscid forces header
       
       if ( VSPAERO().AdjointSolutionForceType() == ADJOINT_INVISCID_FORCES                            ||
          ( VSPAERO().AdjointSolutionForceType() == ADJOINT_INVISCID_AND_VISCOUS_FORCES && Case == 2 ) ||
          ( VSPAERO().AdjointSolutionForceType() == ADJOINT_WAKE_AND_VISCOUS_FORCES     && Case == 2 )    ) {
   
                         // 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012          
          fprintf(StabFile,"  Inviscid     Inviscid     Inviscid     Inviscid     Inviscid     Inviscid     Inviscid     Inviscid     Inviscid     Inviscid     Inviscid     Inviscid \n");    
          fprintf(StabFile,"    CFx          CFy          CFz          CMx          CMy          CMz          CL           CD           CS           CMl          CMm          CMn\n");
          fprintf(StabFile,"#\n");

          fprintf(StabFile,"%12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f \n",
                  VSPAERO().CFix(),
                  VSPAERO().CFiy(),
                  VSPAERO().CFiz(),
                         
                  VSPAERO().CMix(),
                  VSPAERO().CMiy(),
                  VSPAERO().CMiz(),
                         
                  VSPAERO().CLi(),
                  VSPAERO().CDi(),
                  VSPAERO().CSi(),
                  
                  VSPAERO().CMli(),
                  VSPAERO().CMmi(),
                  VSPAERO().CMni());     

          printf("\n");
         
          fprintf(StabFile,"#\n");
         
          fprintf(StabFile,"#\n");
          
          //                        123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012           
          fprintf(StabFile,"#             Base    Derivative:                                                                               "); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) fprintf(StabFile,"             ");     fprintf(StabFile,"\n");
          fprintf(StabFile,"#             Aero         wrt          wrt          wrt          wrt          wrt          wrt          wrt    "); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) fprintf(StabFile,"      wrt    ");     fprintf(StabFile,"\n");
          fprintf(StabFile,"Coef          Inviscid     Alpha        Beta          p            q            r           Mach         U      "); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) fprintf(StabFile,"  ConGrp_%-3d",n);   fprintf(StabFile,"\n");
          fprintf(StabFile,"#              -           per          per          per          per          per          per          per    "); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) fprintf(StabFile,"      per    ");     fprintf(StabFile,"\n");
          fprintf(StabFile,"#              -           rad          rad          rad          rad          rad          M            u      "); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) fprintf(StabFile,"      rad    ");     fprintf(StabFile,"\n");
         
          fprintf(StabFile,"#\n");
         
          fprintf(StabFile,"CFx    "); PRINT_STAB_LINE( VSPAERO().CFix(),
                                                       VSPAERO().pCFix_pAlpha(),
                                                       VSPAERO().pCFix_pBeta(),
                                                       VSPAERO().pCFix_pP(),
                                                       VSPAERO().pCFix_pQ(),
                                                       VSPAERO().pCFix_pR(),
                                                       VSPAERO().pCFix_pMach(),
                                                       VSPAERO().pCFix_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCFix_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CFy    "); PRINT_STAB_LINE( VSPAERO().CFiy(),
                                                       VSPAERO().pCFiy_pAlpha(),
                                                       VSPAERO().pCFiy_pBeta(),
                                                       VSPAERO().pCFiy_pP(),
                                                       VSPAERO().pCFiy_pQ(),
                                                       VSPAERO().pCFiy_pR(),
                                                       VSPAERO().pCFiy_pMach(),
                                                       VSPAERO().pCFiy_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCFiy_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CFz    "); PRINT_STAB_LINE( VSPAERO().CFiz(),
                                                       VSPAERO().pCFiz_pAlpha(),
                                                       VSPAERO().pCFiz_pBeta(),
                                                       VSPAERO().pCFiz_pP(),
                                                       VSPAERO().pCFiz_pQ(),
                                                       VSPAERO().pCFiz_pR(),
                                                       VSPAERO().pCFiz_pMach(),
                                                       VSPAERO().pCFiz_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCFiz_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CMx    "); PRINT_STAB_LINE( VSPAERO().CMix(),
                                                       VSPAERO().pCMix_pAlpha(),
                                                       VSPAERO().pCMix_pBeta(),
                                                       VSPAERO().pCMix_pP(),
                                                       VSPAERO().pCMix_pQ(),
                                                       VSPAERO().pCMix_pR(),
                                                       VSPAERO().pCMix_pMach(),
                                                       VSPAERO().pCMix_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMix_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CMy    "); PRINT_STAB_LINE( VSPAERO().CMiy(),
                                                       VSPAERO().pCMiy_pAlpha(),
                                                       VSPAERO().pCMiy_pBeta(),
                                                       VSPAERO().pCMiy_pP(),
                                                       VSPAERO().pCMiy_pQ(),
                                                       VSPAERO().pCMiy_pR(),
                                                       VSPAERO().pCMiy_pMach(),
                                                       VSPAERO().pCMiy_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMiy_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CMz    "); PRINT_STAB_LINE( VSPAERO().CMiz(),
                                                       VSPAERO().pCMiz_pAlpha(),
                                                       VSPAERO().pCMiz_pBeta(),
                                                       VSPAERO().pCMiz_pP(),
                                                       VSPAERO().pCMiz_pQ(),
                                                       VSPAERO().pCMiz_pR(),
                                                       VSPAERO().pCMiz_pMach(),
                                                       VSPAERO().pCMiz_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMiz_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CL     "); PRINT_STAB_LINE( VSPAERO().CLi(),
                                                       VSPAERO().pCLi_pAlpha(),
                                                       VSPAERO().pCLi_pBeta(),
                                                       VSPAERO().pCLi_pP(),
                                                       VSPAERO().pCLi_pQ(),
                                                       VSPAERO().pCLi_pR(),
                                                       VSPAERO().pCLi_pMach(),
                                                       VSPAERO().pCLi_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCLi_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CD     "); PRINT_STAB_LINE( VSPAERO().CDi(),
                                                       VSPAERO().pCDi_pAlpha(),
                                                       VSPAERO().pCDi_pBeta(),
                                                       VSPAERO().pCDi_pP(),
                                                       VSPAERO().pCDi_pQ(),
                                                       VSPAERO().pCDi_pR(),
                                                       VSPAERO().pCDi_pMach(),
                                                       VSPAERO().pCDi_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCDi_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CS     "); PRINT_STAB_LINE( VSPAERO().CSi(),
                                                       VSPAERO().pCSi_pAlpha(),
                                                       VSPAERO().pCSi_pBeta(),
                                                       VSPAERO().pCSi_pP(),
                                                       VSPAERO().pCSi_pQ(),
                                                       VSPAERO().pCSi_pR(),
                                                       VSPAERO().pCSi_pMach(),
                                                       VSPAERO().pCSi_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCSi_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CML    "); PRINT_STAB_LINE( VSPAERO().CMli(),
                                                       VSPAERO().pCMli_pAlpha(),
                                                       VSPAERO().pCMli_pBeta(),
                                                       VSPAERO().pCMli_pP(),
                                                       VSPAERO().pCMli_pQ(),
                                                       VSPAERO().pCMli_pR(),
                                                       VSPAERO().pCMli_pMach(),
                                                       VSPAERO().pCMli_pMach()*VSPAERO().Mach());

          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMli_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CMm    "); PRINT_STAB_LINE( VSPAERO().CMmi(),
                                                       VSPAERO().pCMmi_pAlpha(),
                                                       VSPAERO().pCMmi_pBeta(),
                                                       VSPAERO().pCMmi_pP(),
                                                       VSPAERO().pCMmi_pQ(),
                                                       VSPAERO().pCMmi_pR(),
                                                       VSPAERO().pCMmi_pMach(),
                                                       VSPAERO().pCMmi_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMmi_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CMn    "); PRINT_STAB_LINE( VSPAERO().CMni(),
                                                       VSPAERO().pCMni_pAlpha(),
                                                       VSPAERO().pCMni_pBeta(),
                                                       VSPAERO().pCMni_pP(),
                                                       VSPAERO().pCMni_pQ(),
                                                       VSPAERO().pCMni_pR(),
                                                       VSPAERO().pCMni_pMach(),
                                                       VSPAERO().pCMni_pMach()*VSPAERO().Mach());

          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMni_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"#\n");
          fprintf(StabFile,"#\n");
          fprintf(StabFile,"#\n");
                                      
       }
   
   
       // Viscous forces header
       
       if ( VSPAERO().AdjointSolutionForceType() == ADJOINT_VISCOUS_FORCES                             ||
          ( VSPAERO().AdjointSolutionForceType() == ADJOINT_INVISCID_AND_VISCOUS_FORCES && Case == 3 ) ||
          ( VSPAERO().AdjointSolutionForceType() == ADJOINT_WAKE_AND_VISCOUS_FORCES     && Case == 3 )    ) {
   
                         // 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012          
          fprintf(StabFile,"   Viscous      Viscous      Viscous      Viscous      Viscous      Viscous      Viscous      Viscous      Viscous      Viscous      Viscous      Viscous \n");    
          fprintf(StabFile,"    CFx          CFy          CFz          CMx          CMy          CMz          CL           CD           CS           CMl          CMm          CMn\n");
          fprintf(StabFile,"#\n");

          fprintf(StabFile,"%12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f \n",
                  VSPAERO().CFox(),
                  VSPAERO().CFoy(),
                  VSPAERO().CFoz(),
                  
                  VSPAERO().CMox(),
                  VSPAERO().CMoy(),
                  VSPAERO().CMoz(),
                         
                  VSPAERO().CLo(),
                  VSPAERO().CDo(),
                  VSPAERO().CSo(),
                  
                  VSPAERO().CMlo(),
                  VSPAERO().CMmo(),
                  VSPAERO().CMno());     

          printf("\n");
         
          fprintf(StabFile,"#\n");
         
          fprintf(StabFile,"#\n");
          
          //                        123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012 123456789012           
          fprintf(StabFile,"#             Base    Derivative:                                                                               "); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) fprintf(StabFile,"             ");     fprintf(StabFile,"\n");
          fprintf(StabFile,"#             Aero         wrt          wrt          wrt          wrt          wrt          wrt          wrt    "); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) fprintf(StabFile,"      wrt    ");     fprintf(StabFile,"\n");
          fprintf(StabFile,"Coef          Viscous      Alpha        Beta          p            q            r           Mach         U      "); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) fprintf(StabFile,"  ConGrp_%-3d",n);   fprintf(StabFile,"\n");
          fprintf(StabFile,"#              -           per          per          per          per          per          per          per    "); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) fprintf(StabFile,"      per    ");     fprintf(StabFile,"\n");
          fprintf(StabFile,"#              -           rad          rad          rad          rad          rad          M            u      "); for ( n = 1 ; n <= NumberOfControlGroups_ ; n++ ) fprintf(StabFile,"      rad    ");     fprintf(StabFile,"\n");
         
          fprintf(StabFile,"#\n");
         
          fprintf(StabFile,"CFx    "); PRINT_STAB_LINE( VSPAERO().CFox(),
                                                       VSPAERO().pCFox_pAlpha(),
                                                       VSPAERO().pCFox_pBeta(),
                                                       VSPAERO().pCFox_pP(),
                                                       VSPAERO().pCFox_pQ(),
                                                       VSPAERO().pCFox_pR(),
                                                       VSPAERO().pCFox_pMach(),
                                                       VSPAERO().pCFox_pMach()*VSPAERO().Mach());

          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCFox_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CFy    "); PRINT_STAB_LINE( VSPAERO().CFoy(),
                                                       VSPAERO().pCFoy_pAlpha(),
                                                       VSPAERO().pCFoy_pBeta(),
                                                       VSPAERO().pCFoy_pP(),
                                                       VSPAERO().pCFoy_pQ(),
                                                       VSPAERO().pCFoy_pR(),
                                                       VSPAERO().pCFoy_pMach(),
                                                       VSPAERO().pCFoy_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCFoy_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CFz    "); PRINT_STAB_LINE( VSPAERO().CFoz(),
                                                       VSPAERO().pCFoz_pAlpha(),
                                                       VSPAERO().pCFoz_pBeta(),
                                                       VSPAERO().pCFoz_pP(),
                                                       VSPAERO().pCFoz_pQ(),
                                                       VSPAERO().pCFoz_pR(),
                                                       VSPAERO().pCFoz_pMach(),
                                                       VSPAERO().pCFoz_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCFoz_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CMx    "); PRINT_STAB_LINE( VSPAERO().CMox(),
                                                       VSPAERO().pCMox_pAlpha(),
                                                       VSPAERO().pCMox_pBeta(),
                                                       VSPAERO().pCMox_pP(),
                                                       VSPAERO().pCMox_pQ(),
                                                       VSPAERO().pCMox_pR(),
                                                       VSPAERO().pCMox_pMach(),
                                                       VSPAERO().pCMox_pMach()*VSPAERO().Mach());

          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMox_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CMy    "); PRINT_STAB_LINE( VSPAERO().CMoy(),
                                                       VSPAERO().pCMoy_pAlpha(),
                                                       VSPAERO().pCMoy_pBeta(),
                                                       VSPAERO().pCMoy_pP(),
                                                       VSPAERO().pCMoy_pQ(),
                                                       VSPAERO().pCMoy_pR(),
                                                       VSPAERO().pCMoy_pMach(),
                                                       VSPAERO().pCMoy_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMoy_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CMz    "); PRINT_STAB_LINE( VSPAERO().CMoz(),
                                                       VSPAERO().pCMoz_pAlpha(),
                                                       VSPAERO().pCMoz_pBeta(),
                                                       VSPAERO().pCMoz_pP(),
                                                       VSPAERO().pCMoz_pQ(),
                                                       VSPAERO().pCMoz_pR(),
                                                       VSPAERO().pCMoz_pMach(),
                                                       VSPAERO().pCMoz_pMach()*VSPAERO().Mach());

          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMoz_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CL     "); PRINT_STAB_LINE( VSPAERO().CLo(),
                                                       VSPAERO().pCLo_pAlpha(),
                                                       VSPAERO().pCLo_pBeta(),
                                                       VSPAERO().pCLo_pP(),
                                                       VSPAERO().pCLo_pQ(),
                                                       VSPAERO().pCLo_pR(),
                                                       VSPAERO().pCLo_pMach(),
                                                       VSPAERO().pCLo_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCLo_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CD     "); PRINT_STAB_LINE( VSPAERO().CDo(),
                                                       VSPAERO().pCDo_pAlpha(),
                                                       VSPAERO().pCDo_pBeta(),
                                                       VSPAERO().pCDo_pP(),
                                                       VSPAERO().pCDo_pQ(),
                                                       VSPAERO().pCDo_pR(),
                                                       VSPAERO().pCDo_pMach(),
                                                       VSPAERO().pCDo_pMach()*VSPAERO().Mach());

          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCDo_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CS     "); PRINT_STAB_LINE( VSPAERO().CSo(),
                                                       VSPAERO().pCSo_pAlpha(),
                                                       VSPAERO().pCSo_pBeta(),
                                                       VSPAERO().pCSo_pP(),
                                                       VSPAERO().pCSo_pQ(),
                                                       VSPAERO().pCSo_pR(),
                                                       VSPAERO().pCSo_pMach(),
                                                       VSPAERO().pCSo_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCSo_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CML    "); PRINT_STAB_LINE( VSPAERO().CMlo(),
                                                       VSPAERO().pCMlo_pAlpha(),
                                                       VSPAERO().pCMlo_pBeta(),
                                                       VSPAERO().pCMlo_pP(),
                                                       VSPAERO().pCMlo_pQ(),
                                                       VSPAERO().pCMlo_pR(),
                                                       VSPAERO().pCMlo_pMach(),
                                                       VSPAERO().pCMlo_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMlo_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CMm    "); PRINT_STAB_LINE( VSPAERO().CMmo(),
                                                       VSPAERO().pCMmo_pAlpha(),
                                                       VSPAERO().pCMmo_pBeta(),
                                                       VSPAERO().pCMmo_pP(),
                                                       VSPAERO().pCMmo_pQ(),
                                                       VSPAERO().pCMmo_pR(),
                                                       VSPAERO().pCMmo_pMach(),
                                                       VSPAERO().pCMmo_pMach()*VSPAERO().Mach());

          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMmo_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"CMn    "); PRINT_STAB_LINE( VSPAERO().CMno(),
                                                       VSPAERO().pCMno_pAlpha(),
                                                       VSPAERO().pCMno_pBeta(),
                                                       VSPAERO().pCMno_pP(),
                                                       VSPAERO().pCMno_pQ(),
                                                       VSPAERO().pCMno_pR(),
                                                       VSPAERO().pCMno_pMach(),
                                                       VSPAERO().pCMno_pMach()*VSPAERO().Mach());
         
          for ( i = 1 ; i <= NumberOfControlGroups_ ; i++ ) { fprintf(StabFile,"%12.7f ",ControlSurfaceGroup_[i].pCMno_pDelta()); }; fprintf(StabFile,"\n");
         
          fprintf(StabFile,"#\n");
          fprintf(StabFile,"#\n");
          fprintf(StabFile,"#\n");
                                      
       }        

    }
    
    // Calculate static margin and neutral point and write them out
    
    char headerFormatStr[] = "%-20s %12s %-20s\n";
    char dataFormatStr[] = "%-20s %12.7lf %-20s\n";

    fprintf( StabFile, headerFormatStr, "# Result", "Value   ", "  Units" );

    SM = -1.0 * VSPAERO().pCMmt_pAlpha() / VSPAERO().pCLt_pAlpha(); // -1 * CMm_alpha / CL_alpha
    X_np = SM * Cref_ + Xcg_;

    fprintf( StabFile, dataFormatStr, "SM", SM, "no_unit" );
    fprintf( StabFile, dataFormatStr, "X_np", X_np, "Lunit" );

    fprintf( StabFile, "#\n" );
    fprintf( StabFile, "#\n" );
    fprintf( StabFile, "#\n" );
    
    fflush(NULL);
    
    fclose(StabFile);

}
 
/*##############################################################################
#                                                                              #
#                               PRINT_STAB_LINE                                #
#                                                                              #
##############################################################################*/

void PRINT_STAB_LINE(double F1,
                     double F2,
                     double F3,
                     double F4,
                     double F5,
                     double F6,
                     double F7,
                     double F8)
                     
{

    fprintf(StabFile,"%12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f %12.7f ",
            F1, 
            F2,
            F3,
            F4,
            F5,
            F6,
            F7,
            F8);
   
}

/*##############################################################################
#                                                                              #
#                   UnsteadyStabilityAndControlSolve                           #
#                                                                              #
##############################################################################*/

void UnsteadyStabilityAndControlSolve(void)
{

    int i, j, k, p, pm, pm1, Case, NumCases;
    char StabFileName[MAX_CHAR_SIZE];
    double  CL_damp,  CL_avg;
    double  CD_damp,  CD_avg;
    double  CS_damp,  CS_avg;   
    double CFx_damp, CFx_avg;
    double CFy_damp, CFy_avg;
    double CFz_damp, CFz_avg;
    double CMx_damp, CMx_avg;
    double CMy_damp, CMy_avg;
    double CMz_damp, CMz_avg;     
    double Fact, T, Theta;  

    if ( StabControlRun_ == 2 ) snprintf(StabFileName,sizeof(StabFileName)*sizeof(char),"%s.pstab",FileName); // Roll analysis
                                
    if ( StabControlRun_ == 3 ) snprintf(StabFileName,sizeof(StabFileName)*sizeof(char),"%s.qstab",FileName); // Pitch analysis
                                
    if ( StabControlRun_ == 4 ) snprintf(StabFileName,sizeof(StabFileName)*sizeof(char),"%s.rstab",FileName); // Yaw analysis

    if ( (StabFile = fopen(StabFileName,"w")) == NULL ) {

       printf("Could not open the stability and control file for output! \n");

       exit(1);

    }
    
    NumCases = NumberOfBetas_ * NumberOfMachs_ * NumberOfAoAs_;
       
    Case = 0;
    
    // Loop over all the cases
       
    for ( i = 1 ; i <= NumberOfBetas_ ; i++ ) {
       
       for ( j = 1 ; j <= NumberOfMachs_; j++ ) {
             
          for ( k = 1 ; k <= NumberOfAoAs_ ; k++ ) {
             
             Case++;
             
             // Set free stream conditions
             
             VSPAERO().AngleOfBeta()   = BetaList_[i] * TORAD;
             VSPAERO().Mach()          = MachList_[j];  
             VSPAERO().AngleOfAttack() =  AoAList_[k] * TORAD;
      
             VSPAERO().RotationalRate_p() = 0.;
             VSPAERO().RotationalRate_q() = 0.;
             VSPAERO().RotationalRate_r() = 0.;

             // Set Control surface group deflection to un-perturbed control surface deflections

             ApplyControlDeflections();
             
             // Write out generic header file
                 
             VSPAERO().WriteCaseHeader(StabFile);

             // Unsteady solve
             
             if ( Case <= NumCases ) {
            
                VSPAERO().Solve(Case);
                
             }
             
             else {
                
                VSPAERO().Solve(-Case);
                
             }
                          
             // Calculate the damping derivatives

// Old method     
    
       //       CL_damp = (  VSPAERO().CL_Unsteady(16) -  VSPAERO().CL_Unsteady(32) )/( 2. * VSPAERO().ReducedFrequency() * VSPAERO().Unsteady_AngleMax() * PI / 180. );
       //       CD_damp = (  VSPAERO().CD_Unsteady(16) -  VSPAERO().CD_Unsteady(32) )/( 2. * VSPAERO().ReducedFrequency() * VSPAERO().Unsteady_AngleMax() * PI / 180. );
       //       CS_damp = (  VSPAERO().CS_Unsteady(16) -  VSPAERO().CS_Unsteady(32) )/( 2. * VSPAERO().ReducedFrequency() * VSPAERO().Unsteady_AngleMax() * PI / 180. );   
       //      CFx_damp = ( VSPAERO().CFx_Unsteady(16) - VSPAERO().CFx_Unsteady(32) )/( 2. * VSPAERO().ReducedFrequency() * VSPAERO().Unsteady_AngleMax() * PI / 180. );
       //      CFy_damp = ( VSPAERO().CFy_Unsteady(16) - VSPAERO().CFy_Unsteady(32) )/( 2. * VSPAERO().ReducedFrequency() * VSPAERO().Unsteady_AngleMax() * PI / 180. );
       //      CFz_damp = ( VSPAERO().CFz_Unsteady(16) - VSPAERO().CFz_Unsteady(32) )/( 2. * VSPAERO().ReducedFrequency() * VSPAERO().Unsteady_AngleMax() * PI / 180. );
       //      CMx_damp = ( VSPAERO().CMx_Unsteady(16) - VSPAERO().CMx_Unsteady(32) )/( 2. * VSPAERO().ReducedFrequency() * VSPAERO().Unsteady_AngleMax() * PI / 180. );
       //      CMy_damp = ( VSPAERO().CMy_Unsteady(16) - VSPAERO().CMy_Unsteady(32) )/( 2. * VSPAERO().ReducedFrequency() * VSPAERO().Unsteady_AngleMax() * PI / 180. );
       //      CMz_damp = ( VSPAERO().CMz_Unsteady(16) - VSPAERO().CMz_Unsteady(32) )/( 2. * VSPAERO().ReducedFrequency() * VSPAERO().Unsteady_AngleMax() * PI / 180. );        

              CL_avg = 0.;
              CD_avg = 0.;
              CS_avg = 0.;
             CFx_avg = 0.;
             CFy_avg = 0.;
             CFz_avg = 0.;
             CMx_avg = 0.;
             CMy_avg = 0.;
             CMz_avg = 0.;

             // Sum up from T = DT, to N*DT
             
             for ( p = VSPAERO().NumberOfTimeSteps()/2 ; p <= VSPAERO().NumberOfTimeSteps() ; p++ ) {
         
                 CL_avg += VSPAERO().VSPGeom().ComponentGroupList(1).CLi(p);
                 CD_avg += VSPAERO().VSPGeom().ComponentGroupList(1).CDi(p);
                 CS_avg += VSPAERO().VSPGeom().ComponentGroupList(1).CSi(p);
                 
                CFx_avg += VSPAERO().VSPGeom().ComponentGroupList(1).CFix(p);
                CFy_avg += VSPAERO().VSPGeom().ComponentGroupList(1).CFiy(p);
                CFz_avg += VSPAERO().VSPGeom().ComponentGroupList(1).CFiz(p);
                CMx_avg += VSPAERO().VSPGeom().ComponentGroupList(1).CMix(p);
                CMy_avg += VSPAERO().VSPGeom().ComponentGroupList(1).CMiy(p);
                CMz_avg += VSPAERO().VSPGeom().ComponentGroupList(1).CMiz(p);
            
             }
             
             // Calculate average
             
              CL_avg /= (VSPAERO().NumberOfTimeSteps()/2 + 1);
              CD_avg /= (VSPAERO().NumberOfTimeSteps()/2 + 1);
              CS_avg /= (VSPAERO().NumberOfTimeSteps()/2 + 1);
              
             CFx_avg /= (VSPAERO().NumberOfTimeSteps()/2 + 1);
             CFy_avg /= (VSPAERO().NumberOfTimeSteps()/2 + 1);
             CFz_avg /= (VSPAERO().NumberOfTimeSteps()/2 + 1);
             CMx_avg /= (VSPAERO().NumberOfTimeSteps()/2 + 1);
             CMy_avg /= (VSPAERO().NumberOfTimeSteps()/2 + 1);
             CMz_avg /= (VSPAERO().NumberOfTimeSteps()/2 + 1);
             
             printf("CMy_avg: %f \n",CMy_avg);
             
             // Integrate deltas
              
              CL_damp = 0.;
              CD_damp = 0.;
              CS_damp = 0.;             
             CFx_damp = 0.;             
             CFy_damp = 0.;             
             CFz_damp = 0.;             
             CMx_damp = 0.;             
             CMy_damp = 0.;             
             CMz_damp = 0.;             
             
             for ( p = VSPAERO().NumberOfTimeSteps()/2 + 1 ; p <= VSPAERO().NumberOfTimeSteps() ; p++ ) {
         
                 pm  = p;
                 pm1 = p - 1;
                 
                 if ( p == VSPAERO().NumberOfTimeSteps() ) pm1 = VSPAERO().NumberOfTimeSteps()/2;
                 
                 T = VSPAERO().DeltaTime() * 0.5 * (double) (2*(p-1) + 1);
                 
                 Theta = VSPAERO().Unsteady_AngleRate() * T;

                 CL_damp += 2.*( 0.5*(  VSPAERO().VSPGeom().ComponentGroupList(1).CLi(pm1) +  VSPAERO().VSPGeom().ComponentGroupList(1).CLi(pm) ) -  CL_avg ) * cos( Theta ) * VSPAERO().DeltaTime();
                 CD_damp += 2.*( 0.5*(  VSPAERO().VSPGeom().ComponentGroupList(1).CDi(pm1) +  VSPAERO().VSPGeom().ComponentGroupList(1).CDi(pm) ) -  CD_avg ) * cos( Theta ) * VSPAERO().DeltaTime();
                 CS_damp += 2.*( 0.5*(  VSPAERO().VSPGeom().ComponentGroupList(1).CSi(pm1) +  VSPAERO().VSPGeom().ComponentGroupList(1).CSi(pm) ) -  CS_avg ) * cos( Theta ) * VSPAERO().DeltaTime();
                                                                                                    
                CFx_damp += 2.*( 0.5*(  VSPAERO().VSPGeom().ComponentGroupList(1).CFix(pm1) + VSPAERO().VSPGeom().ComponentGroupList(1).CFix(pm) ) - CFx_avg ) * cos( Theta ) * VSPAERO().DeltaTime();
                CFy_damp += 2.*( 0.5*(  VSPAERO().VSPGeom().ComponentGroupList(1).CFiy(pm1) + VSPAERO().VSPGeom().ComponentGroupList(1).CFiy(pm) ) - CFy_avg ) * cos( Theta ) * VSPAERO().DeltaTime();
                CFz_damp += 2.*( 0.5*(  VSPAERO().VSPGeom().ComponentGroupList(1).CFiz(pm1) + VSPAERO().VSPGeom().ComponentGroupList(1).CFiz(pm) ) - CFz_avg ) * cos( Theta ) * VSPAERO().DeltaTime();
                CMx_damp += 2.*( 0.5*(  VSPAERO().VSPGeom().ComponentGroupList(1).CMix(pm1) + VSPAERO().VSPGeom().ComponentGroupList(1).CMix(pm) ) - CMx_avg ) * cos( Theta ) * VSPAERO().DeltaTime();
                CMy_damp += 2.*( 0.5*(  VSPAERO().VSPGeom().ComponentGroupList(1).CMiy(pm1) + VSPAERO().VSPGeom().ComponentGroupList(1).CMiy(pm) ) - CMy_avg ) * cos( Theta ) * VSPAERO().DeltaTime();
                CMz_damp += 2.*( 0.5*(  VSPAERO().VSPGeom().ComponentGroupList(1).CMiz(pm1) + VSPAERO().VSPGeom().ComponentGroupList(1).CMiz(pm) ) - CMz_avg ) * cos( Theta ) * VSPAERO().DeltaTime();

             }
                  
             Fact = 0.5 * VSPAERO().DeltaTime() * VSPAERO().NumberOfTimeSteps() * VSPAERO().ReducedFrequency() * VSPAERO().Unsteady_AngleMax() * PI / 180.;
              
              CL_damp /= Fact;    
              CD_damp /= Fact;    
              CS_damp /= Fact;    
             CFx_damp /= Fact;    
             CFy_damp /= Fact;    
             CFz_damp /= Fact;    
             CMx_damp /= Fact;    
             CMy_damp /= Fact;    
             CMz_damp /= Fact;    

             if ( StabControlRun_ != 1 )
             {
                 fprintf(StabFile, "# Name \t\t Value \n");
             }
                 
             // Roll analysis
             
             if ( StabControlRun_ == 2 ) {
         
                fprintf(StabFile,"CFx_p \t\t %12.7f \n", CFx_damp);
                fprintf(StabFile,"CFy_p \t\t %12.7f \n", CFy_damp);
                fprintf(StabFile,"CFz_p \t\t %12.7f \n", CFz_damp);
            
                fprintf(StabFile,"CMx_p \t\t %12.7f \n", CMx_damp);
                fprintf(StabFile,"CMy_p \t\t %12.7f \n", CMy_damp);
                fprintf(StabFile,"CMz_p \t\t %12.7f \n", CMz_damp);
            
                fprintf(StabFile," CL_p \t\t %12.7f \n", CL_damp);
                fprintf(StabFile," CD_p \t\t %12.7f \n", CD_damp);
                fprintf(StabFile," CS_p \t\t %12.7f \n", CS_damp);
          
                fprintf(StabFile,"CMl_p \t\t %12.7f \n",-CMx_damp);
                fprintf(StabFile,"CMm_p \t\t %12.7f \n", CMy_damp);
                fprintf(StabFile,"CMn_p \t\t %12.7f \n",-CMz_damp);
                
             }
             
             // Pitch analysis
             
             if ( StabControlRun_ == 3 ) {
         
                fprintf(StabFile,"CFx_(q + alpha_dot) \t\t %12.7f \n", CFx_damp);
                fprintf(StabFile,"CFy_(q + alpha_dot) \t\t %12.7f \n", CFy_damp);
                fprintf(StabFile,"CFz_(q + alpha_dot) \t\t %12.7f \n", CFz_damp);
            
                fprintf(StabFile,"CMx_(q + alpha_dot) \t\t %12.7f \n", CMx_damp);
                fprintf(StabFile,"CMy_(q + alpha_dot) \t\t %12.7f \n", CMy_damp);
                fprintf(StabFile,"CMz_(q + alpha_dot) \t\t %12.7f \n", CMz_damp);
            
                fprintf(StabFile," CL_(q + alpha_dot) \t\t %12.7f \n", CL_damp);
                fprintf(StabFile," CD_(q + alpha_dot) \t\t %12.7f \n", CD_damp);
                fprintf(StabFile," CS_(q + alpha_dot) \t\t %12.7f \n", CS_damp);
          
                fprintf(StabFile,"CMl_(q + alpha_dot) \t\t %12.7f \n",-CMx_damp);
                fprintf(StabFile,"CMm_(q + alpha_dot) \t\t %12.7f \n", CMy_damp);
                fprintf(StabFile,"CMn_(q + alpha_dot) \t\t %12.7f \n",-CMz_damp);
                
             }
                         
             // Yaw analysis
             
             if ( StabControlRun_ == 4 ) {
         
                fprintf(StabFile,"CFx_(r - beta_dot) \t\t %12.7f \n", CFx_damp);
                fprintf(StabFile,"CFy_(r - beta_dot) \t\t %12.7f \n", CFy_damp);
                fprintf(StabFile,"CFz_(r - beta_dot) \t\t %12.7f \n", CFz_damp);
            
                fprintf(StabFile,"CMx_(r - beta_dot) \t\t %12.7f \n", CMx_damp);
                fprintf(StabFile,"CMy_(r - beta_dot) \t\t %12.7f \n", CMy_damp);
                fprintf(StabFile,"CMz_(r - beta_dot) \t\t %12.7f \n", CMz_damp);
            
                fprintf(StabFile," CL_(r - beta_dot) \t\t %12.7f \n", CL_damp);
                fprintf(StabFile," CD_(r - beta_dot) \t\t %12.7f \n", CD_damp);
                fprintf(StabFile," CS_(r - beta_dot) \t\t %12.7f \n", CS_damp);
          
                fprintf(StabFile,"CMl_(r - beta_dot) \t\t %12.7f \n",-CMx_damp);
                fprintf(StabFile,"CMm_(r - beta_dot) \t\t %12.7f \n", CMy_damp);
                fprintf(StabFile,"CMn_(r - beta_dot) \t\t %12.7f \n",-CMz_damp);
                
             }  
             
             fprintf(StabFile,"#\n");
             fprintf(StabFile,"#\n");
             fprintf(StabFile,"#\n");    
             
          }
          
       }
       
    }
    
    fclose(StabFile);
    
}    

/*##############################################################################
#                                                                              #
#                                   Noise                                      #
#                                                                              #
##############################################################################*/

void Noise(void)
{

 //  int NumCases;
 //
 //  ApplyControlDeflections();
 //  
 //  NumCases = NumberOfBetas_ * NumberOfMachs_ * NumberOfAoAs_ * NumberOfReCrefs_;
 //  
 //  if ( NumCases != 1 ) {
 //     
 //     printf("Don't know how to set up a noise case with more than one Mach-Alpha-Cref case! \n");
 //     exit(1);
 //     
 //  }
 //
 //  // Set free stream conditions
 //  
 //  VSPAERO().AngleOfBeta()   = BetaList_[1] * TORAD;
 //  VSPAERO().Mach()          = MachList_[1];  
 //  VSPAERO().AngleOfAttack() =  AoAList_[1] * TORAD;
 //  
 //  VSPAERO().RotationalRate_p() = 0.;
 //  VSPAERO().RotationalRate_q() = 0.;
 //  VSPAERO().RotationalRate_r() = 0.;
 //     
 //   VSPAERO().WriteOutNoiseFiles(NumCases);

}

/*##############################################################################
#                                                                              #
#                           CalculateAerodynamicCenter                         #
#                                                                              #
##############################################################################*/

void CalculateAerodynamicCenter(void)
{

    int ic, jc, kc, Case;
    double DeltaXcg;
    char StabFileName[MAX_CHAR_SIZE];
    
    // Open the stability and control output file
    
    snprintf(StabFileName,sizeof(StabFileName)*sizeof(char),"%s.aerocenter.stab",FileName);

    if ( (StabFile = fopen(StabFileName,"w")) == NULL ) {

       printf("Could not open the stability and control file for output! \n");

       exit(1);

    }
     
    printf("Calculating Aerodynamic Center... \n"); 
     
    for ( ic = 1 ; ic <= NumberOfBetas_ ; ic++ ) {
       
       for ( jc = 1 ; jc <= NumberOfMachs_; jc++ ) {
             
          for ( kc = 1 ; kc <= NumberOfAoAs_ ; kc++ ) {
                  
             // Set free stream conditions
             
             Beta_ = BetaList_[ic];
             Mach_ = MachList_[jc];  
             AoA_  =  AoAList_[kc];
             
             // Solve the base case
             
             snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Base Aero         ");
                          
             VSPAERO().Mach()          = Mach_;
             VSPAERO().AngleOfAttack() =  AoA_ * TORAD;
             VSPAERO().AngleOfBeta()   = Beta_ * TORAD;
      
             VSPAERO().RotationalRate_p() = 0.;
             VSPAERO().RotationalRate_q() = 0.;
             VSPAERO().RotationalRate_r() = 0.;
             
             VSPAERO().SaveRestartFile() = VSPAERO().DoRestart() = 0;
             
             VSPAERO().Solve(1);

             Case = 1;

             // KJ inviscid forces
                          
             CLiForCase[Case]  =  VSPAERO().CLi(); 
             CDiForCase[Case]  =  VSPAERO().CDi();       
             CSiForCase[Case]  =  VSPAERO().CSi();        
                                  
             CFixForCase[Case] =  VSPAERO().CFix();
             CFiyForCase[Case] =  VSPAERO().CFiy();       
             CFizForCase[Case] =  VSPAERO().CFiz();       
                                  
             CMixForCase[Case] =  VSPAERO().CMix();      
             CMiyForCase[Case] =  VSPAERO().CMiy();      
             CMizForCase[Case] =  VSPAERO().CMiz();    
              
             CMilForCase[Case] = -VSPAERO().CMix();      
             CMimForCase[Case] =  VSPAERO().CMiy();      
             CMinForCase[Case] = -VSPAERO().CMiz();  

             // Wake inviscid forces
             
             CLwForCase[Case]  =  VSPAERO().CLiw(); 
             CDwForCase[Case]  =  VSPAERO().CDiw();       
             CSwForCase[Case]  =  VSPAERO().CSiw();        
                                             
             CFwxForCase[Case] =  VSPAERO().CFiwx();
             CFwyForCase[Case] =  VSPAERO().CFiwy();       
             CFwzForCase[Case] =  VSPAERO().CFiwz();       

             // Viscous forces and moments

             CLoForCase[Case]  =  VSPAERO().CLo(); 
             CDoForCase[Case]  =  VSPAERO().CDo();       
             CSoForCase[Case]  =  VSPAERO().CSo();        
                                  
             CFoxForCase[Case] =  VSPAERO().CFox();
             CFoyForCase[Case] =  VSPAERO().CFoy();       
             CFozForCase[Case] =  VSPAERO().CFoz();       
                                  
             CMoxForCase[Case] =  VSPAERO().CMox();      
             CMoyForCase[Case] =  VSPAERO().CMoy();      
             CMozForCase[Case] =  VSPAERO().CMoz();    
             
             CMolForCase[Case] = -VSPAERO().CMox();      
             CMomForCase[Case] =  VSPAERO().CMoy();      
             CMonForCase[Case] = -VSPAERO().CMoz();       
          
             // Total forces and moments, based on wake forces
             
             CLtForCase[Case]  =  VSPAERO().CLo() + VSPAERO().CLiw(); 
             CDtForCase[Case]  =  VSPAERO().CDo() + VSPAERO().CDiw();         
             CStForCase[Case]  =  VSPAERO().CSo() + VSPAERO().CSiw();         
                             
             CFtxForCase[Case] =  VSPAERO().CFox() + VSPAERO().CFiwx();
             CFtyForCase[Case] =  VSPAERO().CFoy() + VSPAERO().CFiwy();      
             CFtzForCase[Case] =  VSPAERO().CFoz() + VSPAERO().CFiwz();       
                              
             CMtxForCase[Case] =  VSPAERO().CMox() + VSPAERO().CMix();           
             CMtyForCase[Case] =  VSPAERO().CMoy() + VSPAERO().CMiy();         
             CMtzForCase[Case] =  VSPAERO().CMoz() + VSPAERO().CMiz(); 
             
             CMtlForCase[Case] = -VSPAERO().CMox() - VSPAERO().CMix();           
             CMtmForCase[Case] =  VSPAERO().CMoy() + VSPAERO().CMiy();           
             CMtnForCase[Case] = -VSPAERO().CMoz() - VSPAERO().CMiz();     
                     
             // Solve the perturbed case
             
             snprintf(VSPAERO().CaseString(),MAX_CHAR_SIZE*sizeof(char),"Alpha      +%5.3lf",1.);
                   
             VSPAERO().Mach()          = Mach_;
             VSPAERO().AngleOfAttack() =  ( AoA_ + 1.) * TORAD;
             VSPAERO().AngleOfBeta()   = Beta_ * TORAD;
      
             VSPAERO().RotationalRate_p() = 0.;
             VSPAERO().RotationalRate_q() = 0.;
             VSPAERO().RotationalRate_r() = 0.;
                          
             VSPAERO().SaveRestartFile() = VSPAERO().DoRestart() = 0;
             
             VSPAERO().Solve(-2);

             Case = 2;

             // KJ inviscid forces
                          
             CLiForCase[Case]  =  VSPAERO().CLi(); 
             CDiForCase[Case]  =  VSPAERO().CDi();       
             CSiForCase[Case]  =  VSPAERO().CSi();        
                                  
             CFixForCase[Case] =  VSPAERO().CFix();
             CFiyForCase[Case] =  VSPAERO().CFiy();       
             CFizForCase[Case] =  VSPAERO().CFiz();       
                                  
             CMixForCase[Case] =  VSPAERO().CMix();      
             CMiyForCase[Case] =  VSPAERO().CMiy();      
             CMizForCase[Case] =  VSPAERO().CMiz();    
              
             CMilForCase[Case] = -VSPAERO().CMix();      
             CMimForCase[Case] =  VSPAERO().CMiy();      
             CMinForCase[Case] = -VSPAERO().CMiz();  

             // Wake inviscid forces
             
             CLwForCase[Case]  =  VSPAERO().CLiw(); 
             CDwForCase[Case]  =  VSPAERO().CDiw();       
             CSwForCase[Case]  =  VSPAERO().CSiw();        
                                             
             CFwxForCase[Case] =  VSPAERO().CFiwx();
             CFwyForCase[Case] =  VSPAERO().CFiwy();       
             CFwzForCase[Case] =  VSPAERO().CFiwz();       

             // Viscous forces and moments

             CLoForCase[Case]  =  VSPAERO().CLo(); 
             CDoForCase[Case]  =  VSPAERO().CDo();       
             CSoForCase[Case]  =  VSPAERO().CSo();        
                                  
             CFoxForCase[Case] =  VSPAERO().CFox();
             CFoyForCase[Case] =  VSPAERO().CFoy();       
             CFozForCase[Case] =  VSPAERO().CFoz();       
                                  
             CMoxForCase[Case] =  VSPAERO().CMox();      
             CMoyForCase[Case] =  VSPAERO().CMoy();      
             CMozForCase[Case] =  VSPAERO().CMoz();    
             
             CMolForCase[Case] = -VSPAERO().CMox();      
             CMomForCase[Case] =  VSPAERO().CMoy();      
             CMonForCase[Case] = -VSPAERO().CMoz();       
          
             // Total forces and moments, based on wake forces
             
             CLtForCase[Case]  =  VSPAERO().CLo() + VSPAERO().CLiw(); 
             CDtForCase[Case]  =  VSPAERO().CDo() + VSPAERO().CDiw();         
             CStForCase[Case]  =  VSPAERO().CSo() + VSPAERO().CSiw();         
                             
             CFtxForCase[Case] =  VSPAERO().CFox() + VSPAERO().CFiwx();
             CFtyForCase[Case] =  VSPAERO().CFoy() + VSPAERO().CFiwy();      
             CFtzForCase[Case] =  VSPAERO().CFoz() + VSPAERO().CFiwz();       
                              
             CMtxForCase[Case] =  VSPAERO().CMox() + VSPAERO().CMix();           
             CMtyForCase[Case] =  VSPAERO().CMoy() + VSPAERO().CMiy();         
             CMtzForCase[Case] =  VSPAERO().CMoz() + VSPAERO().CMiz(); 
             
             CMtlForCase[Case] = -VSPAERO().CMox() - VSPAERO().CMix();           
             CMtmForCase[Case] =  VSPAERO().CMoy() + VSPAERO().CMiy();           
             CMtnForCase[Case] = -VSPAERO().CMoz() - VSPAERO().CMiz();     

             // Calculate aero center shift
             
             DeltaXcg = -( CMtyForCase[2] - CMtyForCase[1] ) / ( CFtzForCase[2] - CFtzForCase[1] ) * Cref_;
             
             VSPAERO().WriteCaseHeader(StabFile);

             fprintf(StabFile,"Aerodynamic Center is at: (%12.7f, %12.7f, %12.7f) \n\n", 
             Xcg_ + DeltaXcg, Ycg_, Zcg_);

             printf("\n");
    
          }
          
       }
       
    }
                   
    fclose(StabFile);
    
}

/*##############################################################################
#                                                                              #
#                                     TrimVehicle                              #
#                                                                              #
##############################################################################*/

void TrimVehicle(void)
{

    int Iter, Converged;
    double L2Res, Relax;
    MATRIX Residual(2), Delta(2), Jacobian(2,2);
    char TrimFileName[MAX_CHAR_SIZE];    
    FILE *TrimFile;

    
    // Open the stability and control output file
    
    snprintf(TrimFileName,sizeof(TrimFileName)*sizeof(char),"%s.trim",FileName);

    if ( (TrimFile = fopen(TrimFileName,"w")) == NULL ) {

       printf("Could not open the trim file for output! \n");

       exit(1);

    }
    //                1234567890 1234567890 1234567890 1234567890 1234567890 1234567890 1234567890 
    fprintf(TrimFile,"      Iter       AoA        Def         CL         CM       L2Res \n");
          
    // Total forces and moments
         
    VSPAERO().AdjointSolutionForceType() = ADJOINT_TOTAL_FORCES_USING_WAKE_FORCES;
    
    // Only one control surface, and only one mach,alpha,beta case
    
    if ( NumberOfControlGroups_ != 1 ) { printf("Can only trim with 1 control surface! \n");fflush(NULL);exit(1); };
    
    if ( NumberOfAoAs_          != 1 ) { printf("Can only trim with 1 AoA case! \n");fflush(NULL);exit(1); };
                                
    if ( NumberOfBetas_         != 1 ) { printf("Can only trim with 1 Beta case! \n");fflush(NULL);exit(1); };
                                
    if ( NumberOfReCrefs_       != 1 ) { printf("Can only trim with 1 ReCref case! \n");fflush(NULL);exit(1); };
    
    Relax = 0.75;
    
    Converged = 0;

    Iter = 1;
    
    while ( Iter <= TrimNumberOfIterations_ && !Converged ) {
       
       Solve();
       
       // Calculate control group stability derivatives
       
       CalculateAdjointControlDerivatives();    
       
       // Trim vehicle to desire CL, CM = 0
       
       Residual(1) = -(VSPAERO().CLt() - TrimCLRequired_);
       Residual(2) = -(VSPAERO().CMmt() - 0.);
                      
       Jacobian(1,1) = VSPAERO().pCLt_pAlpha();  Jacobian(1,2) = ControlSurfaceGroup_[1].pCLt_pDelta();     
       Jacobian(2,1) = VSPAERO().pCMmt_pAlpha(); Jacobian(2,2) = ControlSurfaceGroup_[1].pCMmt_pDelta();                      
                      
       Delta = Residual/Jacobian;
       
       Delta(1) *= Relax;
       Delta(2) *= Relax;
       
       AoAList_[1] += Delta(1)/TORAD;
       
       ControlSurfaceGroup_[1].ControlSurface_DeflectionAngle() += Delta(2)/TORAD;
       
       L2Res = sqrt((Residual(1)*Residual(1) + Residual(2)*Residual(2))/2.);
       
       printf("\n\n\nTrim Iteration: %d --> Alpha: %f ... Def: %f ... CL: %f ... CM: %f .. L2Res: %f \n\n\n",
       Iter,
       AoAList_[1],
       ControlSurfaceGroup_[1].ControlSurface_DeflectionAngle(),
       VSPAERO().CLt(),
       VSPAERO().CMmt(),
       L2Res);
       
       fprintf(TrimFile,"%10d %10.5f %10.5f %10.5f %10.5f %10.5f \n",
       Iter,
       AoAList_[1],
       ControlSurfaceGroup_[1].ControlSurface_DeflectionAngle(),
       VSPAERO().CLt(),
       VSPAERO().CMmt(),
       L2Res);       

       if ( L2Res <= TrimTolerance_ ) Converged = 1;
       
       Iter++;
       
    }
    
    fclose(TrimFile);
   
}

/*##############################################################################
#                                                                              #
#                              FiniteDiffTestSolve                             #
#                                                                              #
##############################################################################*/

void FiniteDiffTestSolve(void)
{

    int i, j, Case, NumCases, LoadGroup;
    double Delta, *TempXYZ;
    char TestFileName[MAX_CHAR_SIZE];
    FILE *FiniteDiffFile;

    // Open the output file for the test derivatives
    
    snprintf(TestFileName,sizeof(TestFileName)*sizeof(char),"%s.fd.gradient",FileName);

    if ( (FiniteDiffFile = fopen(TestFileName,"w")) == NULL ) {

       printf("Could not open the finite differences output file! \n");

       exit(1);

    }
    
    ApplyControlDeflections();
    
    NumCases = NumberOfBetas_ * NumberOfMachs_ * NumberOfAoAs_ * NumberOfReCrefs_;
    
    if ( NumCases > 1 ) {
       
       printf("Please choose a single Mach, AoA, Beta, and Re for complex diff test \n");
       fflush(NULL);
       exit(1);
       
    }

    // Set free stream conditions
    
    VSPAERO().AngleOfBeta()   = BetaList_[1] * TORAD;
    VSPAERO().Mach()          = MachList_[1];  
    VSPAERO().AngleOfAttack() =  AoAList_[1] * TORAD;
    
    VSPAERO().RotationalRate_p() = 0.;
    VSPAERO().RotationalRate_q() = 0.;
    VSPAERO().RotationalRate_r() = 0.;    
            
    // Loop over the grid nodes

    TempXYZ = new double[3*VSPAERO().VSPGeom().Grid(0).NumberOfNodes() + 1];
    
    for ( j = 1 ; j <= VSPAERO().VSPGeom().Grid(0).NumberOfNodes() ; j++ ) {
    
       TempXYZ[3*j-2] = VSPAERO().VSPGeom().Grid(0).NodeList(j).x();
       TempXYZ[3*j-1] = VSPAERO().VSPGeom().Grid(0).NodeList(j).y();
       TempXYZ[3*j  ] = VSPAERO().VSPGeom().Grid(0).NodeList(j).z();
       
    }
    
    double Fxmt, Fxpt, Fymt, Fypt, Fzmt, Fzpt;
    double Mxmt, Mxpt, Mymt, Mypt, Mzmt, Mzpt;

    double Fxmi, Fxpi, Fymi, Fypi, Fzmi, Fzpi;
    double Mxmi, Mxpi, Mymi, Mypi, Mzmi, Mzpi;
    
    double Fxmo, Fxpo, Fymo, Fypo, Fzmo, Fzpo;
    double Mxmo, Mxpo, Mymo, Mypo, Mzmo, Mzpo;
    
    double Fxmw, Fxpw, Fymw, Fypw, Fzmw, Fzpw;
            
    double dFidxyz[3][3], dMidxyz[3][3];
    double dFodxyz[3][3], dModxyz[3][3];
    double dFtdxyz[3][3], dMtdxyz[3][3];
    
    double dFwdxyz[3][3];
    
    Case = 0;
    
                            //1234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890 12345678901234567890  
    fprintf(FiniteDiffFile,"     1              2                    3                    4                    5                    6                    7                    8                    9                   10                   11                   12                   13                   14                   15                   16                   17                   18                  19                    20                   21                   22                  23                   24                   25                   26                   27                   28                   29                   30                   31                   32                   33                   34                   35                   36                  37                    28                   39                   40                   41                   42                   43                   44                   45                   46                   47                   48                   49                   50                   51                   52                   53                   54                  55                    56                   57                   58                   59                   60                   61                   62                   63                   64                   64                   66                   67                   68                   69                   70                   71                   72                   73                   74                   75                   76 \n");
    fprintf(FiniteDiffFile,"   Node             x                    y                    z                  pFxpX                pFxpY                pFxpZ                pFypX                pFypY                pFypZ                pFzpX                pFzpY                pFzpZ                pMxpX                pMxpY                pMxpZ                pMypX                pMypY               pMypZ                 pMzpX                pMzpY                pMzpZ               ");             
    fprintf(FiniteDiffFile,"pFxpX_i              pFxpY_i              pFxpZ_i              pFypX_i              pFypY_i              pFypZ_i              pFzpX_i              pFzpY_i              pFzpZ_i              pMxpX_i              pMxpY_i              pMxpZ_i              pMypX_i              pMyPyi              pMypZ_i               pMzpX_i              pMzpY_i              pMzpZ_i              ");             
    fprintf(FiniteDiffFile,"pFxpX_o              pFxpY_o              pFxpZ_o              pFypX_o              pFypY_o              pFypZ_o              pFzpX_o              pFzpY_o              pFzpZ_o              pMxpX_o              pMxpY_o              pMxpZ_o              pMypX_o              pMyPyi              pMypZ_o               pMzpX_o              pMzpY_o              pMzpZ_o              ");             
    fprintf(FiniteDiffFile,"pFxpX_w              pFxpY_w              pFxpZ_w              pFypX_w              pFypY_w              pFypZ_w              pFzpX_w              pFzpY_w              pFzpZ_w              pFxpX_wt             pFxpY_wt             pFxpZ_wt             pFypX_wt             pFypY_wt             pFypZ_wt             pFzpX_wt             pFzpY_wt             pFzpZ_wt             \n");             
        

   
    // Do initial solve to set things up
    
  //  Case++;
      
  //  VSPAERO().Solve(Case);    
    
    
    for ( j = 1 ; j <= VSPAERO().VSPGeom().Grid(0).NumberOfNodes() ; j++ ) {
    
       VSPAERO().VSPGeom().Grid(0).NodeList(j).x() = TempXYZ[3*j-2];
       VSPAERO().VSPGeom().Grid(0).NodeList(j).y() = TempXYZ[3*j-1];
       VSPAERO().VSPGeom().Grid(0).NodeList(j).z() = TempXYZ[3*j  ];
       
    }         
              
  //  VSPAERO().UpdateMeshes();
              
    Delta = 1.e-6;    
    
    if ( DoUnsteadyAnalysis_ ) {
       
       Delta = 1.e-6;         
       
 //     VSPAERO().FreezeMultiPoleAtIteration() = 0;


    }  
    
    // This needs to be set to either 0, 1, 2 ... to specify the group forces to use
    // 0 ... is the total vehicle forces, 1, 2 ... N is the nth group forces/moments
     
    LoadGroup = FiniteDiffTestLoadGroup_; 
                  
    for ( i = FiniteDiffTestStartNode_ ; i <= VSPAERO().VSPGeom().Grid(0).NumberOfSurfaceNodes() ; i += FiniteDiffTestStepSize_ ) {

    // X
    
        printf("Working on node %d of %d \n",i,VSPAERO().VSPGeom().Grid(0).NumberOfNodes());
        
        // + 
        
           Case++;
             
           VSPAERO().VSPGeom().Grid(0).NodeList(i).x() += Delta;
           
           VSPAERO().UpdateMeshes();
           
           VSPAERO().Solve(Case);
           
           if ( RestartFromPreviousSolve_ ) VSPAERO().RestartFromPreviousSolve() = RestartFromPreviousSolve_;         
           
           if ( !DoUnsteadyAnalysis_ ) {
             
              Fxpi = (                    VSPAERO().CFix() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fypi = (                    VSPAERO().CFiy() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzpi = (                    VSPAERO().CFiz() ) * 0.5 * Sref_ * Vref_ * Vref_;

              Fxpw = (                    VSPAERO().CFiwx() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fypw = (                    VSPAERO().CFiwy() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzpw = (                    VSPAERO().CFiwz() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                   
              Mxpi = (                    VSPAERO().CMix() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mypi = (                    VSPAERO().CMiy() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzpi = (                    VSPAERO().CMiz() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              
              Fxpo = ( VSPAERO().CFox()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fypo = ( VSPAERO().CFoy()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzpo = ( VSPAERO().CFoz()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
                                     
              Mxpo = ( VSPAERO().CMox()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mypo = ( VSPAERO().CMoy()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzpo = ( VSPAERO().CMoz()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              
              Fxpt = ( VSPAERO().CFox() + VSPAERO().CFix() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fypt = ( VSPAERO().CFoy() + VSPAERO().CFiy() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzpt = ( VSPAERO().CFoz() + VSPAERO().CFiz() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                      
              Mxpt = ( VSPAERO().CMox() + VSPAERO().CMix() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mypt = ( VSPAERO().CMoy() + VSPAERO().CMiy() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzpt = ( VSPAERO().CMoz() + VSPAERO().CMiz() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              
           }
           
           else {

              Fxpi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fypi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzpi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                                                                            
              Mxpi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mypi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzpi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                 
              Fxpo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFox_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fypo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoy_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzpo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoz_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                                                                                                  
              Mxpo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMox_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mypo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoy_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzpo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoz_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                                                             
              Fxpt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFox_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fypt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoy_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzpt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoz_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                                                                          
              Mxpt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMox_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mypt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoy_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzpt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoz_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
        
           }       
            
           for ( j = 1 ; j <= VSPAERO().VSPGeom().Grid(0).NumberOfNodes() ; j++ ) {
           
              VSPAERO().VSPGeom().Grid(0).NodeList(j).x() = TempXYZ[3*j-2];
              VSPAERO().VSPGeom().Grid(0).NodeList(j).y() = TempXYZ[3*j-1];
              VSPAERO().VSPGeom().Grid(0).NodeList(j).z() = TempXYZ[3*j  ];
              
           }         
              
        // - 
        
           Case++;
             
           VSPAERO().VSPGeom().Grid(0).NodeList(i).x() -= Delta;
           
           VSPAERO().UpdateMeshes();
           
           VSPAERO().Solve(Case);
           
           if ( !DoUnsteadyAnalysis_ ) {

              Fxmi = (                    VSPAERO().CFix() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fymi = (                    VSPAERO().CFiy() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzmi = (                    VSPAERO().CFiz() ) * 0.5 * Sref_ * Vref_ * Vref_;
                        
              Fxmw = (                    VSPAERO().CFiwx() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fymw = (                    VSPAERO().CFiwy() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzmw = (                    VSPAERO().CFiwz() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                 
              Mxmi = (                    VSPAERO().CMix() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mymi = (                    VSPAERO().CMiy() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzmi = (                    VSPAERO().CMiz() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                
              Fxmo = ( VSPAERO().CFox()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fymo = ( VSPAERO().CFoy()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzmo = ( VSPAERO().CFoz()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
                                   
              Mxmo = ( VSPAERO().CMox()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mymo = ( VSPAERO().CMoy()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzmo = ( VSPAERO().CMoz()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
               
              Fxmt = ( VSPAERO().CFox() + VSPAERO().CFix() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fymt = ( VSPAERO().CFoy() + VSPAERO().CFiy() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzmt = ( VSPAERO().CFoz() + VSPAERO().CFiz() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                  
              Mxmt = ( VSPAERO().CMox() + VSPAERO().CMix() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mymt = ( VSPAERO().CMoy() + VSPAERO().CMiy() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzmt = ( VSPAERO().CMoz() + VSPAERO().CMiz() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                
           }
           
           else {

              Fxmi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fymi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzmi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                                                                          
              Mxmi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mymi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzmi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                                                                                                                               
              Fxmo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFox_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fymo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoy_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzmo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoz_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                                                                                               
              Mxmo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMox_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mymo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoy_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzmo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoz_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                                                                                                               
              Fxmt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFox_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fymt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoy_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzmt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoz_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                          
              Mxmt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMox_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mymt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoy_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzmt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoz_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
      
           }    
              
           for ( j = 1 ; j <= VSPAERO().VSPGeom().Grid(0).NumberOfNodes() ; j++ ) {
           
              VSPAERO().VSPGeom().Grid(0).NodeList(j).x() = TempXYZ[3*j-2];
              VSPAERO().VSPGeom().Grid(0).NodeList(j).y() = TempXYZ[3*j-1];
              VSPAERO().VSPGeom().Grid(0).NodeList(j).z() = TempXYZ[3*j  ];
              
           }
          
           dFidxyz[0][0] = ( Fxpi - Fxmi )/(2.*Delta);
           dFidxyz[1][0] = ( Fypi - Fymi )/(2.*Delta);
           dFidxyz[2][0] = ( Fzpi - Fzmi )/(2.*Delta);

           dFwdxyz[0][0] = ( Fxpw - Fxmw )/(2.*Delta);
           dFwdxyz[1][0] = ( Fypw - Fymw )/(2.*Delta);
           dFwdxyz[2][0] = ( Fzpw - Fzmw )/(2.*Delta);
                                         
           dMidxyz[0][0] = ( Mxpi - Mxmi )/(2.*Delta);
           dMidxyz[1][0] = ( Mypi - Mymi )/(2.*Delta);
           dMidxyz[2][0] = ( Mzpi - Mzmi )/(2.*Delta);

           dFodxyz[0][0] = ( Fxpo - Fxmo )/(2.*Delta);
           dFodxyz[1][0] = ( Fypo - Fymo )/(2.*Delta);
           dFodxyz[2][0] = ( Fzpo - Fzmo )/(2.*Delta);
                     
           dModxyz[0][0] = ( Mxpo - Mxmo )/(2.*Delta);
           dModxyz[1][0] = ( Mypo - Mymo )/(2.*Delta);
           dModxyz[2][0] = ( Mzpo - Mzmo )/(2.*Delta);
           
           dFtdxyz[0][0] = ( Fxpt - Fxmt )/(2.*Delta);
           dFtdxyz[1][0] = ( Fypt - Fymt )/(2.*Delta);
           dFtdxyz[2][0] = ( Fzpt - Fzmt )/(2.*Delta);
                          
           dMtdxyz[0][0] = ( Mxpt - Mxmt )/(2.*Delta);
           dMtdxyz[1][0] = ( Mypt - Mymt )/(2.*Delta);
           dMtdxyz[2][0] = ( Mzpt - Mzmt )/(2.*Delta);
           
    // Y

        // Central differences
        
        if ( !Symmetry_ || VSPAERO().VSPGeom().Grid(0).NodeList(i).y() > 1.e-6 ) {
           
           // + 
           
              Case++;
                
              VSPAERO().VSPGeom().Grid(0).NodeList(i).y() += Delta;
              
              VSPAERO().UpdateMeshes();
              
              VSPAERO().Solve(Case);
              
              if ( !DoUnsteadyAnalysis_ ) {
                 
                 Fxpi = (                    VSPAERO().CFix() ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fypi = (                    VSPAERO().CFiy() ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fzpi = (                    VSPAERO().CFiz() ) * 0.5 * Sref_ * Vref_ * Vref_;
                        
                 Fxpw = (                    VSPAERO().CFiwx() ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fypw = (                    VSPAERO().CFiwy() ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fzpw = (                    VSPAERO().CFiwz() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                                                                         
                 Mxpi = (                    VSPAERO().CMix() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                 Mypi = (                    VSPAERO().CMiy() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
                 Mzpi = (                    VSPAERO().CMiz() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                 
                 Fxpo = ( VSPAERO().CFox()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fypo = ( VSPAERO().CFoy()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fzpo = ( VSPAERO().CFoz()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
                                        
                 Mxpo = ( VSPAERO().CMox()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                 Mypo = ( VSPAERO().CMoy()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
                 Mzpo = ( VSPAERO().CMoz()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                 
                 Fxpt = ( VSPAERO().CFox() + VSPAERO().CFix() ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fypt = ( VSPAERO().CFoy() + VSPAERO().CFiy() ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fzpt = ( VSPAERO().CFoz() + VSPAERO().CFiz() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                         
                 Mxpt = ( VSPAERO().CMox() + VSPAERO().CMix() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                 Mypt = ( VSPAERO().CMoy() + VSPAERO().CMiy() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
                 Mzpt = ( VSPAERO().CMoz() + VSPAERO().CMiz() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                 
              }
              
              else {

                 Fxpi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fypi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fzpi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                                                                             
                 Mxpi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                 Mypi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
                 Mzpi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                                                                                                                     
                 Fxpo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFox_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fypo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoy_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fzpo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoz_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                                                                                                     
                 Mxpo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMox_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                 Mypo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoy_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
                 Mzpo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoz_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                                                                                                                  
                 Fxpt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFox_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fypt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoy_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fzpt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoz_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                                                                   
                 Mxpt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMox_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                 Mypt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoy_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
                 Mzpt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoz_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                 
              }      
            
              for ( j = 1 ; j <= VSPAERO().VSPGeom().Grid(0).NumberOfNodes() ; j++ ) {
              
                 VSPAERO().VSPGeom().Grid(0).NodeList(j).x() = TempXYZ[3*j-2];
                 VSPAERO().VSPGeom().Grid(0).NodeList(j).y() = TempXYZ[3*j-1];
                 VSPAERO().VSPGeom().Grid(0).NodeList(j).z() = TempXYZ[3*j  ];
                 
              }
                       
           // -
                       
              Case++;
                 
              VSPAERO().VSPGeom().Grid(0).NodeList(i).y() -= Delta;
              
              VSPAERO().UpdateMeshes();
              
              VSPAERO().Solve(Case);
                
              if ( !DoUnsteadyAnalysis_ ) {
                 
                    Fxmi = (                    VSPAERO().CFix() ) * 0.5 * Sref_ * Vref_ * Vref_;
                    Fymi = (                    VSPAERO().CFiy() ) * 0.5 * Sref_ * Vref_ * Vref_;
                    Fzmi = (                    VSPAERO().CFiz() ) * 0.5 * Sref_ * Vref_ * Vref_;
              
                    Fxmw = (                    VSPAERO().CFiwx() ) * 0.5 * Sref_ * Vref_ * Vref_;
                    Fymw = (                    VSPAERO().CFiwy() ) * 0.5 * Sref_ * Vref_ * Vref_;
                    Fzmw = (                    VSPAERO().CFiwz() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                       
                    Mxmi = (                    VSPAERO().CMix() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                    Mymi = (                    VSPAERO().CMiy() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
                    Mzmi = (                    VSPAERO().CMiz() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                    
                    Fxmo = ( VSPAERO().CFox()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
                    Fymo = ( VSPAERO().CFoy()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
                    Fzmo = ( VSPAERO().CFoz()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
                                         
                    Mxmo = ( VSPAERO().CMox()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                    Mymo = ( VSPAERO().CMoy()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
                    Mzmo = ( VSPAERO().CMoz()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                    
                    Fxmt = ( VSPAERO().CFox() + VSPAERO().CFix() ) * 0.5 * Sref_ * Vref_ * Vref_;
                    Fymt = ( VSPAERO().CFoy() + VSPAERO().CFiy() ) * 0.5 * Sref_ * Vref_ * Vref_;
                    Fzmt = ( VSPAERO().CFoz() + VSPAERO().CFiz() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                      
                    Mxmt = ( VSPAERO().CMox() + VSPAERO().CMix() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                    Mymt = ( VSPAERO().CMoy() + VSPAERO().CMiy() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
                    Mzmt = ( VSPAERO().CMoz() + VSPAERO().CMiz() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                    
              }
                 
              else {

                 Fxmi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fymi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fzmi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                                                                              
                 Mxmi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                 Mymi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
                 Mzmi = (                                                               VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                                                                                                                               
                 Fxmo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFox_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fymo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoy_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fzmo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoz_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                                                                               
                 Mxmo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMox_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                 Mymo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoy_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
                 Mzmo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoz_avg()                                                               ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                                                                                                                   
                 Fxmt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFox_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fymt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoy_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                 Fzmt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoz_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                
                 Mxmt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMox_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                 Mymt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoy_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
                 Mzmt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoz_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                  
              }    
                 
              for ( j = 1 ; j <= VSPAERO().VSPGeom().Grid(0).NumberOfNodes() ; j++ ) {
              
                 VSPAERO().VSPGeom().Grid(0).NodeList(j).x() = TempXYZ[3*j-2];
                 VSPAERO().VSPGeom().Grid(0).NodeList(j).y() = TempXYZ[3*j-1];
                 VSPAERO().VSPGeom().Grid(0).NodeList(j).z() = TempXYZ[3*j  ];
                 
              }         
              
              dFidxyz[0][1] = ( Fxpi - Fxmi )/(2.*Delta);
              dFidxyz[1][1] = ( Fypi - Fymi )/(2.*Delta);
              dFidxyz[2][1] = ( Fzpi - Fzmi )/(2.*Delta);

              dFwdxyz[0][1] = ( Fxpw - Fxmw )/(2.*Delta);
              dFwdxyz[1][1] = ( Fypw - Fymw )/(2.*Delta);
              dFwdxyz[2][1] = ( Fzpw - Fzmw )/(2.*Delta);
                                           
              dMidxyz[0][1] = ( Mxpi - Mxmi )/(2.*Delta);
              dMidxyz[1][1] = ( Mypi - Mymi )/(2.*Delta);
              dMidxyz[2][1] = ( Mzpi - Mzmi )/(2.*Delta);
                       
              dFodxyz[0][1] = ( Fxpo - Fxmo )/(2.*Delta);
              dFodxyz[1][1] = ( Fypo - Fymo )/(2.*Delta);
              dFodxyz[2][1] = ( Fzpo - Fzmo )/(2.*Delta);
                          
              dModxyz[0][1] = ( Mxpo - Mxmo )/(2.*Delta);
              dModxyz[1][1] = ( Mypo - Mymo )/(2.*Delta);
              dModxyz[2][1] = ( Mzpo - Mzmo )/(2.*Delta);
                       
              dFtdxyz[0][1] = ( Fxpt - Fxmt )/(2.*Delta);
              dFtdxyz[1][1] = ( Fypt - Fymt )/(2.*Delta);
              dFtdxyz[2][1] = ( Fzpt - Fzmt )/(2.*Delta);
                          
              dMtdxyz[0][1] = ( Mxpt - Mxmt )/(2.*Delta);
              dMtdxyz[1][1] = ( Mypt - Mymt )/(2.*Delta);
              dMtdxyz[2][1] = ( Mzpt - Mzmt )/(2.*Delta);
              
        }
        
        // Just zero gradients across symmetry plane
        
        else {

           dFidxyz[0][1] = 0.;
           dFidxyz[1][1] = 0.;
           dFidxyz[2][1] = 0.;
                     
           dMidxyz[0][1] = 0.;
           dMidxyz[1][1] = 0.;
           dMidxyz[2][1] = 0.;
                       
           dFidxyz[0][1] = 0.;
           dFidxyz[1][1] = 0.;
           dFidxyz[2][1] = 0.;
                       
           dMidxyz[0][1] = 0.;
           dMidxyz[1][1] = 0.;
           dMidxyz[2][1] = 0.;
                       
           dFtdxyz[0][1] = 0.;
           dFtdxyz[1][1] = 0.;
           dFtdxyz[2][1] = 0.;
                     
           dMtdxyz[0][1] = 0.;
           dMtdxyz[1][1] = 0.;
           dMtdxyz[2][1] = 0.;
        
        }           
           
        // Z
             
        // + 
        
           Case++;
             
           VSPAERO().VSPGeom().Grid(0).NodeList(i).z() += Delta;
           
           VSPAERO().UpdateMeshes();
           
           VSPAERO().Solve(Case);
           
           if ( !DoUnsteadyAnalysis_ ) {
              
              Fxpi = (                    VSPAERO().CFix() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fypi = (                    VSPAERO().CFiy() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzpi = (                    VSPAERO().CFiz() ) * 0.5 * Sref_ * Vref_ * Vref_;

              Fxpw = (                    VSPAERO().CFiwx() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fypw = (                    VSPAERO().CFiwy() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzpw = (                    VSPAERO().CFiwz() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                    
              Mxpi = (                    VSPAERO().CMix() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mypi = (                    VSPAERO().CMiy() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzpi = (                    VSPAERO().CMiz() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              
              Fxpo = ( VSPAERO().CFox()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fypo = ( VSPAERO().CFoy()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzpo = ( VSPAERO().CFoz()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
                                     
              Mxpo = ( VSPAERO().CMox()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mypo = ( VSPAERO().CMoy()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzpo = ( VSPAERO().CMoz()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              
              Fxpt = ( VSPAERO().CFox() + VSPAERO().CFix() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fypt = ( VSPAERO().CFoy() + VSPAERO().CFiy() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzpt = ( VSPAERO().CFoz() + VSPAERO().CFiz() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                      
              Mxpt = ( VSPAERO().CMox() + VSPAERO().CMix() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mypt = ( VSPAERO().CMoy() + VSPAERO().CMiy() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzpt = ( VSPAERO().CMoz() + VSPAERO().CMiz() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              
           }
           
           else {

              Fxpi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fypi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzpi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                                                                             
              Mxpi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mypi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzpi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                                                                                                                     
              Fxpo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFox_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fypo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoy_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzpo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoz_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                                                                                                
              Mxpo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMox_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mypo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoy_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzpo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoz_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                                                                                                    
              Fxpt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFox_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fypt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoy_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzpt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoz_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                           
              Mxpt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMox_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mypt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoy_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzpt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoz_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                 
              
           }    

           for ( j = 1 ; j <= VSPAERO().VSPGeom().Grid(0).NumberOfNodes() ; j++ ) {
           
              VSPAERO().VSPGeom().Grid(0).NodeList(j).x() = TempXYZ[3*j-2];
              VSPAERO().VSPGeom().Grid(0).NodeList(j).y() = TempXYZ[3*j-1];
              VSPAERO().VSPGeom().Grid(0).NodeList(j).z() = TempXYZ[3*j  ];
              
           }    
                
        // - 
        
           Case++;
             
           VSPAERO().VSPGeom().Grid(0).NodeList(i).z() -= Delta;
           
           VSPAERO().UpdateMeshes();
           
           VSPAERO().Solve(Case);
           
           if ( !DoUnsteadyAnalysis_ ) {
              
              Fxmi = (                    VSPAERO().CFix() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fymi = (                    VSPAERO().CFiy() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzmi = (                    VSPAERO().CFiz() ) * 0.5 * Sref_ * Vref_ * Vref_;

              Fxmw = (                    VSPAERO().CFiwx() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fymw = (                    VSPAERO().CFiwy() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzmw = (                    VSPAERO().CFiwz() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                  
              Mxmi = (                    VSPAERO().CMix() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mymi = (                    VSPAERO().CMiy() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzmi = (                    VSPAERO().CMiz() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                
              Fxmo = ( VSPAERO().CFox()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fymo = ( VSPAERO().CFoy()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzmo = ( VSPAERO().CFoz()                    ) * 0.5 * Sref_ * Vref_ * Vref_;
                                    
              Mxmo = ( VSPAERO().CMox()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mymo = ( VSPAERO().CMoy()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzmo = ( VSPAERO().CMoz()                    ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                
              Fxmt = ( VSPAERO().CFox() + VSPAERO().CFix() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fymt = ( VSPAERO().CFoy() + VSPAERO().CFiy() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzmt = ( VSPAERO().CFoz() + VSPAERO().CFiz() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                  
              Mxmt = ( VSPAERO().CMox() + VSPAERO().CMix() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mymt = ( VSPAERO().CMoy() + VSPAERO().CMiy() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzmt = ( VSPAERO().CMoz() + VSPAERO().CMiz() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              
           }
           
           else {

              Fxmi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fymi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzmi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                                                                           
              Mxmi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mymi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzmi = (                                                                VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                                                                                                                     
              Fxmo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFox_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fymo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoy_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzmo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoz_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                                                                                                                 
              Mxmo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMox_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mymo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoy_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzmo = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoz_avg()                                                                ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                                                                                                    
              Fxmt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFox_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fymt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoy_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
              Fzmt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFoz_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CFiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_;
                                                           
              Mxmt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMox_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMix_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
              Mymt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoy_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiy_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Cref_;
              Mzmt = ( VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMoz_avg() + VSPAERO().VSPGeom().ComponentGroupList(LoadGroup).CMiz_avg() ) * 0.5 * Sref_ * Vref_ * Vref_ * Bref_;
                 
              
           }    
               
           //VSPAERO().VSPGeom().Grid(0).NodeList(i).z() += Delta;

           for ( j = 1 ; j <= VSPAERO().VSPGeom().Grid(0).NumberOfNodes() ; j++ ) {
           
              VSPAERO().VSPGeom().Grid(0).NodeList(j).x() = TempXYZ[3*j-2];
              VSPAERO().VSPGeom().Grid(0).NodeList(j).y() = TempXYZ[3*j-1];
              VSPAERO().VSPGeom().Grid(0).NodeList(j).z() = TempXYZ[3*j  ];
              
           }         
                          
           dFidxyz[0][2] = ( Fxpi - Fxmi )/(2.*Delta);
           dFidxyz[1][2] = ( Fypi - Fymi )/(2.*Delta);
           dFidxyz[2][2] = ( Fzpi - Fzmi )/(2.*Delta);

           dFwdxyz[0][2] = ( Fxpw - Fxmw )/(2.*Delta);
           dFwdxyz[1][2] = ( Fypw - Fymw )/(2.*Delta);
           dFwdxyz[2][2] = ( Fzpw - Fzmw )/(2.*Delta);
                                    
           dMidxyz[0][2] = ( Mxpi - Mxmi )/(2.*Delta);
           dMidxyz[1][2] = ( Mypi - Mymi )/(2.*Delta);
           dMidxyz[2][2] = ( Mzpi - Mzmi )/(2.*Delta);
                     
           dFodxyz[0][2] = ( Fxpo - Fxmo )/(2.*Delta);
           dFodxyz[1][2] = ( Fypo - Fymo )/(2.*Delta);
           dFodxyz[2][2] = ( Fzpo - Fzmo )/(2.*Delta);
                          
           dModxyz[0][2] = ( Mxpo - Mxmo )/(2.*Delta);
           dModxyz[1][2] = ( Mypo - Mymo )/(2.*Delta);
           dModxyz[2][2] = ( Mzpo - Mzmo )/(2.*Delta);
                     
           dFtdxyz[0][2] = ( Fxpt - Fxmt )/(2.*Delta);
           dFtdxyz[1][2] = ( Fypt - Fymt )/(2.*Delta);
           dFtdxyz[2][2] = ( Fzpt - Fzmt )/(2.*Delta);
                      
           dMtdxyz[0][2] = ( Mxpt - Mxmt )/(2.*Delta);
           dMtdxyz[1][2] = ( Mypt - Mymt )/(2.*Delta);
           dMtdxyz[2][2] = ( Mzpt - Mzmt )/(2.*Delta);

        // Output results

        fprintf(FiniteDiffFile,"%10d %20.10e %20.10e %20.10e ",
         i,
         VSPAERO().VSPGeom().Grid(0).NodeList(i).x(),
         VSPAERO().VSPGeom().Grid(0).NodeList(i).y(),
         VSPAERO().VSPGeom().Grid(0).NodeList(i).z());

        fprintf(FiniteDiffFile,"%20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e ",
         dFtdxyz[0][0],
         dFtdxyz[0][1],
         dFtdxyz[0][2],
         dFtdxyz[1][0],
         dFtdxyz[1][1],
         dFtdxyz[1][2],
         dFtdxyz[2][0],
         dFtdxyz[2][1],
         dFtdxyz[2][2],
          
         dMtdxyz[0][0],
         dMtdxyz[0][1],
         dMtdxyz[0][2],
         dMtdxyz[1][0],
         dMtdxyz[1][1],
         dMtdxyz[1][2],
         dMtdxyz[2][0],
         dMtdxyz[2][1],
         dMtdxyz[2][2]);

        fprintf(FiniteDiffFile,"%20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e ",
         dFidxyz[0][0],
         dFidxyz[0][1],
         dFidxyz[0][2],
         dFidxyz[1][0],
         dFidxyz[1][1],
         dFidxyz[1][2],
         dFidxyz[2][0],
         dFidxyz[2][1],
         dFidxyz[2][2],
          
         dMidxyz[0][0],
         dMidxyz[0][1],
         dMidxyz[0][2],
         dMidxyz[1][0],
         dMidxyz[1][1],
         dMidxyz[1][2],
         dMidxyz[2][0],
         dMidxyz[2][1],
         dMidxyz[2][2]);
         
        fprintf(FiniteDiffFile,"%20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e ",                  
         dFodxyz[0][0],
         dFodxyz[0][1],
         dFodxyz[0][2],
         dFodxyz[1][0],
         dFodxyz[1][1],
         dFodxyz[1][2],
         dFodxyz[2][0],
         dFodxyz[2][1],
         dFodxyz[2][2],
          
         dModxyz[0][0],
         dModxyz[0][1],
         dModxyz[0][2],
         dModxyz[1][0],
         dModxyz[1][1],
         dModxyz[1][2],
         dModxyz[2][0],
         dModxyz[2][1],
         dModxyz[2][2]);                 
         
        fprintf(FiniteDiffFile,"%20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e ",                  
         dFwdxyz[0][0],
         dFwdxyz[0][1],
         dFwdxyz[0][2],
         dFwdxyz[1][0],
         dFwdxyz[1][1],
         dFwdxyz[1][2],
         dFwdxyz[2][0],
         dFwdxyz[2][1],
         dFwdxyz[2][2]);

        fprintf(FiniteDiffFile,"%20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e %20.10e \n",                  
         dFwdxyz[0][0] + dFodxyz[0][0],
         dFwdxyz[0][1] + dFodxyz[0][1],
         dFwdxyz[0][2] + dFodxyz[0][2],
         dFwdxyz[1][0] + dFodxyz[1][0],
         dFwdxyz[1][1] + dFodxyz[1][1],
         dFwdxyz[1][2] + dFodxyz[1][2],
         dFwdxyz[2][0] + dFodxyz[2][0],
         dFwdxyz[2][1] + dFodxyz[2][1],
         dFwdxyz[2][2] + dFodxyz[2][2]);                                    
    }
    
    delete [] TempXYZ;

}

#ifdef VSPAERO_OPT

/*##############################################################################
#                                                                              #
#                            VSPAERO_Optimize                                  #
#                                                                              #
##############################################################################*/

void VSPAERO_Optimize(void)
{
   
    int Case, NumberOfThreads;
    int i, j, Iter, NumberOfParameterValues, NumberOfNodes, Done, NumSteps;
    int NumberOfForwardSolves, NumberOfAdjointSolves, NumberOfGeometryUpdates;
    int ConGroup;

    double CL, CD, CS, CML, CMM, CMN, F, F1;
    double Delta, Delta1, StepSize, FReduction, GReduction;    
    double *NodeXYZ, *dFdMesh[3], *dF_dParameter, *GradientNew, *GradientOld;
    double *SearchDirectionOld, *SearchDirectionNew;
    double *ParameterValuesNew, *ParameterValuesOld, Time0, TotalTime, *MeshNodes;
    double Time, ForwardSolveTime, AdjointSolveTime, GeometryUpdateTime;

    double dCL_dParameter;
    double dCD_dParameter;
    double dCS_dParameter;
                                                   
    double dCML_dParameter;
    double dCMM_dParameter;
    double dCMN_dParameter;
                           
    char HistoryFileName[MAX_CHAR_SIZE], CommandLine[MAX_CHAR_SIZE], OptimizationSetupFileName[MAX_CHAR_SIZE], **OpenVSP_ParameterNames;
    char OpenVSP_FileName[MAX_CHAR_SIZE], OpenVSP_VSPGeomFileName[MAX_CHAR_SIZE], NewFileName[MAX_CHAR_SIZE];

    MATRIX Hessian;
    
    FILE *HistoryFile, *OptimizationSetupFile;
    
    // Zero out statistics
    
    ForwardSolveTime = AdjointSolveTime = GeometryUpdateTime = 0.;

    NumberOfForwardSolves = NumberOfAdjointSolves = NumberOfGeometryUpdates = 0;

    // OPENMP stuff
                             
#ifdef VSPAERO_OPENMP
   
    printf("Initializing OPENMP for %d threads \n",NumberOfThreads_);
   
    omp_set_num_threads(NumberOfThreads_);
    
    NumberOfThreads = omp_get_max_threads();

    printf("NumberOfThreads_: %d \n",NumberOfThreads);
    
#else

    NumberOfThreads = 1;

    printf("Single threaded build.\n");

#endif

    // Write out 2D FEM file
    
    if ( Write2DFEMFile_ ) VSPAERO().Write2DFEMFile() = 1;
    
    // Write out Tecplot file
    
    if ( WriteTecplotFile_ ) VSPAERO().WriteTecplotFile() = 1;
        
    // Save optimization data
    
    if ( OptimizationSolve_ ) VSPAERO().OptimizationSolve() = 1;
        
    // Set number of farfield wake nodes

    if ( NumberOfWakeNodes_ > 0 ) VSPAERO().SetNumberOfWakeTrailingNodes(NumberOfWakeNodes_);       
               
    // Force farfield distance for wake adaption
    
    if ( SetFarDist_ ) VSPAERO().SetFarFieldDist(FarDist_);

    printf("Running wing optimization... \n");fflush(NULL);

    // Read in the OpenVSP geometry
    
    snprintf(OpenVSP_FileName,sizeof(OpenVSP_FileName)*sizeof(char),"%s.vsp3",FileName);

    vsp::ReadVSPFile( OpenVSP_FileName );
    
    // Initialize the starting geometry
    
    Time = Time0 = myclock();
    
    vsp::SetAnalysisInputDefaults( "VSPAEROComputeGeometry" );
    
    vsp::SetAnalysisInputDefaults( "VSPAEROSweep" ); // We use the user define thick/thin sets in the VSPAERO setup gui

    int m_SymFlagVec = 0;
    
    vsp::SetIntAnalysisInput("VSPAEROComputeGeometry", "Symmetry", {m_SymFlagVec}, 0);

    vsp::SetIntAnalysisInput("VSPAEROComputeGeometry", "CullFracFlag", {1}, 0);
    
    vsp::SetDoubleAnalysisInput("VSPAEROComputeGeometry", "CullFrac", {0.1}, 0);

    // Create the initial .vspgeom file for analysis
    
    string compgeom_resid = vsp::ExecAnalysis( "VSPAEROComputeGeometry" );

    // Also save a copy
    
    snprintf(NewFileName,sizeof(NewFileName)*sizeof(char),"%s.Initial.vspgeom",FileName);
    
    vsp::ExportFile( NewFileName, vsp::SET_ALL, vsp::EXPORT_VSPGEOM );

    GeometryUpdateTime += myclock() - Time;
                            
    // Initialize VSPAERO solver settings

    VSPAERO().Sref() = Sref_;

    VSPAERO().Cref() = Cref_;

    VSPAERO().Bref() = Bref_;
    
    VSPAERO().Xcg() = Xcg_;

    VSPAERO().Ycg() = Ycg_;

    VSPAERO().Zcg() = Zcg_;
    
    VSPAERO().Mach() = Mach_;
    
    VSPAERO().AngleOfAttack() = AoA_ * TORAD;

    VSPAERO().AngleOfBeta() = Beta_ * TORAD;
    
    VSPAERO().Vinf() = Vinf_;
    
    VSPAERO().Vref() = Vref_;
    
    VSPAERO().Machref() = Machref_;
    
    VSPAERO().Density() = Rho_;
    
    VSPAERO().ReCref() = ReCref_;
    
    VSPAERO().RotationalRate_p() = 0.0;
    
    VSPAERO().RotationalRate_q() = 0.0;
    
    VSPAERO().RotationalRate_r() = 0.0;    

    VSPAERO().DoSymmetryPlaneSolve() = Symmetry_;
        
    VSPAERO().StallModelIsOn() = StallModelIsOn_;
    
    VSPAERO().WakeIterations() = WakeIterations_;
    
    VSPAERO().ForwardGMRESConvergenceFactor() = ForwardGMRESConvergenceFactor_;
    
    VSPAERO().AdjointGMRESConvergenceFactor() = AdjointGMRESConvergenceFactor_;
    
    VSPAERO().NonLinearConvergenceFactor() = NonLinearConvergenceFactor_;

    VSPAERO().WakeRelax() = WakeRelax_;
    
    VSPAERO().ImplicitWake() = ImplicitWake_;
    
    VSPAERO().DoAdjointSolve() = 1; // This needs to be set before Setup() is called... 
    
    if ( !OptimizationUsingWakeForces_ ) {
       
       VSPAERO().AdjointSolutionForceType() = ADJOINT_TOTAL_FORCES; // Only total forces gradients

    }
    
    else {
       
       VSPAERO().AdjointSolutionForceType() = ADJOINT_TOTAL_FORCES_USING_WAKE_FORCES; // Only total forces gradients, but based on Trefftz forces
          
    }

    VSPAERO().ReadFile(FileName);

    VSPAERO().Setup();

    // Load in the optimization parameter value list
    
    ParameterData_.ReadOpenVSPDesFile(FileName);

    NumberOfParameterValues = ParameterData_.NumberOfParameters();
    
    printf("NumberOfParameterValues: %d \n",NumberOfParameterValues);
    
//    ParameterData_ = ReadOpenVSPDesFile(FileName,NumberOfParameterValues);
    
    dF_dParameter = new double[NumberOfParameterValues + 1];
    
    ParameterValuesOld = new double[NumberOfParameterValues + 1];
    
    ParameterValuesNew = new double[NumberOfParameterValues + 1];

    GradientNew = new double[NumberOfParameterValues + 1];
    
    GradientOld = new double[NumberOfParameterValues + 1];
    
    SearchDirectionOld = new double[NumberOfParameterValues + 1];

    SearchDirectionNew = new double[NumberOfParameterValues + 1];

    for ( j = 1 ; j <= NumberOfParameterValues ; j++ ) {

       GradientOld[j] = GradientNew[j] = dF_dParameter[j] = 0.;
       
       SearchDirectionOld[j] = SearchDirectionNew[j] = 0.;
       
       ParameterValuesOld[j] = ParameterValuesNew[j] = ParameterData_.ParameterValues(j);

    }
    
    Hessian.size(NumberOfParameterValues,NumberOfParameterValues);
      
    // Calculate partials of mesh wrt parameters

    Time = myclock();
        
    dMesh_dOpenVSP_Parameter_ = CalculateOpenVSPGeometryGradients(FileName,ParameterData_);
    
    GeometryUpdateTime += myclock() - Time;
    
    NumberOfGeometryUpdates += 2*ParameterData_.NumberOfOpenVSP_Parameters() + 1;

    printf("Finished calculate mesh gradients... \n");fflush(NULL);

    // Allocate some space for the derivatives 
    
    dFdMesh[0] = new double[VSPAERO().VSPGeom().Grid(0).NumberOfSurfaceNodes() + 1];
    dFdMesh[1] = new double[VSPAERO().VSPGeom().Grid(0).NumberOfSurfaceNodes() + 1];
    dFdMesh[2] = new double[VSPAERO().VSPGeom().Grid(0).NumberOfSurfaceNodes() + 1];
    
    // Open the history file

    snprintf(HistoryFileName,sizeof(HistoryFileName)*sizeof(char),"%s.opt.history",FileName);

    if ( (HistoryFile = fopen(HistoryFileName, "w")) == NULL ) {
    
       printf("Could not open the optimization history output file! \n");
    
       exit(1);
    
    }
    
    // Clean up any old opt adb files
    
    snprintf(CommandLine,sizeof(CommandLine)*sizeof(char),"rm %s.opt.*.adb",FileName);
    
    system(CommandLine);

    // Header

    for ( j = 1 ; j <= NumberOfParameterValues ; j++ ) {
       
       fprintf(HistoryFile,"# %-10d    %s \n",j,ParameterData_.ParameterFullNamePath(j));
       
    }

    fprintf(HistoryFile,"\n\n\n\n");
     
                        //1234567890 1234567890 1234567890 1234567890 1234567890 1234567890 1234567890 1234567890 1234567890 1234567890 1234567890 1234567890 1234567890 1234567890 1234567890 
    fprintf(HistoryFile,"    Iter        CL         CD         CS        CML        CMM        CMN        L/D         F      FReduction   GradF    GradReduct   1DSteps   StepSize     Time");    
       
    for ( j = 1 ; j <= NumberOfParameterValues ; j++ ) {
       
       fprintf(HistoryFile,"%10d ",j);
       
    }
    
    fprintf(HistoryFile,"\n");
          
    TotalTime = myclock() - Time0;

    Done = 0;
    
    Iter = 1;
    
    while ( Iter <= OptimizationNumberOfIterations_ && !Done ) {

       // Solve the forward problem and the adjoint
       
       printf("Running VSPAERO forward and adjoint solvers... \n");fflush(NULL);

       VSPAERO().NoADBFile() = 0;
       
       F = DoForwardSolve(NumberOfParameterValues, 
                          ParameterData_,
                          ParameterValuesNew,
                          CL,
                          CD,
                          CS,
                          CML,
                          CMM,
                          CMN,
                          GeometryUpdateTime,
                          ForwardSolveTime,
                          AdjointSolveTime,
                          NumberOfGeometryUpdates,
                          NumberOfForwardSolves,
                          NumberOfAdjointSolves,                     
                          1);

       VSPAERO().NoADBFile() = 1;
       
       if ( Iter == 1 ) {
          
          F1 = F;
          
          Delta = StepSize = 0.;
          
          GReduction = FReduction = 0;
          
          NumSteps = 0;

          fprintf(HistoryFile,"%10d %10.5f %10.5f %10.5f %10.5f %10.5f %10.5f %10.5f %10.5f %10.5f %10.5f %10.5f %10d %10.5f %10.5f ",0,CL,CD,CS,CML,CMM,CMN,CL/CD,F,FReduction,Delta,GReduction,NumSteps,StepSize,TotalTime);

          for ( j = 1 ; j <= NumberOfParameterValues ; j++ ) {
             
             fprintf(HistoryFile,"%10.5f ",ParameterData_.ParameterValues(j));
             
          }
          
          fprintf(HistoryFile,"\n");
          
       }

       // Calculate derivatives of F wrt mesh
    
       for ( i = 1 ; i <= VSPAERO().VSPGeom().Grid(1).NumberOfSurfaceNodes() ; i++ ) {
       
          dFdMesh[0][i] = 2.*Optimization_Lambda_1_*(CL  - Optimization_CL_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCLt_DX() 
                        + 2.*Optimization_Lambda_2_*(CD  - Optimization_CD_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCDt_DX() 
                        + 2.*Optimization_Lambda_3_*(CS  - Optimization_CS_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCSt_DX() 
                                                
                        + 2.*Optimization_Lambda_4_*(CML - Optimization_CML_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMlt_DX()
                        + 2.*Optimization_Lambda_5_*(CMM - Optimization_CMM_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMmt_DX()
                        + 2.*Optimization_Lambda_6_*(CMN - Optimization_CMN_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMnt_DX();
                                                
          dFdMesh[1][i] = 2.*Optimization_Lambda_1_*(CL  - Optimization_CL_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCLt_DY() 
                        + 2.*Optimization_Lambda_2_*(CD  - Optimization_CD_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCDt_DY() 
                        + 2.*Optimization_Lambda_3_*(CS  - Optimization_CS_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCSt_DY() 
                                                 
                        + 2.*Optimization_Lambda_4_*(CML - Optimization_CML_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMlt_DY()
                        + 2.*Optimization_Lambda_5_*(CMM - Optimization_CMM_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMmt_DY()
                        + 2.*Optimization_Lambda_6_*(CMN - Optimization_CMN_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMnt_DY();
                                                 
          dFdMesh[2][i] = 2.*Optimization_Lambda_1_*(CL  - Optimization_CL_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCLt_DZ() 
                        + 2.*Optimization_Lambda_2_*(CD  - Optimization_CD_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCDt_DZ() 
                        + 2.*Optimization_Lambda_3_*(CS  - Optimization_CS_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCSt_DZ() 
                                                 
                        + 2.*Optimization_Lambda_4_*(CML - Optimization_CML_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMlt_DZ()
                        + 2.*Optimization_Lambda_5_*(CMM - Optimization_CMM_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMmt_DZ()
                        + 2.*Optimization_Lambda_6_*(CMN - Optimization_CMN_Required_)*VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMnt_DZ();

       }

       // Calculate derivatives of F wrt OpenVSP parameters
       
       if ( ParameterData_.NumberOfVSPAERO_Parameters() > 0 ) CalculateAdjointControlDerivatives();
       
       for ( j = 1 ; j <= ParameterData_.NumberOfOpenVSP_Parameters() ; j++ ) {
          
          dF_dParameter[j] = 0;
       
          for ( i = 1 ; i <= VSPAERO().VSPGeom().Grid(1).NumberOfSurfaceNodes() ; i++ ) {
             
             dF_dParameter[j] +=   dFdMesh[0][i] * dMesh_dOpenVSP_Parameter_[j][3*i-2]
                                 + dFdMesh[1][i] * dMesh_dOpenVSP_Parameter_[j][3*i-1]
                                 + dFdMesh[2][i] * dMesh_dOpenVSP_Parameter_[j][3*i  ];
                        
          }
          
       }  
          
       // Calculate derivatives of F wrt VSPAERO parameters

       for ( i = 1 ; i <= ParameterData_.NumberOfVSPAERO_Parameters() ; i++ ) {
          
          j = ParameterData_.NumberOfOpenVSP_Parameters() + i;
          
          dF_dParameter[j] = 0;

          // Mach number
          
          if ( strstr(ParameterData_.VSPAERO_ParameterNames(i),"MACH") != NULL ) {
             
             dCL_dParameter = VSPAERO().pCLt_pMach()*TORAD;
             dCD_dParameter = VSPAERO().pCDt_pMach()*TORAD;
             dCS_dParameter = VSPAERO().pCSt_pMach()*TORAD;
             
             dCML_dParameter = VSPAERO().pCMlt_pMach()*TORAD;
             dCMM_dParameter = VSPAERO().pCMmt_pMach()*TORAD;
             dCMN_dParameter = VSPAERO().pCMnt_pMach()*TORAD;            

          }
          
          // Alpha

          if ( strstr(ParameterData_.VSPAERO_ParameterNames(i),"ALPHA") != NULL ) {
             
             dCL_dParameter = VSPAERO().pCLt_pAlpha()*TORAD;
             dCD_dParameter = VSPAERO().pCDt_pAlpha()*TORAD;
             dCS_dParameter = VSPAERO().pCSt_pAlpha()*TORAD;
             
             dCML_dParameter = VSPAERO().pCMlt_pAlpha()*TORAD;
             dCMM_dParameter = VSPAERO().pCMmt_pAlpha()*TORAD;
             dCMN_dParameter = VSPAERO().pCMnt_pAlpha()*TORAD;    
     
          }
          
          // Beta

          if ( strstr(ParameterData_.VSPAERO_ParameterNames(i),"BETA") != NULL ) {
             
             dCL_dParameter = VSPAERO().pCLt_pBeta()*TORAD;
             dCD_dParameter = VSPAERO().pCDt_pBeta()*TORAD;
             dCS_dParameter = VSPAERO().pCSt_pBeta()*TORAD;
             
             dCML_dParameter = VSPAERO().pCMlt_pBeta()*TORAD;
             dCMM_dParameter = VSPAERO().pCMmt_pBeta()*TORAD;
             dCMN_dParameter = VSPAERO().pCMnt_pBeta()*TORAD;    
                     
          }

          // XCG
          
          if ( strstr(ParameterData_.VSPAERO_ParameterNames(i),"XCG") != NULL ) {
             
             dCL_dParameter = VSPAERO().pCLt_pCGx();
             dCD_dParameter = VSPAERO().pCDt_pCGx();
             dCS_dParameter = VSPAERO().pCSt_pCGx();
             
             dCML_dParameter = VSPAERO().pCMlt_pCGx();
             dCMM_dParameter = VSPAERO().pCMmt_pCGx();
             dCMN_dParameter = VSPAERO().pCMnt_pCGx();    
             
             printf("VSPAERO().pCMmt_pCGx(): %f \n",VSPAERO().pCMmt_pCGx());fflush(NULL);

          }            
          
          // YCG
          
          if ( strstr(ParameterData_.VSPAERO_ParameterNames(i),"YCG") != NULL ) {
             
             dCL_dParameter = VSPAERO().pCLt_pCGy();
             dCD_dParameter = VSPAERO().pCDt_pCGy();
             dCS_dParameter = VSPAERO().pCSt_pCGy();
             
             dCML_dParameter = VSPAERO().pCMlt_pCGy();
             dCMM_dParameter = VSPAERO().pCMmt_pCGy();
             dCMN_dParameter = VSPAERO().pCMnt_pCGy();  
                       
          }    
          
          // ZCG
          
          if ( strstr(ParameterData_.VSPAERO_ParameterNames(i),"ZCG") != NULL ) {
             
             dCL_dParameter = VSPAERO().pCLt_pCGz();
             dCD_dParameter = VSPAERO().pCDt_pCGz();
             dCS_dParameter = VSPAERO().pCSt_pCGz();
             
             dCML_dParameter = VSPAERO().pCMlt_pCGz();
             dCMM_dParameter = VSPAERO().pCMmt_pCGz();
             dCMN_dParameter = VSPAERO().pCMnt_pCGz();  
                       
          }    
       
          // Control groups

          if ( strstr(ParameterData_.VSPAERO_ParameterNames(i),"ConGroup") != NULL ) {
             
             sscanf(ParameterData_.VSPAERO_ParameterNames(i),"ConGroup:%d",&ConGroup);
                         
              dCL_dParameter = ( ControlSurfaceGroup_[ConGroup].pCLi_pDelta()  +  ControlSurfaceGroup_[ConGroup].pCLo_pDelta() )*TORAD;
              dCD_dParameter = ( ControlSurfaceGroup_[ConGroup].pCDi_pDelta()  +  ControlSurfaceGroup_[ConGroup].pCDo_pDelta() )*TORAD;
              dCS_dParameter = ( ControlSurfaceGroup_[ConGroup].pCSi_pDelta()  +  ControlSurfaceGroup_[ConGroup].pCSo_pDelta() )*TORAD;
                                                                                                                              
             dCML_dParameter = ( ControlSurfaceGroup_[ConGroup].pCMli_pDelta() + ControlSurfaceGroup_[ConGroup].pCMlo_pDelta() )*TORAD;
             dCMM_dParameter = ( ControlSurfaceGroup_[ConGroup].pCMmi_pDelta() + ControlSurfaceGroup_[ConGroup].pCMmo_pDelta() )*TORAD;
             dCMN_dParameter = ( ControlSurfaceGroup_[ConGroup].pCMni_pDelta() + ControlSurfaceGroup_[ConGroup].pCMno_pDelta() )*TORAD;
              
             //printf("dCL_dParameter: %f \n",dCL_dParameter);fflush(NULL);
             //printf("dCD_dParameter: %f \n",dCD_dParameter);fflush(NULL);
             //printf("dCS_dParameter: %f \n",dCS_dParameter);fflush(NULL);
             //
             //printf("dCML_dParameter: %f \n",dCML_dParameter);fflush(NULL);
             //printf("dCMM_dParameter: %f \n",dCMM_dParameter);fflush(NULL);
             //printf("dCMN_dParameter: %f \n",dCMN_dParameter);fflush(NULL);
                                
          }
          
          dF_dParameter[j] = 2.*Optimization_Lambda_1_*(CL  - Optimization_CL_Required_)*dCL_dParameter
                           + 2.*Optimization_Lambda_2_*(CD  - Optimization_CD_Required_)*dCD_dParameter
                           + 2.*Optimization_Lambda_3_*(CS  - Optimization_CS_Required_)*dCS_dParameter
                                                   
                           + 2.*Optimization_Lambda_4_*(CML - Optimization_CML_Required_)*dCML_dParameter
                           + 2.*Optimization_Lambda_5_*(CMM - Optimization_CMM_Required_)*dCMM_dParameter
                           + 2.*Optimization_Lambda_6_*(CMN - Optimization_CMN_Required_)*dCMN_dParameter;
          
           
       }  
       
       //for ( i = 1 ; i <= ParameterData_.NumberOfParameters() ; i++ ) {
       //
       //   printf("dF_dParameter[%d]: %f \n",i,dF_dParameter[i]);
       //
       //}
       
       // Store old and new gradients
       
       for ( j = 1 ; j <= NumberOfParameterValues ; j++ ) {
       
          GradientOld[j] = GradientNew[j];
          
          GradientNew[j] = dF_dParameter[j];
        
       }

       Delta = 0.;
       
       for ( j = 1 ; j <= NumberOfParameterValues ; j++ ) {
       
          Delta += GradientNew[j]*GradientNew[j];
          
       }
       
       Delta = sqrt(Delta);
 
       if ( Iter == 1 ) Delta1 = Delta;
                    
       // BFGS
       
       if ( OptimizationMethod_ == OPT_BFGS ) {
          
          BFGSState(Iter,
                    NumberOfParameterValues,
                    GradientOld,
                    GradientNew,
                    ParameterValuesOld,
                    ParameterValuesNew,    
                    SearchDirectionOld,             
                    SearchDirectionNew,
                    Hessian);
                 
       }
       
       // CG
       
       else if ( OptimizationMethod_ == OPT_CGS ) {
           
          CGState(Iter,
                  NumberOfParameterValues,
                  GradientOld,
                  GradientNew,
                  SearchDirectionNew);
                  
       }
       
       else {
          
          printf("Unknown Optimization method! \n");
          fflush(NULL);exit(1);
          
       }
      
       for ( j = 1 ; j <= NumberOfParameterValues ; j++ ) {
          
          ParameterValuesOld[j] = ParameterValuesNew[j];
          
          SearchDirectionOld[j] = SearchDirectionNew[j];
                    
       }

       // Do 1D search for minimum along this search direction

       NumSteps = Do1DFunctionMinimization(NumberOfParameterValues, 
                                           ParameterData_,
                                           ParameterValuesNew,
                                           SearchDirectionNew,
                                           StepSize,
                                           F,
                                           CL,
                                           CD,
                                           CS,
                                           CML,
                                           CMM,
                                           CMN,
                                           GeometryUpdateTime,
                                           ForwardSolveTime,
                                           AdjointSolveTime,                            
                                           NumberOfGeometryUpdates,
                                           NumberOfForwardSolves,
                                           NumberOfAdjointSolves);

       for ( j = 1 ; j <= NumberOfParameterValues ; j++ ) {
          
          ParameterData_.ParameterValues(j) = ParameterValuesNew[j];
          
       }
                                          
       TotalTime = myclock() - Time0;

       FReduction = log10(F/F1);

       GReduction = log10(Delta/Delta1);
       
       fprintf(HistoryFile,"%10d %10.5f %10.5f %10.5f %10.5f %10.5f %10.5f %10.5f %10.5f %10.5f %10.5f %10.5f %10d %10.5f %10.5f ",Iter,CL,CD,CS,CML,CMM,CMN,CL/CD,F,FReduction,Delta,GReduction,NumSteps,StepSize,TotalTime);

       for ( j = 1 ; j <= NumberOfParameterValues ; j++ ) {
          
          fprintf(HistoryFile,"%10.5f ",ParameterData_.ParameterValues(j));
          
       }
       
       fprintf(HistoryFile,"\n");
    
       // Update the mesh gradients
       
       if ( OptimizationUpdateGeometryGradients_ ) {
          
          dMesh_dOpenVSP_Parameter_ = CalculateOpenVSPGeometryGradients(FileName,ParameterData_);
          
       }
       
       if ( GReduction <= log10(OptimizationGradientReduction_) ) Done = 1;

       ParameterData_.WriteVSPDesFile(FileName, Iter, ParameterValuesNew);

       //WriteVSPDesFile(FileName, Iter, NumberOfParameterValues,ParameterData_.OpenVSP_ParameterNames, ParameterValuesNew);
       
       Iter++;

    }
    
    // Save the final state
    
    SaveVSPGeomFile(FileName, ParameterData_);
    
    // Save a final des file

    ParameterData_.WriteFinalVSPDesFile(FileName, ParameterValuesNew);
    
    // Output some solver stats...

    printf("\n\n");
    printf("NumberOfForwardSolves:   %d \n",NumberOfForwardSolves);
    printf("NumberOfAdjointSolves:   %d \n",NumberOfAdjointSolves);
    printf("NumberOfGeometryUpdates: %d \n",NumberOfGeometryUpdates);
    printf("\n\n");
    printf("Forward  Solve  Time %f seconds \n",ForwardSolveTime);
    printf("Adoint   Solve  Time %f seconds \n",AdjointSolveTime);
    printf("Geometry Update Time %f seconds \n",GeometryUpdateTime);
    printf("Total Optimization time: %f seconds \n",TotalTime);
        
    fprintf(HistoryFile,"\n\n");
    fprintf(HistoryFile,"NumberOfForwardSolves:   %d \n",NumberOfForwardSolves);
    fprintf(HistoryFile,"NumberOfAdjointSolves:   %d \n",NumberOfAdjointSolves);
    fprintf(HistoryFile,"NumberOfGeometryUpdates: %d \n",NumberOfGeometryUpdates);
    fprintf(HistoryFile,"\n\n");
    fprintf(HistoryFile,"Forward  Solve  Time %f seconds \n",ForwardSolveTime);
    fprintf(HistoryFile,"Adoint   Solve  Time %f seconds \n",AdjointSolveTime);
    fprintf(HistoryFile,"Geometry Update Time %f seconds \n",GeometryUpdateTime);
    fprintf(HistoryFile,"Total Optimization time: %f seconds \n",TotalTime);
       
    fclose(HistoryFile);
    
    // Free up memory
    
    DeleteMeshGradients();
    
    // Exit
    
    exit(0);
    
}

/*##############################################################################
#                                                                              #
#                        Do1DFunctionMinimization                              #
#                                                                              #
##############################################################################*/

int Do1DFunctionMinimization(int NumberOfParameterValues, 
                             OPTIMIZATION_PARAMETERS &ParameterData_,
                             double *ParameterValues,
                             double *SearchDirection,
                             double &StepSize,
                             double &F,
                             double &CL,
                             double &CD,
                             double &CS,
                             double &CML,
                             double &CMM,
                             double &CMN,
                             double &GeometryUpdateTime,
                             double &ForwardSolveTime,
                             double &AdjointSolveTime,                            
                             int &NumberOfGeometryUpdates,
                             int &NumberOfForwardSolves,
                             int &NumberOfAdjointSolves) {

    int j, Iter, IterMax, TotalIters, Done, FunctionHasDecreased;
    double *NewParameterValues;
    double a, b, X1, X2, X3, X4, Xmin;
    double Delta, F1, F2, F3, F4, Error;
   
    NewParameterValues = new double[NumberOfParameterValues + 1];
    
    // Incoming solution 
    
    X1 = 0.;
    
    F1 = F;
    
    // Calculate magnitude of the gradient and normalize it
       
    Delta = Normalize(SearchDirection, NumberOfParameterValues);
     
    // Do a few steps out until the function starts to increase again
    
    X3 = 0.25*Delta;       
  
    IterMax = OptimizationNumber1DSearchSteps_;
    
    FunctionHasDecreased = 0;
    
    Done = 0;
    
    Iter = 1;
    
    while ( Iter <= IterMax/2 && !Done ) {
       
       // Take step 
       
       for ( j = 1 ; j <= NumberOfParameterValues ; j++ ) {
       
          NewParameterValues[j] = ParameterValues[j] + X3 * SearchDirection[j];
          
          //printf("NewParameterValues[%d]: %f \n",j,NewParameterValues[j]);fflush(NULL);
          
       }
                
       F3 = DoForwardSolve(NumberOfParameterValues, 
                           ParameterData_,
                           NewParameterValues,
                           CL,
                           CD,
                           CS,
                           CML,
                           CMM,
                           CMN,
                           GeometryUpdateTime,
                           ForwardSolveTime,
                           AdjointSolveTime,
                           NumberOfGeometryUpdates,
                           NumberOfForwardSolves,
                           NumberOfAdjointSolves,                     
                           0);
                     
       if ( F3 < F1 && Iter < IterMax/2 ) {

          printf("Function decreased... \n");
          printf("\n\n\n\nX3: %f ... F3: %f after %d steps \n\n\n\n",X3,F3,Iter);
          
          X1 = X3;
          
          F1 = F3;
          
          X3 *= 1.618;
          
          FunctionHasDecreased = 1;
          
       }
       
       else if ( F3 > F1 && FunctionHasDecreased == 0 ) {

          printf("Function increased... \n");
          printf("\n\n\n\nX3: %f ... F3: %f after %d steps \n\n\n\n",X3,F3,Iter);
          
          X3 /= 1.618;
          
       }
       
       else {

          printf("Function increased... but we also saw a minimum... \n");
          printf("\n\n\n\nX3: %f ... F3: %f after %d steps \n\n\n\n",X3,F3,Iter);
          
          Done = 1;
          
       }

       Iter++;
       
    }
    
    TotalIters = Iter - 1;

    printf("\n\n\n\nStarting 1D search with X1, F1: %f, %f and X3, F3: %f, %f after %d steps \n\n\n\n",X1,F1,X3,F3,Iter-1);
    
    // Just take what we've got after 5 steps... good enough
    
    if ( F3 < F1 ) {

       for ( j = 1 ; j <= NumberOfParameterValues ; j++ ) {
       
          ParameterValues[j] = NewParameterValues[j];
          
       }
       
       F = F3;
       
       StepSize = X3;
              
       return Iter-1;
       
    }
    
    // 3rd interior point
       
    //b/a = 1.618;
    //a = b/1.618;
    //
    //a + b = X3 - X1;
    //b/1.618 + b = X3 - X1;
    //b*(1. + 1.618)/1.618 = X3 - X1;
    
    b = 1.618*(X3 - X1)/2.2618;
    
    a = X3 - X1 - b;
    
    X2 = X1 + a;

    // Take step 
    
    for ( j = 1 ; j <= NumberOfParameterValues ; j++ ) {
    
       NewParameterValues[j] = ParameterValues[j] + X2 * SearchDirection[j];
       
    }
           
    F2 = DoForwardSolve(NumberOfParameterValues, 
                        ParameterData_,
                        NewParameterValues,
                        CL,
                        CD,
                        CS,
                        CML,
                        CMM,
                        CMN,
                        GeometryUpdateTime,
                        ForwardSolveTime,
                        AdjointSolveTime,
                        NumberOfGeometryUpdates,
                        NumberOfForwardSolves,
                        NumberOfAdjointSolves,                     
                        0);    

    printf("\n\n\n\nX2, F2: %f %f \n\n\n\n",X2,F2);
                                               
    // Golden section search
    
    Iter--;
    
    Done = 0;
    
    while ( Iter <= IterMax && !Done ) {
       
       //b/a = 1.618;
       //a = b/1.618;
       //
       //a + b = X3 - X2;
       //b/1.618 + b = X3 - X2;
       //b*(1. + 1.618)/1.618 = X3 - X2;
       
       b = 1.618*(X3 - X2)/2.2618;
       a = X3 - X2 - b;
       
       X4 = X2 + a;

       // Take step 
       
       for ( j = 1 ; j <= NumberOfParameterValues ; j++ ) {
       
          NewParameterValues[j] = ParameterValues[j] + X4 * SearchDirection[j];
          
       }
              
       F4 = DoForwardSolve(NumberOfParameterValues, 
                           ParameterData_,
                           NewParameterValues,
                           CL,
                           CD,
                           CS,
                           CML,
                           CMM,
                           CMN,
                           GeometryUpdateTime,
                           ForwardSolveTime,
                           AdjointSolveTime,
                           NumberOfGeometryUpdates,
                           NumberOfForwardSolves,
                           NumberOfAdjointSolves,                     
                           0);       

       Error = ABS(X3 - X1);

       // Choose the new interval
       
       if ( F4 > F2 ) {

          Xmin = X2;
                    
          X1 = X1;
          X2 = X2;
          X3 = X4;
          
          F2 = F4;
          
       }
       
       else {

          Xmin = X4;
                    
          X1 = X2;
          X2 = X4;
          X3 = X3;

          F2 = F4;
          
       }
       
       printf("\n\n\n\n1D search iter: %d --> F: %f \n\n\n\n",Iter,F4);fflush(NULL);
       printf("New interval: X1,X3: %f %f ... Error: %f \n",X1,X3,X3-X1);
       
       if ( Error <= 0.5*sqrt(OptimizationFunctionReduction_) ) Done = 1;
       
       Iter++;
       
    }
    
    TotalIters += Iter - 1;
    
    // Do one last solve and return the value as the minimum found
    
    StepSize = Xmin;
    
    for ( j = 1 ; j <= NumberOfParameterValues ; j++ ) {
    
       ParameterValues[j] += StepSize * SearchDirection[j];
       
    }                           
            
    F = DoForwardSolve(NumberOfParameterValues, 
                       ParameterData_,
                       ParameterValues,
                       CL,
                       CD,
                       CS,
                       CML,
                       CMM,
                       CMN,
                       GeometryUpdateTime,
                       ForwardSolveTime,
                       AdjointSolveTime,
                       NumberOfGeometryUpdates,
                       NumberOfForwardSolves,
                       NumberOfAdjointSolves,                     
                       0);  

    TotalIters++;
                               
    return TotalIters;                       
                           
}

/*##############################################################################
#                                                                              #
#                            DoForwardSolve                                    #
#                                                                              #
##############################################################################*/

double DoForwardSolve(int NumberOfParameterValues, 
                      OPTIMIZATION_PARAMETERS &ParameterData_,
                      double *ParameterValues,
                      double &CL,
                      double &CD,
                      double &CS,
                      double &CML,
                      double &CMM,
                      double &CMN,
                      double &GeometryUpdateTime,
                      double &ForwardSolveTime,
                      double &AdjointSolveTime,
                      int &NumberOfGeometryUpdates,
                      int &NumberOfForwardSolves,
                      int &NumberOfAdjointSolves,                     
                      int DoAdjointSolve)
{
   
    int i, j, ConGroup;
    double *NodeXYZ, F, Time;

    Time = myclock();
    
    NodeXYZ = CreateVSPGeometry(FileName,ParameterData_,ParameterValues);
    
    GeometryUpdateTime += myclock() - Time;

    NumberOfGeometryUpdates++;

    // Update mesh
    
    for ( j = 1 ; j <= VSPAERO().VSPGeom().Grid(0).NumberOfSurfaceNodes() ; j++ ) {

       VSPAERO().VSPGeom().Grid(0).NodeList(j).x() = NodeXYZ[3*j-2];
       VSPAERO().VSPGeom().Grid(0).NodeList(j).y() = NodeXYZ[3*j-1];
       VSPAERO().VSPGeom().Grid(0).NodeList(j).z() = NodeXYZ[3*j  ];

    }
    
    // Update VSPAERO parameters
    
    for ( i = 1 ; i <= ParameterData_.NumberOfVSPAERO_Parameters() ; i++ ) {
       
       j = ParameterData_.NumberOfOpenVSP_Parameters() + i;

       // Mach number
       
       if ( strstr(ParameterData_.VSPAERO_ParameterNames(i),"MACH") != NULL ) {
          
          VSPAERO().Mach() = ParameterValues[j];           
       }
       
       // Alpha

       if ( strstr(ParameterData_.VSPAERO_ParameterNames(i),"ALPHA") != NULL ) {
          
          VSPAERO().AngleOfAttack() = ParameterValues[j]*TORAD;            
          
          printf("Alpha: ParameterValues[%d]: %f \n",j,ParameterValues[j]);fflush(NULL);
                  
       }
       
       // Beta

       if ( strstr(ParameterData_.VSPAERO_ParameterNames(i),"BETA") != NULL ) {
          
          VSPAERO().AngleOfBeta() = ParameterValues[j]*TORAD;             
  
       }    

       // Control surfaces
       
       if ( strstr(ParameterData_.VSPAERO_ParameterNames(i),"ConGroup") != NULL ) {
          
          sscanf(ParameterData_.VSPAERO_ParameterNames(i),"ConGroup:%d",&ConGroup);
              
          printf("Setting control surface %d deflection to: %f degrees \n",ConGroup,ParameterValues[j]);
  
          ControlSurfaceGroup_[ConGroup].ControlSurface_DeflectionAngle() =  ParameterValues[j];

       }  
       
       // XCG
       
       if ( strstr(ParameterData_.VSPAERO_ParameterNames(i),"XCG") != NULL ) {
          
          VSPAERO().Xcg() = ParameterValues[j];

       }            

       // YCG
       
       if ( strstr(ParameterData_.VSPAERO_ParameterNames(i),"YCG") != NULL ) {
          
          VSPAERO().Ycg() = ParameterValues[j];

       }    
       
       // ZCG
       
       if ( strstr(ParameterData_.VSPAERO_ParameterNames(i),"ZCG") != NULL ) {
          
          VSPAERO().Zcg() = ParameterValues[j];

       }    
                            
    } 
    
    if ( ParameterData_.NumberOfVSPAERO_Parameters() > 0 ) ApplyControlDeflections();
                    
    Time = myclock();
                 
    VSPAERO().VSPGeom().UpdateMeshes();
    
    GeometryUpdateTime += myclock() - Time;

    delete [] NodeXYZ;
    
    // Do a forward solve only to evaluate the functional

    Time = myclock();
    
    VSPAERO().DoAdjointSolve() = DoAdjointSolve;
                 
    if ( DoAdjointSolve )  NumberOfAdjointSolves += 6;
 
    NumberOfForwardSolves++;
           
    VSPAERO().Solve(NumberOfForwardSolves);
    
    if ( DoAdjointSolve ) {
       
       AdjointSolveTime += myclock() - Time;

    }
    
    else {
           
       ForwardSolveTime += myclock() - Time;
    
    }
                 
    if ( !OptimizationUsingWakeForces_   ) {
       
       CL = VSPAERO().CLi() + VSPAERO().CLo();
       CD = VSPAERO().CDi() + VSPAERO().CDo();
       CS = VSPAERO().CSi() + VSPAERO().CSo();
       
       CML = VSPAERO().CMix() + VSPAERO().CMox();
       CMM = VSPAERO().CMiy() + VSPAERO().CMoy();
       CMN = VSPAERO().CMiz() + VSPAERO().CMoy();
       
    }
    
    else if ( OptimizationUsingWakeForces_ ) {
       
       CL = VSPAERO().CLiw() + VSPAERO().CLo();
       CD = VSPAERO().CDiw() + VSPAERO().CDo();
       CS = VSPAERO().CSiw() + VSPAERO().CSo();

       CML = VSPAERO().CMix() + VSPAERO().CMox();
       CMM = VSPAERO().CMiy() + VSPAERO().CMoy();
       CMN = VSPAERO().CMiz() + VSPAERO().CMoy();

    }

    // Weights
   
    if ( NumberOfForwardSolves == 1 ) {
       
       Optimization_Lambda_1_ = Optimization_CL_Weight_ / pow(CL-Optimization_CL_Required_,2.);
       Optimization_Lambda_2_ = Optimization_CD_Weight_ / pow(CD-Optimization_CD_Required_,2.);
       Optimization_Lambda_3_ = Optimization_CS_Weight_ / pow(CS-Optimization_CS_Required_,2.);
                           
       Optimization_Lambda_4_ = Optimization_CML_Weight_ / pow(CML-Optimization_CML_Required_,2.);
       Optimization_Lambda_5_ = Optimization_CMM_Weight_ / pow(CMM-Optimization_CMM_Required_,2.);
       Optimization_Lambda_6_ = Optimization_CMN_Weight_ / pow(CMN-Optimization_CMN_Required_,2.);
       
       if ( ABS(CL) > 0. ) {
          
          if ( ABS(CD ) > 0. ) Optimization_Lambda_2_ *= 20.*pow(CD /CL,2.);
          if ( ABS(CS ) > 0. ) Optimization_Lambda_3_ *= 20.*pow(CS /CL,2.);

       }

       printf("Setting Optimization_Lambda_1_ for CL to: %f \n",Optimization_Lambda_1_);
       printf("Setting Optimization_Lambda_2_ for CD to: %f \n",Optimization_Lambda_2_);
       printf("Setting Optimization_Lambda_3_ for CS to: %f \n",Optimization_Lambda_3_);
       printf("Setting Optimization_Lambda_4_ for CL to: %f \n",Optimization_Lambda_4_);
       printf("Setting Optimization_Lambda_5_ for CM to: %f \n",Optimization_Lambda_5_);
       printf("Setting Optimization_Lambda_6_ for CN to: %f \n",Optimization_Lambda_6_);         
       
      // fflush(NULL);exit(1);
            
    }

    F = Optimization_Lambda_1_ * pow(CL  - Optimization_CL_Required_,2.)
      + Optimization_Lambda_2_ * pow(CD  - Optimization_CD_Required_,2.) 
      + Optimization_Lambda_3_ * pow(CS  - Optimization_CS_Required_,2.) 
                            
      + Optimization_Lambda_4_ * pow(CML - Optimization_CML_Required_,2.)
      + Optimization_Lambda_5_ * pow(CMM - Optimization_CMM_Required_,2.)
      + Optimization_Lambda_6_ * pow(CMN - Optimization_CMN_Required_,2.);
      
    VSPAERO().DoAdjointSolve() = 0;
     
    return F;
          
}

/*##############################################################################
#                                                                              #
#                            CreateVSPGeometry                                 #
#                                                                              #
##############################################################################*/

double *CreateVSPGeometry(char *FileName, OPTIMIZATION_PARAMETERS &ParameterData_, double *ParameterValues)
{
    
    int i, j, Node, NumVars;
    int Surface;
    int surf_indx;
    int degen_type;
    int *DidThisNode;    
    double Value, *MeshNodesXYZ;
    char DesignFileName[MAX_CHAR_SIZE];
    FILE *DesignFile, *OptDesFile;
    
    // Update the VSP geometry

    for ( i = 1 ; i <= ParameterData_.NumberOfOpenVSP_Parameters() ; i++ ) {

//       std::string cpp_str(OpenVSP_ParameterNames[i]);

//       double temp = vsp::SetParmVal( cpp_str, ParameterValues[i] );

       double temp = vsp::SetParmVal( ParameterData_.OpenVSP_ParameterNames(i), ParameterValues[i] );
    
    }

    vsp::Update();
 
    // Now parse the new geometry and create a new list of xyz node data
    
    vector<double> uvec, wvec;
     
    uvec.resize( 1 );
    
    wvec.resize( 1 );
     
    MeshNodesXYZ = new double[3*VSPAERO().VSPGeom().Grid(1).NumberOfNodes() + 1];

    DidThisNode = new int[VSPAERO().VSPGeom().Grid(1).NumberOfNodes() + 1];
    
    zero_int_array(DidThisNode, VSPAERO().VSPGeom().Grid(1).NumberOfNodes());
    
    // Loop over loops and calculate the new xyz locations of every node... yes, this means
    // we do a lot of the nodes more than once... oh well.

    for ( i = 1 ; i <= VSPAERO().VSPGeom().Grid(1).NumberOfSurfaceLoops() ; i++ ) {
       
       Surface = VSPAERO().VSPGeom().Grid(1).LoopList(i).SurfaceID();
       
       surf_indx = VSPAERO().VSPGeom().VSPSurfaceIDForSurface(Surface);
       
       degen_type = VSPAERO().VSPGeom().VSPSurfaceDegenType(Surface);
       
       string geom_id = VSPAERO().VSPGeom().SurfaceGIDList(Surface);

       for ( j = 1 ; j <= VSPAERO().VSPGeom().Grid(1).LoopList(i).NumberOfNodes() ; j++ ) {
          
          Node = VSPAERO().VSPGeom().Grid(1).LoopList(i).Node(j);
          
          if (1|| !DidThisNode[Node] ) {
          
             uvec[0] = VSPAERO().VSPGeom().Grid(1).LoopList(i).U_Node(j);
             wvec[0] = VSPAERO().VSPGeom().Grid(1).LoopList(i).V_Node(j);
             
             vector< vec3d > ptvec = vsp::CompVecDegenPnt01( geom_id, surf_indx, degen_type, uvec, wvec);
             
             MeshNodesXYZ[3*Node - 2] = ptvec[0].x();
             MeshNodesXYZ[3*Node - 1] = ptvec[0].y();
             MeshNodesXYZ[3*Node    ] = ptvec[0].z();
             
           //  printf("Node: %d --> x,y,z: %f, %f ... %f, %f .. %f, %f \n",
           //  Node,
           //  VSPAERO().VSPGeom().Grid(1).NodeList(Node).x(), ptvec[0].x(),
           //  VSPAERO().VSPGeom().Grid(1).NodeList(Node).y(), ptvec[0].y(),
           //  VSPAERO().VSPGeom().Grid(1).NodeList(Node).z(), ptvec[0].z());
               
             DidThisNode[Node] = 1;
             
          }
          
       }
      
    }
    
    delete [] DidThisNode;
    
    return MeshNodesXYZ;

}

/*##############################################################################
#                                                                              #
#                            SaveVSPGeomFile                                   #
#                                                                              #
##############################################################################*/

void SaveVSPGeomFile(char *FileName, OPTIMIZATION_PARAMETERS &ParameterData_)
{
    
    int i, NumVars;
    double Value;
    char DesignFileName[MAX_CHAR_SIZE], Variable[MAX_CHAR_SIZE];
    FILE *DesignFile, *OptDesFile;
    
    // Update the VSP geometry

    for ( i = 1 ; i <= ParameterData_.NumberOfOpenVSP_Parameters() ; i++ ) {

       double temp = vsp::SetParmVal( ParameterData_.OpenVSP_ParameterNames(i), ParameterData_.ParameterValues(i) );
    
    }

    vsp::Update();
    
    // Save the current geometry out as a vspgeom file
    
    vsp::SetAnalysisInputDefaults( "VSPAEROComputeGeometry" );

    vsp::SetAnalysisInputDefaults( "VSPAEROSweep" ); // We use the user define thick/thin sets in the VSPAERO setup gui

  // vsp::SetIntAnalysisInput("VSPAEROComputeGeometry", "GeomSet", {vsp::SET_FIRST_USER + 0}, 0);      // Thick geometry -- "Panel"... we assume it's set 0
  // 
  // vsp::SetIntAnalysisInput("VSPAEROComputeGeometry", "ThinGeomSet", {vsp::SET_FIRST_USER + 1}, 0);  // Thin geometry -- "VLM"... we assume it's set 1
    
    int m_SymFlagVec = 0;
    
    vsp::SetIntAnalysisInput("VSPAEROComputeGeometry", "Symmetry", {m_SymFlagVec}, 0);

    vsp::SetIntAnalysisInput("VSPAEROComputeGeometry", "CullFracFlag", {1}, 0);
    
    vsp::SetDoubleAnalysisInput("VSPAEROComputeGeometry", "CullFrac", {0.1}, 0);

    string compgeom_resid = vsp::ExecAnalysis( "VSPAEROComputeGeometry" );
 
}

/*##############################################################################
#                                                                              #
#                    CalculateOpenVSPGeometryGradients                         #
#                                                                              #
##############################################################################*/

double **CalculateOpenVSPGeometryGradients(char *FileName, OPTIMIZATION_PARAMETERS &ParameterData_)
{
    
    int i, j, NumberOfMeshNodes;
    double **dMesh_Parameter, *NewParameterValues, Delta, *MeshMinus;
    
    printf("Calculating OpenVSP mesh gradients ... \n");fflush(NULL);
    
    // Create space for the mesh gradients
    
    NewParameterValues = new double[ParameterData_.NumberOfOpenVSP_Parameters() + 1];
    
    dMesh_Parameter = new double*[ParameterData_.NumberOfOpenVSP_Parameters() + 1];

    for ( i = 1 ; i <= ParameterData_.NumberOfOpenVSP_Parameters() ; i++ ) {

       NewParameterValues[i] = ParameterData_.ParameterValues(i);

    }

    // Create the baseline geometry

    dMesh_Parameter[0] = CreateVSPGeometry(FileName,ParameterData_,ParameterData_.ParameterValues());

    // Loop over parameters and calculate mesh gradients using finite differences
    
    Delta = 0.01;
    
    for ( i = 1 ; i <= ParameterData_.NumberOfOpenVSP_Parameters() ; i++ ) {
    
       printf("Working on parameter: %d out of %d \r",i,ParameterData_.NumberOfOpenVSP_Parameters());fflush(NULL);
         
       // + Perturbation
       
       NewParameterValues[i] = ParameterData_.ParameterValues(i) + Delta;
       
       dMesh_Parameter[i] = CreateVSPGeometry(FileName,ParameterData_,NewParameterValues);

       // - Perturbation
    
       NewParameterValues[i] = ParameterData_.ParameterValues(i) - Delta;
       
       MeshMinus = CreateVSPGeometry(FileName,ParameterData_,NewParameterValues);

       // Calculate derivative using central differences
       
       for ( j = 1 ; j <= 3*VSPAERO().VSPGeom().Grid(1).NumberOfSurfaceNodes() ; j++ ) {

          dMesh_Parameter[i][j] = ( dMesh_Parameter[i][j] - MeshMinus[j] )/(2.*Delta);

       }
       
       delete [] MeshMinus;
       
       NewParameterValues[i] = ParameterData_.ParameterValues(i);

    }
    
    delete [] NewParameterValues;

    return dMesh_Parameter;
 
}

/*##############################################################################
#                                                                              #
#                        DeleteMeshGradients                                   #
#                                                                              #
##############################################################################*/

void DeleteMeshGradients(void)
{
    
    int i;
    
    for ( i = 1 ; i <= ParameterData_.NumberOfOpenVSP_Parameters() ; i++ ) {

       delete [] dMesh_dOpenVSP_Parameter_[i];
       
    }
    
    delete [] dMesh_dOpenVSP_Parameter_;
    
}
    
/*##############################################################################
#                                                                              #
#                                   Normalize                                  #
#                                                                              #
##############################################################################*/

double Normalize(double *Vector, int Length)
{
   
   int i;
   double Mag;
   
   Mag = 0.;
   
   for ( i = 1 ; i <= Length ; i++ ) {
      
      Mag += Vector[i]*Vector[i];
      
   }
   
   Mag = sqrt(Mag);
   
   for ( i = 1 ; i <= Length ; i++ ) {
      
      Vector[i] /= Mag;
      
   }
   
   return Mag;
   
}

/*##############################################################################
#                                                                              #
#                                   CGState                                    #
#                                                                              #
##############################################################################*/

void CGState(int Iter, int NumberOfParameters, double *GradientOld, double *GradientNew, double *SearchDirectionNew)
{
   
   int i;
   double Dot;
   
   // Steepest descent the first time
   
   if ( Iter == 1 ) {
      
      for ( i = 1 ; i <= NumberOfParameters ; i++ ) {
      
         SearchDirectionNew[i] = -GradientNew[i];
      
      }
      
   }
   
   // CG
   
   else {
      
      Dot = 0.;
      
      for ( i = 1 ; i <= NumberOfParameters ; i++ ) {
         
         Dot += GradientOld[i]*GradientNew[i];
         
      }   
      
      for ( i = 1 ; i <= NumberOfParameters ; i++ ) {
         
         SearchDirectionNew[i] = -(GradientNew[i] - Dot * GradientOld[i]);
         
      }    
      
   }  

}

/*##############################################################################
#                                                                              #
#                                   BFGSState                                  #
#                                                                              #
##############################################################################*/

void BFGSState(int Iter, 
               int NumberOfParameters,
               double *GradientOld,
               double *GradientNew,
               double *ParameterOld,
               double *ParameterNew,
               double *SearchDirectionOld,
               double *SearchDirectionNew,
               MATRIX &Hessian)
{
   
   int i, j;
   
   double *s, *y, Denom;
   MATRIX D, E;
   
   // First iteration
   
   if ( Iter == 1 ) {
      
      for ( i = 1 ; i <= NumberOfParameters ; i++ ) {
         
         for ( j = 1 ; j <= NumberOfParameters ; j++ ) {
            
            Hessian(i,j) = 0.;
            
         }
         
         Hessian(i,i) = 1.;
         
         SearchDirectionNew[i] = -GradientNew[i];
          
      }
      
   }
   
   // Iterations 2 and above
   
   else {
      
      s = new double[NumberOfParameters + 1];
      y = new double[NumberOfParameters + 1];
     
      for ( i = 1 ; i <= NumberOfParameters ; i++ ) {
         
         // Change in design
         
         s[i] = ParameterNew[i] - ParameterOld[i];
         
         // Change in gradient
         
         y[i] = GradientNew[i] - GradientOld[i];
         
      }
      
      // Update D
      
      D.size(NumberOfParameters,NumberOfParameters);
      
      Denom = 0.;
      
      for ( i = 1 ; i <= NumberOfParameters ; i++ ) {
         
         Denom += y[i] * s[i];
         
      }

      for ( i = 1 ; i <= NumberOfParameters ; i++ ) {
         
         for ( j = 1 ; j <= NumberOfParameters ; j++ ) {
            
            D(i,j) = y[i]*y[j] / Denom;
            
         }

      }      
      
      // Update E
      
      E.size(NumberOfParameters,NumberOfParameters);
      
      Denom = 0.;
      
      for ( i = 1 ; i <= NumberOfParameters ; i++ ) {
         
         Denom += GradientOld[i] * SearchDirectionOld[i];

      }

      for ( i = 1 ; i <= NumberOfParameters ; i++ ) {
         
         for ( j = 1 ; j <= NumberOfParameters ; j++ ) {
            
            E(i,j) = GradientOld[i]*GradientOld[j] / Denom;
            
         }

      }
      
      // Update the Hessian
      
      for ( i = 1 ; i <= NumberOfParameters ; i++ ) {
         
         for ( j = 1 ; j <= NumberOfParameters ; j++ ) {
            
            Hessian(i,j) += D(i,j) + E(i,j);
            
         }

      }     
      
      delete [] s;
      delete [] y;       
      
      // Calculate the new search direction 
      
      MATRIX d, g;
      
      d.size(NumberOfParameters);
      g.size(NumberOfParameters);
      
      for ( i = 1 ; i <= NumberOfParameters ; i++ ) {
      
         g(i) = -GradientNew[i];
         
      }
      
      d = g/Hessian;
      
      for ( i = 1 ; i <= NumberOfParameters ; i++ ) {
      
         SearchDirectionNew[i] = d(i);

      }      
  
   }

}

/*##############################################################################
#                                                                              #
#                          VSPAERO_Optimize_Setup                              #
#                                                                              #
##############################################################################*/

OPTIMIZATION_PARAMETERS *VSPAERO_Optimize_Setup(void)
{
   
    int NumberOfThreads;
    int NumberOfParameterValues;
    double **dMesh_dParameter;
    char HistoryFileName[MAX_CHAR_SIZE], CommandLine[MAX_CHAR_SIZE];
    char OpenVSP_FileName[MAX_CHAR_SIZE], NewFileName[MAX_CHAR_SIZE];
    
    FILE *HistoryFile, *OptimizationSetupFile;

    // OPENMP stuff
                             
#ifdef VSPAERO_OPENMP
   
    printf("Initializing OPENMP for %d threads \n",NumberOfThreads_);
   
    omp_set_num_threads(NumberOfThreads_);
    
    NumberOfThreads = omp_get_max_threads();

    printf("NumberOfThreads_: %d \n",NumberOfThreads);
    
#else

    NumberOfThreads = 1;

    printf("Single threaded build.\n");

#endif

    // Write out 2D FEM file
    
    if ( Write2DFEMFile_ ) VSPAERO().Write2DFEMFile() = 1;
    
    // Write out Tecplot file
    
    if ( WriteTecplotFile_ ) VSPAERO().WriteTecplotFile() = 1;
        
    // Save optimization data
    
    if ( OptimizationSolve_ ) VSPAERO().OptimizationSolve() = 1;
        
    // Set number of farfield wake nodes

    if ( NumberOfWakeNodes_ > 0 ) VSPAERO().SetNumberOfWakeTrailingNodes(NumberOfWakeNodes_);       
               
    // Force farfield distance for wake adaption
    
    if ( SetFarDist_ ) VSPAERO().SetFarFieldDist(FarDist_);

    printf("Running wing optimization... \n");fflush(NULL);

    // Read in the OpenVSP geometry
    
    snprintf(OpenVSP_FileName,sizeof(OpenVSP_FileName)*sizeof(char),"%s.vsp3",FileName);

    vsp::ReadVSPFile( OpenVSP_FileName );
    
    // Initialize the starting geometry
        
    vsp::SetAnalysisInputDefaults( "VSPAEROComputeGeometry" );
    
    vsp::SetAnalysisInputDefaults( "VSPAEROSweep" ); // We use the user define thick/thin sets in the VSPAERO setup gui

    int m_SymFlagVec = 0;
    
    vsp::SetIntAnalysisInput("VSPAEROComputeGeometry", "Symmetry", {m_SymFlagVec}, 0);

    vsp::SetIntAnalysisInput("VSPAEROComputeGeometry", "CullFracFlag", {1}, 0);
    
    vsp::SetDoubleAnalysisInput("VSPAEROComputeGeometry", "CullFrac", {0.1}, 0);

    // Create the initial .vspgeom file for analysis
    
    string compgeom_resid = vsp::ExecAnalysis( "VSPAEROComputeGeometry" );

    // Also save a copy
    
    snprintf(NewFileName,sizeof(NewFileName)*sizeof(char),"%s.Initial.vspgeom",FileName);
    
    vsp::ExportFile( NewFileName, vsp::SET_ALL, vsp::EXPORT_VSPGEOM );
                            
    // Initialize VSPAERO solver settings

    VSPAERO().Sref() = Sref_;

    VSPAERO().Cref() = Cref_;

    VSPAERO().Bref() = Bref_;
    
    VSPAERO().Xcg() = Xcg_;

    VSPAERO().Ycg() = Ycg_;

    VSPAERO().Zcg() = Zcg_;
    
    VSPAERO().Mach() = Mach_;
    
    VSPAERO().AngleOfAttack() = AoA_ * TORAD;

    VSPAERO().AngleOfBeta() = Beta_ * TORAD;
    
    VSPAERO().Vinf() = Vinf_;
    
    VSPAERO().Vref() = Vref_;
    
    VSPAERO().Machref() = Machref_;
    
    VSPAERO().Density() = Rho_;
    
    VSPAERO().ReCref() = ReCref_;
    
    VSPAERO().RotationalRate_p() = 0.0;
    
    VSPAERO().RotationalRate_q() = 0.0;
    
    VSPAERO().RotationalRate_r() = 0.0;    

    VSPAERO().DoSymmetryPlaneSolve() = Symmetry_;
        
    VSPAERO().StallModelIsOn() = StallModelIsOn_;
    
    VSPAERO().WakeIterations() = WakeIterations_;
    
    VSPAERO().ForwardGMRESConvergenceFactor() = ForwardGMRESConvergenceFactor_;
    
    VSPAERO().AdjointGMRESConvergenceFactor() = AdjointGMRESConvergenceFactor_;
    
    VSPAERO().NonLinearConvergenceFactor() = NonLinearConvergenceFactor_;

    VSPAERO().WakeRelax() = WakeRelax_;
    
    VSPAERO().ImplicitWake() = ImplicitWake_;
    
    VSPAERO().DoAdjointSolve() = 1; // This needs to be set before Setup() is called... 
    
    if ( !OptimizationUsingWakeForces_ ) {
       
       VSPAERO().AdjointSolutionForceType() = ADJOINT_TOTAL_FORCES; // Only total forces gradients

    }
    
    else {
       
       VSPAERO().AdjointSolutionForceType() = ADJOINT_TOTAL_FORCES_USING_WAKE_FORCES; // Only total forces gradients, but based on Trefftz forces
          
    }
      
    VSPAERO().ReadFile(FileName);

    VSPAERO().Setup();

    // Load in the optimization parameter value list

    ParameterData_.ReadOpenVSPDesFile(FileName);

    NumberOfParameterValues = ParameterData_.NumberOfParameters();
        
    // Calculate partials of mesh wrt parameters

    dMesh_dOpenVSP_Parameter_ = CalculateOpenVSPGeometryGradients(FileName,ParameterData_);

    printf("Finished calculate mesh gradients... \n");fflush(NULL);

    // Open the history file

    snprintf(HistoryFileName,sizeof(HistoryFileName)*sizeof(char),"%s.opt.history",FileName);

    if ( (HistoryFile = fopen(HistoryFileName, "w")) == NULL ) {
    
       printf("Could not open the optimization history output file! \n");
    
       exit(1);
    
    }
    
    // Clean up any old opt adb files
    
    snprintf(CommandLine,sizeof(CommandLine)*sizeof(char),"rm %s.opt.*.adb",FileName);
    
    system(CommandLine);

    // Header
     
                        //1234567890 1234567890 1234567890 1234567890 1234567890 1234567890 1234567890 1234567890 1234567890 1234567890
    fprintf(HistoryFile,"    Iter        CL         CD         CS        CML        CMM        CMN        L/D         F         Time   \n");    

    fclose(HistoryFile);
    
    return &ParameterData_;

}

/*##############################################################################
#                                                                              #
#                          VSPAERO_Optimize_Gradients                          #
#                                                                              #
##############################################################################*/

GRADIENT_DATA *VSPAERO_Optimize_Gradients(OPTIMIZATION_PARAMETERS *ParameterData, int Iter, bool CalculateGradients)
{   
   
    int i, j;
    int NumberOfForwardSolves, NumberOfAdjointSolves, NumberOfGeometryUpdates, NumberOfParameterValues;
    double CL, CD, CS, CML, CMM, CMN, F;
    double *dFdMesh[3], *dF_dParameter, *dF_dParam;
    double Time0, TotalTime;
    double Time, ForwardSolveTime, AdjointSolveTime, GeometryUpdateTime;
    double dCL_dp, dCD_dp, dCS_dp;
    double dCML_dp, dCMM_dp, dCMN_dp;
    char HistoryFileName[MAX_CHAR_SIZE], **ParameterNames;

    FILE *HistoryFile;
    
    GRADIENT_DATA *GradientData;
    
    GradientData = new GRADIENT_DATA;

    NumberOfParameterValues = ParameterData->NumberOfParameters();

    dF_dParam = new double[NumberOfParameterValues * 6 + 1 + 1000];

    // Zero out statistics
    
    ForwardSolveTime = AdjointSolveTime = GeometryUpdateTime = 0.;

    NumberOfForwardSolves = NumberOfAdjointSolves = NumberOfGeometryUpdates = 0;

    Time = Time0 = myclock();
    
    // Solve the forward problem and the adjoint
    
    printf("Running VSPAERO forward and adjoint solvers... \n");fflush(NULL);
    
    F = DoForwardSolve(NumberOfParameterValues, 
                      *ParameterData,
                      ParameterData->ParameterValues(),
                      CL,
                      CD,
                      CS,
                      CML,
                      CMM,
                      CMN,
                      GeometryUpdateTime,
                      ForwardSolveTime,
                      AdjointSolveTime,
                      NumberOfGeometryUpdates,
                      NumberOfForwardSolves,
                      NumberOfAdjointSolves,                     
                      1);
    
    if ( CalculateGradients ) {

      // Initialize to zero
      
      for ( i = 0 ; i <= NumberOfParameterValues * 6 ; i++) {
      
         dF_dParam[i] = 0.;
         
      }

      // Loop over OpenVSP parameters
      
      for ( j = 1 ; j <= NumberOfParameterValues; j++) {   
         
         // Loop over mesh nodes
         
         for ( i = 1 ; i <= VSPAERO().VSPGeom().Grid(1).NumberOfSurfaceNodes(); i++) {

               // CL
               
               dF_dParam[6*(j-1) + 0] += VSPAERO().VSPGeom().Grid(1).NodeList(i).DCLt_DX()  * dMesh_dOpenVSP_Parameter_[j][3*i-2] 
                                       + VSPAERO().VSPGeom().Grid(1).NodeList(i).DCLt_DY()  * dMesh_dOpenVSP_Parameter_[j][3*i-1]
                                       + VSPAERO().VSPGeom().Grid(1).NodeList(i).DCLt_DZ()  * dMesh_dOpenVSP_Parameter_[j][3*i  ];
                                                                                           
               // CD                                                                       
                                                                                           
               dF_dParam[6*(j-1) + 1] += VSPAERO().VSPGeom().Grid(1).NodeList(i).DCDt_DX()  * dMesh_dOpenVSP_Parameter_[j][3*i-2] 
                                       + VSPAERO().VSPGeom().Grid(1).NodeList(i).DCDt_DY()  * dMesh_dOpenVSP_Parameter_[j][3*i-1] 
                                       + VSPAERO().VSPGeom().Grid(1).NodeList(i).DCDt_DZ()  * dMesh_dOpenVSP_Parameter_[j][3*i  ];
                                                                                           
               // CS                                                                       
                                                                                           
               dF_dParam[6*(j-1) + 2] += VSPAERO().VSPGeom().Grid(1).NodeList(i).DCSt_DX()  * dMesh_dOpenVSP_Parameter_[j][3*i-2] 
                                       + VSPAERO().VSPGeom().Grid(1).NodeList(i).DCSt_DY()  * dMesh_dOpenVSP_Parameter_[j][3*i-1]
                                       + VSPAERO().VSPGeom().Grid(1).NodeList(i).DCSt_DZ()  * dMesh_dOpenVSP_Parameter_[j][3*i  ];

               // CML
               
               dF_dParam[6*(j-1) + 3] += VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMlt_DX() * dMesh_dOpenVSP_Parameter_[j][3*i-2] 
                                       + VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMlt_DY() * dMesh_dOpenVSP_Parameter_[j][3*i-1] 
                                       + VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMlt_DZ() * dMesh_dOpenVSP_Parameter_[j][3*i  ];
                      
               // CMM
                                                                                                         
               dF_dParam[6*(j-1) + 4] += VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMmt_DX() * dMesh_dOpenVSP_Parameter_[j][3*i-2] 
                                       + VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMmt_DY() * dMesh_dOpenVSP_Parameter_[j][3*i-1] 
                                       + VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMmt_DZ() * dMesh_dOpenVSP_Parameter_[j][3*i  ];

               // CMLN
                                                                                                          
               dF_dParam[6*(j-1) + 5] += VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMnt_DX() * dMesh_dOpenVSP_Parameter_[j][3*i-2] 
                                       + VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMnt_DY() * dMesh_dOpenVSP_Parameter_[j][3*i-1] 
                                       + VSPAERO().VSPGeom().Grid(1).NodeList(i).DCMnt_DZ() * dMesh_dOpenVSP_Parameter_[j][3*i  ];

             //  dF_dParam[j * 3 + 0] += dCL_dp;
             //  dF_dParam[j * 3 + 1] += dCD_dp;
             //  dF_dParam[j * 3 + 2] += dCS_dp;
             //  dF_dParam[j * 3 + 3] += dCML_dp;
             //  dF_dParam[j * 3 + 4] += dCMm_dp;
             //  dF_dParam[j * 3 + 5] += dCMn_dp;
         
         }
         
      }

    }

    snprintf(HistoryFileName,sizeof(HistoryFileName)*sizeof(char),"%s.opt.history",FileName);

    if ( (HistoryFile = fopen(HistoryFileName, "a")) == NULL ) {
    
       printf("Could not open the optimization history output file! \n");
    
       exit(1);
    
    }

    TotalTime = myclock() - Time0;
    printf("VSPAERO_Optimize_Gradients run time: %f\n",TotalTime);
    fprintf(HistoryFile,"%10d %10.5f %10.5f %10.5f %10.5f %10.5f %10.5f %10.5f %10.5f %10.5f\n",Iter,CL,CD,CS,CML,CMM,CMN,CL/CD,F,TotalTime);

    // Update the mesh gradients
    
    if ( OptimizationUpdateGeometryGradients_ ) {
       
       dMesh_dOpenVSP_Parameter_ = CalculateOpenVSPGeometryGradients(FileName,*ParameterData);
       
    }
    
    GradientData->CL  = CL;
    GradientData->CD  = CD;
    GradientData->CS  = CS;
    GradientData->CML = CML;
    GradientData->CMM = CMM;
    GradientData->CMN = CMN;
    GradientData->dF_dParameter = dF_dParam;
       
    fclose(HistoryFile);

    return GradientData;
    
}

/*##############################################################################
#                                                                              #
#                          get_dF_dParameter_array                             #
#                                                                              #
##############################################################################*/

std::vector<double> get_dF_dParameter_array(double* ptr, int n_params, int n_outputs) {
   std::vector<double> result(n_params * n_outputs); 
   
   for (int i = 0; i <= n_params * n_outputs; ++i) {
      result[i] = ptr[i]; 
   }

   return result;
}

/*##############################################################################
#                                                                              #
#                          get_ParameterNames_array                            #
#                                                                              #
##############################################################################*/

std::vector<std::string> get_ParameterNames_array(char** names, int num_names) {
    std::vector<std::string> result;
    result.reserve(num_names);

    for (int i = 0; i < num_names; ++i) {
        if (names[i]) {
            result.emplace_back(names[i]);
        } 
        else {
            result.emplace_back(""); // Handle null pointers
        }
    }

    return result;
}

/*##############################################################################
#                                                                              #
#                             SetParameterValue                                #
#                                                                              #
##############################################################################*/

void SetParameterValue(OPTIMIZATION_PARAMETERS *ParameterData, int index, double value) {
    if (index >= 0 && index <= ParameterData->NumberOfParameters()) {
        ParameterData->ParameterValues(index) = value;
    }
}

#endif

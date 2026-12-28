#include "../../src/vsp_aero/Solver/VSP_Edge.H"
#include <algorithm>
#include <cmath>
#include <cstdio>

using namespace VSPAERO_SOLVER;

static int check(VSP_NODE& a, VSP_NODE& b)
{
    VSP_EDGE edge;
    edge.Setup(a, b);
    edge.SetMachNumber(0.15);
    edge.Gamma() = 71.84826235619977;
    edge.CoreWidth() = 0.;
    edge.SetTolerance(1.e-5);
    double target[] = {(a.x()+b.x())/2., (a.y()+b.y())/2., (a.z()+b.z())/2.};
    double q[3] = {};
    edge.InducedVelocity(target, q);
    for (double value : q) if (value != 0.) return 1;

    // Compare target derivatives with centered finite differences.
    // Moving both endpoints with it must preserve the zero velocity.
    for (int j = 0; j < 3; ++j) {
        double direction[3] = {}, grad[3] = {}, plus[3] = {}, minus[3] = {};
        direction[j] = 1.;
        for (int i = 0; i < 3; ++i) edge.dXYZ1()[i] = edge.dXYZ2()[i] = 0.;
        edge.dInducedVelocity_dMesh(target, direction, grad);
        const double step = 1.e-8;
        const double saved = target[j];
        target[j] = saved + step;
        edge.InducedVelocity(target, plus);
        target[j] = saved - step;
        edge.InducedVelocity(target, minus);
        target[j] = saved;
        for (int i = 0; i < 3; ++i) {
            double fd = (plus[i]-minus[i])/(2.*step);
            if (!std::isfinite(fd) || !std::isfinite(grad[i]) ||
                std::abs(fd-grad[i]) > 1.e-5*std::max(1.,std::abs(fd))) return 2;
        }
        edge.dXYZ1()[j] = edge.dXYZ2()[j] = 1.;
        edge.dInducedVelocity_dMesh(target, direction, grad);
        for (double value : grad) if (!std::isfinite(value) || std::abs(value) > 0.001) return 3;
    }
    return 0;
}

int main()
{
    // Edge 282-283 from the thick parity wing.
    VSP_NODE a, b;
    a.x() = 1.094088092; a.y() = -3.995643298; a.z() = 0.1803482751;
    b.x() = 1.071918604; b.y() = -3.994883439; b.z() = 0.2023734913;
    int result = check(a,b);
    if (!result) result = check(b,a);
    if (result) std::printf("Midpoint check failed at stage %d\n", result);
    return result;
}

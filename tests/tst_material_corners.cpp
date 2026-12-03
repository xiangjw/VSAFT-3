// Calls the solver's BulidNodMatMat_3D on a small structured grid with several
// multi-layer materials and checks that each material's 8 nodes are its box corners.
#include <cstdio>
#include <vector>

// z comes last so the old (x, y, nnode) routine ignores it and fails on the assertions.
extern "C" void bulidnodmatmat_3d(long long* nmat, long long* nodMatMat, long long* nelem,
                                  long long* nodMat, double* x, double* y, long long* nnode,
                                  double* z);

int main()
{
    const int nx = 4, ny = 4, nz = 3;
    long long nnode = (nx + 1) * (ny + 1) * (nz + 1), nelem = nx * ny * nz, nmat = 4;
    std::vector<double> x(nnode), y(nnode), z(nnode);
    auto id = [&](int i, int j, int k) { return i + (nx + 1) * j + (nx + 1) * (ny + 1) * k; };
    for (int k = 0; k <= nz; ++k)
        for (int j = 0; j <= ny; ++j)
            for (int i = 0; i <= nx; ++i) {
                x[id(i, j, k)] = i; y[id(i, j, k)] = j; z[id(i, j, k)] = k;
            }

    std::vector<long long> nodMat(nelem * 9), nodMatMat(nmat * 9, 0);
    int e = 0;
    for (int k = 0; k < nz; ++k)
        for (int j = 0; j < ny; ++j)
            for (int i = 0; i < nx; ++i, ++e) {
                const int n[8] = {id(i, j, k),     id(i + 1, j, k),     id(i + 1, j, k + 1),     id(i, j, k + 1),
                                  id(i, j + 1, k), id(i + 1, j + 1, k), id(i + 1, j + 1, k + 1), id(i, j + 1, k + 1)};
                for (int q = 0; q < 8; ++q) nodMat[q * nelem + e] = n[q] + 1;
                nodMat[8 * nelem + e] = 1 + (i >= 2) + 2 * (k >= 1);
            }

    bulidnodmatmat_3d(&nmat, nodMatMat.data(), &nelem, nodMat.data(), x.data(), y.data(), &nnode, z.data());

    // Material m spans x in [x0,x1], y in [0,4], z in [z0,z1]; slots follow the element node order.
    int bad = 0;
    for (int m = 0; m < nmat; ++m) {
        const int x0 = (m % 2) * 2, x1 = x0 + 2, z0 = m >= 2 ? 1 : 0, z1 = m >= 2 ? 3 : 1;
        const int want[8][3] = {{x0, 0, z0}, {x1, 0, z0}, {x1, 0, z1}, {x0, 0, z1},
                                {x0, 4, z0}, {x1, 4, z0}, {x1, 4, z1}, {x0, 4, z1}};
        for (int s = 0; s < 8; ++s) {
            long long node = nodMatMat[s * nmat + m] - 1;
            if (node < 0 || x[node] != want[s][0] || y[node] != want[s][1] || z[node] != want[s][2]) {
                std::printf("material %d slot %d: want (%d,%d,%d)\n", m + 1, s + 1,
                            want[s][0], want[s][1], want[s][2]);
                ++bad;
            }
        }
    }
    std::printf("%d wrong corners\n", bad);
    return bad != 0;
}

// The State Variable Fields result (O-Plot-Stress#.dat) of a 3D model must mark wells
// with 3D geometry at the well's x and y. 2D markers (no Z) land at the origin in Tecplot.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

extern "C" void well_tecplot_state(long long* modDims23, long long* nelsrc, long long* nsourc,
                                   long long* nodhead, long long* nhead, double* x, double* y,
                                   double* z, long long* nnode, long long* idhead, long long* ids,
                                   long long* fileId);

static std::string markers(long long dims)
{
    namespace fs = std::filesystem;
    // The solver leaves the unit open, so each case gets its own directory.
    const fs::path dir = fs::temp_directory_path() / "tst_well_markers_3d" / std::to_string(dims);
    fs::remove_all(dir);
    fs::create_directories(dir);
    fs::current_path(dir);

    // 2 x 2 x 2 nodes over [0,10]^3; the pumping well is node 8 (10,10,10),
    // the monitoring well node 2 (10,0,0).
    double x[8] = {0, 10, 0, 10, 0, 10, 0, 10};
    double y[8] = {0, 0, 10, 10, 0, 0, 10, 10};
    double z[8] = {0, 0, 0, 0, 10, 10, 10, 10};
    long long nelsrc = 8, nsourc = 1, nodhead = 2, nhead = 1, nnode = 8, idhead = 1, ids = 1;
    long long unit = 70 + dims;  // a unit stays open in its first directory
    well_tecplot_state(&dims, &nelsrc, &nsourc, &nodhead, &nhead, x, y, z, &nnode, &idhead,
                       &ids, &unit);

    std::ifstream in("fort." + std::to_string(unit));
    std::stringstream text;
    text << in.rdbuf();
    return text.str();
}

int main()
{
    int failures = 0;
    const std::string three = markers(3);
    const bool line3d = three.find("line3D") != std::string::npos &&
                        three.find("CS=GRID3D") != std::string::npos;
    const bool no2d = three.find("T=circle") == std::string::npos &&
                      three.find("T=square") == std::string::npos;
    std::printf("3D: line3D markers %s, 2D markers %s\n", line3d ? "yes" : "no  FAIL",
                no2d ? "absent" : "present  FAIL");
    failures += !line3d + !no2d;

    const std::string two = markers(2);
    const bool square = two.find("T=square") != std::string::npos;
    std::printf("2D: square marker %s\n", square ? "yes" : "no  FAIL");
    failures += !square;
    return failures != 0;
}

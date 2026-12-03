// Calls the solver's printout_FwdObs_for_inverse for a flow-only run (kprob 2) with
// total head output. The solver allocates obvconc as (1,1) there, so the
// cross-correlation row must hold the head series only, not count concentrations.
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

extern "C" void printout_fwdobs_for_inverse(long long* nhead, long long* kfltyp, long long* ihead,
                                            long long* count, long long* nodhead, double* obvtime,
                                            double* pressure, double* total, double* fx, double* fy,
                                            double* moisture, double* conc, long long* nnode,
                                            char* names, long long* kct, long long* kprob,
                                            size_t namesLen);

int main()
{
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "tst_fwdobs_inverse";
    fs::remove_all(dir);
    fs::create_directories(dir);
    fs::current_path(dir);

    long long nhead = 1, kfltyp = 1, ihead = 1, count = 3, nnode = 10, kct = 1, kprob = 2;
    long long nodhead = 7;
    double time[3] = {1, 2, 3}, head[3] = {101, 102, 103}, zero[3] = {};
    // Only conc[0] is the solver's (1,1) array; the rest marks values read past it.
    double conc[3] = {0, 777, 777};
    char names[40];
    std::snprintf(names, sizeof names, "%-39s", "Well1");
    printout_fwdobs_for_inverse(&nhead, &kfltyp, &ihead, &count, &nodhead, time, head, head,
                                zero, zero, zero, conc, &nnode, names, &kct, &kprob, 40);

    std::ifstream in("file_for_cross_correlation.dat");
    std::string line;
    std::getline(in, line);  // times
    std::getline(in, line);  // node, then values
    std::istringstream row(line);
    int values = -1;
    for (std::string tok; row >> tok;) ++values;
    std::printf("row has %d values, want %lld\n", values, count);
    return values != count;
}

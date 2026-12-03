// Calls the solver's printout_FwdObs_for_inverse for every kprob x ihead and checks the
// cross-correlation row: heads only for flow (the solver allocates obvconc as (1,1) there,
// so it must not be read), heads then concentrations for transport.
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

// Returns the number of values after the node number in the first well row.
static int crossCorrelationValues(long long kprob, long long ihead, long long count)
{
    namespace fs = std::filesystem;
    // One directory per case: the solver leaves unit 54 (fort.54) open, so it cannot be removed.
    const fs::path dir = fs::temp_directory_path() / "tst_fwdobs_inverse" /
                         (std::to_string(kprob) + "_" + std::to_string(ihead));
    fs::remove_all(dir);
    fs::create_directories(dir);
    fs::current_path(dir);

    long long nhead = 1, kfltyp = 1, kct = 1, nnode = 10;
    long long nodhead = 7;
    double time[3] = {1, 2, 3}, head[3] = {101, 102, 103}, zero[3] = {};
    // Flow: only conc[0] is the solver's (1,1) array; the rest marks values read past it.
    double flowConc[3] = {0, 777, 777};
    double transportConc[3] = {5, 6, 7};
    double* conc = kprob >= 3 ? transportConc : flowConc;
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
    return values;
}

int main()
{
    int failures = 0;
    for (long long kprob = 1; kprob <= 4; ++kprob)
        for (long long ihead = 0; ihead <= 1; ++ihead) {
            const long long count = 3;
            const int want = static_cast<int>(kprob >= 3 ? 2 * count : count);
            std::fprintf(stderr, "kprob %lld ihead %lld...\n", kprob, ihead);
            const int got = crossCorrelationValues(kprob, ihead, count);
            std::printf("kprob %lld ihead %lld: row has %d values, want %d%s\n", kprob, ihead, got,
                        want, got == want ? "" : "  FAIL");
            failures += got != want;
        }
    return failures != 0;
}

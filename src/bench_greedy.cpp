// bench_greedy.cpp -- main : benchmark of Member D's 3 greedy algorithms.
// Reads the dataset CSVs (via dataset.hpp) and writes ONE result CSV per algorithm:
//   <prefix>_value.csv   (greedy_value  : highest value first)
//   <prefix>_weight.csv  (greedy_weight : lowest weight first)
//   <prefix>_ratio.csv   (greedy_ratio  : best value/weight ratio first)
//
// Usage: ./bench_greedy [--data data] [--prefix results_greedy]
//                       [--per-family 3] [--reps 10] [--sizes 10,20,50,...]

#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "bench.hpp"
#include "common.hpp"
#include "dataset.hpp"

// Defined in greedy_fractional.cpp
ResultFrac greedyHighestValue(const std::vector<long long>&, const std::vector<long long>&, long long);
ResultFrac greedyLowestWeight(const std::vector<long long>&, const std::vector<long long>&, long long);
ResultFrac greedyBestRatio(const std::vector<long long>&, const std::vector<long long>&, long long);

// Defined in greedy_verify.cpp
bool isFeasibleFrac(const std::vector<long long>&, const std::vector<long long>&, long long, const ResultFrac&);
bool isOptimalByDuality(const std::vector<long long>&, const std::vector<long long>&, long long, const ResultFrac&, double relTol = 1e-9);

namespace {

std::vector<int> parseSizes(const std::string& csv) {
    std::vector<int> sizes;
    std::stringstream ss(csv);
    std::string item;
    while (std::getline(ss, item, ',')) {
        if (!item.empty()) sizes.push_back(std::stoi(item));
    }
    return sizes;
}

}  // namespace

int main(int argc, char** argv) {
    std::string dataRoot = "data";
    std::string prefix = "results_greedy";
    int perFamily = 3;
    int reps = 10;
    std::vector<int> sizes = {10, 20, 30, 50, 75, 100, 150, 250, 400, 650, 1000};

    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto nextVal = [&]() -> std::string {
            if (i + 1 >= argc) {
                std::cerr << "Missing argument after " << arg << "\n";
                std::exit(2);
            }
            return argv[++i];
        };

        if (arg == "--data") dataRoot = nextVal();
        else if (arg == "--prefix") prefix = nextVal();
        else if (arg == "--per-family") perFamily = std::stoi(nextVal());
        else if (arg == "--reps") reps = std::stoi(nextVal());
        else if (arg == "--sizes") sizes = parseSizes(nextVal());
        else {
            std::cerr << "Unknown option: " << arg << "\n";
            return 2;
        }
    }

    const std::string csvValue = prefix + "_value.csv";
    const std::string csvWeight = prefix + "_weight.csv";
    const std::string csvRatio = prefix + "_ratio.csv";

    // Start from clean files so re-running does not duplicate rows.
    std::remove(csvValue.c_str());
    std::remove(csvWeight.c_str());
    std::remove(csvRatio.c_str());

    volatile double sink = 0.0;
    int totalRows = 0;
    int checkFailures = 0;

    for (int n : sizes) {
        std::vector<Instance> instances;
        try {
            instances = loadSample(dataRoot, n, perFamily);
        } catch (const std::exception& e) {
            std::cerr << "[skip] n=" << n << ": " << e.what() << "\n";
            continue;
        }

        for (const auto& inst : instances) {
            const int actualN =
                inst.n > 0 ? inst.n : static_cast<int>(inst.weights.size());

            auto runOne = [&](const char* algoName, const std::string& outCsv,
                              bool checkOptimal, auto&& fn) {
                // One run for the result value + correctness checks (not timed).
                ResultFrac res = fn(inst.weights, inst.values, inst.capacity);

                if (!isFeasibleFrac(inst.weights, inst.values, inst.capacity, res)) {
                    std::cerr << "[WARN] " << algoName << " infeasible on "
                              << inst.id << "\n";
                    ++checkFailures;
                }
                if (checkOptimal &&
                    !isOptimalByDuality(inst.weights, inst.values, inst.capacity, res)) {
                    std::cerr << "[WARN] " << algoName << " not optimal on "
                              << inst.id << "\n";
                    ++checkFailures;
                }

                // Timed repetitions.
                double totalMs = 0.0;
                for (int r = 0; r < reps; ++r) {
                    ResultFrac tmp;
                    totalMs += timeMs([&]() {
                        tmp = fn(inst.weights, inst.values, inst.capacity);
                    });
                    sink = sink + tmp.value;
                }
                const double avgMs = totalMs / static_cast<double>(reps);

                BenchRow row{
                    algoName,
                    inst.id,
                    inst.family,
                    actualN,
                    inst.capacity,
                    avgMs,
                    res.value,
                    false,
                    peakMemoryKB()
                };
                appendRow(outCsv, row);
                ++totalRows;
            };

            runOne("greedy_value",  csvValue,  false, greedyHighestValue);
            runOne("greedy_weight", csvWeight, false, greedyLowestWeight);
            runOne("greedy_ratio",  csvRatio,  true,  greedyBestRatio);
        }
    }

    std::cout << "Termine : " << totalRows << " lignes ecrites dans\n  "
              << csvValue << "\n  " << csvWeight << "\n  " << csvRatio << "\n";
    if (checkFailures > 0)
        std::cout << "Attention : " << checkFailures << " verification(s) echouee(s).\n";
    (void)sink;
    return 0;
}

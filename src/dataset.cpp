// dataset.cpp -- implementation of loadSample() declared in dataset.hpp
//
// Expected layout (either of the two works):
//   <dataRoot>/knapsack_n0010/instances_n0010.csv  +  items_n0010.csv
//   <dataRoot>/instances_n0010.csv                 +  items_n0010.csv
//
// instances_nXXXX.csv : instance_id,family,n,replicate,capacity
// items_nXXXX.csv     : instance_id,item_index,weight,profit
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

#include "common.hpp"
#include "dataset.hpp"

namespace {

std::vector<std::string> splitCsv(const std::string& line) {
    std::vector<std::string> out;
    std::string cell;
    std::stringstream ss(line);
    while (std::getline(ss, cell, ',')) {
        if (!cell.empty() && cell.back() == '\r') cell.pop_back();
        out.push_back(cell);
    }
    return out;
}

bool fileExists(const std::string& path) {
    std::ifstream f(path);
    return f.good();
}

std::string pad4(int n) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%04d", n);
    return buf;
}

}  // namespace

std::vector<Instance> loadSample(const std::string& dataRoot, int n, int perFamily) {
    const std::string tag = "n" + pad4(n);
    const std::string instName = "instances_" + tag + ".csv";
    const std::string itemName = "items_" + tag + ".csv";

    const std::string dirA = dataRoot + "/knapsack_" + tag + "/";
    const std::string dirB = dataRoot + "/";

    std::string dir;
    if (fileExists(dirA + instName)) dir = dirA;
    else if (fileExists(dirB + instName)) dir = dirB;
    else throw std::runtime_error("file not found: " + dirA + instName);

    // 1) Instances: keep replicates 1..perFamily of every family.
    std::vector<Instance> out;
    std::unordered_map<std::string, size_t> indexById;

    {
        std::ifstream f(dir + instName);
        if (!f) throw std::runtime_error("cannot open " + dir + instName);
        std::string line;
        std::getline(f, line);  // header
        while (std::getline(f, line)) {
            if (line.empty() || line == "\r") continue;
            const auto c = splitCsv(line);
            if (c.size() < 5) continue;
            const int replicate = std::stoi(c[3]);
            if (replicate < 1 || replicate > perFamily) continue;

            Instance inst;
            inst.id = c[0];
            inst.family = c[1];
            inst.n = std::stoi(c[2]);
            inst.capacity = std::stoll(c[4]);
            indexById[inst.id] = out.size();
            out.push_back(std::move(inst));
        }
    }

    // 2) Items: streamed line by line, only selected instances are stored.
    {
        std::ifstream f(dir + itemName);
        if (!f) throw std::runtime_error("cannot open " + dir + itemName);
        std::string line;
        std::getline(f, line);  // header
        while (std::getline(f, line)) {
            if (line.empty() || line == "\r") continue;
            const auto c = splitCsv(line);
            if (c.size() < 4) continue;
            const auto it = indexById.find(c[0]);
            if (it == indexById.end()) continue;
            Instance& inst = out[it->second];
            inst.weights.push_back(std::stoll(c[2]));
            inst.values.push_back(std::stoll(c[3]));
        }
    }

    return out;
}

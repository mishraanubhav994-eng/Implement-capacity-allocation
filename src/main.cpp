// SWYNEX Task 03: allocate shipments to vehicles without exceeding capacity.
#include <cctype>
#include <fstream>
#include <iostream>
#include <queue>
#include <set>
#include <string>
#include <vector>

struct Shipment {
    std::string id, zone, priority;
    int weight, limit; // limit = vehicle_capacity field of the row
    int rank;
    std::size_t seq;
};

struct Vehicle {
    std::string id, zone;
    int capacity, load;
};

struct ServedLater { // high before medium before low, FIFO on ties
    bool operator()(const Shipment& a, const Shipment& b) const {
        if (a.rank != b.rank) return a.rank < b.rank;
        return a.seq > b.seq;
    }
};

const std::string SHIP_HEADER = "shipment_id,zone,weight,priority,vehicle_capacity";
const std::string VEH_HEADER = "vehicle_id,zone,capacity";

static std::vector<std::string> split(const std::string& line) {
    std::vector<std::string> out;
    std::size_t start = 0, pos;
    while ((pos = line.find(',', start)) != std::string::npos) {
        out.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }
    out.push_back(line.substr(start));
    return out;
}

static bool parsePositive(const std::string& s, int& value) {
    if (s.empty() || s.size() > 7) return false;
    for (unsigned char c : s)
        if (!std::isdigit(c)) return false;
    value = std::stoi(s);
    return value > 0 && value <= 1000000;
}

static bool hasEmpty(const std::vector<std::string>& f) {
    for (const auto& x : f)
        if (x.empty()) return true;
    return false;
}

static bool readLine(std::ifstream& in, std::string& line) {
    if (!std::getline(in, line)) return false;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return true;
}

static bool openCsv(std::ifstream& in, const std::string& path, const std::string& header) {
    in.open(path);
    std::string line;
    if (!in) std::cerr << "ERROR: cannot open file: " << path << "\n";
    else if (!readLine(in, line)) std::cerr << "ERROR: file is empty: " << path << "\n";
    else if (line != header) std::cerr << "ERROR: invalid header in " << path << ", expected: " << header << "\n";
    else return true;
    return false;
}

// A bad fleet file stops the run: allocating against a partial fleet would mislead.
static bool loadVehicles(const std::string& path, std::vector<Vehicle>& fleet) {
    std::ifstream in;
    if (!openCsv(in, path, VEH_HEADER)) return false;
    std::set<std::string> seen;
    std::string line;
    std::size_t lineNo = 1;
    while (readLine(in, line)) {
        ++lineNo;
        if (line.empty()) continue;
        const auto f = split(line);
        Vehicle v{};
        if (f.size() != 3 || hasEmpty(f) || !parsePositive(f[2], v.capacity) || !seen.insert(f[0]).second) {
            std::cerr << "ERROR: invalid vehicle at line " << lineNo << "\n";
            return false;
        }
        v.id = f[0];
        v.zone = f[1];
        fleet.push_back(v);
    }
    if (fleet.empty()) std::cerr << "ERROR: no vehicles in " << path << "\n";
    return !fleet.empty();
}

static std::string parseShipment(const std::string& line, Shipment& s) {
    const auto f = split(line);
    if (f.size() != 5) return "expected 5 fields";
    if (hasEmpty(f)) return "missing value";
    s.id = f[0];
    s.zone = f[1];
    s.priority = f[3];
    if (s.priority == "high") s.rank = 3;
    else if (s.priority == "medium") s.rank = 2;
    else if (s.priority == "low") s.rank = 1;
    else return "unknown priority";
    if (!parsePositive(f[2], s.weight)) return "weight must be a positive integer";
    if (!parsePositive(f[4], s.limit)) return "vehicle_capacity must be a positive integer";
    if (s.weight > s.limit) return "weight exceeds vehicle_capacity";
    return "";
}

int main(int argc, char* argv[]) {
    if (argc != 4) {
        std::cerr << "Usage: " << argv[0] << " <shipments.csv> <vehicles.csv> <output_dir>\n";
        return 1;
    }
    std::vector<Vehicle> fleet;
    std::ifstream in;
    if (!openCsv(in, argv[1], SHIP_HEADER) || !loadVehicles(argv[2], fleet)) return 1;

    std::priority_queue<Shipment, std::vector<Shipment>, ServedLater> pq;
    std::set<std::string> seen;
    std::vector<std::string> unallocated; // CSV rows
    std::string line;
    std::size_t lineNo = 1, rejected = 0;
    while (readLine(in, line)) {
        ++lineNo;
        if (line.empty()) continue;
        Shipment s{};
        std::string reason = parseShipment(line, s);
        if (reason.empty() && !seen.insert(s.id).second) reason = "duplicate shipment_id";
        if (!reason.empty()) {
            const auto f = split(line);
            std::cerr << "REJECTED line " << lineNo << ": " << reason << "\n";
            unallocated.push_back(f[0] + ",line " + std::to_string(lineNo) + ",invalid: " + reason);
            ++rejected;
            continue;
        }
        s.seq = lineNo;
        pq.push(s);
    }
    if (pq.empty() && rejected == 0) {
        std::cerr << "ERROR: no shipments in input\n";
        return 1;
    }

    const std::string dir = argv[3];
    std::ofstream alloc(dir + "/allocations.csv");
    std::ofstream un(dir + "/unallocated.csv");
    std::ofstream sum(dir + "/vehicle_summary.csv");
    if (!alloc || !un || !sum) {
        std::cerr << "ERROR: cannot write to output directory: " << dir << "\n";
        return 1;
    }

    alloc << "shipment_id,vehicle_id,zone,weight,priority\n";
    std::size_t allocated = 0;
    while (!pq.empty()) {
        const Shipment s = pq.top();
        pq.pop();
        bool zoneFound = false, fitsEmpty = false, placed = false;
        for (auto& v : fleet) { // first fit, in fleet file order
            if (v.zone != s.zone) continue;
            zoneFound = true;
            if (s.weight <= v.capacity) fitsEmpty = true;
            if (s.weight <= v.capacity - v.load) {
                v.load += s.weight;
                alloc << s.id << ',' << v.id << ',' << s.zone << ',' << s.weight << ',' << s.priority << '\n';
                ++allocated;
                placed = true;
                break;
            }
        }
        if (!placed) {
            const char* reason = !zoneFound ? "no vehicle in zone"
                                 : !fitsEmpty ? "heavier than any vehicle in zone"
                                              : "insufficient remaining capacity";
            unallocated.push_back(s.id + ",line " + std::to_string(s.seq) + "," + reason);
        }
    }

    un << "shipment_id,input_line,reason\n";
    for (const auto& row : unallocated) un << row << '\n';
    sum << "vehicle_id,zone,capacity,load,remaining\n";
    for (const auto& v : fleet)
        sum << v.id << ',' << v.zone << ',' << v.capacity << ',' << v.load << ',' << v.capacity - v.load << '\n';

    std::cout << "Allocated: " << allocated << ", Unallocated: " << unallocated.size()
              << " (invalid rows: " << rejected << ")\n";
    return rejected ? 2 : 0;
}

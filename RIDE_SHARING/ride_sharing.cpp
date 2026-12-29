
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <queue>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

using std::cerr;
using std::cin;
using std::cout;
using std::string;
using std::vector;
namespace fs = std::filesystem;


//  Small utilities (string helpers, money formatting, timestamps, safe input)

namespace util {

string trim(const string& s) {
    size_t b = 0, e = s.size();
    while (b < e && std::isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

string toLower(string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Commas would corrupt our CSV files, so they are replaced with spaces.
string sanitize(string s) {
    std::replace(s.begin(), s.end(), ',', ' ');
    std::replace(s.begin(), s.end(), '\n', ' ');
    std::replace(s.begin(), s.end(), '\r', ' ');
    return trim(s);
}

vector<string> splitCsv(const string& line) {
    vector<string> out;
    std::stringstream ss(line);
    string field;
    while (std::getline(ss, field, ',')) out.push_back(trim(field));
    if (!line.empty() && line.back() == ',') out.push_back("");
    return out;
}

string money(double v) {
    std::ostringstream os;
    os << '$' << std::fixed << std::setprecision(2) << v;
    return os.str();
}

double round2(double v) { return std::round(v * 100.0) / 100.0; }

string currentTimestamp() {
    std::time_t t = std::time(nullptr);
    std::tm tmv{};
#ifdef _WIN32
    localtime_s(&tmv, &t);
#else
    localtime_r(&t, &tmv);
#endif
    char buf[32];
    std::strftime(buf, sizeof buf, "%Y-%m-%d %H:%M:%S", &tmv);
    return buf;
}

// Strict numeric parsing: the whole string must be consumed.
bool parseInt(const string& s, int& out) {
    try {
        size_t pos = 0;
        long v = std::stol(s, &pos);
        if (pos != s.size() || v < -2000000000L || v > 2000000000L) return false;
        out = static_cast<int>(v);
        return true;
    } catch (...) { return false; }
}

bool parseDouble(const string& s, double& out) {
    try {
        size_t pos = 0;
        double v = std::stod(s, &pos);
        if (pos != s.size() || !std::isfinite(v)) return false;
        out = v;
        return true;
    } catch (...) { return false; }
}

bool isDigitsOnly(const string& s) {
    return !s.empty() && std::all_of(s.begin(), s.end(),
        [](unsigned char c) { return std::isdigit(c) != 0; });
}

// Thrown when stdin is closed (Ctrl-D / end of piped input) so we can save & exit.
struct InputClosed {};

string readLine(const string& prompt) {
    cout << prompt << std::flush;
    string s;
    if (!std::getline(cin, s)) throw InputClosed{};
    return trim(s);
}

string readNonEmpty(const string& prompt) {
    while (true) {
        string s = sanitize(readLine(prompt));
        if (!s.empty()) return s;
        cout << "  ! Input cannot be empty.\n";
    }
}

// Maps a place name to a stable coordinate (0-20, i.e. a ~20 km city area) so passengers only need to type names.
// Same name (ignoring case) always gives the same coordinate. Replace with a real map lookup if available.
int locationToCoordinate(const string& name) {
    unsigned int h = 2166136261u;  // FNV-1a hash
    for (unsigned char c : toLower(name)) { h ^= c; h *= 16777619u; }
    return static_cast<int>(h % 21u);
}

int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        int v;
        if (parseInt(readLine(prompt), v) && v >= lo && v <= hi) return v;
        cout << "  ! Please enter a whole number between " << lo << " and " << hi << ".\n";
    }
}

double readDouble(const string& prompt, double lo, double hi) {
    while (true) {
        double v;
        if (parseDouble(readLine(prompt), v) && v >= lo && v <= hi) return v;
        cout << "  ! Please enter a number between " << lo << " and " << hi << ".\n";
    }
}

bool readYesNo(const string& prompt) {
    while (true) {
        string s = toLower(readLine(prompt + " (y/n): "));
        if (s == "y" || s == "yes") return true;
        if (s == "n" || s == "no") return false;
        cout << "  ! Please answer y or n.\n";
    }
}

string readPhone(const string& prompt) {
    while (true) {
        string s = readLine(prompt);
        if (isDigitsOnly(s) && s.size() >= 7 && s.size() <= 15) return s;
        cout << "  ! Phone must be 7-15 digits (numbers only).\n";
    }
}


template <class Writer>
bool writeFileAtomically(const string& path, Writer writer) {
    const string tmp = path + ".tmp";
    {
        std::ofstream out(tmp, std::ios::trunc);
        if (!out) { cerr << "  ! Error: cannot open '" << tmp << "' for writing.\n"; return false; }
        writer(out);
        out.flush();
        if (!out) { cerr << "  ! Error: write failed for '" << tmp << "'.\n"; return false; }
    }
    std::error_code ec;
    fs::rename(tmp, path, ec);
    if (ec) { cerr << "  ! Error: cannot replace '" << path << "': " << ec.message() << "\n"; return false; }
    return true;
}

}  


//  Vehicle  +  fixed configuration stored in a std::vector

class Vehicle {
    string type_;
    int capacity_;
    double farePerKm_;
public:
    Vehicle(string type, int capacity, double farePerKm)
        : type_(std::move(type)), capacity_(capacity), farePerKm_(farePerKm) {}
    const string& getType() const { return type_; }
    int getCapacity() const { return capacity_; }
    double getFarePerKm() const { return farePerKm_; }
};

// Fixed configuration data (Array/Vector requirement).
const vector<Vehicle>& vehicleCatalog() {
    static const vector<Vehicle> catalog = {
        {"Bike", 1, 50.0}, {"Auto", 3, 70.0}, {"Sedan", 4, 90.0}, {"SUV", 6, 120.0}};
    return catalog;
}

// Case-insensitive lookup; returns nullptr when the type is unknown.
const Vehicle* findVehicle(const string& type) {
    const string key = util::toLower(type);
    for (const Vehicle& v : vehicleCatalog())
        if (util::toLower(v.getType()) == key) return &v;
    return nullptr;
}

// Lets the user pick a vehicle type from a numbered list.
const Vehicle& chooseVehicle() {
    const auto& cat = vehicleCatalog();
    for (size_t i = 0; i < cat.size(); ++i)
        cout << "   " << (i + 1) << ". " << std::left << std::setw(6) << cat[i].getType()
             << " seats " << cat[i].getCapacity() << ", " << util::money(cat[i].getFarePerKm()) << "/km\n";
    int c = util::readInt("  Choose vehicle (1-" + std::to_string(cat.size()) + "): ", 1, static_cast<int>(cat.size()));
    return cat[static_cast<size_t>(c - 1)];
}


//  Ride

class Ride {
public:
    string id, passengerId, driverId, pickupLocation, dropLocation;
    double distance = 0.0, fare = 0.0;
    string status = "Requested";  // Requested -> Accepted -> Completed

    Ride() = default;
    Ride(string id_, string pid, string pickup, string drop, double dist)
        : id(std::move(id_)), passengerId(std::move(pid)), pickupLocation(std::move(pickup)),
          dropLocation(std::move(drop)), distance(dist) {}

    // fare = distance * rate per km (rounded to cents). Stores and returns it.
    double calculateFare(double dist, double farePerKm) {
        distance = dist;
        fare = util::round2(dist * farePerKm);
        return fare;
    }

    // Only forward transitions are allowed: Requested -> Accepted -> Completed.
    bool updateStatus(const string& newStatus) {
        auto rank = [](const string& s) {
            return s == "Requested" ? 0 : s == "Accepted" ? 1 : s == "Completed" ? 2 : -1;
        };
        int cur = rank(status), nxt = rank(newStatus);
        if (nxt < 0 || nxt != cur + 1) return false;
        status = newStatus;
        return true;
    }
};


//  User hierarchy

class User {
protected:
    string id_, name_, phone_;
    bool loggedIn_ = false;
public:
    User() = default;
    User(string id, string name, string phone)
        : id_(std::move(id)), name_(std::move(name)), phone_(std::move(phone)) {}
    virtual ~User() = default;

    virtual void login() { loggedIn_ = true; }
    virtual void logout() { loggedIn_ = false; }

    const string& getId() const { return id_; }
    const string& getName() const { return name_; }
    const string& getPhone() const { return phone_; }
    bool isLoggedIn() const { return loggedIn_; }

    virtual string toCsv() const = 0;  // one line for the data file
};

class Driver : public User {
    string vehicleType_;
    double rating_ = 5.0;
    int location_ = 0;
    bool onTrip_ = false;
    static constexpr int kRatingWeight = 10;  // rating is a weighted moving average
public:
    Driver() = default;
    Driver(string id, string name, string phone, string vehicleType, double rating, int location)
        : User(std::move(id), std::move(name), std::move(phone)),
          vehicleType_(std::move(vehicleType)), rating_(rating), location_(location) {}

    const string& getVehicleType() const { return vehicleType_; }
    double getRating() const { return rating_; }
    int getLocation() const { return location_; }

    // "Available" = online (logged in) and not currently on a trip.
    bool isAvailable() const { return loggedIn_ && !onTrip_; }

    void updateLocation(int newLocation) { location_ = newLocation; }

    // Accept a ride: ride becomes "Accepted", driver becomes busy.
    bool acceptRide(Ride& ride) {
        if (!isAvailable() || !ride.updateStatus("Accepted")) return false;
        ride.driverId = id_;
        onTrip_ = true;
        return true;
    }

    // Trip finished: driver is free again at the drop-off coordinate.
    void finishRide(int dropCoordinate) { onTrip_ = false; location_ = dropCoordinate; }

    void applyRating(int stars) {
        rating_ = util::round2((rating_ * kRatingWeight + stars) / (kRatingWeight + 1));
    }

    string toCsv() const override {
        std::ostringstream os;
        os << id_ << ',' << name_ << ',' << phone_ << ',' << vehicleType_ << ','
           << std::fixed << std::setprecision(2) << rating_ << ',' << location_;
        return os.str();
    }
};

class Passenger : public User {
    double walletBalance_ = 0.0;
public:
    Passenger() = default;
    Passenger(string id, string name, string phone, double wallet)
        : User(std::move(id), std::move(name), std::move(phone)), walletBalance_(wallet) {}

    double getWalletBalance() const { return walletBalance_; }
    void addFunds(double amount) { if (amount > 0) walletBalance_ += amount; }
    bool deduct(double amount) {
        if (amount < 0 || amount > walletBalance_ + 1e-9) return false;
        walletBalance_ = std::max(0.0, walletBalance_ - amount);
        return true;
    }

    // Creates a ride request in the "Requested" state (queued by the system).
    Ride requestRide(const string& rideId, const string& pickup, const string& drop, double distance) const {
        return Ride(rideId, id_, pickup, drop, distance);
    }

    // Rates a driver (1-5 stars). Driver is found through the hash table.
    bool rateDriver(const string& driverId, int rating, std::unordered_map<string, Driver>& drivers) {
        if (rating < 1 || rating > 5) return false;
        auto it = drivers.find(driverId);
        if (it == drivers.end()) return false;
        it->second.applyRating(rating);
        return true;
    }

    string toCsv() const override {
        std::ostringstream os;
        os << id_ << ',' << name_ << ',' << phone_ << ',' << std::fixed << std::setprecision(2) << walletBalance_;
        return os.str();
    }
};


//  RideHistory  -  singly linked list (append at tail, O(1))

struct RideNode {
    string id, date, passengerId, driverId;
    int rating = 0;
    double fare = 0.0;
    RideNode* next = nullptr;
};

class RideHistory {
    RideNode* head_ = nullptr;
    RideNode* tail_ = nullptr;
    size_t count_ = 0;
public:
    RideHistory() = default;
    RideHistory(const RideHistory&) = delete;  // owns raw nodes
    RideHistory& operator=(const RideHistory&) = delete;
    ~RideHistory() { clear(); }

    void clear() {
        while (head_) { RideNode* n = head_; head_ = head_->next; delete n; }
        tail_ = nullptr;
        count_ = 0;
    }

    void addRecord(const string& id, const string& date, int rating,
                   const string& passengerId, const string& driverId, double fare) {
        RideNode* n = new RideNode{id, date, passengerId, driverId, rating, fare, nullptr};
        if (tail_) tail_->next = n; else head_ = n;
        tail_ = n;
        ++count_;
    }

    size_t size() const { return count_; }

    // Largest numeric suffix among ride IDs like "R1007" (used to continue numbering).
    int maxIdNumber() const {
        int best = 1000;
        for (const RideNode* n = head_; n; n = n->next) {
            int v;
            if (n->id.size() > 1 && util::parseInt(n->id.substr(1), v)) best = std::max(best, v);
        }
        return best;
    }

    // Prints rides in chronological order; optional filter by passenger.
    void viewHistory(const string& passengerId = "") const {
        cout << "\n  " << std::left << std::setw(8) << "RideID" << std::setw(21) << "Date"
             << std::setw(8) << "Pass." << std::setw(8) << "Driver" << std::setw(9) << "Fare"
             << "Rating\n  " << string(62, '-') << "\n";
        size_t shown = 0;
        for (const RideNode* n = head_; n; n = n->next) {
            if (!passengerId.empty() && n->passengerId != passengerId) continue;
            cout << "  " << std::left << std::setw(8) << n->id << std::setw(21) << n->date
                 << std::setw(8) << n->passengerId << std::setw(8) << n->driverId
                 << std::setw(9) << util::money(n->fare) << n->rating << "/5\n";
            ++shown;
        }
        if (shown == 0) cout << "  (no completed rides)\n";
        else cout << "  " << string(62, '-') << "\n  Total rides shown: " << shown << "\n";
    }

    void write(std::ostream& out) const {
        for (const RideNode* n = head_; n; n = n->next)
            out << n->id << ',' << n->date << ',' << n->rating << ',' << n->passengerId << ','
                << n->driverId << ',' << std::fixed << std::setprecision(2) << n->fare << '\n';
    }

    // Returns false only if the file cannot be opened; malformed lines are skipped.
    bool loadFromFile(const string& path) {
        std::ifstream in(path);
        if (!in) return false;
        clear();
        string line;
        int lineNo = 0;
        while (std::getline(in, line)) {
            ++lineNo;
            if (util::trim(line).empty()) continue;
            auto f = util::splitCsv(line);
            int rating; double fare;
            if (f.size() != 6 || !util::parseInt(f[2], rating) || !util::parseDouble(f[5], fare)) {
                cerr << "  ! " << path << ": skipped malformed line " << lineNo << "\n";
                continue;
            }
            addRecord(f[0], f[1], rating, f[3], f[4], fare);
        }
        return true;
    }
};


//  Priority-queue comparator for driver matching (min-heap behaviour)
//  Top of heap = nearest driver; ties -> higher rating; then smaller ID.

struct DriverPriority {
    int pickup;  // pickup coordinate
    // std::priority_queue keeps the element for which comp() is "never less" on top,
    // so return true when `a` has LOWER priority than `b`.
    bool operator()(const Driver* a, const Driver* b) const {
        int da = std::abs(a->getLocation() - pickup);
        int db = std::abs(b->getLocation() - pickup);
        if (da != db) return da > db;                                 // nearer wins
        if (a->getRating() != b->getRating()) return a->getRating() < b->getRating();  // higher rating wins
        return a->getId() > b->getId();                               // deterministic
    }
};

using DriverHeap = std::priority_queue<Driver*, vector<Driver*>, DriverPriority>;

// ============================================================================
//  RideSharingSystem - owns the data structures, persistence and the UI
// ============================================================================
class RideSharingSystem {
    struct RideRequest { Ride ride; string vehicleType; int pickupCoord; };

    const string kPassengerFile = "passengers.txt";
    const string kDriverFile = "drivers.txt";
    const string kHistoryFile = "ride_history.txt";

    std::unordered_map<string, Passenger> passengers_;  // hash table, O(1) lookup
    std::unordered_map<string, Driver> drivers_;        // hash table, O(1) lookup
    std::queue<RideRequest> requestQueue_;              // FIFO ride requests
    RideHistory history_;                               // linked list
    string currentPassengerId_;                         // "" when nobody is logged in
    int rideCounter_ = 1000;

    // ------------------------------------------------------------ persistence
    bool savePassengers() const {
        return util::writeFileAtomically(kPassengerFile, [&](std::ostream& out) {
            for (const auto& kv : passengers_) out << kv.second.toCsv() << '\n';
        });
    }
    bool saveDrivers() const {
        return util::writeFileAtomically(kDriverFile, [&](std::ostream& out) {
            for (const auto& kv : drivers_) out << kv.second.toCsv() << '\n';
        });
    }
    bool saveHistory() const {
        return util::writeFileAtomically(kHistoryFile, [&](std::ostream& out) { history_.write(out); });
    }
    bool saveAll() const {
        bool a = savePassengers(), b = saveDrivers(), c = saveHistory();
        return a && b && c;
    }

    void seedPassengers() {
        passengers_.emplace("P101", Passenger("P101", "Alice Smith", "9876543210", 150.00));
        passengers_.emplace("P102", Passenger("P102", "Bob Jones", "9876543211", 200.00));
        passengers_.emplace("P103", Passenger("P103", "Charlie Brown", "9876543212", 85.50));
    }
    void seedDrivers() {
        auto add = [&](const char* id, const char* n, const char* ph, const char* v, double r, int loc) {
            drivers_.emplace(id, Driver(id, n, ph, v, r, loc));
        };
        add("D201", "David Miller", "9123456780", "Sedan", 4.8, 3);
        add("D202", "Emma Watson", "9123456781", "Bike", 4.9, 1);
        add("D203", "Frank Castle", "9123456782", "SUV", 4.5, 5);
        add("D204", "Grace Hopper", "9123456783", "Auto", 4.7, 2);
        add("D205", "Hank Shrader", "9123456784", "Sedan", 4.2, 2);
    }

    void loadPassengers() {
        std::ifstream in(kPassengerFile);
        if (!in) {  // first run: create seed data
            cout << "  First run: creating " << kPassengerFile << " with seed data.\n";
            seedPassengers();
            savePassengers();
            return;
        }
        string line; int lineNo = 0;
        while (std::getline(in, line)) {
            ++lineNo;
            if (util::trim(line).empty()) continue;
            auto f = util::splitCsv(line);
            double bal;
            if (f.size() != 4 || f[0].empty() || !util::parseDouble(f[3], bal) || bal < 0 ||
                passengers_.count(f[0])) {
                cerr << "  ! " << kPassengerFile << ": skipped bad/duplicate line " << lineNo << "\n";
                continue;
            }
            passengers_.emplace(f[0], Passenger(f[0], f[1], f[2], bal));
        }
    }

    void loadDrivers() {
        std::ifstream in(kDriverFile);
        if (!in) {
            cout << "  First run: creating " << kDriverFile << " with seed data.\n";
            seedDrivers();
            for (auto& kv : drivers_) kv.second.login();
            saveDrivers();
            return;
        }
        string line; int lineNo = 0;
        while (std::getline(in, line)) {
            ++lineNo;
            if (util::trim(line).empty()) continue;
            auto f = util::splitCsv(line);
            double rating; int loc;
            const Vehicle* v = f.size() == 6 ? findVehicle(f[3]) : nullptr;
            if (!v || f[0].empty() || !util::parseDouble(f[4], rating) || rating < 0 || rating > 5 ||
                !util::parseInt(f[5], loc) || drivers_.count(f[0])) {
                cerr << "  ! " << kDriverFile << ": skipped bad/duplicate line " << lineNo << "\n";
                continue;
            }
            drivers_.emplace(f[0], Driver(f[0], f[1], f[2], v->getType(), rating, loc));
        }
        for (auto& kv : drivers_) kv.second.login();  // all drivers start online
    }

    void loadAll() {
        loadPassengers();
        loadDrivers();
        if (!history_.loadFromFile(kHistoryFile)) {
            cout << "  First run: creating empty " << kHistoryFile << ".\n";
            saveHistory();
        }
        // Drivers loaded from the seed branch are already logged in; make sure of it:
        for (auto& kv : drivers_) if (!kv.second.isLoggedIn()) kv.second.login();
        rideCounter_ = history_.maxIdNumber();
    }

    // ------------------------------------------------------------ helpers
    template <class Map>
    static string nextId(const Map& m, char prefix, int start) {
        int best = start - 1;
        for (const auto& kv : m) {
            int v;
            if (kv.first.size() > 1 && kv.first[0] == prefix && util::parseInt(kv.first.substr(1), v))
                best = std::max(best, v);
        }
        return string(1, prefix) + std::to_string(best + 1);
    }

    Passenger* currentPassenger() {
        if (currentPassengerId_.empty()) return nullptr;
        auto it = passengers_.find(currentPassengerId_);
        return it == passengers_.end() ? nullptr : &it->second;
    }

    static void line() { cout << string(64, '=') << "\n"; }

    // ------------------------------------------------------------ menu 1
    void passengerMenu() {
        while (true) {
            line();
            cout << " PASSENGER MENU";
            if (Passenger* p = currentPassenger()) cout << "   [logged in: " << p->getName() << "]";
            cout << "\n  1. Register new passenger\n  2. Login\n  3. Logout\n"
                    "  4. Add money to wallet\n  5. Back\n";
            switch (util::readInt("Choice: ", 1, 5)) {
                case 1: registerPassenger(); break;
                case 2: loginPassenger(); break;
                case 3: logoutPassenger(); break;
                case 4: topUpWallet(); break;
                default: return;
            }
        }
    }

    void registerPassenger() {
        string name = util::readNonEmpty("  Full name: ");
        string phone = util::readPhone("  Phone (digits): ");
        double wallet = util::readDouble("  Initial wallet balance ($): ", 0.0, 1000000.0);
        string id = nextId(passengers_, 'P', 101);
        passengers_.emplace(id, Passenger(id, name, phone, util::round2(wallet)));
        passengers_[id].login();
        if (Passenger* old = currentPassenger()) old->logout();
        currentPassengerId_ = id;
        cout << "  Registered and logged in. Your passenger ID is " << id << "\n";
        if (!savePassengers()) cerr << "  ! Warning: could not save passengers.\n";
    }

    void loginPassenger() {
        string id = util::readLine("  Passenger ID (e.g. P101): ");
        auto it = passengers_.find(id);  // O(1) hash lookup
        if (it == passengers_.end()) { cout << "  ! No passenger with ID '" << id << "'.\n"; return; }
        if (Passenger* old = currentPassenger()) old->logout();
        it->second.login();
        currentPassengerId_ = id;
        cout << "  Welcome, " << it->second.getName() << "! Wallet: "
             << util::money(it->second.getWalletBalance()) << "\n";
    }

    void logoutPassenger() {
        Passenger* p = currentPassenger();
        if (!p) { cout << "  ! Nobody is logged in.\n"; return; }
        p->logout();
        cout << "  Goodbye, " << p->getName() << ".\n";
        currentPassengerId_.clear();
    }

    void topUpWallet() {
        Passenger* p = currentPassenger();
        if (!p) { cout << "  ! Please login first.\n"; return; }
        double amt = util::readDouble("  Amount to add ($): ", 0.01, 100000.0);
        p->addFunds(util::round2(amt));
        cout << "  New balance: " << util::money(p->getWalletBalance()) << "\n";
        if (!savePassengers()) cerr << "  ! Warning: could not save passengers.\n";
    }

    // ------------------------------------------------------------ menu 2
    void driverMenu() {
        while (true) {
            line();
            cout << " DRIVER MENU\n  1. Register new driver\n  2. Update driver location\n"
                    "  3. Go online / offline\n  4. Back\n";
            switch (util::readInt("Choice: ", 1, 4)) {
                case 1: registerDriver(); break;
                case 2: updateDriverLocation(); break;
                case 3: toggleDriverAvailability(); break;
                default: return;
            }
        }
    }

    Driver* askDriver() {
        string id = util::readLine("  Driver ID (e.g. D201): ");
        auto it = drivers_.find(id);
        if (it == drivers_.end()) { cout << "  ! No driver with ID '" << id << "'.\n"; return nullptr; }
        return &it->second;
    }

    void registerDriver() {
        string name = util::readNonEmpty("  Full name: ");
        string phone = util::readPhone("  Phone (digits): ");
        const Vehicle& v = chooseVehicle();
        int loc = util::readInt("  Current location coordinate (0-1000): ", 0, 1000);
        string id = nextId(drivers_, 'D', 201);
        drivers_.emplace(id, Driver(id, name, phone, v.getType(), 5.0, loc));  // new drivers start at 5.0
        drivers_[id].login();
        cout << "  Driver registered and online. ID: " << id << "\n";
        if (!saveDrivers()) cerr << "  ! Warning: could not save drivers.\n";
    }

    void updateDriverLocation() {
        Driver* d = askDriver();
        if (!d) return;
        d->updateLocation(util::readInt("  New location coordinate (0-1000): ", 0, 1000));
        cout << "  Location updated.\n";
        if (!saveDrivers()) cerr << "  ! Warning: could not save drivers.\n";
    }

    void toggleDriverAvailability() {
        Driver* d = askDriver();
        if (!d) return;
        if (d->isLoggedIn()) d->logout(); else d->login();
        cout << "  " << d->getName() << " is now " << (d->isLoggedIn() ? "ONLINE" : "OFFLINE") << ".\n";
    }

    // ------------------------------------------------------------ menu 3
    void requestRideFlow() {
        Passenger* p = currentPassenger();
        if (!p) { cout << "  ! Please login as a passenger first (menu option 1).\n"; return; }

        cout << "\n  REQUEST A RIDE  (wallet: " << util::money(p->getWalletBalance()) << ")\n";
        string pickup = util::readNonEmpty("  Pickup location: ");
        string drop = util::readNonEmpty("  Drop location: ");
        if (util::toLower(pickup) == util::toLower(drop)) {
            cout << "  ! Pickup and drop locations cannot be the same.\n";
            return;
        }
        int pickupCoord = util::locationToCoordinate(pickup);
        int dropCoord = util::locationToCoordinate(drop);
        double dist = std::max(1.0, static_cast<double>(std::abs(dropCoord - pickupCoord)));

        // 1) Enqueue (FIFO) ...  (the vehicle type is decided automatically when a driver is matched)
        string rideId = "R" + std::to_string(++rideCounter_);
        requestQueue_.push({p->requestRide(rideId, pickup, drop, dist), "", pickupCoord});
        cout << "  Ride requested (" << rideId << ").\n";

        // 2) ... and process every pending request in arrival order.
        while (!requestQueue_.empty()) {
            RideRequest req = requestQueue_.front();
            requestQueue_.pop();
            processRequest(req);
        }
    }

    void processRequest(RideRequest& req) {
        Ride& ride = req.ride;
        auto pit = passengers_.find(ride.passengerId);
        if (pit == passengers_.end()) { cout << "  ! Passenger not found; request dropped.\n"; return; }
        Passenger& pax = pit->second;

        // Build the min-heap of available drivers (any vehicle type) whose fare the passenger can afford.
        DriverHeap heap(DriverPriority{req.pickupCoord});
        bool anyAvailable = false;
        double cheapest = -1.0;
        for (auto& kv : drivers_) {
            if (!kv.second.isAvailable()) continue;
            const Vehicle* v = findVehicle(kv.second.getVehicleType());
            if (!v) continue;
            anyAvailable = true;
            double f = util::round2(ride.distance * v->getFarePerKm());
            if (cheapest < 0 || f < cheapest) cheapest = f;
            if (pax.getWalletBalance() + 1e-9 >= f) heap.push(&kv.second);
        }
        if (!anyAvailable) {
            cout << "  ! Sorry, no drivers are available right now.\n";
            return;
        }
        if (heap.empty()) {
            cout << "  ! Insufficient wallet balance: lowest available fare " << util::money(cheapest)
                 << ", balance " << util::money(pax.getWalletBalance())
                 << ". Top up your wallet and try again.\n";
            return;
        }

        Driver* driver = heap.top();  // nearest, then highest rated
        const Vehicle* veh = findVehicle(driver->getVehicleType());
        double fare = ride.calculateFare(ride.distance, veh->getFarePerKm());
        if (!driver->acceptRide(ride)) { cout << "  ! Driver could not accept the ride.\n"; return; }
        int away = std::abs(driver->getLocation() - req.pickupCoord);
        cout << "\n  Matched driver: " << driver->getName() << " (" << driver->getId() << "), "
             << driver->getVehicleType() << ", rating " << std::fixed << std::setprecision(1)
             << driver->getRating() << ", " << away << " km from pickup.\n"
             << "  Ride status: " << ride.status << "\n";

        // Trip is simulated as completed immediately.
        ride.updateStatus("Completed");
        driver->finishRide(req.pickupCoord + static_cast<int>(std::lround(ride.distance)));
        pax.deduct(fare);
        cout << "  Ride status: " << ride.status << "  |  Fare charged: " << util::money(fare)
             << "  |  Wallet left: " << util::money(pax.getWalletBalance()) << "\n";

        // No rating is asked here; the ride is stored as unrated (0) and the driver's rating is unchanged.
        history_.addRecord(ride.id, util::currentTimestamp(), 0, pax.getId(), driver->getId(), fare);
        if (!saveAll()) cerr << "  ! Warning: some data files could not be saved.\n";
    }

    // ------------------------------------------------------------ menu 4 / 5
    void viewHistoryFlow() {
        string filter;
        if (Passenger* p = currentPassenger())
            if (util::readYesNo("  Show only " + p->getName() + "'s rides?")) filter = p->getId();
        history_.viewHistory(filter);
    }

    void listDrivers() const {
        vector<const Driver*> v;
        for (const auto& kv : drivers_) v.push_back(&kv.second);
        std::sort(v.begin(), v.end(), [](const Driver* a, const Driver* b) { return a->getId() < b->getId(); });
        cout << "\n  " << std::left << std::setw(7) << "ID" << std::setw(16) << "Name" << std::setw(13) << "Phone"
             << std::setw(8) << "Vehicle" << std::setw(8) << "Rating" << std::setw(6) << "Loc" << "Status\n  "
             << string(66, '-') << "\n";
        for (const Driver* d : v)
            cout << "  " << std::left << std::setw(7) << d->getId() << std::setw(16) << d->getName()
                 << std::setw(13) << d->getPhone() << std::setw(8) << d->getVehicleType() << std::setw(8)
                 << std::fixed << std::setprecision(2) << d->getRating() << std::setw(6) << d->getLocation()
                 << (d->isAvailable() ? "Available" : d->isLoggedIn() ? "On trip" : "Offline") << "\n";
        if (v.empty()) cout << "  (no drivers)\n";
    }

    void listPassengers() const {
        vector<const Passenger*> v;
        for (const auto& kv : passengers_) v.push_back(&kv.second);
        std::sort(v.begin(), v.end(), [](const Passenger* a, const Passenger* b) { return a->getId() < b->getId(); });
        cout << "\n  " << std::left << std::setw(7) << "ID" << std::setw(16) << "Name" << std::setw(13)
             << "Phone" << "Wallet\n  " << string(48, '-') << "\n";
        for (const Passenger* p : v)
            cout << "  " << std::left << std::setw(7) << p->getId() << std::setw(16) << p->getName()
                 << std::setw(13) << p->getPhone() << util::money(p->getWalletBalance()) << "\n";
        if (v.empty()) cout << "  (no passengers)\n";
    }

    void lookupById() const {
        string id = util::readLine("  Enter ID (P... or D...): ");
        if (auto p = passengers_.find(id); p != passengers_.end()) {
            cout << "  Passenger " << p->second.getId() << ": " << p->second.getName() << ", "
                 << p->second.getPhone() << ", wallet " << util::money(p->second.getWalletBalance()) << "\n";
        } else if (auto d = drivers_.find(id); d != drivers_.end()) {
            cout << "  Driver " << d->second.getId() << ": " << d->second.getName() << ", "
                 << d->second.getPhone() << ", " << d->second.getVehicleType() << ", rating "
                 << std::fixed << std::setprecision(2) << d->second.getRating() << ", location "
                 << d->second.getLocation() << "\n";
        } else {
            cout << "  ! No user with ID '" << id << "'.\n";
        }
    }

    void viewUsersMenu() const {
        cout << "  1. All drivers\n  2. All passengers\n  3. Look up one ID (hash table)\n"
                "  4. All drivers and passengers\n";
        switch (util::readInt("Choice: ", 1, 4)) {
            case 1: listDrivers(); break;
            case 2: listPassengers(); break;
            case 4: cout << "\n  DRIVERS"; listDrivers(); cout << "\n  PASSENGERS"; listPassengers(); break;
            default: lookupById(); break;
        }
    }

public:
    void run() {
        cout << "\n  Loading data...\n";
        loadAll();
        cout << "  Loaded " << passengers_.size() << " passengers, " << drivers_.size()
             << " drivers, " << history_.size() << " past rides.\n";
        try {
            while (true) {
                line();
                cout << "            RIDE-SHARING SYSTEM  -  MAIN MENU\n";
                line();
                cout << "  1. Passenger Registration & Login\n"
                        "  2. Driver Registration & Availability Setup\n"
                        "  3. Request a Ride\n"
                        "  4. View Ride History\n"
                        "  5. View All Drivers / Passengers\n"
                        "  6. Save Data & Exit\n";
                switch (util::readInt("Choice: ", 1, 6)) {
                    case 1: passengerMenu(); break;
                    case 2: driverMenu(); break;
                    case 3: requestRideFlow(); break;
                    case 4: viewHistoryFlow(); break;
                    case 5: viewUsersMenu(); break;
                    default:
                        if (saveAll()) cout << "  Data saved. Goodbye!\n";
                        else cerr << "  ! Exiting, but some files could not be saved.\n";
                        return;
                }
            }
        } catch (const util::InputClosed&) {
            cout << "\n  Input closed. Saving data...\n";
            saveAll();
        }
    }
};

int main() {
    try {
        RideSharingSystem system;
        system.run();
    } catch (const std::exception& e) {
        cerr << "Fatal error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}
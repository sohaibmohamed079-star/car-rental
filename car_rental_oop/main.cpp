// ============================================================================
//  Car Rental System  -  C++17  -  Object-Oriented Programming
//  Single file project (main.cpp)
//
//  Features (13):
//   1 Admin Role            2 Price Calculation     3 Password Hashing
//   4 Input Validation      5 Advance Reservation   6 Search and Filter
//   7 Coupons and Discounts 8 Car and User Ratings  9 Balance Top-up
//  10 Invoice              11 Car Maintenance      12 Admin Reports
//  13 Exception Handling
//
//  Build:  g++ -std=c++17 -O2 -Wall -Wextra main.cpp -o carrental
// ============================================================================
#ifdef _MSC_VER
#define _CRT_SECURE_NO_WARNINGS
#endif

#include <algorithm>
#include <chrono>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using namespace std;

// ============================================================================
//  Feature 13: Custom exception classes
// ============================================================================
class RentalException : public runtime_error {
public:
    explicit RentalException(const string& msg) : runtime_error(msg) {}
};

class ValidationException : public RentalException {
public:
    explicit ValidationException(const string& msg) : RentalException(msg) {}
};

class AuthenticationException : public RentalException {
public:
    explicit AuthenticationException(const string& msg) : RentalException(msg) {}
};

class NotFoundException : public RentalException {
public:
    explicit NotFoundException(const string& msg) : RentalException(msg) {}
};

class FileException : public RentalException {
public:
    explicit FileException(const string& msg) : RentalException(msg) {}
};

class CarNotAvailableException : public RentalException {
public:
    explicit CarNotAvailableException(const string& msg) : RentalException(msg) {}
};

// Thrown when a reservation period overlaps with another booking
class ReservationOverlapException : public CarNotAvailableException {
public:
    explicit ReservationOverlapException(const string& msg) : CarNotAvailableException(msg) {}
};

class InsufficientBalanceException : public RentalException {
public:
    InsufficientBalanceException(double required, double available)
        : RentalException(buildMessage(required, available)) {}

private:
    static string buildMessage(double required, double available) {
        ostringstream o;
        o << fixed << setprecision(2) << "Required " << required << " EGP but your balance is only "
          << available << " EGP. Please deposit first.";
        return o.str();
    }
};

// Thrown when the input stream ends (Ctrl+D / Ctrl+Z); used to quit cleanly
struct EndOfInputException {};

// ============================================================================
//  Small utilities
// ============================================================================
namespace Util {

inline string trim(const string& s) {
    size_t b = s.find_first_not_of(" \t\r\n");
    if (b == string::npos) return "";
    size_t e = s.find_last_not_of(" \t\r\n");
    return s.substr(b, e - b + 1);
}

inline string toLower(string s) {
    for (char& c : s) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    return s;
}

inline string toUpper(string s) {
    for (char& c : s) c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
    return s;
}

// Split by delimiter and KEEP empty fields (needed for file records)
inline vector<string> split(const string& s, char delim) {
    vector<string> out;
    string cur;
    for (char c : s) {
        if (c == delim) { out.push_back(cur); cur.clear(); }
        else cur += c;
    }
    out.push_back(cur);
    return out;
}

inline double round2(double v) { return round(v * 100.0) / 100.0; }

inline string money(double v) {
    if (fabs(v) < 0.005) v = 0.0;
    ostringstream o;
    o << fixed << setprecision(2) << v;
    return o.str();
}

// Remove characters that would break the '|' separated text files
inline string sanitize(string s) {
    for (char& c : s) if (c == '|' || c == '\n' || c == '\r') c = '/';
    return s;
}

// Cut long text so table columns stay aligned
inline string fit(const string& s, size_t width) {
    return s.size() <= width ? s : s.substr(0, width - 1) + ".";
}

inline string timeNow() {
    time_t t = chrono::system_clock::to_time_t(chrono::system_clock::now());
    tm* lt = localtime(&t);
    ostringstream o;
    o << setfill('0') << setw(2) << lt->tm_hour << ":" << setw(2) << lt->tm_min << ":" << setw(2) << lt->tm_sec;
    return o.str();
}

inline string rule(size_t n = 78, char c = '-') { return string(n, c); }

} // namespace Util

// ============================================================================
//  Date  (simple date struct, no external libraries)
// ============================================================================
struct Date {
    int year = 1970, month = 1, day = 1;

    static bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0); }

    static int daysInMonth(int y, int m) {
        static const int d[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        return (m == 2 && isLeap(y)) ? 29 : d[m - 1];
    }

    static bool isValid(int y, int m, int d) {
        if (y < 1900 || y > 2200 || m < 1 || m > 12 || d < 1) return false;
        return d <= daysInMonth(y, m);
    }

    // Parse "YYYY-MM-DD". Returns false when the text is not a real date.
    static bool parse(const string& s, Date& out) {
        if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
        for (size_t i = 0; i < s.size(); ++i) {
            if (i == 4 || i == 7) continue;
            if (!isdigit(static_cast<unsigned char>(s[i]))) return false;
        }
        int y = stoi(s.substr(0, 4)), m = stoi(s.substr(5, 2)), d = stoi(s.substr(8, 2));
        if (!isValid(y, m, d)) return false;
        out.year = y; out.month = m; out.day = d;
        return true;
    }

    // Today's date using std::chrono
    static Date today() {
        time_t t = chrono::system_clock::to_time_t(chrono::system_clock::now());
        tm* lt = localtime(&t);
        Date d;
        d.year = lt->tm_year + 1900; d.month = lt->tm_mon + 1; d.day = lt->tm_mday;
        return d;
    }

    // Days since 1970-01-01 (civil calendar algorithm)
    long long toDays() const {
        long long y = year, m = month, d = day;
        y -= m <= 2;
        long long era = (y >= 0 ? y : y - 399) / 400;
        long long yoe = y - era * 400;
        long long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
        long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        return era * 146097 + doe - 719468;
    }

    static Date fromDays(long long z) {
        z += 719468;
        long long era = (z >= 0 ? z : z - 146096) / 146097;
        long long doe = z - era * 146097;
        long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
        long long y = yoe + era * 400;
        long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
        long long mp = (5 * doy + 2) / 153;
        long long d = doy - (153 * mp + 2) / 5 + 1;
        long long m = mp + (mp < 10 ? 3 : -9);
        Date r;
        r.year = static_cast<int>(y + (m <= 2)); r.month = static_cast<int>(m); r.day = static_cast<int>(d);
        return r;
    }

    Date addDays(int n) const { return fromDays(toDays() + n); }

    string toString() const {
        ostringstream o;
        o << setfill('0') << setw(4) << year << "-" << setw(2) << month << "-" << setw(2) << day;
        return o.str();
    }

    bool operator<(const Date& o) const { return toDays() < o.toDays(); }
    bool operator==(const Date& o) const { return toDays() == o.toDays(); }
    bool operator<=(const Date& o) const { return toDays() <= o.toDays(); }
};

// ============================================================================
//  Feature 3: Password hashing  (SHA-256 + random salt)
// ============================================================================
class SHA256 {
    static uint32_t rotr(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }

public:
    static string hash(const string& input) {
        static const uint32_t K[64] = {
            0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
            0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
            0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
            0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
            0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
            0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
            0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
            0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};

        uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                         0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};

        // Padding: 0x80, zeros, then 64-bit message length in bits
        vector<uint8_t> msg(input.begin(), input.end());
        uint64_t bitLen = static_cast<uint64_t>(input.size()) * 8ULL;
        msg.push_back(0x80);
        while (msg.size() % 64 != 56) msg.push_back(0x00);
        for (int i = 7; i >= 0; --i) msg.push_back(static_cast<uint8_t>((bitLen >> (i * 8)) & 0xFF));

        for (size_t off = 0; off < msg.size(); off += 64) {
            uint32_t w[64];
            for (int i = 0; i < 16; ++i)
                w[i] = (uint32_t(msg[off + 4 * i]) << 24) | (uint32_t(msg[off + 4 * i + 1]) << 16) |
                       (uint32_t(msg[off + 4 * i + 2]) << 8) | uint32_t(msg[off + 4 * i + 3]);
            for (int i = 16; i < 64; ++i) {
                uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
                uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
                w[i] = w[i - 16] + s0 + w[i - 7] + s1;
            }
            uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];
            for (int i = 0; i < 64; ++i) {
                uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
                uint32_t ch = (e & f) ^ (~e & g);
                uint32_t t1 = hh + S1 + ch + K[i] + w[i];
                uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
                uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
                uint32_t t2 = S0 + maj;
                hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
            }
            h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
        }
        ostringstream o;
        for (int i = 0; i < 8; ++i) o << hex << setw(8) << setfill('0') << h[i];
        return o.str();
    }
};

class PasswordHasher {
public:
    // Random 16 hex characters used as salt
    static string generateSalt() {
        static random_device rd;
        static mt19937_64 gen(rd());
        uniform_int_distribution<int> dist(0, 15);
        const char* hexDigits = "0123456789abcdef";
        string salt;
        for (int i = 0; i < 16; ++i) salt += hexDigits[dist(gen)];
        return salt;
    }
    static string hashWithSalt(const string& password, const string& salt) {
        return SHA256::hash(salt + password);
    }
};

// ============================================================================
//  Feature 4: Input validation helpers (every input goes through here)
// ============================================================================
namespace Input {

// Reads one full line. Clears a failed cin state; throws at end of input.
inline string readLine(const string& prompt) {
    cout << prompt;
    string s;
    if (!getline(cin, s)) {
        if (cin.eof()) throw EndOfInputException();
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return "";
    }
    return Util::trim(s);
}

inline bool parseInt(const string& s, long long& out) {
    try {
        size_t pos = 0;
        out = stoll(s, &pos);
        return pos == s.size();
    } catch (...) { return false; }
}

inline bool parseDouble(const string& s, double& out) {
    try {
        size_t pos = 0;
        out = stod(s, &pos);
        return pos == s.size() && isfinite(out);
    } catch (...) { return false; }
}

// Blank input -> nullopt. Otherwise re-asks until the value is valid.
inline optional<int> readOptionalInt(const string& prompt, int lo, int hi) {
    while (true) {
        string line = readLine(prompt);
        if (line.empty()) return nullopt;
        long long v;
        if (!parseInt(line, v)) { cout << "  Invalid input: please enter a whole number.\n"; continue; }
        if (v < lo || v > hi) { cout << "  Value must be between " << lo << " and " << hi << ".\n"; continue; }
        return static_cast<int>(v);
    }
}

inline int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        auto v = readOptionalInt(prompt, lo, hi);
        if (v) return *v;
        cout << "  This field is required.\n";
    }
}

inline optional<double> readOptionalDouble(const string& prompt, double lo, double hi) {
    while (true) {
        string line = readLine(prompt);
        if (line.empty()) return nullopt;
        double v;
        if (!parseDouble(line, v)) { cout << "  Invalid input: please enter a number.\n"; continue; }
        if (v < lo || v > hi) { cout << "  Value must be between " << lo << " and " << hi << ".\n"; continue; }
        return v;
    }
}

inline double readDouble(const string& prompt, double lo, double hi) {
    while (true) {
        auto v = readOptionalDouble(prompt, lo, hi);
        if (v) return *v;
        cout << "  This field is required.\n";
    }
}

// Free text: not empty, no '|' character, limited length. Blank -> nullopt when optional.
inline optional<string> readOptionalText(const string& prompt, size_t maxLen = 20) {
    while (true) {
        string line = readLine(prompt);
        if (line.empty()) return nullopt;
        if (line.find('|') != string::npos) { cout << "  The character '|' is not allowed.\n"; continue; }
        if (line.size() > maxLen) { cout << "  Maximum length is " << maxLen << " characters.\n"; continue; }
        return line;
    }
}

inline string readText(const string& prompt, size_t maxLen = 20) {
    while (true) {
        auto v = readOptionalText(prompt, maxLen);
        if (v) return *v;
        cout << "  This field is required.\n";
    }
}

inline string readName(const string& prompt) {
    while (true) {
        string s = readText(prompt, 40);
        bool ok = s.size() >= 2;
        for (char c : s) {
            unsigned char u = static_cast<unsigned char>(c);
            if (!(isalpha(u) || u >= 128 || c == ' ' || c == '.' || c == '-')) ok = false;
        }
        if (ok) return s;
        cout << "  Name must be at least 2 characters (letters, spaces, '.' or '-').\n";
    }
}

inline bool isValidEmail(const string& e) {
    if (e.size() < 5 || e.size() > 60) return false;
    if (e.find(' ') != string::npos || e.find('|') != string::npos) return false;
    size_t at = e.find('@');
    if (at == string::npos || at == 0 || e.find('@', at + 1) != string::npos) return false;
    size_t dot = e.find('.', at + 1);
    if (dot == string::npos || dot == at + 1 || dot == e.size() - 1) return false;
    return true;
}

inline string readEmail(const string& prompt) {
    while (true) {
        string e = Util::toLower(readLine(prompt));
        if (isValidEmail(e)) return e;
        cout << "  Invalid email format (example: name@mail.com).\n";
    }
}

inline string readPassword(const string& prompt) {
    while (true) {
        string p = readLine(prompt);
        bool hasLetter = false, hasDigit = false;
        for (char c : p) {
            if (isalpha(static_cast<unsigned char>(c))) hasLetter = true;
            if (isdigit(static_cast<unsigned char>(c))) hasDigit = true;
        }
        if (p.size() >= 6 && hasLetter && hasDigit) return p;
        cout << "  Password must be at least 6 characters and contain letters and digits.\n";
    }
}

inline optional<Date> readOptionalDate(const string& prompt) {
    while (true) {
        string line = readLine(prompt);
        if (line.empty()) return nullopt;
        Date d;
        if (Date::parse(line, d)) return d;
        cout << "  Invalid date. Use the format YYYY-MM-DD (example: 2026-12-31).\n";
    }
}

inline Date readDate(const string& prompt) {
    while (true) {
        auto d = readOptionalDate(prompt);
        if (d) return *d;
        cout << "  This field is required.\n";
    }
}

inline bool readYesNo(const string& prompt) {
    while (true) {
        string s = Util::toLower(readLine(prompt + " (y/n): "));
        if (s == "y" || s == "yes") return true;
        if (s == "n" || s == "no") return false;
        cout << "  Please answer y or n.\n";
    }
}

inline void pause() {
    cout << "\nPress Enter to continue...";
    string s;
    if (!getline(cin, s)) throw EndOfInputException();
}

} // namespace Input

// Runs one menu action; converts exceptions into friendly messages (Feature 13)
template <typename F>
void guarded(F action, bool pauseAfter = true) {
    try {
        action();
    } catch (const EndOfInputException&) {
        throw;
    } catch (const InsufficientBalanceException& e) {
        cout << "\n[Insufficient balance] " << e.what() << "\n";
    } catch (const ReservationOverlapException& e) {
        cout << "\n[Reservation conflict] " << e.what() << "\n";
    } catch (const CarNotAvailableException& e) {
        cout << "\n[Car not available] " << e.what() << "\n";
    } catch (const NotFoundException& e) {
        cout << "\n[Not found] " << e.what() << "\n";
    } catch (const ValidationException& e) {
        cout << "\n[Invalid] " << e.what() << "\n";
    } catch (const FileException& e) {
        cout << "\n[File error] " << e.what() << "\n";
    } catch (const RentalException& e) {
        cout << "\n[Error] " << e.what() << "\n";
    } catch (const exception& e) {
        cout << "\n[Unexpected error] " << e.what() << "\n";
    }
    if (pauseAfter) Input::pause();
}

// ============================================================================
//  Domain classes
// ============================================================================
enum class CarStatus { Available = 0, UnderMaintenance = 1 };
enum class RentalStatus { Reserved = 0, Active = 1, Returned = 2, Cancelled = 3 };
enum class CouponType { Percent = 0, Fixed = 1 };

// ---------------------------------------------------------------- Car
class Car {
    int id;
    string brand, model, type, color;
    int year;
    double dailyRate;
    int mileage;
    CarStatus status;
    Date lastServiceDate;
    int serviceAlertMileage;  // alert when mileage reaches this value

public:
    Car(int id_, string brand_, string model_, string type_, string color_, int year_, double rate_,
        int mileage_, CarStatus status_, Date lastService_, int alertMileage_)
        : id(id_), brand(move(brand_)), model(move(model_)), type(move(type_)), color(move(color_)),
          year(year_), dailyRate(rate_), mileage(mileage_), status(status_), lastServiceDate(lastService_),
          serviceAlertMileage(alertMileage_) {}

    int getId() const { return id; }
    const string& getBrand() const { return brand; }
    const string& getModel() const { return model; }
    const string& getType() const { return type; }
    const string& getColor() const { return color; }
    int getYear() const { return year; }
    double getDailyRate() const { return dailyRate; }
    int getMileage() const { return mileage; }
    CarStatus getStatus() const { return status; }
    Date getLastServiceDate() const { return lastServiceDate; }
    int getServiceAlertMileage() const { return serviceAlertMileage; }

    void setBrand(const string& v) { brand = v; }
    void setModel(const string& v) { model = v; }
    void setType(const string& v) { type = v; }
    void setColor(const string& v) { color = v; }
    void setYear(int v) { year = v; }
    void setDailyRate(double v) { dailyRate = v; }
    void setMileage(int v) { mileage = v; }
    void addMileage(int km) { mileage += km; }
    void setStatus(CarStatus s) { status = s; }
    void setLastServiceDate(Date d) { lastServiceDate = d; }
    void setServiceAlertMileage(int m) { serviceAlertMileage = m; }

    bool needsService() const { return mileage >= serviceAlertMileage; }
    string fullName() const { return brand + " " + model; }

    string toRecord() const {
        ostringstream o;
        o << id << "|" << brand << "|" << model << "|" << type << "|" << color << "|" << year << "|"
          << Util::money(dailyRate) << "|" << mileage << "|" << static_cast<int>(status) << "|"
          << lastServiceDate.toString() << "|" << serviceAlertMileage;
        return o.str();
    }
};

// ---------------------------------------------------------------- Users (inheritance + polymorphism)
class RentalSystem;  // forward declaration

class User {
protected:
    int id;
    string name, email, salt, passwordHash;

    string baseRecord() const {
        return to_string(id) + "|" + name + "|" + email + "|" + salt + "|" + passwordHash;
    }

public:
    User(int id_, string name_, string email_, string salt_, string hash_)
        : id(id_), name(move(name_)), email(move(email_)), salt(move(salt_)), passwordHash(move(hash_)) {}
    virtual ~User() = default;

    int getId() const { return id; }
    const string& getName() const { return name; }
    const string& getEmail() const { return email; }

    bool verifyPassword(const string& password) const {
        return PasswordHasher::hashWithSalt(password, salt) == passwordHash;
    }

    virtual string role() const = 0;
    virtual double getBalance() const { return 0.0; }
    virtual string toRecord() const = 0;
    virtual void run(RentalSystem& system) = 0;  // role specific menu
};

class Customer : public User {
    double balance;

public:
    Customer(int id_, string name_, string email_, string salt_, string hash_, double balance_ = 0.0)
        : User(id_, move(name_), move(email_), move(salt_), move(hash_)), balance(balance_) {}

    double getBalance() const override { return balance; }

    void deposit(double amount) {
        if (amount <= 0) throw ValidationException("Deposit amount must be positive.");
        balance = Util::round2(balance + amount);
    }

    // Also used for payments: throws if the balance is not enough
    void withdraw(double amount) {
        if (amount <= 0) throw ValidationException("Amount must be positive.");
        if (amount > balance + 1e-9) throw InsufficientBalanceException(amount, balance);
        balance = Util::round2(balance - amount);
    }

    string role() const override { return "Customer"; }
    string toRecord() const override { return "CUSTOMER|" + baseRecord() + "|" + Util::money(balance); }
    void run(RentalSystem& system) override;
};

class Admin : public User {
public:
    using User::User;
    string role() const override { return "Admin"; }
    string toRecord() const override { return "ADMIN|" + baseRecord() + "|0.00"; }
    void run(RentalSystem& system) override;
};

// ---------------------------------------------------------------- Coupon
class Coupon {
    string code;
    CouponType type;
    double value;   // percent (1-100) or fixed amount
    Date expiry;
    bool active;

public:
    Coupon(string code_, CouponType type_, double value_, Date expiry_, bool active_ = true)
        : code(move(code_)), type(type_), value(value_), expiry(expiry_), active(active_) {}

    const string& getCode() const { return code; }
    CouponType getType() const { return type; }
    double getValue() const { return value; }
    Date getExpiry() const { return expiry; }
    bool isActive() const { return active; }
    bool isExpired(const Date& today) const { return expiry < today; }

    double discountFor(double base) const {
        double d = (type == CouponType::Percent) ? base * value / 100.0 : value;
        return Util::round2(min(d, base));
    }

    string describe() const {
        return type == CouponType::Percent ? Util::money(value) + "%" : Util::money(value) + " EGP";
    }

    string toRecord() const {
        return code + "|" + to_string(static_cast<int>(type)) + "|" + Util::money(value) + "|" +
               expiry.toString() + "|" + (active ? "1" : "0");
    }
};

// ---------------------------------------------------------------- Plain records
struct Rental {
    int id = 0, userId = 0, carId = 0;
    Date start, end, returnDate;
    bool hasReturnDate = false;
    RentalStatus status = RentalStatus::Reserved;
    double base = 0;       // daily rate x days
    double discount = 0;   // coupon + automatic discounts
    string coupon;         // coupon code used ("" if none)
    double lateFee = 0;    // charged when the car is returned late

    int days() const { return static_cast<int>(end.toDays() - start.toDays()); }
    double prepaid() const { return Util::round2(base - discount); }
    double totalPaid() const { return Util::round2(prepaid() + lateFee); }
};

struct Transaction {
    int id = 0, userId = 0;
    string type;  // Deposit, Withdraw, Rental Payment, Late Fee, Refund
    double amount = 0, balanceAfter = 0;
    string date, time, note;
};

struct Rating {
    int id = 0, rentalId = 0, raterId = 0;
    string targetType;  // "CAR" or "USER"
    int targetId = 0;
    int stars = 0;
    string comment;
};

// ============================================================================
//  Feature 2 + 7: Price calculation, automatic discounts, late fee
// ============================================================================
struct PriceBreakdown {
    int days = 0;
    double dailyRate = 0, base = 0, autoDiscount = 0, couponDiscount = 0, totalDiscount = 0, total = 0;
    string autoReason;
};

class PricingEngine {
public:
    static constexpr int LONG_RENTAL_DAYS = 7;           // 7+ days -> 10% off
    static constexpr double LONG_RENTAL_PERCENT = 10.0;
    static constexpr int REPEAT_CUSTOMER_RENTALS = 3;    // 3+ finished rentals -> 5% off
    static constexpr double REPEAT_PERCENT = 5.0;
    static constexpr double LATE_FEE_MULTIPLIER = 1.5;   // each late day = 150% of the daily rate

    // Price = daily rate x days, minus automatic discount and optional coupon
    static PriceBreakdown calculate(double dailyRate, int days, int finishedRentals, const Coupon* coupon) {
        PriceBreakdown p;
        p.days = days;
        p.dailyRate = dailyRate;
        p.base = Util::round2(dailyRate * days);
        double percent = 0;
        if (days >= LONG_RENTAL_DAYS) { percent += LONG_RENTAL_PERCENT; p.autoReason += "long rental "; }
        if (finishedRentals >= REPEAT_CUSTOMER_RENTALS) { percent += REPEAT_PERCENT; p.autoReason += "repeat customer "; }
        p.autoDiscount = Util::round2(p.base * percent / 100.0);
        p.couponDiscount = coupon ? coupon->discountFor(p.base) : 0.0;
        p.totalDiscount = min(p.base, Util::round2(p.autoDiscount + p.couponDiscount));
        p.total = Util::round2(p.base - p.totalDiscount);
        return p;
    }

    static double lateFee(double dailyRate, int lateDays) {
        return Util::round2(dailyRate * lateDays * LATE_FEE_MULTIPLIER);
    }
};

// ============================================================================
//  RentalSystem : owns all data, business logic, file handling and screens
// ============================================================================
const string USERS_FILE = "users.txt";
const string CARS_FILE = "cars.txt";
const string RENTALS_FILE = "rentals.txt";
const string TRANSACTIONS_FILE = "transactions.txt";
const string COUPONS_FILE = "coupons.txt";
const string RATINGS_FILE = "ratings.txt";

class RentalSystem {
    vector<unique_ptr<User>> users;
    vector<Car> cars;
    vector<Rental> rentals;
    vector<Transaction> transactions;
    vector<Coupon> coupons;
    vector<Rating> ratings;
    int skippedLines = 0;

    // ------------------------------------------------------------ file handling
    static vector<string> readLines(const string& file) {
        vector<string> out;
        ifstream in(file);
        if (!in) return out;  // a missing file simply means "no data yet"
        string line;
        while (getline(in, line)) {
            line = Util::trim(line);
            if (!line.empty()) out.push_back(line);
        }
        return out;
    }

    static void writeLines(const string& file, const vector<string>& lines) {
        ofstream out(file, ios::trunc);
        if (!out) throw FileException("Cannot open file for writing: " + file);
        for (const auto& l : lines) out << l << '\n';
        out.flush();
        if (!out) throw FileException("Failed while writing file: " + file);
    }

    static Date mustParseDate(const string& s) {
        Date d;
        if (!Date::parse(s, d)) throw runtime_error("bad date");
        return d;
    }

    void loadAll() {
        users.clear(); cars.clear(); rentals.clear(); transactions.clear(); coupons.clear(); ratings.clear();
        skippedLines = 0;

        for (const auto& line : readLines(USERS_FILE)) {
            try {
                auto f = Util::split(line, '|');
                if (f.size() != 7) throw runtime_error("fields");
                int id = stoi(f[1]);
                if (f[0] == "ADMIN") users.push_back(make_unique<Admin>(id, f[2], f[3], f[4], f[5]));
                else if (f[0] == "CUSTOMER") users.push_back(make_unique<Customer>(id, f[2], f[3], f[4], f[5], stod(f[6])));
                else throw runtime_error("role");
            } catch (const exception&) { ++skippedLines; }
        }
        for (const auto& line : readLines(CARS_FILE)) {
            try {
                auto f = Util::split(line, '|');
                if (f.size() != 11) throw runtime_error("fields");
                cars.emplace_back(stoi(f[0]), f[1], f[2], f[3], f[4], stoi(f[5]), stod(f[6]), stoi(f[7]),
                                  stoi(f[8]) == 1 ? CarStatus::UnderMaintenance : CarStatus::Available,
                                  mustParseDate(f[9]), stoi(f[10]));
            } catch (const exception&) { ++skippedLines; }
        }
        for (const auto& line : readLines(RENTALS_FILE)) {
            try {
                auto f = Util::split(line, '|');
                if (f.size() != 11) throw runtime_error("fields");
                Rental r;
                r.id = stoi(f[0]); r.userId = stoi(f[1]); r.carId = stoi(f[2]);
                r.start = mustParseDate(f[3]); r.end = mustParseDate(f[4]);
                if (f[5] != "-") { r.returnDate = mustParseDate(f[5]); r.hasReturnDate = true; }
                int st = stoi(f[6]);
                if (st < 0 || st > 3) throw runtime_error("status");
                r.status = static_cast<RentalStatus>(st);
                r.base = stod(f[7]); r.discount = stod(f[8]);
                r.coupon = (f[9] == "-") ? "" : f[9];
                r.lateFee = stod(f[10]);
                rentals.push_back(r);
            } catch (const exception&) { ++skippedLines; }
        }
        for (const auto& line : readLines(TRANSACTIONS_FILE)) {
            try {
                auto f = Util::split(line, '|');
                if (f.size() != 8) throw runtime_error("fields");
                Transaction t;
                t.id = stoi(f[0]); t.userId = stoi(f[1]); t.type = f[2];
                t.amount = stod(f[3]); t.balanceAfter = stod(f[4]);
                t.date = f[5]; t.time = f[6]; t.note = f[7];
                transactions.push_back(t);
            } catch (const exception&) { ++skippedLines; }
        }
        for (const auto& line : readLines(COUPONS_FILE)) {
            try {
                auto f = Util::split(line, '|');
                if (f.size() != 5) throw runtime_error("fields");
                coupons.emplace_back(f[0], stoi(f[1]) == 1 ? CouponType::Fixed : CouponType::Percent,
                                     stod(f[2]), mustParseDate(f[3]), f[4] == "1");
            } catch (const exception&) { ++skippedLines; }
        }
        for (const auto& line : readLines(RATINGS_FILE)) {
            try {
                auto f = Util::split(line, '|');
                if (f.size() != 7) throw runtime_error("fields");
                Rating r;
                r.id = stoi(f[0]); r.rentalId = stoi(f[1]); r.raterId = stoi(f[2]);
                r.targetType = f[3]; r.targetId = stoi(f[4]); r.stars = stoi(f[5]); r.comment = f[6];
                ratings.push_back(r);
            } catch (const exception&) { ++skippedLines; }
        }
        if (skippedLines > 0)
            cout << "[Warning] " << skippedLines << " corrupted line(s) were ignored while loading data.\n";
    }

    void saveAll() const {
        vector<string> lines;
        for (const auto& u : users) lines.push_back(u->toRecord());
        writeLines(USERS_FILE, lines);

        lines.clear();
        for (const auto& c : cars) lines.push_back(c.toRecord());
        writeLines(CARS_FILE, lines);

        lines.clear();
        for (const auto& r : rentals) {
            ostringstream o;
            o << r.id << "|" << r.userId << "|" << r.carId << "|" << r.start.toString() << "|" << r.end.toString()
              << "|" << (r.hasReturnDate ? r.returnDate.toString() : "-") << "|" << static_cast<int>(r.status)
              << "|" << Util::money(r.base) << "|" << Util::money(r.discount) << "|"
              << (r.coupon.empty() ? "-" : r.coupon) << "|" << Util::money(r.lateFee);
            lines.push_back(o.str());
        }
        writeLines(RENTALS_FILE, lines);

        lines.clear();
        for (const auto& t : transactions) {
            ostringstream o;
            o << t.id << "|" << t.userId << "|" << t.type << "|" << Util::money(t.amount) << "|"
              << Util::money(t.balanceAfter) << "|" << t.date << "|" << t.time << "|" << t.note;
            lines.push_back(o.str());
        }
        writeLines(TRANSACTIONS_FILE, lines);

        lines.clear();
        for (const auto& c : coupons) lines.push_back(c.toRecord());
        writeLines(COUPONS_FILE, lines);

        lines.clear();
        for (const auto& r : ratings) {
            ostringstream o;
            o << r.id << "|" << r.rentalId << "|" << r.raterId << "|" << r.targetType << "|" << r.targetId << "|"
              << r.stars << "|" << r.comment;
            lines.push_back(o.str());
        }
        writeLines(RATINGS_FILE, lines);
    }

    // First run only: create a default admin, sample cars and sample coupons
    void seedIfEmpty() {
        if (!users.empty() || !cars.empty()) return;
        string salt = PasswordHasher::generateSalt();
        users.push_back(make_unique<Admin>(1, "System Admin", "admin@rental.com", salt,
                                           PasswordHasher::hashWithSalt("Admin123", salt)));
        Date today = Date::today();
        struct Seed { const char *b, *m, *t, *c; int y; double r; int km; };
        const Seed seeds[] = {
            {"Toyota", "Corolla", "Sedan", "White", 2022, 50, 15000},
            {"Hyundai", "Elantra", "Sedan", "Black", 2023, 55, 8000},
            {"Kia", "Sportage", "SUV", "Silver", 2021, 80, 32000},
            {"Nissan", "Qashqai", "SUV", "Blue", 2022, 85, 21000},
            {"Mercedes", "C200", "Luxury", "Gray", 2024, 150, 5000},
            {"Honda", "Civic", "Sedan", "Red", 2020, 45, 60000},
            {"Chevrolet", "Spark", "Hatchback", "Yellow", 2019, 30, 78000}};
        int id = 1;
        for (const auto& s : seeds) {
            cars.emplace_back(id++, s.b, s.m, s.t, s.c, s.y, s.r, s.km, CarStatus::Available, today, s.km + 10000);
        }
        coupons.emplace_back("WELCOME10", CouponType::Percent, 10, today.addDays(365));
        coupons.emplace_back("SAVE50", CouponType::Fixed, 50, today.addDays(180));
        saveAll();
        cout << "First run: sample data created.\n"
             << "Default admin  ->  email: admin@rental.com   password: Admin123\n";
    }

    // ------------------------------------------------------------ id generators
    int nextUserId() const { int m = 0; for (const auto& u : users) m = max(m, u->getId()); return m + 1; }
    int nextCarId() const { int m = 0; for (const auto& c : cars) m = max(m, c.getId()); return m + 1; }
    int nextRentalId() const { int m = 0; for (const auto& r : rentals) m = max(m, r.id); return m + 1; }
    int nextTransactionId() const { int m = 0; for (const auto& t : transactions) m = max(m, t.id); return m + 1; }
    int nextRatingId() const { int m = 0; for (const auto& r : ratings) m = max(m, r.id); return m + 1; }

    // ------------------------------------------------------------ lookups
    User* findUserById(int id) const {
        for (const auto& u : users) if (u->getId() == id) return u.get();
        return nullptr;
    }
    User* findUserByEmail(const string& email) const {
        for (const auto& u : users) if (u->getEmail() == email) return u.get();
        return nullptr;
    }
    Car* findCar(int id) {
        for (auto& c : cars) if (c.getId() == id) return &c;
        return nullptr;
    }
    const Car* findCar(int id) const {
        for (const auto& c : cars) if (c.getId() == id) return &c;
        return nullptr;
    }
    Car& getCar(int id) {
        Car* c = findCar(id);
        if (!c) throw NotFoundException("Car #" + to_string(id) + " does not exist.");
        return *c;
    }
    Rental* findRental(int id) {
        for (auto& r : rentals) if (r.id == id) return &r;
        return nullptr;
    }
    Coupon* findCoupon(const string& code) {
        for (auto& c : coupons) if (c.getCode() == code) return &c;
        return nullptr;
    }
    string userName(int id) const {
        const User* u = findUserById(id);
        return u ? u->getName() : "Unknown user #" + to_string(id);
    }
    string carLabel(int id) const {
        const Car* c = findCar(id);
        return c ? c->fullName() + " (#" + to_string(id) + ")" : "Deleted car #" + to_string(id);
    }

    // ------------------------------------------------------------ business helpers
    static string rentalStatusText(RentalStatus s) {
        switch (s) {
            case RentalStatus::Reserved: return "Reserved";
            case RentalStatus::Active: return "Active";
            case RentalStatus::Returned: return "Returned";
            default: return "Cancelled";
        }
    }

    bool hasActiveRental(int carId) const {
        for (const auto& r : rentals) if (r.carId == carId && r.status == RentalStatus::Active) return true;
        return false;
    }

    string carStatusText(const Car& c) const {
        if (c.getStatus() == CarStatus::UnderMaintenance) return "Maintenance";
        return hasActiveRental(c.getId()) ? "Rented" : "Available";
    }

    int finishedRentalsOf(int userId) const {
        int n = 0;
        for (const auto& r : rentals) if (r.userId == userId && r.status == RentalStatus::Returned) ++n;
        return n;
    }

    // Feature 5: overlap check. Periods are [start, end): a car can be taken on the day it comes back.
    void ensureCarIsFree(int carId, const Date& start, const Date& end) const {
        Date today = Date::today();
        for (const auto& r : rentals) {
            if (r.carId != carId) continue;
            if (r.status != RentalStatus::Reserved && r.status != RentalStatus::Active) continue;
            bool overlap = start < r.end && r.start < end;
            // An overdue active rental still blocks the car until it is returned
            bool overdueBlock = r.status == RentalStatus::Active && r.end < today && start <= today;
            if (overlap || overdueBlock)
                throw ReservationOverlapException("The car is already booked from " + r.start.toString() +
                                                  " to " + r.end.toString() + ". Choose other dates.");
        }
    }

    // Feature 8: ratings
    double averageRating(const string& targetType, int targetId, int& count) const {
        double sum = 0;
        count = 0;
        for (const auto& r : ratings)
            if (r.targetType == targetType && r.targetId == targetId) { sum += r.stars; ++count; }
        return count ? sum / count : 0.0;
    }

    string ratingText(const string& targetType, int targetId) const {
        int n;
        double avg = averageRating(targetType, targetId, n);
        if (n == 0) return "N/A";
        ostringstream o;
        o << fixed << setprecision(1) << avg << " (" << n << ")";
        return o.str();
    }

    bool isRated(int rentalId, const string& targetType) const {
        for (const auto& r : ratings) if (r.rentalId == rentalId && r.targetType == targetType) return true;
        return false;
    }

    void addRating(int rentalId, int raterId, const string& type, int targetId) {
        int stars = Input::readInt("Rating 1-5 (0 = skip): ", 0, 5);
        if (stars == 0) { cout << "Rating skipped.\n"; return; }
        string comment = Util::sanitize(Input::readLine("Comment (optional): "));
        if (comment.size() > 200) comment.resize(200);
        Rating r;
        r.id = nextRatingId(); r.rentalId = rentalId; r.raterId = raterId;
        r.targetType = type; r.targetId = targetId; r.stars = stars; r.comment = comment;
        ratings.push_back(r);
        saveAll();
        cout << "Thank you! Rating saved.\n";
    }

    // Feature 9: every balance operation is logged
    void logTransaction(int userId, const string& type, double amount, double balanceAfter, const string& note) {
        Transaction t;
        t.id = nextTransactionId(); t.userId = userId; t.type = type; t.amount = Util::round2(amount);
        t.balanceAfter = balanceAfter; t.date = Date::today().toString(); t.time = Util::timeNow();
        t.note = Util::sanitize(note);
        transactions.push_back(t);
    }

    static double revenueSign(const Transaction& t) {
        if (t.type == "Rental Payment" || t.type == "Late Fee") return 1.0;
        if (t.type == "Refund") return -1.0;
        return 0.0;
    }

    // ------------------------------------------------------------ printing helpers
    void printCars(const vector<const Car*>& list) const {
        if (list.empty()) { cout << "No cars found.\n"; return; }
        cout << left << setw(5) << "ID" << setw(11) << "Brand" << setw(11) << "Model" << setw(11) << "Type"
             << setw(9) << "Color" << setw(6) << "Year" << setw(10) << "Rate/day" << setw(11) << "Rating"
             << "Status\n" << Util::rule(78) << "\n";
        for (const Car* c : list) {
            cout << left << setw(5) << c->getId() << setw(11) << Util::fit(c->getBrand(), 10)
                 << setw(11) << Util::fit(c->getModel(), 10) << setw(11) << Util::fit(c->getType(), 10)
                 << setw(9) << Util::fit(c->getColor(), 8) << setw(6) << c->getYear()
                 << setw(10) << Util::money(c->getDailyRate()) << setw(11) << ratingText("CAR", c->getId())
                 << carStatusText(*c) << "\n";
        }
    }

    vector<const Car*> allCarPointers() const {
        vector<const Car*> v;
        for (const auto& c : cars) v.push_back(&c);
        return v;
    }

    void printRentals(const vector<const Rental*>& list, bool showCustomer) const {
        if (list.empty()) { cout << "No rentals found.\n"; return; }
        Date today = Date::today();
        cout << left << setw(5) << "ID";
        if (showCustomer) cout << setw(16) << "Customer";
        cout << setw(22) << "Car" << setw(12) << "Start" << setw(12) << "End" << setw(12) << "Returned"
             << setw(11) << "Status" << setw(10) << "Paid" << "\n" << Util::rule(showCustomer ? 100 : 84) << "\n";
        for (const Rental* r : list) {
            cout << left << setw(5) << r->id;
            if (showCustomer) cout << setw(16) << Util::fit(userName(r->userId), 15);
            string st = rentalStatusText(r->status);
            if (r->status == RentalStatus::Active && r->end < today) st = "OVERDUE";
            cout << setw(22) << Util::fit(carLabel(r->carId), 21) << setw(12) << r->start.toString()
                 << setw(12) << r->end.toString() << setw(12) << (r->hasReturnDate ? r->returnDate.toString() : "-")
                 << setw(11) << st << Util::money(r->totalPaid()) << "\n";
        }
    }

    vector<const Rental*> rentalsOf(int userId, RentalStatus status) const {
        vector<const Rental*> v;
        for (const auto& r : rentals) if (r.userId == userId && r.status == status) v.push_back(&r);
        return v;
    }

    // Asks for a rental id that must be part of `allowed`
    Rental& chooseRental(const vector<const Rental*>& allowed, const string& prompt) {
        int id = Input::readInt(prompt, 0, numeric_limits<int>::max());
        if (id == 0) throw ValidationException("Operation cancelled.");
        for (const Rental* r : allowed) if (r->id == id) return *findRental(id);
        throw NotFoundException("Rental #" + to_string(id) + " is not in the list above.");
    }

    // ------------------------------------------------------------ Feature 10: invoice
    string buildInvoice(const Rental& r) const {
        const User* u = findUserById(r.userId);
        const Car* c = findCar(r.carId);
        int lateDays = 0;
        if (r.hasReturnDate) lateDays = max(0, static_cast<int>(r.returnDate.toDays() - r.end.toDays()));
        ostringstream o;
        o << Util::rule(56, '=') << "\n"
          << "                 CAR RENTAL INVOICE\n"
          << Util::rule(56, '=') << "\n"
          << "Invoice No  : INV-" << setfill('0') << setw(5) << r.id << setfill(' ') << "\n"
          << "Issued On   : " << Date::today().toString() << " " << Util::timeNow() << "\n"
          << Util::rule(56) << "\n"
          << "Customer    : " << (u ? u->getName() : "Unknown") << " (" << (u ? u->getEmail() : "-") << ")\n"
          << "Car         : " << (c ? c->fullName() + " - " + c->getType() + ", " + c->getColor() : "Deleted car") << "\n"
          << "Rental from : " << r.start.toString() << " to " << r.end.toString() << " (" << r.days() << " day(s))\n"
          << "Returned on : " << (r.hasReturnDate ? r.returnDate.toString() : "-") << "\n"
          << Util::rule(56) << "\n"
          << "Daily rate  : " << Util::money(c ? c->getDailyRate() : (r.days() ? r.base / r.days() : 0)) << " EGP\n"
          << "Price       : " << Util::money(r.base) << " EGP\n"
          << "Discount    : -" << Util::money(r.discount) << " EGP"
          << (r.coupon.empty() ? "" : "  (coupon " + r.coupon + ")") << "\n"
          << "Late fee    : " << Util::money(r.lateFee) << " EGP  (" << lateDays << " late day(s))\n"
          << Util::rule(56) << "\n"
          << "TOTAL       : " << Util::money(r.totalPaid()) << " EGP\n"
          << Util::rule(56, '=') << "\n";
        return o.str();
    }

    void saveInvoiceToFile(const Rental& r) const {
        string fileName = "invoice_" + to_string(r.id) + ".txt";
        ofstream out(fileName, ios::trunc);
        if (!out) throw FileException("Could not save invoice file: " + fileName);
        out << buildInvoice(r);
        out.flush();
        if (!out) throw FileException("Could not write invoice file: " + fileName);
        cout << "Invoice saved to file: " << fileName << "\n";
    }

    // ------------------------------------------------------------ account actions
    void registerCustomer() {
        cout << "\n--- Register a new customer ---\n";
        string name = Input::readName("Full name: ");
        string email;
        while (true) {
            email = Input::readEmail("Email: ");
            if (!findUserByEmail(email)) break;
            cout << "  This email is already registered.\n";
        }
        string password;
        while (true) {
            password = Input::readPassword("Password (min 6 chars, letters + digits): ");
            if (password == Input::readLine("Confirm password: ")) break;
            cout << "  Passwords do not match.\n";
        }
        string salt = PasswordHasher::generateSalt();
        users.push_back(make_unique<Customer>(nextUserId(), name, email, salt,
                                              PasswordHasher::hashWithSalt(password, salt), 0.0));
        saveAll();
        cout << "Account created successfully. You can log in now.\n";
    }

    User* login() {
        cout << "\n--- Login ---\n";
        for (int attempt = 1; attempt <= 3; ++attempt) {
            string email = Util::toLower(Input::readLine("Email: "));
            string password = Input::readLine("Password: ");
            User* u = findUserByEmail(email);
            if (u && u->verifyPassword(password)) {
                cout << "\nWelcome, " << u->getName() << " (" << u->role() << ")\n";
                return u;
            }
            cout << "  Wrong email or password (attempt " << attempt << " of 3).\n";
        }
        throw AuthenticationException("Too many failed login attempts.");
    }

public:
    // ------------------------------------------------------------ program entry
    void start() {
        loadAll();
        seedIfEmpty();
        while (true) {
            cout << "\n" << Util::rule(50, '=') << "\n        CAR RENTAL SYSTEM - MAIN MENU\n"
                 << Util::rule(50, '=') << "\n 1. Login\n 2. Register (new customer)\n 0. Exit\n";
            int choice = Input::readInt("Choose: ", 0, 2);
            if (choice == 0) { cout << "Goodbye!\n"; return; }
            if (choice == 1) {
                User* u = nullptr;
                guarded([&] { u = login(); }, false);
                if (u) u->run(*this);   // polymorphic call: Admin or Customer menu
            } else {
                guarded([&] { registerCustomer(); });
            }
        }
    }

    // ------------------------------------------------------------ Feature 6: search & filter
    void browseCars() const {
        cout << "\n--- All cars ---\n";
        printCars(allCarPointers());
    }

    void searchCars() const {
        cout << "\n--- Search and filter ---\n";
        string keyword = Util::toLower(Input::readLine("Keyword in type/brand/model/color (Enter = all): "));
        auto minP = Input::readOptionalDouble("Minimum daily price (Enter = skip): ", 0, 1e7);
        auto maxP = Input::readOptionalDouble("Maximum daily price (Enter = skip): ", 0, 1e7);
        if (minP && maxP && *minP > *maxP) throw ValidationException("Minimum price cannot be greater than maximum price.");
        cout << "Sort by: 1) No sorting  2) Cheapest first  3) Newest first\n";
        int sortChoice = Input::readInt("Choose: ", 1, 3);

        vector<const Car*> result;
        for (const auto& c : cars) {
            if (!keyword.empty()) {
                string hay = Util::toLower(c.getType() + " " + c.getBrand() + " " + c.getModel() + " " + c.getColor());
                if (hay.find(keyword) == string::npos) continue;
            }
            if (minP && c.getDailyRate() < *minP) continue;
            if (maxP && c.getDailyRate() > *maxP) continue;
            result.push_back(&c);
        }
        if (sortChoice == 2)
            stable_sort(result.begin(), result.end(), [](const Car* a, const Car* b) { return a->getDailyRate() < b->getDailyRate(); });
        else if (sortChoice == 3)
            stable_sort(result.begin(), result.end(), [](const Car* a, const Car* b) { return a->getYear() > b->getYear(); });
        cout << "\nResults: " << result.size() << " car(s)\n";
        printCars(result);
    }

    // ------------------------------------------------------------ Customer: booking (Features 2, 5, 7)
    void bookCar(Customer& customer) {
        cout << "\n--- Rent now / reserve in advance ---\n";
        printCars(allCarPointers());
        int carId = Input::readInt("Car ID (0 = cancel): ", 0, numeric_limits<int>::max());
        if (carId == 0) return;
        Car& car = getCar(carId);
        if (car.getStatus() == CarStatus::UnderMaintenance)
            throw CarNotAvailableException("This car is under maintenance and cannot be rented.");

        Date today = Date::today();
        Date start;
        while (true) {
            start = Input::readOptionalDate("Start date YYYY-MM-DD (Enter = today " + today.toString() + "): ").value_or(today);
            if (!(start < today)) break;
            cout << "  The start date cannot be in the past.\n";
        }
        Date end;
        while (true) {
            end = Input::readDate("End date YYYY-MM-DD: ");
            if (!(end <= start)) {
                if (end.toDays() - start.toDays() <= 365) break;
                cout << "  Maximum rental length is 365 days.\n";
            } else cout << "  The end date must be after the start date.\n";
        }
        ensureCarIsFree(carId, start, end);   // overlap check

        // Optional coupon (re-ask until valid or empty)
        const Coupon* coupon = nullptr;
        while (true) {
            string code = Util::toUpper(Input::readLine("Coupon code (Enter = none): "));
            if (code.empty()) break;
            Coupon* c = findCoupon(code);
            if (!c) cout << "  Coupon not found.\n";
            else if (!c->isActive()) cout << "  This coupon is disabled.\n";
            else if (c->isExpired(today)) cout << "  This coupon expired on " << c->getExpiry().toString() << ".\n";
            else { coupon = c; cout << "  Coupon accepted: " << c->describe() << " off.\n"; break; }
        }

        int days = static_cast<int>(end.toDays() - start.toDays());
        PriceBreakdown p = PricingEngine::calculate(car.getDailyRate(), days, finishedRentalsOf(customer.getId()), coupon);

        cout << "\n" << Util::rule(44) << "\n Car      : " << car.fullName()
             << "\n Period   : " << start.toString() << " -> " << end.toString() << " (" << days << " day(s))"
             << "\n Price    : " << Util::money(p.dailyRate) << " x " << p.days << " = " << Util::money(p.base) << " EGP"
             << "\n Discount : -" << Util::money(p.totalDiscount) << " EGP";
        if (!p.autoReason.empty()) cout << "  (auto: " << Util::trim(p.autoReason) << ")";
        cout << "\n TOTAL    : " << Util::money(p.total) << " EGP"
             << "\n Balance  : " << Util::money(customer.getBalance()) << " EGP\n" << Util::rule(44) << "\n";

        if (!Input::readYesNo("Confirm booking and pay now?")) { cout << "Booking cancelled.\n"; return; }

        customer.withdraw(p.total);   // throws InsufficientBalanceException when balance is too low
        Rental r;
        r.id = nextRentalId(); r.userId = customer.getId(); r.carId = carId; r.start = start; r.end = end;
        r.status = (start == today) ? RentalStatus::Active : RentalStatus::Reserved;
        r.base = p.base; r.discount = p.totalDiscount; r.coupon = coupon ? coupon->getCode() : "";
        rentals.push_back(r);
        logTransaction(customer.getId(), "Rental Payment", p.total, customer.getBalance(),
                       "Rental #" + to_string(r.id) + " " + car.fullName());
        saveAll();
        if (r.status == RentalStatus::Active)
            cout << "Car rented successfully! Rental #" << r.id << " is now ACTIVE.\n";
        else
            cout << "Reservation confirmed! Rental #" << r.id << " starts on " << start.toString()
                 << ". Use 'Pick up a reserved car' on that day.\n";
    }

    void showMyRentals(const Customer& customer) const {
        cout << "\n--- My rentals ---\n";
        vector<const Rental*> mine;
        for (const auto& r : rentals) if (r.userId == customer.getId()) mine.push_back(&r);
        printRentals(mine, false);
    }

    void pickUpReserved(Customer& customer) {
        cout << "\n--- Pick up a reserved car ---\n";
        Date today = Date::today();
        vector<const Rental*> ready;
        for (const Rental* r : rentalsOf(customer.getId(), RentalStatus::Reserved))
            if (r->start <= today) ready.push_back(r);
        if (ready.empty()) { cout << "You have no reservation that starts today or earlier.\n"; return; }
        printRentals(ready, false);
        Rental& r = chooseRental(ready, "Rental ID to pick up (0 = cancel): ");
        Car& car = getCar(r.carId);
        if (car.getStatus() == CarStatus::UnderMaintenance)
            throw CarNotAvailableException("The car is under maintenance. You may cancel the reservation for a refund.");
        if (hasActiveRental(r.carId))
            throw CarNotAvailableException("The previous customer has not returned the car yet.");
        r.status = RentalStatus::Active;
        saveAll();
        cout << "Enjoy your ride! Rental #" << r.id << " is now ACTIVE.\n";
    }

    void cancelReservation(Customer& customer) {
        cout << "\n--- Cancel a reservation ---\n";
        auto list = rentalsOf(customer.getId(), RentalStatus::Reserved);
        if (list.empty()) { cout << "You have no reservations.\n"; return; }
        printRentals(list, false);
        Rental& r = chooseRental(list, "Rental ID to cancel (0 = back): ");
        if (!Input::readYesNo("Cancel and refund " + Util::money(r.prepaid()) + " EGP?")) return;
        r.status = RentalStatus::Cancelled;
        customer.deposit(r.prepaid());
        logTransaction(customer.getId(), "Refund", r.prepaid(), customer.getBalance(),
                       "Cancelled reservation #" + to_string(r.id));
        saveAll();
        cout << "Reservation cancelled. " << Util::money(r.prepaid()) << " EGP refunded to your balance.\n";
    }

    // Return a car: late fee, mileage, invoice and rating (Features 2, 8, 10, 11)
    void returnCar(Customer& customer) {
        cout << "\n--- Return a car ---\n";
        auto active = rentalsOf(customer.getId(), RentalStatus::Active);
        if (active.empty()) { cout << "You have no active rentals.\n"; return; }
        printRentals(active, false);
        Rental& r = chooseRental(active, "Rental ID to return (0 = cancel): ");

        Date today = Date::today();
        Date returnDate;
        while (true) {
            returnDate = Input::readOptionalDate("Return date YYYY-MM-DD (Enter = today " + today.toString() + "): ").value_or(today);
            if (!(returnDate < r.start)) break;
            cout << "  The return date cannot be before the start date (" << r.start.toString() << ").\n";
        }
        int km = Input::readInt("Distance driven during the rental (km): ", 0, 100000);

        Car& car = getCar(r.carId);
        int lateDays = max(0, static_cast<int>(returnDate.toDays() - r.end.toDays()));
        double fee = PricingEngine::lateFee(car.getDailyRate(), lateDays);
        if (fee > 0) {
            cout << "Late return: " << lateDays << " day(s) x " << Util::money(car.getDailyRate())
                 << " x " << PricingEngine::LATE_FEE_MULTIPLIER << " = " << Util::money(fee) << " EGP late fee.\n";
            customer.withdraw(fee);   // throws if balance is not enough; nothing is changed in that case
            logTransaction(customer.getId(), "Late Fee", fee, customer.getBalance(),
                           "Late return of rental #" + to_string(r.id));
        }
        r.status = RentalStatus::Returned;
        r.returnDate = returnDate; r.hasReturnDate = true; r.lateFee = fee;
        car.addMileage(km);
        saveAll();

        cout << "\nCar returned successfully.\n";
        if (car.needsService())
            cout << "[Maintenance alert] " << car.fullName() << " reached " << car.getMileage()
                 << " km. It is now due for service.\n";
        cout << "\n" << buildInvoice(r);
        try { saveInvoiceToFile(r); } catch (const FileException& e) { cout << "[Warning] " << e.what() << "\n"; }

        if (Input::readYesNo("Would you like to rate this car now?")) addRating(r.id, customer.getId(), "CAR", r.carId);
    }

    void rateReturnedCar(Customer& customer) {
        cout << "\n--- Rate a returned car ---\n";
        vector<const Rental*> list;
        for (const Rental* r : rentalsOf(customer.getId(), RentalStatus::Returned))
            if (!isRated(r->id, "CAR")) list.push_back(r);
        if (list.empty()) { cout << "Nothing to rate: all your returned rentals are already rated.\n"; return; }
        printRentals(list, false);
        Rental& r = chooseRental(list, "Rental ID to rate (0 = cancel): ");
        addRating(r.id, customer.getId(), "CAR", r.carId);
    }

    void viewInvoice(const Customer& customer) {
        cout << "\n--- My invoices ---\n";
        auto list = rentalsOf(customer.getId(), RentalStatus::Returned);
        if (list.empty()) { cout << "You have no completed rentals yet.\n"; return; }
        printRentals(list, false);
        Rental& r = chooseRental(list, "Rental ID to show invoice (0 = cancel): ");
        cout << "\n" << buildInvoice(r);
        if (Input::readYesNo("Save this invoice to a text file?")) saveInvoiceToFile(r);
    }

    // ------------------------------------------------------------ Feature 9: balance
    void depositMoney(Customer& customer) {
        double amount = Input::readDouble("Amount to deposit (1 - 1,000,000): ", 1, 1000000);
        customer.deposit(amount);
        logTransaction(customer.getId(), "Deposit", amount, customer.getBalance(), "Balance top-up");
        saveAll();
        cout << "Deposited " << Util::money(amount) << " EGP. New balance: " << Util::money(customer.getBalance()) << " EGP\n";
    }

    void withdrawMoney(Customer& customer) {
        double amount = Input::readDouble("Amount to withdraw (1 - 1,000,000): ", 1, 1000000);
        customer.withdraw(amount);
        logTransaction(customer.getId(), "Withdraw", amount, customer.getBalance(), "Cash withdrawal");
        saveAll();
        cout << "Withdrew " << Util::money(amount) << " EGP. New balance: " << Util::money(customer.getBalance()) << " EGP\n";
    }

    void balanceMenu(Customer& customer) {
        while (true) {
            cout << "\n--- Balance ---\n Current balance: " << Util::money(customer.getBalance())
                 << " EGP\n 1. Deposit\n 2. Withdraw\n 0. Back\n";
            int ch = Input::readInt("Choose: ", 0, 2);
            if (ch == 0) return;
            guarded([&] { ch == 1 ? depositMoney(customer) : withdrawMoney(customer); }, false);
        }
    }

    void printTransactions(const vector<const Transaction*>& list, bool showUser) const {
        if (list.empty()) { cout << "No transactions found.\n"; return; }
        cout << left << setw(5) << "ID";
        if (showUser) cout << setw(16) << "User";
        cout << setw(16) << "Type" << setw(12) << "Amount" << setw(12) << "Balance" << setw(11) << "Date"
             << setw(9) << "Time" << "Note\n" << Util::rule(showUser ? 108 : 92) << "\n";
        for (const Transaction* t : list) {
            cout << left << setw(5) << t->id;
            if (showUser) cout << setw(16) << Util::fit(userName(t->userId), 15);
            cout << setw(16) << t->type << setw(12) << Util::money(t->amount) << setw(12) << Util::money(t->balanceAfter)
                 << setw(11) << t->date << setw(9) << t->time << Util::fit(t->note, 30) << "\n";
        }
    }

    void showMyTransactions(const Customer& customer) const {
        cout << "\n--- My transaction history ---\n";
        vector<const Transaction*> mine;
        for (const auto& t : transactions) if (t.userId == customer.getId()) mine.push_back(&t);
        printTransactions(mine, false);
    }

    // ------------------------------------------------------------ Admin: cars (Feature 1)
    void addCar() {
        cout << "\n--- Add a car ---\n";
        string brand = Input::readText("Brand: ");
        string model = Input::readText("Model: ");
        string type = Input::readText("Type (Sedan, SUV, ...): ");
        string color = Input::readText("Color: ");
        Date today = Date::today();
        int year = Input::readInt("Year: ", 1990, today.year + 1);
        double rate = Input::readDouble("Daily rate (EGP): ", 1, 100000);
        int mileage = Input::readInt("Current mileage (km): ", 0, 2000000);
        int alert = Input::readInt("Service alert at mileage (km, above current): ", mileage + 1, 3000000);
        Date lastService;
        while (true) {
            lastService = Input::readOptionalDate("Last service date (Enter = today): ").value_or(today);
            if (lastService <= today) break;
            cout << "  The service date cannot be in the future.\n";
        }
        cars.emplace_back(nextCarId(), brand, model, type, color, year, rate, mileage, CarStatus::Available, lastService, alert);
        saveAll();
        cout << "Car added with ID " << cars.back().getId() << ".\n";
    }

    void editCar() {
        cout << "\n--- Edit a car (press Enter to keep the current value) ---\n";
        printCars(allCarPointers());
        int id = Input::readInt("Car ID to edit (0 = cancel): ", 0, numeric_limits<int>::max());
        if (id == 0) return;
        Car& c = getCar(id);
        if (auto v = Input::readOptionalText("Brand [" + c.getBrand() + "]: ")) c.setBrand(*v);
        if (auto v = Input::readOptionalText("Model [" + c.getModel() + "]: ")) c.setModel(*v);
        if (auto v = Input::readOptionalText("Type [" + c.getType() + "]: ")) c.setType(*v);
        if (auto v = Input::readOptionalText("Color [" + c.getColor() + "]: ")) c.setColor(*v);
        if (auto v = Input::readOptionalInt("Year [" + to_string(c.getYear()) + "]: ", 1990, Date::today().year + 1)) c.setYear(*v);
        if (auto v = Input::readOptionalDouble("Daily rate [" + Util::money(c.getDailyRate()) + "]: ", 1, 100000)) c.setDailyRate(*v);
        if (auto v = Input::readOptionalInt("Mileage [" + to_string(c.getMileage()) + "]: ", 0, 2000000)) c.setMileage(*v);
        if (auto v = Input::readOptionalInt("Service alert mileage [" + to_string(c.getServiceAlertMileage()) + "]: ", 1, 3000000))
            c.setServiceAlertMileage(*v);
        saveAll();
        cout << "Car updated.\n";
    }

    void deleteCar() {
        cout << "\n--- Delete a car ---\n";
        printCars(allCarPointers());
        int id = Input::readInt("Car ID to delete (0 = cancel): ", 0, numeric_limits<int>::max());
        if (id == 0) return;
        Car& c = getCar(id);
        for (const auto& r : rentals)
            if (r.carId == id && (r.status == RentalStatus::Active || r.status == RentalStatus::Reserved))
                throw CarNotAvailableException("This car has active or reserved rentals and cannot be deleted.");
        if (!Input::readYesNo("Delete " + c.fullName() + "?")) return;
        cars.erase(remove_if(cars.begin(), cars.end(), [id](const Car& x) { return x.getId() == id; }), cars.end());
        saveAll();
        cout << "Car deleted.\n";
    }

    void manageCars() {
        while (true) {
            cout << "\n--- Manage cars ---\n 1. List cars\n 2. Add car\n 3. Edit car\n 4. Delete car\n 5. Search / filter\n 0. Back\n";
            int ch = Input::readInt("Choose: ", 0, 5);
            if (ch == 0) return;
            guarded([&] {
                switch (ch) {
                    case 1: browseCars(); break;
                    case 2: addCar(); break;
                    case 3: editCar(); break;
                    case 4: deleteCar(); break;
                    default: searchCars(); break;
                }
            });
        }
    }

    // ------------------------------------------------------------ Admin: views
    void listUsers() const {
        cout << "\n--- All users ---\n";
        cout << left << setw(5) << "ID" << setw(18) << "Name" << setw(28) << "Email" << setw(10) << "Role"
             << setw(12) << "Balance" << "Rating\n" << Util::rule(84) << "\n";
        for (const auto& u : users) {
            cout << left << setw(5) << u->getId() << setw(18) << Util::fit(u->getName(), 17)
                 << setw(28) << Util::fit(u->getEmail(), 27) << setw(10) << u->role()
                 << setw(12) << (u->role() == "Customer" ? Util::money(u->getBalance()) : "-")
                 << (u->role() == "Customer" ? ratingText("USER", u->getId()) : "-") << "\n";
        }
    }

    void listAllTransactions() const {
        cout << "\n--- All transactions ---\n";
        vector<const Transaction*> all;
        for (const auto& t : transactions) all.push_back(&t);
        printTransactions(all, true);
    }

    void listAllRentals() const {
        cout << "\n--- All rentals ---\n";
        vector<const Rental*> all;
        for (const auto& r : rentals) all.push_back(&r);
        printRentals(all, true);
    }

    // ------------------------------------------------------------ Admin: coupons (Feature 7)
    void listCoupons() const {
        cout << "\n--- Coupons ---\n";
        if (coupons.empty()) { cout << "No coupons.\n"; return; }
        Date today = Date::today();
        cout << left << setw(14) << "Code" << setw(10) << "Type" << setw(14) << "Value" << setw(13) << "Expires" << "State\n"
             << Util::rule(60) << "\n";
        for (const auto& c : coupons) {
            cout << left << setw(14) << c.getCode() << setw(10) << (c.getType() == CouponType::Percent ? "Percent" : "Fixed")
                 << setw(14) << c.describe() << setw(13) << c.getExpiry().toString()
                 << (c.isExpired(today) ? "Expired" : (c.isActive() ? "Active" : "Disabled")) << "\n";
        }
        cout << "\nAutomatic discounts: " << PricingEngine::LONG_RENTAL_PERCENT << "% for rentals of "
             << PricingEngine::LONG_RENTAL_DAYS << "+ days, " << PricingEngine::REPEAT_PERCENT << "% for customers with "
             << PricingEngine::REPEAT_CUSTOMER_RENTALS << "+ finished rentals.\n";
    }

    void addCoupon() {
        cout << "\n--- Add a coupon ---\n";
        string code;
        while (true) {
            code = Util::toUpper(Input::readText("Code (letters/digits, max 15): ", 15));
            bool ok = true;
            for (char c : code) if (!isalnum(static_cast<unsigned char>(c))) ok = false;
            if (!ok) { cout << "  Only letters and digits are allowed.\n"; continue; }
            if (findCoupon(code)) { cout << "  This code already exists.\n"; continue; }
            break;
        }
        int typeChoice = Input::readInt("Type: 1) Percentage  2) Fixed amount: ", 1, 2);
        double value = (typeChoice == 1) ? Input::readDouble("Percentage (1-100): ", 1, 100)
                                         : Input::readDouble("Fixed amount (EGP): ", 1, 100000);
        Date today = Date::today();
        Date expiry;
        while (true) {
            expiry = Input::readDate("Expiry date YYYY-MM-DD: ");
            if (!(expiry < today)) break;
            cout << "  The expiry date cannot be in the past.\n";
        }
        coupons.emplace_back(code, typeChoice == 1 ? CouponType::Percent : CouponType::Fixed, value, expiry);
        saveAll();
        cout << "Coupon " << code << " created.\n";
    }

    void deleteCoupon() {
        listCoupons();
        string code = Util::toUpper(Input::readLine("Coupon code to delete (Enter = cancel): "));
        if (code.empty()) return;
        if (!findCoupon(code)) throw NotFoundException("Coupon " + code + " does not exist.");
        coupons.erase(remove_if(coupons.begin(), coupons.end(), [&](const Coupon& c) { return c.getCode() == code; }), coupons.end());
        saveAll();
        cout << "Coupon deleted.\n";
    }

    void manageCoupons() {
        while (true) {
            cout << "\n--- Manage coupons ---\n 1. List coupons\n 2. Add coupon\n 3. Delete coupon\n 0. Back\n";
            int ch = Input::readInt("Choose: ", 0, 3);
            if (ch == 0) return;
            guarded([&] {
                if (ch == 1) listCoupons();
                else if (ch == 2) addCoupon();
                else deleteCoupon();
            });
        }
    }

    // ------------------------------------------------------------ Admin: maintenance (Feature 11)
    void showMaintenanceAlerts() const {
        int due = 0;
        for (const auto& c : cars) if (c.needsService() && c.getStatus() != CarStatus::UnderMaintenance) ++due;
        if (due > 0) cout << "\n[ALERT] " << due << " car(s) reached the service mileage. See 'Car maintenance'.\n";
    }

    void listMaintenance() const {
        cout << "\n--- Maintenance overview ---\n";
        cout << left << setw(5) << "ID" << setw(22) << "Car" << setw(10) << "Mileage" << setw(12) << "Alert at"
             << setw(13) << "Last service" << setw(13) << "State" << "Note\n" << Util::rule(84) << "\n";
        for (const auto& c : cars) {
            cout << left << setw(5) << c.getId() << setw(22) << Util::fit(c.fullName(), 21) << setw(10) << c.getMileage()
                 << setw(12) << c.getServiceAlertMileage() << setw(13) << c.getLastServiceDate().toString()
                 << setw(13) << carStatusText(c) << (c.needsService() ? "SERVICE DUE" : "") << "\n";
        }
    }

    void sendToMaintenance() {
        listMaintenance();
        int id = Input::readInt("Car ID to send to maintenance (0 = cancel): ", 0, numeric_limits<int>::max());
        if (id == 0) return;
        Car& c = getCar(id);
        if (c.getStatus() == CarStatus::UnderMaintenance) throw ValidationException("The car is already under maintenance.");
        if (hasActiveRental(id)) throw CarNotAvailableException("The car is currently rented. Wait until it is returned.");
        int futureBookings = 0;
        for (const auto& r : rentals) if (r.carId == id && r.status == RentalStatus::Reserved) ++futureBookings;
        c.setStatus(CarStatus::UnderMaintenance);
        saveAll();
        cout << c.fullName() << " is now UNDER MAINTENANCE and cannot be rented.\n";
        if (futureBookings > 0)
            cout << "[Note] " << futureBookings << " existing reservation(s) cannot be picked up until maintenance ends (customers may cancel for a refund).\n";
    }

    void finishMaintenance() {
        listMaintenance();
        int id = Input::readInt("Car ID that finished maintenance (0 = cancel): ", 0, numeric_limits<int>::max());
        if (id == 0) return;
        Car& c = getCar(id);
        if (c.getStatus() != CarStatus::UnderMaintenance) throw ValidationException("This car is not under maintenance.");
        int nextAlert = Input::readInt("Next service alert at mileage (km, above " + to_string(c.getMileage()) + "): ",
                                       c.getMileage() + 1, 3000000);
        c.setServiceAlertMileage(nextAlert);
        c.setLastServiceDate(Date::today());
        c.setStatus(CarStatus::Available);
        saveAll();
        cout << c.fullName() << " is available again. Last service date set to today.\n";
    }

    void maintenanceMenu() {
        while (true) {
            cout << "\n--- Car maintenance ---\n 1. Overview and alerts\n 2. Send a car to maintenance\n"
                 << " 3. Finish maintenance\n 0. Back\n";
            int ch = Input::readInt("Choose: ", 0, 3);
            if (ch == 0) return;
            guarded([&] {
                if (ch == 1) listMaintenance();
                else if (ch == 2) sendToMaintenance();
                else finishMaintenance();
            });
        }
    }

    // ------------------------------------------------------------ Admin: ratings of customers (Feature 8)
    void rateCustomer(const Admin& admin) {
        cout << "\n--- Rate a customer ---\n";
        vector<const Rental*> list;
        for (const auto& r : rentals)
            if (r.status == RentalStatus::Returned && !isRated(r.id, "USER")) list.push_back(&r);
        if (list.empty()) { cout << "No returned rentals are waiting for a customer rating.\n"; return; }
        printRentals(list, true);
        Rental& r = chooseRental(list, "Rental ID (0 = cancel): ");
        addRating(r.id, admin.getId(), "USER", r.userId);
    }

    // ------------------------------------------------------------ Admin: reports (Feature 12)
    void dailyRevenue() const {
        Date d = Input::readOptionalDate("Date YYYY-MM-DD (Enter = today): ").value_or(Date::today());
        double sum = 0;
        for (const auto& t : transactions) if (t.date == d.toString()) sum += revenueSign(t) * t.amount;
        cout << "Revenue on " << d.toString() << ": " << Util::money(sum) << " EGP\n";
    }

    void monthlyRevenue() const {
        Date today = Date::today();
        int y = Input::readInt("Year (e.g. " + to_string(today.year) + "): ", 1900, 2200);
        int m = Input::readInt("Month (1-12): ", 1, 12);
        ostringstream key;
        key << setfill('0') << setw(4) << y << "-" << setw(2) << m;
        double sum = 0;
        for (const auto& t : transactions) if (t.date.substr(0, 7) == key.str()) sum += revenueSign(t) * t.amount;
        cout << "Revenue in " << key.str() << ": " << Util::money(sum) << " EGP\n";
    }

    void mostRentedCar() const {
        map<int, int> counts;
        for (const auto& r : rentals) if (r.status != RentalStatus::Cancelled) counts[r.carId]++;
        if (counts.empty()) { cout << "No rentals yet.\n"; return; }
        auto best = max_element(counts.begin(), counts.end(),
                                [](const auto& a, const auto& b) { return a.second < b.second; });
        cout << "Most rented car: " << carLabel(best->first) << " with " << best->second << " rental(s).\n";
    }

    void bestCustomer() const {
        map<int, double> spent;
        for (const auto& t : transactions) {
            double s = revenueSign(t);
            if (s != 0.0) spent[t.userId] += s * t.amount;
        }
        if (spent.empty()) { cout << "No payments yet.\n"; return; }
        auto best = max_element(spent.begin(), spent.end(),
                                [](const auto& a, const auto& b) { return a.second < b.second; });
        cout << "Best customer: " << userName(best->first) << " - total spent " << Util::money(best->second) << " EGP.\n";
    }

    void availabilityReport() const {
        int rented = 0, maintenance = 0, available = 0;
        for (const auto& c : cars) {
            if (c.getStatus() == CarStatus::UnderMaintenance) ++maintenance;
            else if (hasActiveRental(c.getId())) ++rented;
            else ++available;
        }
        cout << "Total cars       : " << cars.size() << "\nAvailable        : " << available
             << "\nRented now       : " << rented << "\nUnder maintenance: " << maintenance << "\n";
    }

    void reportsMenu() {
        while (true) {
            cout << "\n--- Admin reports ---\n 1. Daily revenue\n 2. Monthly revenue\n 3. Most rented car\n"
                 << " 4. Best customer\n 5. Available vs rented cars\n 0. Back\n";
            int ch = Input::readInt("Choose: ", 0, 5);
            if (ch == 0) return;
            guarded([&] {
                switch (ch) {
                    case 1: dailyRevenue(); break;
                    case 2: monthlyRevenue(); break;
                    case 3: mostRentedCar(); break;
                    case 4: bestCustomer(); break;
                    default: availabilityReport(); break;
                }
            });
        }
    }
};

// ============================================================================
//  Role menus (Feature 1: customers can never reach the admin menu)
// ============================================================================
void Customer::run(RentalSystem& sys) {
    while (true) {
        cout << "\n" << Util::rule(50, '=') << "\n CUSTOMER MENU - " << name << "   Balance: "
             << Util::money(balance) << " EGP\n" << Util::rule(50, '=') << "\n"
             << "  1. Browse all cars\n  2. Search and filter cars\n  3. Rent now / reserve in advance\n"
             << "  4. My rentals\n  5. Pick up a reserved car\n  6. Cancel a reservation\n  7. Return a car\n"
             << "  8. Rate a returned car\n  9. View / save invoice\n 10. Balance (deposit / withdraw)\n"
             << " 11. Transaction history\n  0. Logout\n";
        int ch = Input::readInt("Choose: ", 0, 11);
        if (ch == 0) { cout << "Logged out.\n"; return; }
        if (ch == 10) { sys.balanceMenu(*this); continue; }
        guarded([&] {
            switch (ch) {
                case 1: sys.browseCars(); break;
                case 2: sys.searchCars(); break;
                case 3: sys.bookCar(*this); break;
                case 4: sys.showMyRentals(*this); break;
                case 5: sys.pickUpReserved(*this); break;
                case 6: sys.cancelReservation(*this); break;
                case 7: sys.returnCar(*this); break;
                case 8: sys.rateReturnedCar(*this); break;
                case 9: sys.viewInvoice(*this); break;
                default: sys.showMyTransactions(*this); break;
            }
        });
    }
}

void Admin::run(RentalSystem& sys) {
    sys.showMaintenanceAlerts();
    while (true) {
        cout << "\n" << Util::rule(50, '=') << "\n ADMIN MENU - " << name << "\n" << Util::rule(50, '=') << "\n"
             << " 1. Manage cars (list / add / edit / delete / search)\n 2. View all users\n"
             << " 3. View all transactions\n 4. View all rentals\n 5. Manage coupons\n"
             << " 6. Car maintenance\n 7. Reports\n 8. Rate a customer\n 0. Logout\n";
        int ch = Input::readInt("Choose: ", 0, 8);
        if (ch == 0) { cout << "Logged out.\n"; return; }
        if (ch == 1) { sys.manageCars(); continue; }
        if (ch == 5) { sys.manageCoupons(); continue; }
        if (ch == 6) { sys.maintenanceMenu(); continue; }
        if (ch == 7) { sys.reportsMenu(); continue; }
        guarded([&] {
            switch (ch) {
                case 2: sys.listUsers(); break;
                case 3: sys.listAllTransactions(); break;
                case 4: sys.listAllRentals(); break;
                default: sys.rateCustomer(*this); break;
            }
        });
    }
}

// ============================================================================
//  main
// ============================================================================
int main() {
    try {
        RentalSystem system;
        system.start();
    } catch (const EndOfInputException&) {
        cout << "\nInput closed. All data was already saved. Goodbye!\n";
    } catch (const exception& e) {
        cerr << "Fatal error: " << e.what() << "\n";
        return 1;
    }
    return 0;
}

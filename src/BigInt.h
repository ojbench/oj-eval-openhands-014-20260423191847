
#ifndef BIGINT_H
#define BIGINT_H

#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <iomanip>

class BigInt {
public:
    static const long long BASE = 1000000000;
    std::vector<long long> digits;
    bool negative;

    BigInt() : negative(false) {}
    BigInt(long long v) {
        if (v < 0) {
            negative = true;
            v = -v;
        } else {
            negative = false;
        }
        if (v == 0) digits.push_back(0);
        while (v > 0) {
            digits.push_back(v % BASE);
            v /= BASE;
        }
    }
    BigInt(std::string s) {
        if (s.empty()) {
            negative = false;
            digits.push_back(0);
            return;
        }
        if (s[0] == '-') {
            negative = true;
            s = s.substr(1);
        } else {
            negative = false;
        }
        for (int i = s.size(); i > 0; i -= 9) {
            if (i < 9)
                digits.push_back(stoll(s.substr(0, i)));
            else
                digits.push_back(stoll(s.substr(i - 9, 9)));
        }
        trim();
    }

    void trim() {
        while (digits.size() > 1 && digits.back() == 0)
            digits.pop_back();
        if (digits.empty()) {
            digits.push_back(0);
            negative = false;
        }
        if (digits.size() == 1 && digits[0] == 0)
            negative = false;
    }

    bool operator<(const BigInt& other) const {
        if (negative != other.negative)
            return negative;
        if (digits.size() != other.digits.size())
            return negative ? digits.size() > other.digits.size() : digits.size() < other.digits.size();
        for (int i = digits.size() - 1; i >= 0; i--) {
            if (digits[i] != other.digits[i])
                return negative ? digits[i] > other.digits[i] : digits[i] < other.digits[i];
        }
        return false;
    }

    bool operator>(const BigInt& other) const { return other < *this; }
    bool operator<=(const BigInt& other) const { return !(*this > other); }
    bool operator>=(const BigInt& other) const { return !(*this < other); }
    bool operator==(const BigInt& other) const {
        return negative == other.negative && digits == other.digits;
    }
    bool operator!=(const BigInt& other) const { return !(*this == other); }

    BigInt operator-() const {
        BigInt res = *this;
        if (res != 0) res.negative = !res.negative;
        return res;
    }

    BigInt operator+(const BigInt& other) const {
        if (negative == other.negative) {
            BigInt res;
            res.negative = negative;
            long long carry = 0;
            for (size_t i = 0; i < std::max(digits.size(), other.digits.size()) || carry; i++) {
                long long sum = carry + (i < digits.size() ? digits[i] : 0) + (i < other.digits.size() ? other.digits[i] : 0);
                res.digits.push_back(sum % BASE);
                carry = sum / BASE;
            }
            res.trim();
            return res;
        }
        return *this - (-other);
    }

    BigInt operator-(const BigInt& other) const {
        if (negative != other.negative)
            return *this + (-other);
        if (abs_less(other)) {
            BigInt res = other.abs_sub(*this);
            res.negative = !negative;
            res.trim();
            return res;
        }
        BigInt res = abs_sub(other);
        res.negative = negative;
        res.trim();
        return res;
    }

    BigInt operator*(const BigInt& other) const {
        BigInt res;
        res.negative = negative != other.negative;
        res.digits.resize(digits.size() + other.digits.size(), 0);
        for (size_t i = 0; i < digits.size(); i++) {
            long long carry = 0;
            for (size_t j = 0; j < other.digits.size() || carry; j++) {
                long long cur = res.digits[i + j] + digits[i] * (j < other.digits.size() ? other.digits[j] : 0) + carry;
                res.digits[i + j] = cur % BASE;
                carry = cur / BASE;
            }
        }
        res.trim();
        return res;
    }

    BigInt operator/(const BigInt& other) const {
        return divmod(other).first;
    }

    BigInt operator%(const BigInt& other) const {
        return divmod(other).second;
    }

    std::pair<BigInt, BigInt> divmod(const BigInt& other) const {
        if (other == 0) throw std::runtime_error("Division by zero");
        BigInt b = other;
        bool res_neg = negative != other.negative;
        bool rem_neg = negative;
        b.negative = false;
        BigInt a = *this;
        a.negative = false;

        BigInt q, r;
        q.digits.resize(a.digits.size());
        for (int i = a.digits.size() - 1; i >= 0; i--) {
            r = r * BASE + a.digits[i];
            long long low = 0, high = BASE - 1, best = 0;
            while (low <= high) {
                long long mid = (low + high) / 2;
                if (b * mid <= r) {
                    best = mid;
                    low = mid + 1;
                } else {
                    high = mid - 1;
                }
            }
            q.digits[i] = best;
            r = r - b * best;
        }
        q.negative = res_neg;
        r.negative = rem_neg;
        q.trim();
        r.trim();
        return {q, r};
    }

    // Python style floor division and modulo
    static std::pair<BigInt, BigInt> py_divmod(const BigInt& a, const BigInt& b) {
        auto dm = a.divmod(b);
        BigInt q = dm.first;
        BigInt r = dm.second;
        if (r != 0 && (a.negative != b.negative)) {
            q = q - 1;
            r = r + b;
        }
        return {q, r};
    }

    bool abs_less(const BigInt& other) const {
        if (digits.size() != other.digits.size())
            return digits.size() < other.digits.size();
        for (int i = digits.size() - 1; i >= 0; i--) {
            if (digits[i] != other.digits[i])
                return digits[i] < other.digits[i];
        }
        return false;
    }

    BigInt abs_sub(const BigInt& other) const {
        BigInt res;
        long long borrow = 0;
        for (size_t i = 0; i < digits.size(); i++) {
            long long sub = digits[i] - borrow - (i < other.digits.size() ? other.digits[i] : 0);
            if (sub < 0) {
                sub += BASE;
                borrow = 1;
            } else {
                borrow = 0;
            }
            res.digits.push_back(sub);
        }
        res.trim();
        return res;
    }

    std::string to_string() const {
        if (digits.empty() || (digits.size() == 1 && digits[0] == 0)) return "0";
        std::string s = negative ? "-" : "";
        s += std::to_string(digits.back());
        for (int i = digits.size() - 2; i >= 0; i--) {
            std::string t = std::to_string(digits[i]);
            s += std::string(9 - t.size(), '0') + t;
        }
        return s;
    }

    double to_double() const {
        return std::stod(to_string());
    }

    explicit operator bool() const {
        return !(digits.size() == 1 && digits[0] == 0);
    }
};

inline std::ostream& operator<<(std::ostream& os, const BigInt& bi) {
    os << bi.to_string();
    return os;
}

#endif

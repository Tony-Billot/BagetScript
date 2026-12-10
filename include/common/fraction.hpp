#pragma once

#include <algorithm>
#include <climits>
#include <cmath>
#include <stdexcept>

struct Fraction
{
    long long num = 0;
    long long den = 1;

    Fraction(double value = 0)
    {
        if (!std::isfinite(value) || std::abs(value) > 9e18)
        {
            throw std::overflow_error("nombre trop grand");
        }

        __int128 p0 = 0, q0 = 1, p1 = 1, q1 = 0;
        double x = value;
        while (true)
        {
            double a = std::floor(x);
            if (std::abs(a) > 9e18)
            {
                break;
            }
            __int128 p2 = (__int128)a * p1 + p0;
            __int128 q2 = (__int128)a * q1 + q0;
            if (q2 > LLONG_MAX || p2 > LLONG_MAX || p2 < -LLONG_MAX)
            {
                break;
            }
            p0 = p1; q0 = q1; p1 = p2; q1 = q2;
            if (x == a || std::abs(value - (double)p1 / (double)q1) <= 1e-15 * std::abs(value))
            {
                break;
            }
            x = 1 / (x - a);
        }
        num = (long long)p1;
        den = (long long)q1;
    }

    static Fraction make(__int128 n, __int128 d)
    {
        if (d < 0)
        {
            n = -n;
            d = -d;
        }
        __int128 a = n < 0 ? -n : n, b = d;
        while (b != 0)
        {
            a %= b;
            std::swap(a, b);
        }
        n /= a;
        d /= a;
        if (n > LLONG_MAX || n < -LLONG_MAX || d > LLONG_MAX)
        {
            return Fraction((double)n / (double)d);
        }
        Fraction result;
        result.num = (long long)n;
        result.den = (long long)d;
        return result;
    }

    operator double() const
    {
        return (double)num / (double)den;
    }
};

inline Fraction operator+(Fraction a, Fraction b) { return Fraction::make((__int128)a.num * b.den + (__int128)b.num * a.den, (__int128)a.den * b.den); }
inline Fraction operator-(Fraction a, Fraction b) { return Fraction::make((__int128)a.num * b.den - (__int128)b.num * a.den, (__int128)a.den * b.den); }
inline Fraction operator*(Fraction a, Fraction b) { return Fraction::make((__int128)a.num * b.num, (__int128)a.den * b.den); }
inline Fraction operator/(Fraction a, Fraction b) { return Fraction::make((__int128)a.num * b.den, (__int128)a.den * b.num); }
inline Fraction operator-(Fraction a) { a.num = -a.num; return a; }
inline bool operator==(Fraction a, Fraction b) { return a.num == b.num && a.den == b.den; }
inline bool operator!=(Fraction a, Fraction b) { return !(a == b); }
inline bool operator<(Fraction a, Fraction b) { return (__int128)a.num * b.den < (__int128)b.num * a.den; }
inline bool operator>(Fraction a, Fraction b) { return b < a; }
inline bool operator<= (Fraction a, Fraction b) { return !(b < a); }
inline bool operator>= (Fraction a, Fraction b) { return !(a < b); }
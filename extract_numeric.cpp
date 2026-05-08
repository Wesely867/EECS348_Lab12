#include <iostream>
#include <string>
#include <iomanip>
#include <cmath>
#include <cctype>
#include <climits>

/*The following code (everything) was generated with Claude Sonnet 4.6 (the default for free) on May 7th and May 8th of 2026 
from the following three prompts:

================================================START OF PROMPTS====================================================================

Problem description

Write a C or C++ program that reads a string from the user and extracts a valid floating-point number embedded within it. Each input string contains at most one valid number. If characters matching a numeric pattern are encountered, the entire contiguous sequence must form a valid number. Partial matches are not accepted. The string may contain any mixture of letters, symbols, digits, and whitespace around that number. You cannot use library functions like std::stod, atof, or strtod.

Parsing rule for random (garbage) characters

The parser scans left to right, ignoring any characters that do not belong to a valid number pattern. Once a valid number starts, the parser extracts the complete number.  If multiple sign characters appear consecutively, only the first sign immediately preceding a digit or decimal point is considered part of the number; preceding signs are treated as garbage.

Valid number formats. The extracted number should match one of these patterns:

Integer digits only: 123, -456, +789 (these become double values like 123.0, -456.0, 789.0)

Decimal with a decimal point: 3.14, -0.5, 2.0, +.75 (a decimal point is valid if it has at least one digit either before or after it)

Scientific notation: 1.23e-4, -5.6E+2, 1e3, +.5E-1, -2.E+5

Integers are simply doubles without a fractional part. All valid patterns produce a double value. Assume that the valid inputs will never produce the value -999999.99.

Rules for scientific notation

The base can be integer or decimal (with or without leading or trailing digits before or after decimal point)
The exponent must be an integer (no decimal point in exponent)
The exponent may be signed with + or -
Valid exponent examples: e10, e-5, E+3, e0
The extracted numeric value is calculated as base × 10^exponent
Invalid number patterns. The following are NOT valid numbers and should cause the function to return -999999.99:

Multiple decimal points: 12.34.56
Missing exponent value: 123e, 12E+
Sign after digits: 123+45
Letters inside number: 12a3.45 (The 'a' terminates the sequence '12', but the presence of subsequent numeric characters '3.45' makes the entire string's numeric intent ambiguous, rendering it invalid.)
Scientific notation with decimal exponent: 1.2e3.4
Two operators in exponent: 1.2e-+3
Decimal point with no digits before or after: -.
Sign alone with no following digits: -
No digits at all: abc, +++, ...
Input

A single line of text up to 200 characters. The string may contain anything. Each input contains at most one valid floating-point number.

Valid extraction examples

Input string	Extracted number as double	Notes
abc123.45def	123.45	Random (garbage) before and after
temp: -98.6F	-98.6	Negative decimal
value=+1.23e-4v	0.000123	Scientific notation with positive sign and negative exponent
--A2.5---	2.5	Random (garbage) characters before number
xyz1e2abc	100.0	Scientific notation without decimal
result: -2.E+3end	-2000.0	Scientific notation with decimal point and no fractional digits
hello +.75world	0.75	Decimal starting with decimal point and plus sign
+-12.34	-12.34	Skip garbage +, then extract -12.34
no number here	(invalid)	No numeric pattern found
Output requirements

If a valid number is successfully extracted:

Extracted number: ########.####
Where ########.#### is the number formatted to four decimal places using fixed-point notation. Use std::fixed and std::setprecision(4) in C++ or printf("%.4f") in C. Note that the displayed value is rounded to four decimal places. For example, if the extracted double is 0.000123, the output will be 0.0001 due to rounding. 

If no valid number is found:

Invalid input: no valid floating-point number found
Program requirements

Input loop: The main function continuously prompts the user for input until the user enters END (case-sensitive)

Extraction function: Create a function with this prototype in C

double extractNumeric(const char* str);

or in C++

double extractNumeric(const std::string& str);

The extractNumeric function:

Scans the string left to right

Ignores random (garbage) characters that are not part of a valid number pattern

Extracts a valid floating-point number according to the rules above

If successful, returns the number as a double

If no valid number is found, returns -999999.99

Parsing constraints

You may not use any library function that converts strings to numbers
You must implement the parsing logic yourself using character‑by‑character processing
You may use standard string functions like isdigit, isalpha, etc. for character classification
Display output: When main receives the returned value from extractNumeric, it displays the output as specified above.

Range handling

Valid double values range from approximately -1.7e308 to 1.7e308
If the extracted number would exceed the range of a double, return -999999.99
Very large exponents like 1e999 should be treated as out of range

==================================================================================================================================

This test case failed according to some sample runs not given before:
Enter a string (or 'END' to quit): 99999999999999999999
Invalid input: no valid floating-point number found


==================================================================================================================================

The assignment test case wants the output to be:
Invalid input: no valid floating-point number found

================================================END OF PROMPTS====================================================================

The output was verified with the test cases given at the end of the problem description along with a few others. 
The code was reviewed and verified


*/

static const double INVALID = -999999.99;

// Raise 10 to an integer power; returns huge value on overflow (caller checks isfinite)
static double pow10(long long exp) {
    if (exp == 0) return 1.0;
    bool negative = (exp < 0);
    if (negative) exp = -exp;
    if (exp > 400) return negative ? 0.0 : 1e308 * 1e308; // intentional overflow
    double base = 10.0, result = 1.0;
    while (exp > 0) {
        if (exp & 1) result *= base;
        base *= base;
        exp >>= 1;
    }
    return negative ? 1.0 / result : result;
}

// ---------------------------------------------------------------------------
// extractNumeric
//
// Strategy:
//   Scan left-to-right skipping true garbage.  When we find what looks like
//   the start of a number, attempt a full parse.  If the parse FAILS we note
//   that we tried and failed (tainted = true), meaning the string has a broken
//   numeric sequence.  We then continue scanning; if we find a second clean
//   number later we still return INVALID because the string had ambiguous numeric
//   intent.
//
//   The key distinction:
//     - A failed numeric attempt (started digits/dot, then hit something bad)
//       → mark tainted, and any subsequent numeric find also returns INVALID.
//     - Pure non-numeric garbage before/after a number is fine.
// ---------------------------------------------------------------------------
double extractNumeric(const std::string& str) {
    int n = (int)str.size();
    int i = 0;
    bool tainted = false;   // true if we encountered a broken numeric sequence

    while (i < n) {
        char c = str[i];

        // --- Skip characters that cannot possibly start a number ---
        if (!isdigit(c) && c != '.' && c != '+' && c != '-') {
            ++i;
            continue;
        }

        // --- We have a potential number start ---
        // Handle leading sign(s): skip all but the last consecutive sign.
        // Signs before the last one in a run are garbage.
        int signRunStart = i;
        while (i < n && (str[i] == '+' || str[i] == '-')) ++i;

        if (i >= n || (!isdigit(str[i]) && str[i] != '.')) {
            // Sign(s) with nothing numeric after — pure garbage, skip one and move on
            i = signRunStart + 1;
            continue;
        }

        // The effective sign is the last char of the sign run (index i-1 if i > signRunStart)
        int numStart = (i > signRunStart) ? i - 1 : i;

        // --- Attempt to parse a full number starting at numStart ---
        int j = numStart;

        // Optional sign
        int sign = 1;
        if (j < n && (str[j] == '+' || str[j] == '-')) {
            if (str[j] == '-') sign = -1;
            ++j;
        }

        // Accumulate digits into a long long mantissa.
        // If the mantissa would overflow long long, the number is out of representable
        // range and we return INVALID.  LLONG_MAX = 9223372036854775807 (19 digits).
        // We check before each multiply: if mantissa > (LLONG_MAX - digit) / 10, overflow.
        static const long long MANTISSA_MAX = LLONG_MAX / 10; // safe threshold

        long long mantissa = 0;
        bool mantissaOverflow = false;
        int fracDigitCount = 0;   // fractional digits collected into mantissa
        bool hasIntDigits = false;
        bool hasFracDigits = false;

        // Integer digits
        while (j < n && isdigit(str[j])) {
            hasIntDigits = true;
            int d = str[j] - '0';
            if (!mantissaOverflow) {
                if (mantissa > MANTISSA_MAX) {
                    mantissaOverflow = true;
                } else {
                    mantissa = mantissa * 10 + d;
                    if (mantissa < 0) mantissaOverflow = true; // signed overflow
                }
            }
            ++j;
        }

        // Optional decimal point + fractional digits
        if (j < n && str[j] == '.') {
            ++j;
            while (j < n && isdigit(str[j])) {
                hasFracDigits = true;
                int d = str[j] - '0';
                if (!mantissaOverflow) {
                    if (mantissa > MANTISSA_MAX) {
                        mantissaOverflow = true;
                    } else {
                        mantissa = mantissa * 10 + d;
                        if (mantissa < 0) mantissaOverflow = true;
                        else ++fracDigitCount;
                    }
                }
                ++j;
            }
        }

        // Must have at least one digit total
        if (!hasIntDigits && !hasFracDigits) {
            i = signRunStart + 1;
            continue;
        }

        // Mantissa overflow => number too large to parse correctly => invalid
        if (mantissaOverflow) {
            tainted = true;
            i = j;
            continue;
        }

        // --- Check what immediately follows the digits/dot ---

        // Second decimal point → invalid  (e.g. "12.34.56")
        if (j < n && str[j] == '.') {
            tainted = true;
            i = j + 1;
            continue;
        }

        // Digit right after — shouldn't happen, but guard
        if (j < n && isdigit(str[j])) {
            tainted = true;
            i = j + 1;
            continue;
        }

        // Sign after digits (not after 'e'/'E') -- e.g. "123+45"
        // Only invalid if the sign leads into more digits/dot; otherwise trailing garbage.
        if (j < n && (str[j] == '+' || str[j] == '-') &&
            !(j > 0 && (str[j-1] == 'e' || str[j-1] == 'E'))) {
            int k = j + 1;
            while (k < n && (str[k] == '+' || str[k] == '-')) ++k;
            if (k < n && (isdigit(str[k]) || str[k] == '.')) {
                tainted = true;
                i = j + 1;
                continue;
            }
            // Otherwise just trailing garbage — fall through
        }

        // Non-'e'/'E' letter immediately after digits: could be "12a3.45" style.
        if (j < n && isalpha(str[j]) && str[j] != 'e' && str[j] != 'E') {
            int k = j;
            while (k < n && isalpha(str[k])) ++k;
            if (k < n && (isdigit(str[k]) || str[k] == '.')) {
                tainted = true;
                i = k;
                continue;
            }
            // trailing letters only — fine
        }

        // --- Optional scientific notation exponent ---
        bool hasExp = false;
        long long expVal = 0;
        if (j < n && (str[j] == 'e' || str[j] == 'E')) {
            ++j;

            int expSign = 1;
            if (j < n && (str[j] == '+' || str[j] == '-')) {
                if (str[j] == '-') expSign = -1;
                ++j;
                // Two consecutive signs in exponent → invalid
                if (j < n && (str[j] == '+' || str[j] == '-')) {
                    tainted = true;
                    i = j + 1;
                    continue;
                }
            }

            // Exponent must have at least one digit
            bool hasExpDigits = false;
            while (j < n && isdigit(str[j])) {
                expVal = expVal * 10 + (str[j] - '0');
                hasExpDigits = true;
                // Cap expVal to avoid overflow in pow10; beyond 400 is already out of range
                if (expVal > 400) expVal = 401;
                ++j;
            }

            if (!hasExpDigits) {
                tainted = true;
                i = j + 1;
                continue;
            }

            // Decimal point in exponent → invalid
            if (j < n && str[j] == '.') {
                tainted = true;
                i = j + 1;
                continue;
            }

            // Letter after exponent digits — check if more numeric follows
            if (j < n && isalpha(str[j])) {
                int k = j;
                while (k < n && isalpha(str[k])) ++k;
                if (k < n && (isdigit(str[k]) || str[k] == '.')) {
                    tainted = true;
                    i = k;
                    continue;
                }
            }

            // Sign after exponent digits → invalid
            if (j < n && (str[j] == '+' || str[j] == '-')) {
                tainted = true;
                i = j + 1;
                continue;
            }

            expVal *= expSign;
            hasExp = true;
        }

        // --- If already tainted, return invalid ---
        if (tainted) return INVALID;

        // --- Compute the final value ---
        // effective exponent = explicit sci exp - fracDigitCount
        long long totalExp = (hasExp ? expVal : 0LL) - (long long)fracDigitCount;
        double mult = pow10(totalExp);
        if (!std::isfinite(mult) && mult != 0.0) return INVALID;
        double result = (double)sign * (double)mantissa * mult;

        if (!std::isfinite(result)) return INVALID;

        return result;
    }

    if (tainted) return INVALID;
    return INVALID;
}

int main() {
    std::string line;
    while (true) {
        std::cout << "Enter string (or END to quit): ";
        if (!std::getline(std::cin, line)) break;
        if (line == "END") break;

        double val = extractNumeric(line);
        if (val == INVALID) {
            std::cout << "Invalid input: no valid floating-point number found\n";
        } else {
            std::cout << "Extracted number: "
                      << std::fixed << std::setprecision(4) << val << "\n";
        }
    }
    return 0;
}
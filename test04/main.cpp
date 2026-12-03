// 分数＋有効数字 計算の実験用プログラム
//
// 使い方
//   g++ -std=c++17 -o main.exe main.cpp
//   ./main.exe            → メニューを表示
//   ./main.exe test       → 用意したテストケースを実行し calc_result.csv に保存
//   ./main.exe interactive→ 対話モード
//
// 対話モードの入力形式:  <値> <演算子> <値>     例) 1.2 + 1.35
//   演算子 : + - * /   （x も乗算として使える）
//   値の書き方
//     1.35     … 有効数字は自動判定（先頭の0を除いた桁数。末尾の0も数える）→ 3桁
//     1200@2   … 有効数字を明示（1200 を有効2桁として扱う）
//     3c       … 定数（誤差なし。3@c と書いても同じ）
//     ans      … 直前の計算結果（分数のまま引き継ぐ）
//   q で終了
//
// 小数は「整数 / 10^n」の分数に変換する。分母 10^n は定数（有効数字 -1）として扱う。
//   例) 1.35 → 135 / 100   分子: 有効3桁, 分母: 定数
// 結果の有効数字は「分子 ÷ 分母」の割り算として、分子と分母の有効数字の少ない方
// （片方が定数ならもう片方）を採用する。

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

#include "calc.hpp"

namespace {

constexpr int32_t kConst = SigFigResolver::SIGFIG_CONST;

// ---------------------------------------------------------------- 入力の解析

bool ParseValue(const std::string& token, const VAL& ans, bool has_ans,
                VAL* out, std::string* err)
{
    if (token == "ans") {
        if (!has_ans) { *err = "ans: まだ計算結果がありません"; return false; }
        *out = ans;
        return true;
    }

    std::string s = token;
    bool is_const = false;
    bool has_explicit = false;
    int32_t explicit_sig = 0;

    size_t at = s.find('@');
    if (at != std::string::npos) {
        std::string sg = s.substr(at + 1);
        s = s.substr(0, at);
        if (sg == "c" || sg == "C" || sg == "-1") {
            is_const = true;
        } else {
            char* end = nullptr;
            long v = std::strtol(sg.c_str(), &end, 10);
            if (sg.empty() || *end != '\0' || v < 1) {
                *err = token + ": @ の後ろは 1 以上の整数か c を書いてください";
                return false;
            }
            has_explicit = true;
            explicit_sig = static_cast<int32_t>(v);
        }
    }
    if (!s.empty() && (s.back() == 'c' || s.back() == 'C')) {
        is_const = true;
        s.pop_back();
    }

    size_t i = 0;
    bool neg = false;
    if (i < s.size() && (s[i] == '+' || s[i] == '-')) { neg = (s[i] == '-'); ++i; }

    std::string digits;
    int frac_digits = 0;
    bool dot = false;
    for (; i < s.size(); ++i) {
        char c = s[i];
        if (c >= '0' && c <= '9') {
            digits += c;
            if (dot) ++frac_digits;
        } else if (c == '.' && !dot) {
            dot = true;
        } else {
            *err = token + ": 数値として読めません";
            return false;
        }
    }
    if (digits.empty()) { *err = token + ": 数値として読めません"; return false; }

    int64_t n = 0;
    for (char c : digits) {
        n = n * 10 + (c - '0');
        if (n > INT32_MAX) { *err = token + ": 分子が int32_t に収まりません"; return false; }
    }
    int64_t d = 1;
    for (int k = 0; k < frac_digits; ++k) {
        d *= 10;
        if (d > INT32_MAX) { *err = token + ": 小数点以下が長すぎます"; return false; }
    }

    size_t first = digits.find_first_not_of('0');
    int32_t auto_sig = (first == std::string::npos)
                           ? 1
                           : static_cast<int32_t>(digits.size() - first);

    out->numerator = static_cast<int32_t>(neg ? -n : n);
    out->denominator = static_cast<int32_t>(d);
    out->fraction.number_sigfig_numerator =
        is_const ? kConst : (has_explicit ? explicit_sig : auto_sig);
    out->fraction.number_sigfig_denominator = kConst;  // 1 や 10^n は誤差なし
    return true;
}

// ---------------------------------------------------------------- 表示

// 分子・分母の有効数字から、値（分子÷分母）としての有効数字を求める
int32_t ResultSigFig(const VAL& v)
{
    int32_t n = v.fraction.number_sigfig_numerator;
    int32_t d = v.fraction.number_sigfig_denominator;
    if (n == kConst && d == kConst) return kConst;
    if (n == kConst) return d;
    if (d == kConst) return n;
    return n < d ? n : d;
}

std::string SigStr(int32_t sig)
{
    return sig == kConst ? "定数" : ("有効" + std::to_string(sig) + "桁");
}

// num/den を有効数字 sig 桁に四捨五入する（浮動小数点を使わず、筆算で正確に求める）
//   keep : 残った sig 桁の数字列,  exp10 : 先頭の数字の位（10^exp10）
// 戻り値 false は 0 または 分母0
bool RoundSig(int32_t num, int32_t den, int32_t sig,
              bool* neg, std::string* keep, int* exp10)
{
    if (den == 0 || num == 0) return false;
    int64_t n = num, d = den;
    *neg = (n < 0) != (d < 0);
    if (n < 0) n = -n;
    if (d < 0) d = -d;

    int64_t ip = n / d;
    int64_t r = n % d;
    std::string sd;
    int e;
    if (ip > 0) {
        sd = std::to_string(ip);
        e = static_cast<int>(sd.size()) - 1;
    } else {
        e = 0;
        while (true) {
            r *= 10;
            int64_t dg = r / d;
            r %= d;
            --e;
            if (dg != 0) { sd.push_back(static_cast<char>('0' + dg)); break; }
        }
    }
    while (static_cast<int32_t>(sd.size()) < sig + 1) {
        r *= 10;
        sd.push_back(static_cast<char>('0' + r / d));
        r %= d;
    }

    std::string k = sd.substr(0, sig);
    if (sd[sig] >= '5') {  // 四捨五入（絶対値で切り上げ）
        int p = sig - 1;
        while (p >= 0 && k[p] == '9') { k[p] = '0'; --p; }
        if (p >= 0) {
            ++k[p];
        } else {
            k = "1" + k.substr(0, sig - 1);
            ++e;
        }
    }
    *keep = k;
    *exp10 = e;
    return true;
}

std::string RenderPlain(bool neg, const std::string& keep, int e)
{
    int sig = static_cast<int>(keep.size());
    std::string s;
    if (e >= 0) {
        if (sig <= e + 1) {
            s = keep + std::string(e + 1 - sig, '0');
        } else {
            s = keep.substr(0, e + 1) + "." + keep.substr(e + 1);
        }
    } else {
        s = "0." + std::string(-e - 1, '0') + keep;
    }
    return (neg ? "-" : "") + s;
}

std::string RenderSci(bool neg, const std::string& keep, int e)
{
    std::string s = keep.substr(0, 1);
    if (keep.size() > 1) s += "." + keep.substr(1);
    return (neg ? "-" : "") + s + "e" + std::to_string(e);
}

// 有効数字 sig 桁に丸めた値（sig が定数なら正確な値）
std::string FormatValue(int32_t num, int32_t den, int32_t sig, std::string* sci = nullptr)
{
    if (den == 0) { if (sci) *sci = "-"; return "分母が0"; }
    if (num == 0) { if (sci) *sci = "0"; return "0"; }

    bool exact = (sig == kConst);
    int32_t use = exact ? 15 : sig;
    bool neg; std::string keep; int e;
    RoundSig(num, den, use, &neg, &keep, &e);
    std::string plain = RenderPlain(neg, keep, e);
    if (sci) *sci = RenderSci(neg, keep, e);

    if (exact && plain.find('.') != std::string::npos) {  // 正確な値は末尾の0を落とす
        while (plain.back() == '0') plain.pop_back();
        if (plain.back() == '.') plain.pop_back();
    }
    return plain;
}

// 計算の途中経過をそのまま見せる（丸めない値）
std::string RawValue(int32_t num, int32_t den)
{
    return FormatValue(num, den, kConst);
}

std::string FracStr(const VAL& v)
{
    return std::to_string(v.numerator) + "/" + std::to_string(v.denominator);
}

std::string FracDetail(const VAL& v)
{
    return FracStr(v) + "  [分子 " + SigStr(v.fraction.number_sigfig_numerator) +
           ", 分母 " + SigStr(v.fraction.number_sigfig_denominator) + "]";
}

long double ToLD(const VAL& v)
{
    return static_cast<long double>(v.numerator) / static_cast<long double>(v.denominator);
}

// ---------------------------------------------------------------- 計算

struct Outcome {
    bool ok = false;
    std::string error;
    VAL result;
    bool overflow_suspected = false;
};

Outcome Compute(Calculator& calc, const VAL& a, char op, const VAL& b)
{
    Outcome o;
    long double ref = 0;
    switch (op) {
    case '+': o.result = calc.val_add(a, b); ref = ToLD(a) + ToLD(b); break;
    case '-': o.result = calc.val_sub(a, b); ref = ToLD(a) - ToLD(b); break;
    case '*': o.result = calc.val_mul(a, b); ref = ToLD(a) * ToLD(b); break;
    case '/':
        if (b.numerator == 0) { o.error = "0 で割ろうとしました"; return o; }
        o.result = calc.val_div(a, b); ref = ToLD(a) / ToLD(b);
        break;
    default:
        o.error = std::string("未対応の演算子: ") + op;
        return o;
    }
    // int32_t のあふれ検出：long double で計算した値と比べる
    if (o.result.denominator == 0) {
        o.overflow_suspected = true;
    } else {
        long double got = ToLD(o.result);
        long double tol = 1e-9L * (std::fabs(ref) > 1 ? std::fabs(ref) : 1);
        if (std::fabs(got - ref) > tol) o.overflow_suspected = true;
    }
    o.ok = true;
    return o;
}

void PrintOutcome(const VAL& a, char op, const VAL& b, const Outcome& o)
{
    std::cout << "  a          = " << FracDetail(a) << "  (= " << RawValue(a.numerator, a.denominator) << ")\n";
    std::cout << "  b          = " << FracDetail(b) << "  (= " << RawValue(b.numerator, b.denominator) << ")\n";
    if (!o.ok) {
        std::cout << "  エラー: " << o.error << "\n";
        return;
    }
    const VAL& r = o.result;
    int32_t sig = ResultSigFig(r);
    std::string sci;
    std::string rounded = FormatValue(r.numerator, r.denominator, sig, &sci);
    std::cout << "  a " << op << " b      = " << FracDetail(r) << "\n";
    std::cout << "  丸める前   = " << RawValue(r.numerator, r.denominator) << "\n";
    std::cout << "  結果       = " << rounded << "   (" << SigStr(sig) << ", " << sci << ")\n";
    if (o.overflow_suspected) {
        std::cout << "  ※ 警告: long double での計算値と一致しません（int32_t のオーバーフローの疑い）\n";
    }
}

// ---------------------------------------------------------------- テストケース

struct Case {
    std::string a;
    char op;
    std::string b;
    std::string expect;     // 期待する丸め結果
    int32_t expect_sig;     // 期待する有効数字（-1 は定数）
    std::string note;
};

const std::vector<Case> kCases = {
    {"1.2",     '+', "1.35",    "2.6",     2, "課題.mdの例"},
    {"1.35",    '+', "1.2",     "2.6",     2, "順序を入れ替え"},
    {"12.3",    '+', "0.456",   "12.8",    3, ""},
    {"0.012",   '+', "0.0034",  "0.015",   2, "先頭の0は有効数字に数えない"},
    {"1234",    '+', "2c",      "1236",    4, "定数との加算"},
    {"1.2",     '-', "1.35",    "-0.2",    1, "結果が負"},
    {"12.34",   '-', "1.2",     "11.1",    3, "減算: 分母の有効数字に注目"},
    {"10.0",    '-', "9.95",    "0.1",     1, "桁落ち（最低1桁ルールの検証）"},
    {"1.2",     '*', "1.35",    "1.6",     2, ""},
    {"2.0",     '*', "3.14159", "6.3",     2, ""},
    {"1.2",     '/', "3.0",     "0.40",    2, ""},
    {"100",     '/', "3c",      "33.3",    3, "定数での除算"},
    {"1c",      '/', "3c",      "0.333333333333333", kConst, "定数どうし（課題.mdの1/3）"},
    {"ans",     '*', "3c",      "1",       kConst, "直前の1/3に3を掛ける→誤差なしで1"},
    {"1.0",     '/', "3.0",     "0.33",    2, ""},
    {"ans",     '*', "3.0",     "1.0",     2, "分数のまま引き継ぐので1.0"},
    {"1.23456", '*', "1.23456", "1.52414", 6, "int32_tの限界の検証"},
};

int RunTests(const std::string& csv_path)
{
    Calculator calc;
    std::ofstream csv(csv_path, std::ios::binary);
    if (!csv) {
        std::cerr << csv_path << " を開けませんでした\n";
        return 1;
    }
    csv << "\xEF\xBB\xBF";  // Excel で文字化けしないよう BOM を付ける
    csv << "No,式,a(分数),b(分数),結果(分数),分子の有効数字,分母の有効数字,丸める前,"
           "結果,結果の有効数字,期待する結果,期待する有効数字,判定,オーバーフロー疑い,備考\n";

    VAL ans;
    bool has_ans = false;
    int pass = 0, fail = 0;

    for (size_t i = 0; i < kCases.size(); ++i) {
        const Case& c = kCases[i];
        std::string expr = c.a + " " + c.op + " " + c.b;
        std::cout << "[" << (i + 1) << "] " << expr << "   (" << c.note << ")\n";

        VAL a, b;
        std::string err;
        if (!ParseValue(c.a, ans, has_ans, &a, &err) || !ParseValue(c.b, ans, has_ans, &b, &err)) {
            std::cout << "  入力エラー: " << err << "\n\n";
            csv << (i + 1) << "," << expr << ",,,,,,,,,," << c.expect << "," << c.expect_sig
                << ",ERROR,," << c.note << "\n";
            ++fail;
            continue;
        }

        Outcome o = Compute(calc, a, c.op, b);
        PrintOutcome(a, c.op, b, o);
        if (!o.ok) {
            csv << (i + 1) << "," << expr << "," << FracStr(a) << "," << FracStr(b)
                << ",,,,,,," << c.expect << "," << c.expect_sig << ",ERROR,," << c.note << "\n";
            ++fail;
            std::cout << "\n";
            continue;
        }

        const VAL& r = o.result;
        int32_t sig = ResultSigFig(r);
        std::string rounded = FormatValue(r.numerator, r.denominator, sig);
        bool good = (rounded == c.expect && sig == c.expect_sig);
        good ? ++pass : ++fail;

        std::cout << "  期待       = " << c.expect << "   (" << SigStr(c.expect_sig) << ")\n";
        std::cout << "  判定       = " << (good ? "OK" : "NG") << "\n\n";

        csv << (i + 1) << "," << expr << "," << FracStr(a) << "," << FracStr(b) << ","
            << FracStr(r) << "," << r.fraction.number_sigfig_numerator << ","
            << r.fraction.number_sigfig_denominator << ","
            << RawValue(r.numerator, r.denominator) << "," << rounded << "," << sig << ","
            << c.expect << "," << c.expect_sig << "," << (good ? "OK" : "NG") << ","
            << (o.overflow_suspected ? "あり" : "") << "," << c.note << "\n";

        ans = r;
        has_ans = true;
    }

    std::cout << "==== 結果: OK " << pass << " / NG " << fail << " / 全 " << kCases.size()
              << " 件  →  " << csv_path << " に保存しました ====\n";
    return fail == 0 ? 0 : 2;
}

// ---------------------------------------------------------------- 対話モード

void RunInteractive()
{
    Calculator calc;
    VAL ans;
    bool has_ans = false;

    std::cout << "式を入力してください（例: 1.2 + 1.35 / 1200@2 * 3c / ans - 0.5）。q で終了。\n";
    std::string line;
    while (true) {
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, line)) break;
        if (line == "q" || line == "quit" || line == "exit") break;
        if (line.find_first_not_of(" \t\r") == std::string::npos) continue;

        std::istringstream iss(line);
        std::string ta, top, tb, extra;
        if (!(iss >> ta >> top >> tb) || (iss >> extra) || top.size() != 1) {
            std::cout << "  形式: <値> <演算子> <値>  （値と演算子の間は空白で区切る）\n";
            continue;
        }
        char op = top[0] == 'x' ? '*' : top[0];

        VAL a, b;
        std::string err;
        if (!ParseValue(ta, ans, has_ans, &a, &err) || !ParseValue(tb, ans, has_ans, &b, &err)) {
            std::cout << "  入力エラー: " << err << "\n";
            continue;
        }
        Outcome o = Compute(calc, a, op, b);
        PrintOutcome(a, op, b, o);
        if (o.ok) { ans = o.result; has_ans = true; }
    }
}

}  // namespace

int main(int argc, char** argv)
{
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    const std::string csv_path = "calc_result.csv";

    std::string mode = argc > 1 ? argv[1] : "";
    if (mode == "test") return RunTests(csv_path);
    if (mode == "interactive" || mode == "i") { RunInteractive(); return 0; }

    std::cout << "1: テストケースを実行（" << csv_path << " に保存）\n"
              << "2: 対話モード\n"
              << "番号を入力: " << std::flush;
    std::string choice;
    std::getline(std::cin, choice);
    if (choice == "1") return RunTests(csv_path);
    if (choice == "2") { RunInteractive(); return 0; }
    std::cout << "終了します\n";
    return 0;
}

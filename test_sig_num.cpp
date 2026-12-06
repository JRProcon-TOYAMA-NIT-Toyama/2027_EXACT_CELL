// g++ -std=c++11 -Wall -Wextra -o test_sig_num test_sig_num.cpp && ./test_sig_num
#include "sig_num.hpp"
#include <cstdio>

static int g_fail = 0, g_total = 0;

typedef bool (*OpFn)(const SigNum*, const SigNum*, SigNum*);

static void check(const char* name, OpFn op, SigNum a, SigNum b,
                  bool expOk, int64_t expV, int64_t expS) {
    ++g_total;
    SigNum out(777, 777);
    bool ok = op(&a, &b, &out);
    bool pass = (ok == expOk) &&
                (expOk ? (out.value == expV && out.sigfig == expS)
                       : (out.value == 777 && out.sigfig == 777));   // 失敗時は out 不変
    if (!pass) {
        ++g_fail;
        std::printf("FAIL %s: (%lld[%lld], %lld[%lld]) -> ok=%d %lld[%lld], expected ok=%d %lld[%lld]\n",
                    name, (long long)a.value, (long long)a.sigfig,
                    (long long)b.value, (long long)b.sigfig,
                    ok, (long long)out.value, (long long)out.sigfig,
                    expOk, (long long)expV, (long long)expS);
    }
}


#define ADD(av, as, bv, bs, v, s) check("add", SigNum::add, SigNum(av, as), SigNum(bv, bs), true, v, s)
#define SUB(av, as, bv, bs, v, s) check("sub", SigNum::sub, SigNum(av, as), SigNum(bv, bs), true, v, s)
#define MUL(av, as, bv, bs, v, s) check("mul", SigNum::mul, SigNum(av, as), SigNum(bv, bs), true, v, s)
#define FAIL(fn, av, as, bv, bs)  check(#fn "(fail)", SigNum::fn, SigNum(av, as), SigNum(bv, bs), false, 0, 0)

int main() {
    const int64_t C = SigNum::CONSTANT;

    // ---- digits / lowestPlace ----
    ++g_total; if (SigNum::digits(0) != 1 || SigNum::digits(9) != 1 || SigNum::digits(10) != 2 ||
                   SigNum::digits(-12345) != 5 || SigNum::digits(INT64_MAX) != 19 ||
                   SigNum::digits(INT64_MIN) != 19) { ++g_fail; std::printf("FAIL digits\n"); }
    { SigNum x(1200, 2); ++g_total; if (SigNum::lowestPlace(&x) != 2) { ++g_fail; std::printf("FAIL lowestPlace\n"); } }

    // ---- add: 最下位の位で揃える（値は加工しない） ----
    ADD(1200, 2, 34, 2, 1234, 2);       // 百の位 → 12|34 → 2桁
    ADD(123, 3, 456, 3, 579, 3);
    ADD(1234, 4, 5, 1, 1239, 4);        // 一の位どうし
    ADD(9960, 3, 40, 1, 10000, 4);      // 十の位: 1000|0 → 桁上がりで 4桁
    ADD(9950, 2, 49, 2, 9999, 3);       // 百の位: 9999→10000 で 100 → 3桁
    ADD(9900, 2, 40, 2, 9940, 2);       // 百の位: 99|40 → 99 → 2桁
    ADD(5, 3, 7, 2, 12, 3);             // 5[3]=5.00, 7[2]=7.0 → 0.1の位 → 12.0 → 3桁
    ADD(-1200, 2, -34, 2, -1234, 2);    // 負数
    ADD(0, 1, 7, 1, 7, 1);

    // ---- sub ----
    SUB(1234, 4, 1200, 2, 34, 0);       // 百の位で 0 に丸まる → 0
    SUB(1290, 4, 1200, 2, 90, 1);       // 90 → 百の位で 100 → 1桁
    SUB(5000, 4, 4999, 4, 1, 1);        // 桁落ち
    SUB(5, 1, 5, 1, 0, 0);              // 結果 0
    SUB(100, 3, 250, 2, -150, 2);       // 十の位 → -15|0 → 2桁
    SUB(-5, 1, 10, 2, -15, 2);

    // ---- mul: 有効数字の少ない方 ----
    MUL(123, 3, 45, 2, 5535, 2);        // 値はそのまま 5535
    MUL(12, 2, 3456, 4, 41472, 2);
    MUL(-7, 1, 8, 3, -56, 1);
    MUL(0, 2, 999, 3, 0, 2);

    // ---- 定数 (-1) は有効数字に干渉しない ----
    MUL(123, 3, 2, C, 246, 3);
    MUL(2, C, 45, 2, 90, 2);
    MUL(3, C, 4, C, 12, C);             // 両方定数 → 定数
    ADD(1200, 2, 1, C, 1201, 2);        // 定数は位を決めない
    ADD(1, C, 34, 2, 35, 2);
    ADD(10000, 1, 1, C, 10001, 1);
    SUB(1200, 2, 1234, C, -34, 0);      // 1200[2] の百の位で 0
    ADD(3, C, 4, C, 7, C);
    SUB(3, C, 3, C, 0, C);              // 両方定数なら結果 0 でも定数

    // ---- 大きな位 ----
    ADD(INT64_MAX, 1, 0, 1, INT64_MAX, 1);   // 10^18 の位で 9 → 1桁
    ADD(INT64_MAX - 100, 19, 100, 1, INT64_MAX, 17); // 位=10^2 (100[1]), 9.22e18/100 → 17桁
    ADD(5000000000000000000LL, 1, 0, C, 5000000000000000000LL, 1);

    // ---- 失敗系: out は変更されない ----
    FAIL(add, INT64_MAX, 1, 1, 1);
    FAIL(add, INT64_MIN, 1, -1, 1);
    FAIL(sub, INT64_MIN, 1, 1, 1);
    FAIL(sub, INT64_MAX, 1, -1, 1);
    FAIL(mul, INT64_MAX, 1, 2, 1);
    FAIL(mul, INT64_MIN, 1, -1, 1);
    FAIL(mul, 4000000000LL, 1, -4000000000LL, 1);
    FAIL(add, 1, -2, 1, 1);             // 有効数字 < -1 は不正
    FAIL(mul, 1, 1, 1, -5);

    // NULL ポインタ
    {
        SigNum a(1, 1), b(2, 1), out(777, 777);
        ++g_total;
        if (SigNum::add(0, &b, &out) || SigNum::sub(&a, 0, &out) || SigNum::mul(&a, &b, 0) ||
            out.value != 777) { ++g_fail; std::printf("FAIL null\n"); }
    }

    // out が入力と同じアドレス（a = a op b）
    {
        SigNum a(1200, 2), b(34, 2);
        ++g_total;
        if (!SigNum::add(&a, &b, &a) || a.value != 1234 || a.sigfig != 2) { ++g_fail; std::printf("FAIL alias add\n"); }
        SigNum c(123, 3);
        ++g_total;
        if (!SigNum::mul(&c, &c, &c) || c.value != 15129 || c.sigfig != 3) { ++g_fail; std::printf("FAIL alias mul\n"); }
    }

    // 連鎖計算: (1200[2] + 34[2]) * 3[定数]
    {
        SigNum a(1200, 2), b(34, 2), k(3, C), t, r;
        ++g_total;
        if (!SigNum::add(&a, &b, &t) || !SigNum::mul(&t, &k, &r) || r.value != 3702 || r.sigfig != 2) {
            ++g_fail; std::printf("FAIL chain\n");
        }
    }

    std::printf("%d / %d passed\n", g_total - g_fail, g_total);
    return g_fail == 0 ? 0 : 1;
}

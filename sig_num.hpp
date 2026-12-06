#ifndef SIG_NUM_HPP
#define SIG_NUM_HPP

#include <cstdint>

// 整数値と有効数字の組。
//   value  : 値（計算結果は加工せず、そのまま保持する）
//   sigfig : 有効数字の桁数。SigNum::CONSTANT(-1) なら定数（有効数字に干渉しない）
//
// 演算は静的関数 add / sub / mul で行い、結果は out が指す先に書き込む。
//   戻り値: 成功 true / 失敗 false（out 等が NULL、有効数字が -1 未満、オーバーフロー）
//   失敗時 out は変更しない。out は a や b と同じアドレスでもよい。
//
// 有効数字の規則
//   + -  : 最下位の位で揃える。各数の最下位の位 = 桁数(value) - sigfig。
//          そのうち最も大きい位を結果の最下位の位とし、
//          結果の値をその位で四捨五入したときの桁数を有効数字とする（値自体は丸めない）。
//          例: 1200[2] + 34[2] = 1234[2]、 9960[3] + 40[1] = 10000[4]
//          結果がその位で 0 に丸まる場合（例: 1234[4] - 1200[2] = 34）有効数字は 0。
//   *    : 定数でない方の有効数字の最小値。
//   どちらも定数なら結果も定数(-1)。片方だけ定数なら、もう片方だけで決める。
//   値 0 の桁数は 1 として扱う。結果の値が 0 の場合の有効数字は 0（ともに定数なら -1）。
class SigNum {
public:
    static const int64_t CONSTANT = -1;

    int64_t value;
    int64_t sigfig;

    SigNum() : value(0), sigfig(CONSTANT) {}
    SigNum(int64_t v, int64_t s) : value(v), sigfig(s) {}

    bool isConstant() const { return sigfig == CONSTANT; }

    static bool add(const SigNum* a, const SigNum* b, SigNum* out) {
        if (!valid(a, b, out)) return false;
        int64_t v;
        if (!addOverflow(a->value, b->value, &v)) return false;
        return writeAddSub(a, b, v, out);
    }

    static bool sub(const SigNum* a, const SigNum* b, SigNum* out) {
        if (!valid(a, b, out)) return false;
        int64_t v;
        if (!subOverflow(a->value, b->value, &v)) return false;
        return writeAddSub(a, b, v, out);
    }

    static bool mul(const SigNum* a, const SigNum* b, SigNum* out) {
        if (!valid(a, b, out)) return false;
        int64_t v;
        if (!mulOverflow(a->value, b->value, &v)) return false;
        int64_t s;
        if (a->isConstant() && b->isConstant()) s = CONSTANT;
        else if (a->isConstant()) s = b->sigfig;
        else if (b->isConstant()) s = a->sigfig;
        else s = (a->sigfig < b->sigfig) ? a->sigfig : b->sigfig;
        out->value = v;
        out->sigfig = s;
        return true;
    }

    // 10 進桁数（0 は 1 桁）
    static int64_t digits(int64_t v) {
        uint64_t u = absU(v);
        int64_t d = 1;
        while (u >= 10) { u /= 10; ++d; }
        return d;
    }

    // 最下位の有効桁の位（10^place の位）。定数には使わない
    static int64_t lowestPlace(const SigNum* x) {
        return digits(x->value) - x->sigfig;
    }

private:
    static bool valid(const SigNum* a, const SigNum* b, SigNum* out) {
        if (a == 0 || b == 0 || out == 0) return false;
        if (a->sigfig < CONSTANT || b->sigfig < CONSTANT) return false;
        return true;
    }

    static uint64_t absU(int64_t v) {
        return v < 0 ? (uint64_t)0 - (uint64_t)v : (uint64_t)v;
    }

    static bool writeAddSub(const SigNum* a, const SigNum* b, int64_t v, SigNum* out) {
        int64_t s;
        if (a->isConstant() && b->isConstant()) {
            s = CONSTANT;
        } else {
            int64_t place;
            if (a->isConstant()) place = lowestPlace(b);
            else if (b->isConstant()) place = lowestPlace(a);
            else {
                int64_t pa = lowestPlace(a), pb = lowestPlace(b);
                place = (pa > pb) ? pa : pb;
            }
            s = sigfigAtPlace(v, place);
        }
        out->value = v;
        out->sigfig = s;
        return true;
    }

    // v を 10^place の位で四捨五入したときの有効数字の桁数
    static int64_t sigfigAtPlace(int64_t v, int64_t place) {
        uint64_t u = absU(v);
        if (u == 0) return 0;
        if (place <= 0) return digits(v) - place;
        if (place > 19) return 0;              // 10^20 > |int64| の最大値
        uint64_t q = 1;
        for (int64_t i = 0; i < place; ++i) q *= 10;   // 最大 10^19（uint64 に収まる）
        uint64_t r = u / q;
        uint64_t rem = u % q;
        if (rem >= q - rem) ++r;               // rem*2 >= q をオーバーフローなしで判定
        if (r == 0) return 0;
        int64_t d = 1;
        while (r >= 10) { r /= 10; ++d; }
        return d;
    }

    static bool addOverflow(int64_t x, int64_t y, int64_t* r) {
        if ((y > 0 && x > INT64_MAX - y) || (y < 0 && x < INT64_MIN - y)) return false;
        *r = x + y;
        return true;
    }

    static bool subOverflow(int64_t x, int64_t y, int64_t* r) {
        if ((y < 0 && x > INT64_MAX + y) || (y > 0 && x < INT64_MIN + y)) return false;
        *r = x - y;
        return true;
    }

    static bool mulOverflow(int64_t x, int64_t y, int64_t* r) {
        if (x == 0 || y == 0) { *r = 0; return true; }
        if (x > 0) {
            if (y > 0) { if (x > INT64_MAX / y) return false; }
            else       { if (y < INT64_MIN / x) return false; }
        } else {
            if (y > 0) { if (x < INT64_MIN / y) return false; }
            else       { if (x < INT64_MAX / y) return false; }
        }
        *r = x * y;
        return true;
    }
};

#endif // SIG_NUM_HPP

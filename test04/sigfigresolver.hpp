// 有効数字（sigfig）を求めるクラス
// add / sub / mul は 計算結果 と 計算結果の有効数字 をポインタの先に代入する
//   result_out        ← 計算結果
//   result_sigfig_out ← 計算結果の有効数字
//   例) add(1200, 34, 2, 2, &result, &result_sigfig) → result = 1234、result_sigfig = 2
//
// 定数（SIGFIG_CONST = -1）
//   有効数字に -1 を渡すと誤差のない定数として扱い、有効数字の判定では無視する
//   片方だけが定数 → もう片方に合わせる
//     例) 1234(有効4桁) + 2(定数) = 1236 → 有効4桁、123(有効3桁) × 2(定数) = 246 → 有効3桁
//   両方とも定数 → 結果も定数（-1）
//
// add / sub（加算・減算）
//   一番下の有効な桁の位が上にある方（精度の低い方）に合わせる
//   有効数字 = 結果の桁数 - 下の無効な桁数（GetLastDigit）
//   例) 1200(有効2桁) + 34(有効2桁) = 1234
//       1200 は下2桁が無効、34 は下0桁が無効 → 下2桁を無効にそろえる
//       → 4桁 - 2 = 有効2桁（1.2×10^3）
//   0以下になったとき（桁が消えたとき・結果が0のとき）は最低1桁にする
//   例) 1234(有効4桁) - 1200(有効2桁) = 34 → 2桁 - 2 = 0 → 1桁
//
// mul（乗算）
//   有効数字の桁数が少ない方に合わせる
//   例) 12(有効2桁) × 345(有効3桁) = 4140 → 有効2桁（4.1×10^3）
//
// GetDigitCount（private）
//   整数の桁数を符号を無視して数える（1234 → 4、-56 → 2、0 → 1）
//   10 で割った回数を数える。int32_t の最小値を反転してもあふれないよう int64_t で扱う
//
// GetLastDigit（private）
//   「桁数 - 有効数字」= 下の何桁が有効でないか を2つの値で求め、大きい方を返す
//   例) 1200(有効2桁) → 2、34(有効2桁) → 0 → 2 を返す
//   片方が定数のときは、もう片方の値を返す

#ifndef SIGFIGRESOLVER_HPP_
#define SIGFIGRESOLVER_HPP_

#include "value_message.hpp"

class SigFigResolver{
public:
    SigFigResolver(){}
    ~SigFigResolver(){}

    static constexpr int32_t SIGFIG_CONST = -1;

    void add (int32_t val1, int32_t val2,
        int32_t val1_sigfig, int32_t val2_sigfig,
        int32_t* result_out, int32_t* result_sigfig_out
    ){
        int32_t result = val1 + val2;
        int32_t result_sigfig;
        if(val1_sigfig == SIGFIG_CONST && val2_sigfig == SIGFIG_CONST){
            result_sigfig = SIGFIG_CONST;
        } else {
            int32_t last_digit = GetLastDigit(val1, val2, val1_sigfig, val2_sigfig);
            result_sigfig = GetDigitCount(result) - last_digit;
            if(result_sigfig < 1){
                result_sigfig = 1;
            }
        }
        *result_out = result;
        *result_sigfig_out = result_sigfig;
    }

    void sub (int32_t val1, int32_t val2,
        int32_t val1_sigfig, int32_t val2_sigfig,
        int32_t* result_out, int32_t* result_sigfig_out
    ){
        int32_t result = val1 - val2;
        int32_t result_sigfig;
        if(val1_sigfig == SIGFIG_CONST && val2_sigfig == SIGFIG_CONST){
            result_sigfig = SIGFIG_CONST;
        } else {
            int32_t last_digit = GetLastDigit(val1, val2, val1_sigfig, val2_sigfig);
            result_sigfig = GetDigitCount(result) - last_digit;
            if(result_sigfig < 1){
                result_sigfig = 1;
            }
        }
        *result_out = result;
        *result_sigfig_out = result_sigfig;
    }

    void mul (int32_t val1, int32_t val2,
        int32_t val1_sigfig, int32_t val2_sigfig,
        int32_t* result_out, int32_t* result_sigfig_out
    ){
        int32_t result = val1 * val2;
        int32_t result_sigfig;
        if(val1_sigfig == SIGFIG_CONST){
            result_sigfig = val2_sigfig;
        } else if(val2_sigfig == SIGFIG_CONST){
            result_sigfig = val1_sigfig;
        } else if(val1_sigfig < val2_sigfig){
            result_sigfig = val1_sigfig;
        } else {
            result_sigfig = val2_sigfig;
        }
        *result_out = result;
        *result_sigfig_out = result_sigfig;
    }
    

private:
    int32_t GetDigitCount(int32_t val)
    {
        int64_t n = val;
        int count = 0;
        if(n < 0) n = -n;
        do {
            n /= 10;
            count++;
        } while(n > 0);
        return count;
    }

    int32_t GetLastDigit(int32_t val1, int32_t val2,
        int32_t val1_sigfig, int32_t val2_sigfig
    ){
        int32_t last1 = GetDigitCount(val1) - val1_sigfig;
        int32_t last2 = GetDigitCount(val2) - val2_sigfig;
        if(val1_sigfig == SIGFIG_CONST){
            return last2;
        }
        if(val2_sigfig == SIGFIG_CONST){
            return last1;
        }
        if(last1 > last2){
            return last1;
        } else {
            return last2;
        }
    }
};

#endif // SIGFIGRESOLVER_HPP_
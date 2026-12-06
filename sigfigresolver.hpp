#ifndef SIGFIGRESOLVER_HPP
#define SIGFIGRESOLVER_HPP

#include <cstdint>
#include "val_struct.hpp"

class SIGFIG_RESOLVER{
public:
    void input(
        int64_t a_,  int64_t a_sigfig_, int64_t b_, int64_t b_sigfig_
    )
    {
        a = a_;
        a_sigfig = a_sigfig_;
        b = b_;
        b_sigfig = b_sigfig_;
    }

    void add(int64_t *result, int64_t *result_sigfig)
    {
        int64_t a_min_digit, b_min_digit;
        int64_t result_min_digit;

        // どちらかが「有効数字なし」(0)なら結果もなし
        if(a_sigfig == 0 || b_sigfig == 0){
            *result = a + b;
            *result_sigfig = 0;
            return;
        }

        if(a_sigfig == -1 && b_sigfig == -1){
            *result = a + b;
            *result_sigfig = -1;
            return;
        }else if(a_sigfig == -1){
            b_min_digit = get_min_digit(b, b_sigfig);
            result_min_digit = b_min_digit;
        }else if(b_sigfig == -1){
            a_min_digit = get_min_digit(a, a_sigfig);
            result_min_digit = a_min_digit;
        }else{
            a_min_digit = get_min_digit(a, a_sigfig);
            b_min_digit = get_min_digit(b, b_sigfig);

            if(a_min_digit > b_min_digit){
                result_min_digit = a_min_digit;
            }else{
                result_min_digit = b_min_digit;
            }
        }

        *result = a + b;

        int64_t digit_count = 0;
        int64_t value = *result;

        if(value < 0){ value = -value; }
        if(value == 0){
            digit_count = 1;
        }else{
            while(value > 0){
                value /= 10;
                digit_count++;
            }
        }
        *result_sigfig = digit_count - result_min_digit;
        if(*result_sigfig < 1){
            *result_sigfig = 0;
        }
    }

    void mult(int64_t *result, int64_t *result_sigfig)
    {
        *result = a * b;

        // 両方とも定数の場合
        if(a_sigfig == -1 && b_sigfig == -1){
            *result_sigfig = -1;
        }else if(a_sigfig == -1){
            *result_sigfig = b_sigfig;
        }else if(b_sigfig == -1){
            *result_sigfig = a_sigfig;
        }else if(a_sigfig < b_sigfig){
            *result_sigfig = a_sigfig;
        }else{
            *result_sigfig = b_sigfig;
        }
    }

private:
    int64_t a, b;
    int64_t a_sigfig, b_sigfig;

    // 最下位の有効桁の指数を取得
    int64_t get_min_digit(int64_t value, int64_t sigfig)
    {
        if(sigfig <= 0){ return 0; }
        if(value < 0){value = -value;}
        int64_t digit_count = 0;

        while(value > 0){
            value /= 10;
            digit_count++;
        }

        return digit_count - sigfig;
    }
};

#endif // SIGFIGRESOLVER_HPP
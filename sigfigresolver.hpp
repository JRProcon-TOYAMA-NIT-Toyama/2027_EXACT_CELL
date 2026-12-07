#ifndef SIGFIGRESOLVER_HPP_
#define SIGFIGRESOLVER_HPP_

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
        *result = a + b;

        if(a_sigfig == 0 || b_sigfig == 0){
            *result_sigfig = 0;
            return;
        }else if(a_sigfig == -1 && b_sigfig == -1){
            *result_sigfig = -1;
            return;
        }
        int64_t a_digit_num, b_digit_num, min_digit;
        a_digit_num = return_count(a) - a_sigfig;
        b_digit_num = return_count(b) - b_sigfig;

        if(a_sigfig == -1){
            min_digit = b_digit_num;
        }else if(b_sigfig == -1){
            min_digit = a_digit_num;
        }else if(a_digit_num > b_digit_num){
            min_digit = a_digit_num;
        }else{
            min_digit = b_digit_num;
        }

        *result_sigfig = return_count(*result) - min_digit;
        if(*result_sigfig < 1){ *result_sigfig = 0; }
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

    int64_t return_count(int64_t num)
    {
	    int64_t digit = 0;

        do {
            num /= 10;
            digit++;
        } while(num != 0);

        return digit;
    }
};

#endif // SIGFIGRESOLVER_HPP
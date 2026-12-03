#include <iostream>
#include "calc.hpp"
#include "sigfigresolver.hpp"

int main( void )
{
    SigFigResolver sigfig;

    while(1){
        int32_t a, b, a_sigfig, b_sigfig;
        int32_t result;
        int32_t result_sigfig;

        std::cout << "What is a?:";
        std::cin >> a;
        std::cout << "What is the number of significant figures for a?:";
        std::cin >> a_sigfig;
        std::cout << "What is b?:";
        std::cin >> b;
        std::cout << "What is the number of significant figures for b?:";
        std::cin >> b_sigfig;

        sigfig.add(a, b, a_sigfig, b_sigfig, &result, &result_sigfig);
        std::cout << "a = " << a << std::endl;
        std::cout << "b = " << b << std::endl;
        std::cout << "add" << std::endl;
        std::cout << "result = " << result << std::endl;
        std::cout << "result_sigfig = " << result_sigfig << std::endl;
    
        sigfig.sub(a, b, a_sigfig, b_sigfig, &result, &result_sigfig);
        std::cout << "a = " << a << std::endl;
        std::cout << "b = " << b << std::endl;
        std::cout << "sub" << std::endl;
        std::cout << "result = " << result << std::endl;
        std::cout << "result_sigfig = " << result_sigfig << std::endl;

        sigfig.mul(a, b, a_sigfig, b_sigfig, &result, &result_sigfig);
        std::cout << "a = " << a << std::endl;
        std::cout << "b = " << b << std::endl;
        std::cout << "mul" << std::endl;
        std::cout << "result = " << result << std::endl;
        std::cout << "result_sigfig = " << result_sigfig << std::endl;

    }
    return 0;
}
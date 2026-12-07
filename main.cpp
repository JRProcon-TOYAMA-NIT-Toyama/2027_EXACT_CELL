#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include "sigfigresolver.hpp"

int main(void)
{
    int64_t result, result_sigfig;
    SIGFIG_RESOLVER sigfig_resolver;

    sigfig_resolver.input(0, 6, 35, 5);
// 	input()

    sigfig_resolver.mult(&result, &result_sigfig);

    // int64_t を安全に出力するためのフォーマット指定子
    std::printf("%" PRId64 ", %" PRId64 "\n", result, result_sigfig);
    return 0;
}

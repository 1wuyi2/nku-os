#include <stdio.h>
#include <ulib.h>

int zero;

int
main(void) {
    /* C 语言除零属于未定义行为，GCC 13 即使在 -O0 下也会消去除法。
     * 用真实的 RISC-V divw 检验本实验预期的硬件结果，保留失败断言。 */
    int value;
    asm volatile("divw %0, %1, %2" : "=r"(value) : "r"(1), "r"(zero));
    cprintf("value is %d.\n", value);
    panic("FAIL: T.T\n");
}


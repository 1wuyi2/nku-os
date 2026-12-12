#include <stdio.h>
#include <ulib.h>

int main(void)
{
    int pids[3], code;
    const unsigned work[] = {60000000, 1000000, 20000000};
    for (int i = 0; i < 3; i++)
    {
        pids[i] = fork();
        if (pids[i] < 0)
            panic("scheduler workload: fork failed");
        if (pids[i] == 0)
        {
            volatile unsigned value = 0;
            for (unsigned j = 0; j < work[i]; j++)
                value += j;
            exit(i + 1);
        }
    }
    for (int i = 0; i < 3; i++)
        if (waitpid(pids[i], &code) != 0 || code != i + 1)
            panic("scheduler workload: unexpected child status");
    cprintf("scheduler workload PASS\n");
    return 0;
}

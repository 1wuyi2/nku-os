#include <stdio.h>
#include <ulib.h>

int main(void)
{
    int pids[3], code;
    const unsigned estimates[] = {24, 2, 6};
    const unsigned work[] = {60000000, 1000000, 20000000};
    for (int i = 0; i < 3; i++)
    {
        pids[i] = fork_estimated(estimates[i]);
        if (pids[i] < 0)
            panic("scheduler workload: fork failed");
        if (pids[i] == 0)
        {
            cprintf("start job %d\n", i);
            volatile unsigned value = 0;
            for (unsigned j = 0; j < work[i]; j++)
                value += j;
            exit(i + 1);
        }
    }
    cprintf("parent waiting\n");
    for (int i = 0; i < 3; i++)
        if (waitpid(pids[i], &code) != 0 || code != i + 1)
            panic("scheduler workload: unexpected child status");
    cprintf("scheduler workload PASS\n");
    return 0;
}

#include <assert.h>
#include <default_sched.h>
#include <proc.h>
#include <stdio.h>
#include <string.h>

static struct proc_struct tasks[5];

static void reset_tasks(void)
{
    memset(tasks, 0, sizeof(tasks));
    for (unsigned i = 0; i < 5; i++)
    {
        list_init(&tasks[i].run_link);
        tasks[i].lab6_priority = i + 1;
    }
}

static struct proc_struct *take(struct sched_class *policy, struct run_queue *rq)
{
    struct proc_struct *task = policy->pick_next(rq);
    assert(task != NULL && task->rq == rq);
    policy->dequeue(rq, task);
    return task;
}

static void check_stride(void)
{
    struct sched_class *policy = &stride_sched_class;
    struct run_queue rq;
    unsigned counts[5] = {0};
    reset_tasks();
    policy->init(&rq);
    assert(policy->pick_next(&rq) == NULL);
    tasks[0].lab6_priority = 0;
    tasks[4].lab6_priority = 0xffffffffU;
    policy->enqueue(&rq, &tasks[4]);
    assert(take(policy, &rq) == &tasks[4] && tasks[4].lab6_stride == 1);
    tasks[4].lab6_priority = 5;

    for (unsigned i = 0; i < 5; i++) policy->enqueue(&rq, &tasks[i]);
    for (unsigned i = 0; i < 1500; i++)
    {
        struct proc_struct *task = take(policy, &rq);
        counts[task - tasks]++;
        task->time_slice = 1;
        task->need_resched = 0;
        policy->proc_tick(&rq, task);
        assert(task->time_slice == 0 && task->need_resched);
        policy->enqueue(&rq, task);
    }
    assert(rq.stride_clock > (1ULL << 32));
    for (unsigned i = 0; i < 5; i++)
    {
        assert(counts[i] >= 100 * (i + 1) - 2);
        assert(counts[i] <= 100 * (i + 1) + 2);
        policy->dequeue(&rq, &tasks[i]);
        assert(tasks[i].rq == NULL);
    }
    assert(rq.proc_num == 0 && rq.lab6_run_pool == NULL);
    memset(&tasks[0], 0, sizeof(tasks[0]));
    policy->enqueue(&rq, &tasks[0]);
    assert(tasks[0].lab6_stride == (uint32_t)rq.stride_clock);
    assert(take(policy, &rq) == &tasks[0]);
    cprintf("[stride] wrap/priority/heap/tick PASS shares=%u/%u/%u/%u/%u\n",
            counts[0], counts[1], counts[2], counts[3], counts[4]);
}

static void check_fcfs(void)
{
    struct sched_class *policy = &fcfs_sched_class;
    struct run_queue rq;
    reset_tasks();
    policy->init(&rq);
    assert(policy->pick_next(&rq) == NULL);
    policy->enqueue(&rq, &tasks[1]);
    policy->enqueue(&rq, &tasks[0]);
    assert(take(policy, &rq) == &tasks[1]);
    policy->enqueue(&rq, &tasks[2]);
    for (int i = 0; i < 2 * MAX_TIME_SLICE; i++)
        policy->proc_tick(&rq, &tasks[1]);
    assert(!tasks[1].need_resched);
    assert(take(policy, &rq) == &tasks[0]);
    assert(take(policy, &rq) == &tasks[2]);
    assert(rq.proc_num == 0 && policy->pick_next(&rq) == NULL);
    cprintf("[fcfs] arrival order/empty queue/no timer preemption PASS\n");
}

static void check_mlfq(void)
{
    struct sched_class *policy = &mlfq_sched_class;
    struct run_queue rq;
    reset_tasks();
    policy->init(&rq);
    assert(policy->pick_next(&rq) == NULL);
    policy->enqueue(&rq, &tasks[0]);
    policy->enqueue(&rq, &tasks[1]);
    assert(take(policy, &rq) == &tasks[0]);
    for (int i = 0; i < MAX_TIME_SLICE; i++) policy->proc_tick(&rq, &tasks[0]);
    assert(tasks[0].need_resched && tasks[0].mlfq_level == 1);
    policy->enqueue(&rq, &tasks[0]);
    assert(tasks[0].time_slice == 2 * MAX_TIME_SLICE);
    assert(take(policy, &rq) == &tasks[1]);
    assert(take(policy, &rq) == &tasks[0]);
    tasks[0].need_resched = 0;
    policy->enqueue(&rq, &tasks[2]);
    policy->proc_tick(&rq, &tasks[0]);
    assert(tasks[0].need_resched && tasks[0].time_slice == 2 * MAX_TIME_SLICE - 1);
    tasks[3].mlfq_level = 2; // Sleeping across the boost.
    for (unsigned i = 0; i < 20 * MAX_TIME_SLICE && rq.mlfq_epoch == 0; i++)
    {
        policy->proc_tick(&rq, &tasks[0]);
        if (tasks[0].time_slice == 0)
        {
            policy->enqueue(&rq, &tasks[0]);
            policy->dequeue(&rq, &tasks[0]);
        }
    }
    assert(rq.mlfq_epoch == 1);
    policy->enqueue(&rq, &tasks[3]);
    assert(tasks[0].mlfq_level == 0 && tasks[2].mlfq_level == 0 &&
           tasks[3].mlfq_level == 0 && tasks[3].time_slice == MAX_TIME_SLICE);
    assert(take(policy, &rq) == &tasks[2]);
    assert(take(policy, &rq) == &tasks[3]);
    assert(rq.proc_num == 0);
    cprintf("[mlfq] FIFO/demotion/preemption/boost/wakeup PASS\n");
}

static void set_service(int id, unsigned service)
{
    tasks[id].service_ticks = tasks[id].remaining_ticks = service;
}

static void check_sjf(void)
{
    struct sched_class *p = &sjf_sched_class;
    struct run_queue rq;
    reset_tasks();
    p->init(&rq);
    assert(p->pick_next(&rq) == NULL);
    set_service(0, 24);
    set_service(1, 2);
    set_service(2, 2);
    p->enqueue(&rq, &tasks[0]);
    p->enqueue(&rq, &tasks[2]);
    p->enqueue(&rq, &tasks[1]);
    assert(take(p, &rq) == &tasks[2]);
    set_service(3, 1);
    p->enqueue(&rq, &tasks[3]);
    for (int i = 0; i < 2 * MAX_TIME_SLICE; i++) p->proc_tick(&rq, &tasks[2]);
    assert(!tasks[2].need_resched);
    assert(take(p, &rq) == &tasks[3]);
    assert(take(p, &rq) == &tasks[1]);
    assert(take(p, &rq) == &tasks[0] && rq.proc_num == 0);
    cprintf("[sjf] shortest/FIFO/non-preemption PASS\n");
}

static void check_srtf(void)
{
    struct sched_class *p = &srtf_sched_class;
    struct run_queue rq;
    reset_tasks();
    p->init(&rq);
    assert(p->pick_next(&rq) == NULL);
    set_service(0, 8);
    set_service(1, 6);
    set_service(2, 2);
    p->enqueue(&rq, &tasks[0]);
    struct proc_struct *running = take(p, &rq);
    p->proc_tick(&rq, running);
    p->proc_tick(&rq, running);
    assert(running->remaining_ticks == 6);
    p->enqueue(&rq, &tasks[1]);
    assert(!p->preempts(running, &tasks[1]));
    p->enqueue(&rq, &tasks[2]);
    assert(p->preempts(running, &tasks[2]));
    p->proc_tick(&rq, running);
    assert(running->need_resched && running->remaining_ticks == 5);
    p->enqueue(&rq, running);
    assert(take(p, &rq) == &tasks[2]);
    assert(take(p, &rq) == running && running->remaining_ticks == 5);
    running->need_resched = 0;
    for (int i = 0; i < 5; i++) p->proc_tick(&rq, running);
    assert(running->remaining_ticks == 8 && running->need_resched);
    assert(take(p, &rq) == &tasks[1] && rq.proc_num == 0);
    cprintf("[srtf] arrival/tie/preemption/resume/overrun PASS\n");
}

static void check_hrrn(void)
{
    struct sched_class *p = &hrrn_sched_class;
    struct run_queue rq;
    reset_tasks();
    p->init(&rq);
    assert(p->pick_next(&rq) == NULL);
    set_service(0, 8);
    set_service(1, 2);
    p->enqueue(&rq, &tasks[0]);
    for (int i = 0; i < 2; i++) p->proc_tick(&rq, &tasks[2]);
    p->enqueue(&rq, &tasks[1]);
    p->proc_tick(&rq, &tasks[2]);
    assert(take(p, &rq) == &tasks[1]); // 1/2 > 3/8
    for (int i = 0; i < 7; i++) p->proc_tick(&rq, &tasks[1]);
    assert(!tasks[1].need_resched);
    p->enqueue(&rq, &tasks[1]);
    p->proc_tick(&rq, &tasks[2]);
    assert(take(p, &rq) == &tasks[0]); // 11/8 > 1/2
    assert(take(p, &rq) == &tasks[1] && rq.proc_num == 0);
    cprintf("[hrrn] fractional ratio/aging/requeue PASS\n");
}

static void check_cfs(void)
{
    struct sched_class *p = &cfs_sched_class;
    struct run_queue rq;
    unsigned counts[5] = {0};
    reset_tasks();
    p->init(&rq);
    assert(p->pick_next(&rq) == NULL);
    tasks[0].lab6_priority = 0; // Zero normalizes to one.
    for (int i = 0; i < 5; i++) p->enqueue(&rq, &tasks[i]);
    struct proc_struct *running = NULL;
    for (int i = 0; i < 1500; i++)
    {
        if (!running) running = take(p, &rq);
        counts[running - tasks]++;
        p->proc_tick(&rq, running);
        if (running->need_resched)
        {
            running->need_resched = 0;
            p->enqueue(&rq, running);
            running = NULL;
        }
    }
    if (running) p->enqueue(&rq, running);
    for (int i = 0; i < 5; i++)
    {
        unsigned expected = 100 * (i + 1);
        assert(counts[i] >= expected - 2 && counts[i] <= expected + 2);
        p->dequeue(&rq, &tasks[i]);
    }
    p->enqueue(&rq, &tasks[0]);
    running = take(p, &rq);
    for (int i = 0; i < 20; i++) p->proc_tick(&rq, running);
    assert(!running->need_resched && tasks[1].vruntime < rq.min_vruntime);
    p->enqueue(&rq, &tasks[1]);
    assert(tasks[1].vruntime == rq.min_vruntime);
    p->proc_tick(&rq, running);
    assert(running->need_resched && take(p, &rq) == &tasks[1]);
    assert(rq.proc_num == 0);
    cprintf("[cfs] weights/wakeup/preemption PASS shares=%u/%u/%u/%u/%u\n",
            counts[0], counts[1], counts[2], counts[3], counts[4]);
}

static void compare(struct sched_class *policy, const char *name, bool together)
{
    const int arrival[] = {0, together ? 0 : 1, together ? 0 : 2};
    const int service[] = {24, 2, 6};
    int left[] = {24, 2, 6};
    int first[] = {-1, -1, -1}, done[3];
    struct run_queue rq;
    struct proc_struct *running = NULL;
    int completed = 0, switches = 0, last = -1;
    reset_tasks();
    policy->init(&rq);
    for (int tick = 0; completed < 3 && tick < 100; tick++)
    {
        for (int i = 0; i < 3; i++)
        {
            if (arrival[i] != tick) continue;
            set_service(i, service[i]);
            policy->enqueue(&rq, &tasks[i]);
            if (running && policy->preempts && policy->preempts(running, &tasks[i]))
                running->need_resched = 1;
        }
        if (running != NULL && running->need_resched)
        {
            running->need_resched = 0;
            policy->enqueue(&rq, running);
            running = NULL;
        }
        if (running == NULL && rq.proc_num != 0) running = take(policy, &rq);
        if (running == NULL) continue;
        int id = running - tasks;
        if (last >= 0 && last != id) switches++;
        last = id;
        if (first[id] < 0) first[id] = tick;
        policy->proc_tick(&rq, running);
        if (--left[id] == 0)
        {
            done[id] = tick + 1;
            completed++;
            running = NULL;
        }
    }
    assert(completed == 3);
    int response = 0, turnaround = 0, waiting = 0;
    for (int i = 0; i < 3; i++)
    {
        response += first[i] - arrival[i];
        turnaround += done[i] - arrival[i];
        waiting += done[i] - arrival[i] - service[i];
    }
    cprintf("[%s] %s ticks: response_sum=%d turnaround_sum=%d wait_sum=%d switches=%d\n",
            name, together ? "simultaneous" : "model", response, turnaround, waiting, switches);
    if (policy == &sjf_sched_class || policy == &srtf_sched_class)
    {
        if (together) assert(waiting == 10 && switches == 2);
        else if (policy == &srtf_sched_class) assert(waiting == 9 && switches == 3);
        else assert(waiting == 47 && switches == 2);
    }
}

void test_scheduler_extensions(struct sched_class *policy)
{
    const char *name;
    if (policy == &stride_sched_class)
    {
        check_stride();
        name = "stride";
    }
    else if (policy == &fcfs_sched_class)
    {
        check_fcfs();
        name = "fcfs";
    }
    else if (policy == &mlfq_sched_class)
    {
        check_mlfq();
        name = "mlfq";
    }
    else if (policy == &sjf_sched_class)
    {
        check_sjf();
        name = "sjf";
    }
    else if (policy == &srtf_sched_class)
    {
        check_srtf();
        name = "srtf";
    }
    else if (policy == &hrrn_sched_class)
    {
        check_hrrn();
        name = "hrrn";
    }
    else if (policy == &cfs_sched_class)
    {
        check_cfs();
        name = "cfs";
    }
    else
    {
        assert(policy == &default_sched_class);
        name = "rr";
    }
    compare(policy, name, 0);
    compare(policy, name, 1);
}

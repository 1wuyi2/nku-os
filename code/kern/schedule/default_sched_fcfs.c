#include <assert.h>
#include <default_sched.h>
#include <proc.h>

// Lab6 Challenge 1: FCFS, 2413581
static void
fcfs_init(struct run_queue *rq)
{
    list_init(&rq->run_list);
    rq->proc_num = 0;
    rq->max_time_slice = MAX_TIME_SLICE;
}

static void
fcfs_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc->rq == NULL && list_empty(&proc->run_link));
    list_add_before(&rq->run_list, &proc->run_link);
    proc->rq = rq;
    rq->proc_num++;
}

static void
fcfs_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc->rq == rq && !list_empty(&proc->run_link) && rq->proc_num > 0);
    list_del_init(&proc->run_link);
    proc->rq = NULL;
    rq->proc_num--;
}

static struct proc_struct *
fcfs_pick_next(struct run_queue *rq)
{
    return list_empty(&rq->run_list) ? NULL :
           le2proc(list_next(&rq->run_list), run_link);
}

static void
fcfs_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
    // A timer tick does not preempt an FCFS process.
}

struct sched_class fcfs_sched_class = {
    .name = "fcfs_scheduler",
    .init = fcfs_init,
    .enqueue = fcfs_enqueue,
    .dequeue = fcfs_dequeue,
    .pick_next = fcfs_pick_next,
    .proc_tick = fcfs_proc_tick,
};

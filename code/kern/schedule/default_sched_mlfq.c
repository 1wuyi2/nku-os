#include <assert.h>
#include <default_sched.h>
#include <proc.h>

// Lab6 Challenge 1: MLFQ, 2413581
#define MLFQ_LEVELS 3
#define MLFQ_BOOST_TICKS (20 * MAX_TIME_SLICE)

static void
mlfq_init(struct run_queue *rq)
{
    list_init(&rq->run_list);
    rq->proc_num = 0;
    rq->max_time_slice = MAX_TIME_SLICE;
    rq->mlfq_ticks = rq->mlfq_epoch = 0;
}

static void
mlfq_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc->rq == NULL && list_empty(&proc->run_link));
    if (proc->mlfq_epoch != rq->mlfq_epoch)
    {
        proc->mlfq_epoch = rq->mlfq_epoch;
        proc->mlfq_level = 0;
        proc->time_slice = 0;
    }
    assert(proc->mlfq_level < MLFQ_LEVELS);
    int quantum = rq->max_time_slice << proc->mlfq_level;
    if (proc->time_slice <= 0 || proc->time_slice > quantum)
    {
        proc->time_slice = quantum;
    }
    list_entry_t *at = list_next(&rq->run_list);
    while (at != &rq->run_list &&
           le2proc(at, run_link)->mlfq_level <= proc->mlfq_level)
    {
        at = list_next(at);
    }
    list_add_before(at, &proc->run_link);
    proc->rq = rq;
    rq->proc_num++;
}

static void
mlfq_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc->rq == rq && !list_empty(&proc->run_link) && rq->proc_num > 0);
    list_del_init(&proc->run_link);
    proc->rq = NULL;
    rq->proc_num--;
}

static struct proc_struct *
mlfq_pick_next(struct run_queue *rq)
{
    return list_empty(&rq->run_list) ? NULL :
           le2proc(list_next(&rq->run_list), run_link);
}

static void
mlfq_reset(struct run_queue *rq, struct proc_struct *proc)
{
    proc->mlfq_level = 0;
    proc->mlfq_epoch = rq->mlfq_epoch;
    proc->time_slice = rq->max_time_slice;
}

static void
mlfq_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
    assert(proc->rq == NULL);
    if (++rq->mlfq_ticks == MLFQ_BOOST_TICKS)
    {
        rq->mlfq_ticks = 0;
        rq->mlfq_epoch++;
        for (list_entry_t *entry = list_next(&rq->run_list);
             entry != &rq->run_list; entry = list_next(entry))
        {
            mlfq_reset(rq, le2proc(entry, run_link));
        }
        mlfq_reset(rq, proc);
        proc->need_resched = 1;
        return;
    }
    if (proc->time_slice > 0)
    {
        proc->time_slice--;
    }
    struct proc_struct *next = mlfq_pick_next(rq);
    if (proc->time_slice == 0)
    {
        if (proc->mlfq_level + 1 < MLFQ_LEVELS)
        {
            proc->mlfq_level++;
        }
        proc->need_resched = 1;
    }
    else if (next != NULL && next->mlfq_level < proc->mlfq_level)
    {
        proc->need_resched = 1;
    }
}

struct sched_class mlfq_sched_class = {
    .name = "mlfq_scheduler",
    .init = mlfq_init,
    .enqueue = mlfq_enqueue,
    .dequeue = mlfq_dequeue,
    .pick_next = mlfq_pick_next,
    .proc_tick = mlfq_proc_tick,
};

/* SPDX-License-Identifier: GPL-2.0-only */
/*
 * Copyright (c) 2021, The Linux Foundation. All rights reserved.
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 */

#ifndef _LINUX_SCHED_WALT_H
#define _LINUX_SCHED_WALT_H

#include <linux/types.h>
#include <linux/spinlock_types.h>
#include <linux/cpumask.h>
#include <linux/list.h>
#include <linux/rcupdate.h>
#include <linux/atomic.h>

enum pause_client {
	PAUSE_CORE_CTL	= 0x01,
	PAUSE_THERMAL	= 0x02,
	PAUSE_HYP	= 0x04,
	PAUSE_SBT	= 0x08,
};


#define MAX_NUM_BOOST_TYPE 6

#if IS_ENABLED(CONFIG_SCHED_WALT)

#define MAX_CPUS_PER_CLUSTER 6
#define MAX_CLUSTERS 4

struct core_ctl_notif_data {
	unsigned int nr_big;
	unsigned int coloc_load_pct;
	unsigned int ta_util_pct[MAX_CLUSTERS];
	unsigned int cur_cap_pct[MAX_CLUSTERS];
};

enum task_boost_type {
	TASK_BOOST_NONE = 0,
	TASK_BOOST_ON_MID,
	TASK_BOOST_ON_MAX,
	TASK_BOOST_STRICT_MAX,
	TASK_BOOST_END,
};

#define WALT_NR_CPUS 8
#define RAVG_HIST_SIZE 5
/* wts->bucket_bitmask needs to be updated if NUM_BUSY_BUCKETS > 16 */
#define NUM_BUSY_BUCKETS 16
#define NUM_BUSY_BUCKETS_SHIFT 4

struct walt_related_thread_group {
	int			id;
	raw_spinlock_t		lock;
	struct list_head	tasks;
	struct list_head	list;
	bool			skip_min;
	struct rcu_head		rcu;
	u64			last_update;
	u64			downmigrate_ts;
	u64			start_ktime_ts;
};

struct walt_task_struct {
	u32				flags;
	u64				mark_start;
	u64				window_start;
	u32				sum, demand;
	u32				coloc_demand;
	u32				sum_history[RAVG_HIST_SIZE];
	u16				sum_history_util[RAVG_HIST_SIZE];
	u32				curr_window_cpu[WALT_NR_CPUS];
	u32				prev_window_cpu[WALT_NR_CPUS];
	u32				curr_window, prev_window;
	u8				busy_buckets[NUM_BUSY_BUCKETS];
	u16				bucket_bitmask;
	u16				demand_scaled;
	u16				pred_demand_scaled;
	/* porsi yang sudah benar-benar ditambahkan ke cumulative rq avg */
	u16				accounted_demand_scaled;
	u16				accounted_pred_demand_scaled;
	u64				active_time;
	u64				last_win_size;
	int				boost;
	bool				wake_up_idle;
	bool				misfit;
	bool				rtg_high_prio;
	u8				low_latency;
	u64				boost_period;
	u64				boost_expires;
	u64				last_sleep_ts;
	u32				init_load_pct;
	u32				unfilter;
	u64				last_wake_ts;
	u64				last_enqueued_ts;
	struct walt_related_thread_group __rcu	*grp;
	struct list_head		grp_list;
	u64				cpu_cycles;
	bool				iowaited;
	int				prev_on_rq;
	int				prev_on_rq_cpu;
	struct list_head		mvp_list;
	u64				sum_exec_snapshot_for_slice;
	u64				sum_exec_snapshot_for_total;
	u64				total_exec;
	int				mvp_prio;
	int				cidx;
	int				load_boost;
	int64_t				boosted_task_load;
	int				prev_cpu;
	int				new_cpu;
	u8				enqueue_after_migration;
	u8				hung_detect_status;
	int				pipeline_cpu;
	cpumask_t			reduce_mask;
	u64				mark_start_birth_ts;
	u8				high_util_history;
	u8				mpam_part_id;
	u8				yield_state;
	u16				busy_bitmap;
	u32				period_contrib_run;
	u64				yield_ts;
	u64				yield_total_sleep_usec;
	s64				lst_tgt_ns;
	int				lst_state_counter;
	bool				lst;
	int				pipeline_activity_cnt;
	atomic_t			event_windows;
};

#define task_wts(p) (&((p)->wts))
#define wts_to_ts(wts_ptr) container_of(wts_ptr, struct task_struct, wts)

struct notifier_block;
extern int sched_lpm_disallowed_time(int cpu, u64 *timeout);
extern int set_task_boost(int boost, u64 period);
extern void core_ctl_notifier_register(struct notifier_block *n);
extern void core_ctl_notifier_unregister(struct notifier_block *n);
extern int core_ctl_set_boost(bool boost);
extern int walt_set_cpus_taken(struct cpumask *set);
extern int walt_unset_cpus_taken(struct cpumask *unset);
extern cpumask_t walt_get_cpus_taken(void);
extern int walt_get_cpus_in_state1(struct cpumask *cpus);
extern int walt_set_enforce_high_irq_cpus(struct cpumask *set);
extern int walt_unset_enforce_high_irq_cpus(struct cpumask *unset);
extern cpumask_t walt_get_enforce_high_irq_cpus(void);
extern void sched_walt_oscillate(unsigned int busy_cpu);
extern int walt_pause_cpus(struct cpumask *cpus, enum pause_client client);
extern int walt_resume_cpus(struct cpumask *cpus, enum pause_client client);
extern int walt_partial_pause_cpus(struct cpumask *cpus, enum pause_client client);
extern int walt_partial_resume_cpus(struct cpumask *cpus, enum pause_client client);
extern int sched_set_boost(int type);
extern void sched_exit(struct task_struct *p);
extern void sched_update_cpu_freq_min_max(const cpumask_t *cpus, u32 fmin, u32 fmax);
extern bool should_boost_bus_dcvs(void);
extern cpumask_t walt_get_halted_cpus(void);

extern unsigned long walt_cpu_util_freq(int cpu);
#else
static inline void sched_walt_oscillate(unsigned int busy_cpu) { }
static inline int sched_lpm_disallowed_time(int cpu, u64 *timeout) { return INT_MAX; }
static inline int set_task_boost(int boost, u64 period) { return 0; }
static inline int core_ctl_set_boost(bool boost) { return 0; }
static inline void core_ctl_notifier_register(struct notifier_block *n) { }
static inline void core_ctl_notifier_unregister(struct notifier_block *n) { }
static inline int walt_pause_cpus(struct cpumask *cpus, enum pause_client client) { return 0; }
static inline int walt_resume_cpus(struct cpumask *cpus, enum pause_client client) { return 0; }
static inline int walt_partial_pause_cpus(struct cpumask *cpus, enum pause_client client) { return 0; }
static inline int walt_partial_resume_cpus(struct cpumask *cpus, enum pause_client client) { return 0; }
static inline void walt_set_cpus_taken(struct cpumask *set) { }
static inline void walt_unset_cpus_taken(struct cpumask *unset) { }
static inline cpumask_t walt_get_cpus_taken(void) { cpumask_t t = { CPU_BITS_NONE }; return t; }
static inline int sched_set_boost(int type) { return -EINVAL; }
static inline void sched_exit(struct task_struct *p) { }
static inline void sched_update_cpu_freq_min_max(const cpumask_t *cpus, u32 fmin, u32 fmax) { }
static inline bool should_boost_bus_dcvs(void) { return false; }
static inline cpumask_t walt_get_halted_cpus(void) { cpumask_t t = { CPU_BITS_NONE }; return t; }
static inline int walt_set_enforce_high_irq_cpus(struct cpumask *set) { return -EINVAL; }
static inline int walt_unset_enforce_high_irq_cpus(struct cpumask *unset) { return -EINVAL; }
static inline cpumask_t walt_get_enforce_high_irq_cpus(void) { cpumask_t t = { CPU_BITS_NONE }; return t; }
#endif

#endif /* _LINUX_SCHED_WALT_H */

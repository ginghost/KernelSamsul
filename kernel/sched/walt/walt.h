/* SPDX-License-Identifier: GPL-2.0-only */
#ifndef _WALT_H
#define _WALT_H

#include <linux/sched/walt.h>
#include <linux/sched/clock.h>
#include <linux/sched/topology.h>
#include <linux/sched/rt.h>
#include <linux/sched/deadline.h>
#include <linux/sched/cpufreq.h>
#include <linux/sched/cputime.h>
#include <linux/sched/sysctl.h>
#include <linux/cpuidle.h>
#include <linux/irq_work.h>
#include <linux/kthread.h>
#include <linux/platform_device.h>
#include <linux/pm_qos.h>
#include <linux/jump_label.h>
#include <linux/tick.h>
#include "../sched.h"

/* 4.14 <-> 6.6 API Compatibility Layer */
#define __lock lock
#define __state state
#define task_on_cpu(rq, p) task_running(rq, p)

static inline unsigned int cpumask_last(const struct cpumask *srcp)
{
	return find_last_bit(cpumask_bits(srcp), nr_cpumask_bits);
}
#define system_32bit_el0_cpumask() cpu_possible_mask
#define available_idle_cpu(cpu) (idle_cpu(cpu) && !cpu_isolated(cpu))
#define raw_spin_rq_lock(rq) raw_spin_lock(&(rq)->lock)
#define raw_spin_rq_unlock(rq) raw_spin_unlock(&(rq)->lock)
#define raw_spin_rq_lock_irq(rq) raw_spin_lock_irq(&(rq)->lock)
#define raw_spin_rq_unlock_irq(rq) raw_spin_unlock_irq(&(rq)->lock)
#define raw_spin_rq_lock_irqsave(rq, flags) raw_spin_lock_irqsave(&(rq)->lock, flags)
#define raw_spin_rq_unlock_irqrestore(rq, flags) raw_spin_unlock_irqrestore(&(rq)->lock, flags)
#define walt_lockdep_assert_rq(rq, p) lockdep_assert_held(&(rq)->lock)
#define walt_get_idle_exit_latency(rq) ({ struct cpuidle_state *s = idle_get_state(rq); s ? s->exit_latency : 0; })
#undef arch_scale_cpu_capacity
#define arch_scale_cpu_capacity(cpu) topology_get_cpu_scale(NULL, cpu)
#undef arch_scale_freq_capacity
#define arch_scale_freq_capacity(cpu) topology_get_freq_scale(NULL, cpu)
#define arch_scale_thermal_pressure(cpu) (arch_scale_cpu_capacity(cpu) - capacity_orig_of(cpu))
#define sched_cpu_high_irqload(cpu) (per_cpu(walt_rq, cpu).avg_irqload >= sysctl_sched_walt_cpu_high_irqload)
#define sched_irqload(cpu) per_cpu(walt_rq, cpu).avg_irqload
#define walt_fair_task(p) ((p)->sched_class == &fair_sched_class)
#define walt_rt_task(p) rt_task(p)
#define walt_dl_task(p) dl_task(p)
#define get_wts(p) (&((p)->wts))
#define get_wtg(tg) (&((tg)->wtg))

#undef get_wtg
#define get_wtg(tg) (tg)
#define NO_BOOST 0
#define FULL_THROTTLE_BOOST 1
#define CONSERVATIVE_BOOST 2
#define RESTRAINED_BOOST 3
#define STORAGE_BOOST 4
#define BALANCE_BOOST 5
#define FULL_THROTTLE_BOOST_DISABLE -1
#define CONSERVATIVE_BOOST_DISABLE -2
#define RESTRAINED_BOOST_DISABLE -3
#define STORAGE_BOOST_DISABLE -4
#define BALANCE_BOOST_DISABLE -5

#define walt_task_group task_group

#define MSEC_TO_NSEC (1000000ULL)
#define WINDOW_STATS_RECENT		0
#define WINDOW_STATS_MAX		1
#define WINDOW_STATS_MAX_RECENT_AVG	2
#define WINDOW_STATS_AVG		3
#define WINDOW_STATS_INVALID_POLICY	4

#define EXITING_TASK_MARKER	0xdeaddead
#define DEFAULT_CGROUP_COLOC_ID 1
#define MAX_NR_PIPELINE 3
#define MAX_PIPELINE_TYPES 2
#define AUTO_PIPELINE 0
#define MANUAL_PIPELINE 1
#define MAX_MARGIN_LEVELS (MAX_CLUSTERS - 1)
#define NUM_TRACKED_WINDOWS 2
#define NUM_LOAD_INDICES 1000
#define NUM_PIPELINE_BUSY_THRES 3
#define NUM_LOAD_SYNC_SETTINGS 3
#define LIB_PATH_LENGTH 512
#define WALT_MANY_WAKEUP_DEFAULT 1000
#define SCHED_IDLE_ENOUGH_DEFAULT 30
#define SCHED_CLUSTER_UTIL_THRES_PCT_DEFAULT 40
#define SCHED_RAVG_8MS_WINDOW 8000000
#define SCHED_RAVG_12MS_WINDOW 12000000
#define SCHED_RAVG_16MS_WINDOW 16000000
#define DEFAULT_SCHED_RAVG_WINDOW SCHED_RAVG_16MS_WINDOW
#define NR_WINDOWS_PER_SEC (NSEC_PER_SEC / DEFAULT_SCHED_RAVG_WINDOW)
#define FREQ_QOS_MAX_DEFAULT_VALUE S32_MAX
#define FREQ_QOS_MIN_DEFAULT_VALUE 0

enum smart_freq_legacy_reason {
	NO_REASON_SMART_FREQ = 0,
	BOOST_SMART_FREQ,
	TRAILBLAZER_SMART_FREQ,
	SBT_SMART_FREQ,
	BIG_TASKCNT_SMART_FREQ,
	SUSTAINED_HIGH_UTIL_SMART_FREQ,
	PIPELINE_60FPS_OR_LESSER_SMART_FREQ,
	PIPELINE_90FPS_SMART_FREQ,
	PIPELINE_120FPS_OR_GREATER_SMART_FREQ,
	THERMAL_ROTATION_SMART_FREQ,
	LEGACY_SMART_FREQ,
};

enum smart_freq_ipc_reason {
	IPC_A = 0,
	IPC_B,
	IPC_C,
	IPC_D,
	IPC_E,
	SMART_FMAX_IPC_MAX,
};
#define IPC_PARTICIPATION (BIT(IPC_A)|BIT(IPC_B)|BIT(IPC_C)|BIT(IPC_D)|BIT(IPC_E))

enum freq_cap_type {
	SMART_FREQ = 0,
	PARTIAL_HALT_CAP,
	HIGH_PERF_CAP,
	MAX_FREQ_CAP,
};

struct smart_freq_legacy_reason_config {
	unsigned long freq_allowed;
	u64 hyst_ns;
};

struct smart_freq_legacy_reason_status {
	u64 deactivate_ns;
};

struct smart_freq_ipc_reason_config {
	unsigned long ipc;
	unsigned long freq_allowed;
	u64 hyst_ns;
};

struct smart_freq_cluster_info {
	u32 smart_freq_participation_mask;
	u32 smart_freq_ipc_participation_mask;
	u32 cluster_active_reason;
	int cluster_ipc_level;
	u64 min_cycles;
	struct smart_freq_legacy_reason_config legacy_reason_config[LEGACY_SMART_FREQ];
	struct smart_freq_legacy_reason_status legacy_reason_status[LEGACY_SMART_FREQ];
	struct smart_freq_ipc_reason_config ipc_reason_config[SMART_FMAX_IPC_MAX];
};

struct walt_sched_cluster {
	raw_spinlock_t load_lock;
	struct list_head list;
	struct cpumask cpus;
	int id;
	int max_power_cost;
	int min_power_cost;
	int max_possible_capacity;
	int capacity;
	int efficiency;
	int load_scale_factor;
	unsigned int exec_scale_factor;
	unsigned int cur_freq, max_freq, max_mitigated_freq, min_freq;
	unsigned int max_possible_freq;
	unsigned int walt_internal_freq_limit;
	bool freq_init_done;
	u64 aggr_grp_load;
	unsigned long util_to_cost[1024];
	int sibling_cluster;
	u64 found_ts;
	struct smart_freq_cluster_info *smart_freq_info;
};

struct group_cpu_time {
	u64 curr_runnable_sum;
	u64 prev_runnable_sum;
	u64 nt_curr_runnable_sum;
	u64 nt_prev_runnable_sum;
};

struct load_subtractions {
	u64 window_start;
	u64 prev_window_size;
	u64 subs;
	u64 new_subs;
};

struct walt_rq {
	struct task_struct *push_task;
	struct walt_sched_cluster *cluster;
	struct cpumask freq_domain_cpumask;
	struct walt_sched_stats walt_stats;
	u64 window_start;
	u32 task_exec_scale;
	u64 prev_window_size;
	u64 old_busy_time;
	u64 old_estimated_time;
	u64 curr_runnable_sum;
	u64 prev_runnable_sum;
	u64 nt_curr_runnable_sum;
	u64 nt_prev_runnable_sum;
	struct group_cpu_time grp_time;
	struct load_subtractions load_subs[NUM_TRACKED_WINDOWS];
	DECLARE_BITMAP_ARRAY(top_tasks_bitmap, NUM_TRACKED_WINDOWS, NUM_LOAD_INDICES);
	u8 *top_tasks[NUM_TRACKED_WINDOWS];
	u8 curr_table;
	int prev_top;
	int curr_top;
	bool notif_pending;
	bool high_irqload;
	u64 last_cc_update;
	u64 cycles;
	u64 util;
	u64 avg_irqload;
	u64 irqload_ts;
	u64 last_irq_window;
	u64 prev_irq_time;
	unsigned long walt_flags;
	unsigned int uclamp_limit[UCLAMP_CNT];
	struct list_head mvp_tasks;
	int num_mvp_tasks;
	u64 mvp_arrival_time;
	u64 mvp_throttle_time;
	bool skip_mvp;
	u64 lrb_pipeline_start_time;
	u64 latest_clock;
	u32 enqueue_counter;
	struct task_struct *ed_task;
};

DECLARE_PER_CPU(struct walt_rq, walt_rq);

#define WALT_LOW_LATENCY_PROCFS_BIT	BIT(0)
#define WALT_LOW_LATENCY_BINDER_BIT	BIT(1)
#define WALT_LOW_LATENCY_PIPELINE_BIT	BIT(2)
#define WALT_LOW_LATENCY_HEAVY_BIT	BIT(3)

enum {
	WALT_NOT_MVP = 0,
	WALT_RTG_MVP,
	WALT_BINDER_MVP,
	WALT_TASK_BOOST_MVP,
	WALT_LL_MVP,
	WALT_PIPELINE_MVP,
};

#define WALT_MVP_SLICE 3000000ULL
#define WALT_MVP_LIMIT (4 * WALT_MVP_SLICE)

#define WALT_CPUFREQ_WALT_BIT		BIT(0)
#define WALT_CPUFREQ_ROLLOVER_BIT	BIT(1)
#define WALT_CPUFREQ_BOOST_UPDATE_BIT	BIT(2)
#define WALT_CPUFREQ_PL_BIT		BIT(3)
#define WALT_CPUFREQ_EARLY_DET_BIT	BIT(4)
#define WALT_CPUFREQ_UCLAMP_BIT		BIT(5)
#define WALT_CPUFREQ_IC_MIGRATION_BIT	BIT(6)
#define WALT_CPUFREQ_SMART_FREQ_BIT	BIT(7)
#define WALT_CPUFREQ_SHARED_RAIL_BIT	BIT(8)

#define WALT_FEAT_TRAILBLAZER_BIT	BIT(0)
#define WALT_FEAT_SYNC_FREQ_CAP_BIT	BIT(1)

enum {
	SOC_ENABLE_CONSERVATIVE_BOOST_TOPAPP_BIT = 0,
	SOC_ENABLE_CONSERVATIVE_BOOST_FG_BIT,
	SOC_ENABLE_UCLAMP_BOOSTED_BIT,
	SOC_ENABLE_PER_TASK_BOOST_ON_MID_BIT,
	SOC_ENABLE_COLOCATION_PLACEMENT_BOOST_BIT,
	SOC_ENABLE_PIPELINE_SWAPPING_BIT,
	SOC_ENABLE_THERMAL_HALT_LOW_FREQ_BIT,
	SOC_ENABLE_FT_BOOST_TO_ALL,
	SOC_ENABLE_EXPERIMENT3,
	SOC_ENABLE_SILVER_RT_SPREAD_BIT,
	SOC_ENABLE_BOOST_TO_NEXT_CLUSTER_BIT,
	SOC_ENABLE_FORCE_SPECIAL_PIPELINE_PINNING,
	SOC_ENABLE_SW_CYCLE_COUNTER_BIT,
};

#define YIELD_CNT_MASK				0x7F
#define YIELD_INDUCED_SLEEP			BIT(7)
#define MAX_YIELD_CNT_PER_TASK_THR		10
#define MIN_CONTIGUOUS_YIELDING_WINDOW		2
#define FORCE_MIN_CONTIGUOUS_YIELDING_WINDOW	3
#define FORCE_MAX_YIELD_CNT_GLOBAL_THR_DEFAULT	1500
#define FORCE_MAX_YIELD_SLEEP_CNT_GLOBAL_THR	300
#define YIELD_WINDOW_SIZE_NSEC			16000000ULL
#define YIELD_GRACE_PERIOD_NSEC			2000000ULL
#define MIN_FRAME_YIELD_INTERVAL_NSEC		1000000ULL
#define YIELD_SLEEP_HEADROOM			300000ULL
#define YIELD_SLEEP_TIME_USEC			500
#define FRAME120_WINDOW_NSEC			8333333ULL
#define FRAME90_WINDOW_NSEC			11111111ULL
#define FRAME60_WINDOW_NSEC			16666666ULL

#define WALT_TRAILBLAZER_BIT			BIT(0)
#define WALT_IDLE_TASK_BIT			BIT(1)
#define WALT_LRB_PIPELINE_BIT			BIT(2)
#define WALT_INIT_BIT				BIT(3)
#define MIN_UTIL_FOR_STORAGE_BALANCING		700
#define ASYMCAP_BOOST(cpu) (sysctl_sched_asymcap_boost && !is_min_possible_cluster_cpu(cpu))

extern unsigned long __read_mostly soc_flags;
static inline void soc_feat_set(int bit) { __set_bit(bit, &soc_flags); }
static inline void soc_feat_unset(int bit) { __clear_bit(bit, &soc_flags); }
static inline bool soc_feat(int bit) { return test_bit(bit, &soc_flags); }

extern unsigned int debugfs_walt_features;
extern bool walt_disabled;
extern int num_sched_clusters;
extern cpumask_t **cpu_array;
extern struct walt_sched_cluster *sched_cluster[WALT_NR_CPUS];
extern struct list_head cluster_head;
#define for_each_sched_cluster(cluster) list_for_each_entry(cluster, &cluster_head, list)
static inline struct walt_sched_cluster *cpu_cluster(int cpu) { return per_cpu(walt_rq, cpu).cluster; }
static inline int cluster_first_cpu(struct walt_sched_cluster *c) { return cpumask_first(&c->cpus); }

static inline bool same_freq_domain(int src_cpu, int dst_cpu)
{
	return src_cpu == dst_cpu || cpumask_test_cpu(dst_cpu, &per_cpu(walt_rq, src_cpu).freq_domain_cpumask);
}

static inline unsigned int cpu_max_freq(int cpu) { return cpu_cluster(cpu)->max_freq; }
static inline unsigned int cpu_max_possible_freq(int cpu)
{
	return cpu_cluster(cpu)->max_possible_freq;
}
static inline bool same_cluster(int c1, int c2) { return cpu_cluster(c1) == cpu_cluster(c2); }
static inline bool is_min_possible_cluster_cpu(int cpu) { return cpu_cluster(cpu)->id == 0; }
static inline bool is_max_possible_cluster_cpu(int cpu) { return cpu_cluster(cpu)->id == num_sched_clusters - 1; }
static inline bool check_for_higher_capacity(int c1, int c2) { return capacity_orig_of(c1) > capacity_orig_of(c2); }

extern unsigned int sched_ravg_window;
extern unsigned int sched_load_granule;
extern unsigned int walt_rotation_enabled;
extern unsigned int sched_boost_type;
enum sched_boost_policy {
	SCHED_BOOST_NONE,
	SCHED_BOOST_ON_BIG,
	SCHED_BOOST_ON_ALL,
};

extern enum sched_boost_policy boost_policy;
extern unsigned int trailblazer_floor_freq[MAX_CLUSTERS];
extern unsigned int freq_cap[MAX_FREQ_CAP][MAX_CLUSTERS];
extern unsigned int high_perf_cluster_freq_cap[MAX_CLUSTERS];
extern unsigned int sysctl_freq_cap[MAX_CLUSTERS];
extern struct smart_freq_cluster_info default_freq_config[MAX_CLUSTERS];
extern u8 smart_freq_legacy_reason_hyst_ms[LEGACY_SMART_FREQ][WALT_NR_CPUS];
extern bool trailblazer_state;
extern bool prev_is_sbt;
extern int oscillate_cpu;
extern int oscillate_period_ns;
extern bool is_obet;
extern cpumask_t __cpu_halt_mask;
extern cpumask_t __cpu_partial_halt_mask;
#define cpu_halt_mask (&__cpu_halt_mask)
#define cpu_partial_halt_mask (&__cpu_partial_halt_mask)
#define cpu_halted(cpu) cpumask_test_cpu((cpu), cpu_halt_mask)
#define cpu_partial_halted(cpu) cpumask_test_cpu((cpu), cpu_partial_halt_mask)

extern cpumask_t cpus_paused_by_us, cpus_part_paused_by_us, cpus_for_sbt_pause, part_haltable_cpus;
extern cpumask_t asym_cap_sibling_cpus, pipeline_sync_cpus, storage_boost_cpus, cpus_for_pipeline;
extern cpumask_t walt_enforce_high_irq_cpu_mask;
extern struct task_struct *pipeline_special_task;
extern int have_heavy_list, pipeline_nr, soc_sched_lib_name_capacity;
extern unsigned int pipeline_swap_util_th, min_demand_for_activity_cnt;
extern u8 contiguous_yielding_windows;
extern unsigned int total_yield_cnt, total_sleep_cnt, walt_sched_yield_counter;
DECLARE_PER_CPU(unsigned int, walt_yield_to_sleep);
DECLARE_PER_CPU(unsigned int, ipc_level);
DECLARE_PER_CPU(u64, last_ipc_update);
DECLARE_PER_CPU(u64, ipc_deactivate_ns);
DECLARE_PER_CPU(unsigned long, ipc_cnt);
DECLARE_PER_CPU(bool, tickless_mode);

extern unsigned int sysctl_sched_capacity_margin_up_pct[MAX_MARGIN_LEVELS];
extern unsigned int sysctl_sched_capacity_margin_dn_pct[MAX_MARGIN_LEVELS];
extern unsigned int sysctl_sched_early_up[MAX_MARGIN_LEVELS];
extern unsigned int sysctl_sched_early_down[MAX_MARGIN_LEVELS];
extern unsigned int sched_capacity_margin_early_up[WALT_NR_CPUS];
extern unsigned int sched_capacity_margin_early_down[WALT_NR_CPUS];
extern unsigned int sysctl_sched_busy_hyst_enable_cpus, sysctl_sched_busy_hyst;
extern unsigned int sysctl_sched_coloc_busy_hyst_enable_cpus, sysctl_sched_coloc_busy_hyst_max_ms;
extern unsigned int sysctl_sched_coloc_busy_hyst_cpu[WALT_NR_CPUS];
extern unsigned int sysctl_sched_coloc_busy_hyst_cpu_busy_pct[WALT_NR_CPUS];
extern unsigned int sysctl_sched_util_busy_hyst_enable_cpus;
extern unsigned int sysctl_sched_util_busy_hyst_cpu[WALT_NR_CPUS];
extern unsigned int sysctl_sched_util_busy_hyst_cpu_util[WALT_NR_CPUS];
extern unsigned int sysctl_sched_boost, sysctl_sched_wake_up_idle[2];
extern unsigned int sysctl_input_boost_ms, sysctl_input_boost_freq[WALT_NR_CPUS], sysctl_sched_boost_on_input;
extern unsigned int sysctl_sched_coloc_downmigrate_ns, sysctl_sched_group_downmigrate_pct, sysctl_sched_group_upmigrate_pct;
extern unsigned int sysctl_sched_window_stats_policy, sysctl_sched_ravg_window_nr_ticks;
extern unsigned int sysctl_sched_walt_rotate_big_tasks, sysctl_sched_task_unfilter_period;
extern unsigned int sysctl_walt_low_latency_task_threshold, sysctl_sched_conservative_pl;
extern unsigned int sysctl_sched_min_task_util_for_boost, sysctl_sched_min_task_util_for_uclamp;
extern unsigned int sysctl_sched_min_task_util_for_colocation, sysctl_sched_many_wakeup_threshold;
extern const int sched_user_hint_max;
extern unsigned int sysctl_sched_user_hint, sysctl_walt_rtg_cfs_boost_prio, sysctl_sched_sync_hint_enable;
extern unsigned int sysctl_panic_on_walt_bug, sysctl_sched_suppress_region2, sysctl_sched_skip_sp_newly_idle_lb;
extern unsigned int sysctl_sched_hyst_min_coloc_ns, sysctl_sched_asymcap_boost, sysctl_sched_long_running_rt_task_ms;
extern unsigned int sysctl_sched_idle_enough, sysctl_sched_cluster_util_thres_pct;
extern unsigned int sysctl_sched_idle_enough_clust[MAX_CLUSTERS], sysctl_sched_cluster_util_thres_pct_clust[MAX_CLUSTERS];
extern unsigned int sysctl_ed_boost_pct, sysctl_em_inflate_pct, sysctl_em_inflate_thres;
extern unsigned int sysctl_sched_heavy_nr, sysctl_max_freq_partial_halt, sysctl_sched_sbt_pause_cpus;
extern unsigned int sysctl_sched_sbt_enable, sysctl_sched_sbt_delay_windows, sysctl_sched_pipeline_cpus;
extern unsigned int sysctl_sched_pipeline_special, sysctl_sched_pipeline_util_thres;
extern unsigned int sysctl_ipc_freq_levels_cluster0[SMART_FMAX_IPC_MAX], sysctl_ipc_freq_levels_cluster1[SMART_FMAX_IPC_MAX];
extern unsigned int sysctl_ipc_freq_levels_cluster2[SMART_FMAX_IPC_MAX], sysctl_ipc_freq_levels_cluster3[SMART_FMAX_IPC_MAX];
extern unsigned int sysctl_legacy_freq_levels_cluster0[LEGACY_SMART_FREQ*2], sysctl_legacy_freq_levels_cluster1[LEGACY_SMART_FREQ*2];
extern unsigned int sysctl_legacy_freq_levels_cluster2[LEGACY_SMART_FREQ*2], sysctl_legacy_freq_levels_cluster3[LEGACY_SMART_FREQ*2];
extern unsigned int sysctl_sched_walt_core_util[WALT_NR_CPUS], sysctl_pipeline_busy_boost_pct;
extern unsigned int sysctl_sched_lrpb_active_ms[NUM_PIPELINE_BUSY_THRES];
extern unsigned int sysctl_cluster01_load_sync[NUM_LOAD_SYNC_SETTINGS], sysctl_cluster01_load_sync_60fps[NUM_LOAD_SYNC_SETTINGS];
extern unsigned int sysctl_cluster02_load_sync[NUM_LOAD_SYNC_SETTINGS], sysctl_cluster03_load_sync[NUM_LOAD_SYNC_SETTINGS];
extern unsigned int sysctl_cluster10_load_sync[NUM_LOAD_SYNC_SETTINGS], sysctl_cluster10_load_sync_60fps[NUM_LOAD_SYNC_SETTINGS];
extern unsigned int sysctl_cluster12_load_sync[NUM_LOAD_SYNC_SETTINGS], sysctl_cluster13_load_sync[NUM_LOAD_SYNC_SETTINGS];
extern unsigned int sysctl_cluster20_load_sync[NUM_LOAD_SYNC_SETTINGS], sysctl_cluster21_load_sync[NUM_LOAD_SYNC_SETTINGS];
extern unsigned int sysctl_cluster23_load_sync[NUM_LOAD_SYNC_SETTINGS], sysctl_cluster30_load_sync[NUM_LOAD_SYNC_SETTINGS];
extern unsigned int sysctl_cluster31_load_sync[NUM_LOAD_SYNC_SETTINGS], sysctl_cluster32_load_sync[NUM_LOAD_SYNC_SETTINGS];
extern unsigned int load_sync_util_thres[MAX_CLUSTERS][MAX_CLUSTERS], load_sync_util_thres_60fps[MAX_CLUSTERS][MAX_CLUSTERS];
extern unsigned int load_sync_low_pct[MAX_CLUSTERS][MAX_CLUSTERS], load_sync_low_pct_60fps[MAX_CLUSTERS][MAX_CLUSTERS];
extern unsigned int load_sync_high_pct[MAX_CLUSTERS][MAX_CLUSTERS], load_sync_high_pct_60fps[MAX_CLUSTERS][MAX_CLUSTERS];
extern unsigned int sysctl_force_frequent_yielder, sysctl_pipeline_special_task_util_thres;
extern unsigned int sysctl_pipeline_non_special_task_util_thres, sysctl_pipeline_pin_thres_low_pct;
extern unsigned int sysctl_pipeline_pin_thres_high_pct, sysctl_pipeline_rearrange_delay_ms[2];
extern unsigned int sysctl_single_thread_pipeline, sysctl_sched_force_lb_enable, sysctl_sched_dynamic_tp_enable;
extern char sched_lib_name[LIB_PATH_LENGTH], sched_lib_task[LIB_PATH_LENGTH];
extern unsigned int sched_lib_mask_force;
extern unsigned long sched_user_hint_reset_time;
extern struct irq_work walt_migration_irq_work;
extern u64 (*walt_get_cycle_counts_cb)(int cpu, u64 wc);
extern bool use_cycle_counter;
extern struct completion walt_get_cycle_counts_cb_completion;

struct compute_energy_output {
	unsigned long sum_util[MAX_CLUSTERS];
	unsigned long max_util[MAX_CLUSTERS];
	unsigned long cost[MAX_CLUSTERS];
	unsigned int cluster_first_cpu[MAX_CLUSTERS];
};

static inline u64 scale_time_to_util(u64 d)
{
	do_div(d, sched_load_granule);
	return d;
}

static inline u32 task_load(struct task_struct *p) { return p->wts.demand; }

static inline void list_swap(struct list_head *entry1, struct list_head *entry2)
{
	struct list_head *pos = entry2->prev;

	list_del(entry2);
	list_replace(entry1, entry2);
	if (pos == entry1)
		pos = entry2;
	list_add(entry1, pos);
}

static inline struct walt_related_thread_group *task_related_thread_group(struct task_struct *p)
{
	return rcu_dereference(p->wts.grp);
}

static inline bool is_min_capacity_cluster(struct walt_sched_cluster *cluster)
{
	return cluster->id == 0;
}

#ifndef css_tg
#define css_tg(css) container_of((css), struct task_group, css)
#endif
static inline bool task_in_related_thread_group(struct task_struct *p) { return rcu_access_pointer(p->wts.grp) != NULL; }
static inline bool walt_flag_test(struct task_struct *p, int bit) { return test_bit(bit, (unsigned long *)&p->wts.flags); }
static inline void walt_flag_set(struct task_struct *p, int bit, bool set) { if (set) set_bit(bit, (unsigned long *)&p->wts.flags); else clear_bit(bit, (unsigned long *)&p->wts.flags); }
static inline void walt_flag_clear(struct task_struct *p, int bit) { clear_bit(bit, (unsigned long *)&p->wts.flags); }
static inline bool walt_procfs_low_latency_task(struct task_struct *p) { return !!(p->wts.low_latency & WALT_LOW_LATENCY_PROCFS_BIT); }
static inline bool walt_binder_low_latency_task(struct task_struct *p) { return !!(p->wts.low_latency & WALT_LOW_LATENCY_BINDER_BIT); }
static inline bool walt_pipeline_low_latency_task(struct task_struct *p) { return !!(p->wts.low_latency & (WALT_LOW_LATENCY_PIPELINE_BIT | WALT_LOW_LATENCY_HEAVY_BIT)); }
static inline bool walt_low_latency_task(struct task_struct *p) { return !!p->wts.low_latency; }
static inline bool task_rtg_high_prio(struct task_struct *p) { return task_in_related_thread_group(p) && (p->prio <= sysctl_walt_rtg_cfs_boost_prio); }
static inline int walt_nr_rtg_high_prio(int cpu) { return per_cpu(walt_rq, cpu).walt_stats.nr_rtg_high_prio_tasks; }
extern unsigned int walt_big_tasks(int cpu);
extern int walt_trailblazer_tasks(int cpu);
static inline bool is_mvp(struct walt_task_struct *wts) { return !list_empty(&wts->mvp_list) && wts->mvp_list.next; }
static inline bool pipeline_in_progress(void) { return have_heavy_list > 0 || pipeline_nr > 0; }
static inline bool is_state1(void) { return cpumask_empty(cpu_halt_mask) && cpumask_empty(cpu_partial_halt_mask); }
static inline bool is_full_throttle_boost(void) { return sched_boost_type == FULL_THROTTLE_BOOST; }
static inline bool is_storage_boost(void) { return sched_boost_type == STORAGE_BOOST; }
static inline enum sched_boost_policy task_boost_policy(struct task_struct *p) { return (sched_boost_type && task_group(p)->sched_boost_enable[sched_boost_type]) ? boost_policy : SCHED_BOOST_NONE; }
static inline bool task_sched_boost(struct task_struct *p) { return task_group(p)->sched_boost_enable[sched_boost_type]; }
static inline bool rt_boost_on_big(void) { return boost_policy == SCHED_BOOST_ON_BIG; }
static inline bool hmp_capable(void) { return num_sched_clusters > 1; }
static inline int per_task_boost(struct task_struct *p) { if (p->wts.boost_period && sched_clock() > p->wts.boost_expires) { p->wts.boost_period = 0; p->wts.boost_expires = 0; p->wts.boost = 0; } return p->wts.boost; }
static inline bool walt_uclamp_boosted(struct task_struct *p) { return uclamp_eff_value(p, UCLAMP_MIN) > 0; }
static inline unsigned long uclamp_task_util(struct task_struct *p) { return clamp(task_util(p), uclamp_eff_value(p, UCLAMP_MIN), uclamp_eff_value(p, UCLAMP_MAX)); }
static inline bool task_fits_capacity(struct task_struct *p, int cpu) { return capacity_orig_of(cpu) * 1024 > uclamp_task_util(p) * sched_capacity_margin_up[cpu]; }
static inline bool task_fits_max(struct task_struct *p, int cpu) { return is_max_possible_cluster_cpu(cpu) || task_fits_capacity(p, cpu); }
static inline bool task_reject_partialhalt_cpu(struct task_struct *p, int cpu) { return cpu_partial_halted(cpu) && (per_task_boost(p) || walt_uclamp_boosted(p)); }
static inline void walt_irq_work_queue(struct irq_work *work) { irq_work_queue(work); }
#define WALT_BUG(type, p, fmt, ...) do { pr_err_ratelimited("WALT-BUG: " fmt, ##__VA_ARGS__); BUG_ON(sysctl_panic_on_walt_bug); } while (0)
#define WALT_PANIC(cond) BUG_ON((cond) && sysctl_panic_on_walt_bug)
#define WALT_BUG_UPSTREAM 1
#define WALT_BUG_WALT 2
#define WALT_BUG_BRINGUP 3
#define NOHZ_KICK_MASK BIT(NOHZ_BALANCE_KICK)

extern void walt_config(void);
extern void walt_register_sysctl(void);
extern void walt_boost_init(void);
extern void walt_cfs_init(void);
extern void walt_lb_init(void);
extern void walt_rt_init(void);
extern void walt_halt_init(void);
extern void walt_fixup_init(void);
extern void walt_cycle_counter_init(void);
extern int walt_cpufreq_cycle_cntr_driver_register(void);
extern int input_boost_init(void);
extern int core_ctl_init(void);
extern void walt_register_debugfs(void);
extern void walt_mvp_lock_ordering_init(void);
extern int waltgov_register(void);
extern void sched_window_nr_ticks_change(void);
extern void sched_update_hyst_times(void);
extern bool is_rtgb_active(void);
extern u64 get_rtgb_active_time(void);
extern struct walt_related_thread_group *lookup_related_thread_group(unsigned int group_id);
extern void walt_fill_ta_data(struct core_ctl_notif_data *ndata);
extern int walt_find_energy_efficient_cpu(struct task_struct *p, int prev_cpu, int sync, int sibling_count_hint);
extern int walt_get_mvp_task_prio(struct task_struct *p);
extern void walt_cfs_tick(struct rq *rq);
extern void walt_lb_tick(struct rq *rq);
extern void walt_kick_cpu(int cpu);
extern void walt_smp_call_newidle_balance(int cpu);
extern void walt_rotation_checkpoint(int nr_big);
extern bool should_oscillate(unsigned int busy_cpu, int *reason);
extern bool move_storage_load(struct rq *rq);
extern void walt_detach_task(struct task_struct *p, struct rq *src_rq, struct rq *dst_rq);
extern void walt_attach_task(struct task_struct *p, struct rq *rq);
extern int stop_walt_lb_active_migration(void *data);
extern unsigned long walt_lb_cpu_util(int cpu);
extern int add_pipeline(struct walt_task_struct *wts);
extern int remove_pipeline(struct walt_task_struct *wts);
extern void remove_heavy(struct walt_task_struct *wts);
extern void remove_special_task(void);
extern void set_special_task(struct task_struct *p);
extern bool pipeline_check(struct walt_rq *wrq);
extern void pipeline_rearrange(struct walt_rq *wrq, bool found_topapp);
extern bool enable_load_sync(int cpu);
extern int pipeline_fits_smaller_cpus(struct task_struct *p);
extern void walt_configure_single_thread_pipeline(unsigned int val);
extern void smart_freq_init(const char *name);
extern void update_smart_freq_capacities(void);
extern void update_smart_freq_capacities_one_cluster(struct walt_sched_cluster *cluster);
extern void smart_freq_update_reason_common(u64 wallclock, int nr_big, u32 wakeup_ctr_sum);
extern unsigned int get_cluster_ipc_level_freq(int curr_cpu, u64 time);
extern void update_smart_freq_legacy_reason_hyst_time(struct walt_sched_cluster *cluster);
extern void update_cpu_capacity_helper(int cpu);
extern void core_ctl_check(u64 window_start, u32 wakeup_ctr_sum);
extern int core_ctl_set_cluster_boost(int idx, bool boost);
extern void account_yields(u64 wallclock);
extern bool is_sched_lib_task(void);
struct sched_avg_stats {
	int nr;
	int nr_misfit;
	int nr_max;
	int nr_scaled;
	int nr_trailblazer;
};

extern struct sched_avg_stats *sched_get_nr_running_avg(void);
extern unsigned int sched_get_cpu_util_pct(int cpu);
extern unsigned int sched_get_cluster_util_pct(struct walt_sched_cluster *cluster);
extern int sched_boost_handler(struct ctl_table *table, int write, void __user *buffer, size_t *lenp, loff_t *ppos);
extern int sched_busy_hyst_handler(struct ctl_table *table, int write, void __user *buffer, size_t *lenp, loff_t *ppos);
extern int sched_smart_freq_legacy_dump_handler(struct ctl_table *table, int write, void __user *buffer, size_t *lenp, loff_t *ppos);
extern int sched_smart_freq_ipc_dump_handler(struct ctl_table *table, int write, void __user *buffer, size_t *lenp, loff_t *ppos);
extern int sched_smart_freq_legacy_freq_handler(struct ctl_table *table, int write, void __user *buffer, size_t *lenp, loff_t *ppos);
extern int sched_smart_freq_ipc_handler(struct ctl_table *table, int write, void __user *buffer, size_t *lenp, loff_t *ppos);
extern int sched_dynamic_tp_handler(struct ctl_table *table, int write, void __user *buffer, size_t *lenp, loff_t *ppos);
extern int sched_long_running_rt_task_ms_handler(struct ctl_table *table, int write, void __user *buffer, size_t *lenp, loff_t *ppos);
extern void create_util_to_cost(void);
extern u32 cpu_cycles_to_freq(u64 cycles, u64 exec_time);
extern u32 sched_cpu_legacy_freq(int cpu);
static inline unsigned int walt_debug_initial_values(void) { return 0; }

extern atomic64_t walt_irq_work_lastq_ws;

struct walt_cpu_load {
	unsigned long	nl;
	unsigned long	pl;
	bool		rtgb_active;
	u64		ws;
	bool		ed_active;
	bool		trailblazer_state;
};

static inline bool walt_feat(int bit)
{
	return !!(debugfs_walt_features & bit);
}

#define CPUFREQ_REASON_TRAILBLAZER_CPU_BIT	BIT(15)
extern unsigned long cpu_util_freq_walt(int cpu, struct walt_cpu_load *walt_load, unsigned int *reason);

#define CPUFREQ_REASON_FREQ_AGR_BIT		BIT(0)
#define CPUFREQ_REASON_KSOFTIRQD_BIT		BIT(1)
#define CPUFREQ_REASON_TT_LOAD_BIT		BIT(2)
#define CPUFREQ_REASON_SUH_BIT			BIT(3)
#define CPUFREQ_REASON_EARLY_DET_BIT		BIT(4)
#define CPUFREQ_REASON_PIPELINE_BUSY_BIT	BIT(5)
#define CPUFREQ_REASON_BTR_BIT			BIT(6)
#define CPUFREQ_REASON_PL_BIT			BIT(7)
#define CPUFREQ_REASON_ADAPTIVE_LOW_BIT		BIT(8)
#define CPUFREQ_REASON_ADAPTIVE_HIGH_BIT	BIT(9)
#define CPUFREQ_REASON_HISPEED_BIT		BIT(10)
#define CPUFREQ_REASON_RTG_BOOST_BIT		BIT(11)
#define CPUFREQ_REASON_TRAILBLAZER_BIT		BIT(12)
#define CPUFREQ_REASON_SMART_FREQ_BIT		BIT(13)
#define CPUFREQ_REASON_IPC_SMART_FREQ_BIT	BIT(14)



#define WALT_CPUFREQ_PIPELINE_BUSY_BIT		BIT(9)
#define WALT_CPUFREQ_ASYM_FIXUP_BIT		BIT(10)
#define WALT_CPUFREQ_CONTINUE_BIT		BIT(11)
#define WALT_CPUFREQ_TRAILBLAZER_BIT		BIT(12)
#define WALT_FEAT_UCLAMP_FREQ_BIT		BIT(2)
#define SCHED_HIGH_IRQ_TIMEOUT			3
#define CPU_FIRST_ENQ_IN_WINDOW			2

static inline void set_cpu_flag(int cpu, int bit, bool set)
{
	if (set)
		set_bit(bit, &per_cpu(walt_rq, cpu).walt_flags);
	else
		clear_bit(bit, &per_cpu(walt_rq, cpu).walt_flags);
}

static inline bool is_cpu_flag_set(int cpu, int bit)
{
	return test_bit(bit, &per_cpu(walt_rq, cpu).walt_flags);
}

static inline bool is_per_cpu_kthread(struct task_struct *p)
{
	return (p->flags & PF_KTHREAD) && p->nr_cpus_allowed == 1;
}

static inline unsigned int uclamp_rq_get(struct rq *rq, enum uclamp_id clamp_id)
{
	return rq->uclamp[clamp_id].value;
}

extern bool now_is_sbt;
extern bool smart_freq_init_done;
extern char reason_dump[1024];


extern void walt_cfs_deactivate_mvp_task(struct rq *rq, struct task_struct *p);
DECLARE_PER_CPU(u64, rt_task_arrival_time);


#define CPUFREQ_REASON_TRAILBLAZER_STATE_BIT	BIT(16)
#define CPUFREQ_REASON_ADAPTIVE_LVL_1_BIT	BIT(17)
#define CPUFREQ_REASON_HIGH_PERF_CAP_BIT	BIT(18)
#define CPUFREQ_REASON_PARTIAL_HALT_CAP_BIT	BIT(19)
#define CPUFREQ_REASON_UCLAMP_BIT		BIT(20)
#define CPUFREQ_REASON_NWD_BIT			BIT(21)

extern bool cpus_halted_by_client(struct cpumask *cpus, enum pause_client client);
extern u64 walt_sched_clock(void);
extern unsigned int sysctl_sched_walt_cpu_high_irqload;


#ifndef INIT_CSD
#define INIT_CSD(_csd, _func, _info) do { \
	(_csd)->func = (_func); \
	(_csd)->info = (_info); \
	(_csd)->flags = 0; \
} while (0)
#endif


static inline bool cpu_busy_with_softirqs(int cpu)
{
	u32 softirqs = irq_stat[cpu].__softirq_pending & SOFTIRQ_STOP_IDLE_MASK;
	struct task_struct *softirqd = per_cpu(ksoftirqd, cpu);

	if (softirqd && softirqd->on_rq)
		return true;

	return softirqs != 0;
}


extern int cpupri_find_fitness(struct cpupri *cp, struct task_struct *p,
			       struct cpumask *lowest_mask,
			       bool (*fitness_fn)(struct task_struct *p, int cpu));


extern int cpu_l2_sibling[WALT_NR_CPUS];
static inline struct cfs_rq *cfs_rq_of(struct sched_entity *se)
{
	return se->cfs_rq;
}


extern __read_mostly bool sched_freq_aggr_en;
static inline void walt_enable_frequency_aggregation(bool enable)
{
	sched_freq_aggr_en = enable;
}

static inline bool is_suh_max(void)
{
	return sysctl_sched_user_hint == sched_user_hint_max;
}

static inline bool __cpu_overutilized(int cpu, int delta)
{
	return (capacity_orig_of(cpu) * 1024) <
		((cpu_util(cpu) + delta) * sched_capacity_margin_up[cpu]);
}

static inline bool cpu_overutilized(int cpu)
{
	return __cpu_overutilized(cpu, 0);
}

static inline bool walt_get_rtg_status(struct task_struct *p)
{
	struct walt_related_thread_group *grp;
	bool ret = false;

	if (!soc_feat(SOC_ENABLE_COLOCATION_PLACEMENT_BOOST_BIT))
		return ret;

	rcu_read_lock();

	grp = task_related_thread_group(p);
	if (grp)
		ret = grp->skip_min;

	rcu_read_unlock();

	return ret;
}

static inline bool task_reject_partialhalt_cpu(struct task_struct *p, int cpu)
{
	if (p->prio < MAX_RT_PRIO)
		return false;

	if (cpu_partial_halted(cpu) && !task_fits_capacity(p, 0))
		return true;

	return false;
}

static inline int walt_find_and_choose_cluster_packing_cpu(int start_cpu, struct task_struct *p)
{
	struct walt_rq *wrq = &per_cpu(walt_rq, start_cpu);
	struct walt_sched_cluster *cluster = wrq->cluster;
	cpumask_t unhalted_cpus;
	int packing_cpu;

	if (!sysctl_sched_idle_enough_clust[cluster->id])
		return -1;
	if (!sysctl_sched_cluster_util_thres_pct_clust[cluster->id])
		return -1;

	cpumask_andnot(&unhalted_cpus, cpu_active_mask, cpu_halt_mask);
	cpumask_and(&unhalted_cpus, &unhalted_cpus, &cluster->cpus);

	if (is_compat_thread(task_thread_info(p)))
		cpumask_and(&unhalted_cpus, &unhalted_cpus, system_32bit_el0_cpumask());

	packing_cpu = cpumask_first(&unhalted_cpus);

	if (packing_cpu >= nr_cpu_ids)
		return -1;

	if (!cpumask_test_cpu(packing_cpu, &p->cpus_allowed))
		return -1;

	if (sched_get_cluster_util_pct(cluster) >=
	    sysctl_sched_cluster_util_thres_pct_clust[cluster->id])
		return -1;

	if (cpu_util(packing_cpu) >= sysctl_sched_idle_enough_clust[cluster->id])
		return -1;

	if (task_util(p) >= sysctl_sched_idle_enough_clust[cluster->id])
		return -1;

	if (task_reject_partialhalt_cpu(p, packing_cpu))
		return -1;

	if (arch_scale_freq_capacity(packing_cpu) > 450)
		return -1;

	return packing_cpu;
}

#endif /* _WALT_H */

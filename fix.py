#!/usr/bin/env python3
"""Fix kandidat bootloop backport WALT 6.6 di kernel 4.14."""
import difflib
import pathlib
import sys

ROOT = pathlib.Path(".")

PATCHES = [
    # 1. Jangan pernah kembalikan -1 sebagai target CPU dari EAS.
    ("kernel/sched/walt/walt_cfs.c",
     """
fail:
	rcu_read_unlock();
	return -1;
}
""",
     """
fail:
	rcu_read_unlock();
	return prev_cpu;
}
"""),

    # 2. Sanitasi target CPU sebelum masuk set_task_cpu().
    ("kernel/sched/walt/walt_cfs.c",
     """
	*target_cpu = walt_find_energy_efficient_cpu(p, prev_cpu, sync, sibling_count_hint);
}
""",
     """
	*target_cpu = walt_find_energy_efficient_cpu(p, prev_cpu, sync, sibling_count_hint);

	/*
	 * select_task_rq_fair() feeds this straight into set_task_cpu().
	 * Returning -1 (or an inactive CPU) would index task_group arrays
	 * out of bounds and corrupt memory, so always fall back to a valid CPU.
	 */
	if (unlikely(*target_cpu < 0 || *target_cpu >= nr_cpu_ids ||
		     !cpu_active(*target_cpu))) {
		if (prev_cpu >= 0 && prev_cpu < nr_cpu_ids &&
		    cpumask_test_cpu(prev_cpu, &p->cpus_allowed) &&
		    cpu_active(prev_cpu))
			*target_cpu = prev_cpu;
		else
			*target_cpu = cpumask_any_and(&p->cpus_allowed,
						      cpu_active_mask);
		if (unlikely(*target_cpu >= nr_cpu_ids))
			*target_cpu = smp_processor_id();
	}
}
"""),

    # 3. Jangan BUG_ON kalau fast switch tidak bisa diaktifkan.
    ("kernel/sched/walt/cpufreq_walt.c",
     """
	cpufreq_enable_fast_switch(policy);

	if (policy->fast_switch_possible && !policy->fast_switch_enabled)
		BUG_ON(1);
""",
     """
	cpufreq_enable_fast_switch(policy);

	if (policy->fast_switch_possible && !policy->fast_switch_enabled)
		pr_warn("walt: fast switch not enabled on CPU%d, using irq_work\\n",
			policy->cpu);
"""),

    # 4. Jangan tinggalkan sched_cluster[] menunjuk cluster yang sudah di-free.
    ("kernel/sched/walt/walt.c",
     """
		list_del(&cluster->list);
		num_sched_clusters--;
		kfree(cluster);
""",
     """
		list_del(&cluster->list);
		for (i = 0; i < MAX_CLUSTERS; i++) {
			if (sched_cluster[i] == cluster)
				sched_cluster[i] = NULL;
		}
		num_sched_clusters--;
		kfree(cluster);
"""),

    # 5. Jangan menggantung selamanya menunggu tick clock.
    ("kernel/sched/walt/walt.c",
     """
	wait_for_completion_interruptible(&tick_sched_clock_completion);

	while (!rcu_access_pointer(per_cpu(sd_ea, cpumask_first(cpu_online_mask))) &&
""",
     """
	if (!wait_for_completion_timeout(&tick_sched_clock_completion, 5 * HZ)) {
		pr_err("WALT: tick clock never initialized, aborting WALT init\\n");
		return;
	}

	while (!rcu_access_pointer(per_cpu(sd_ea, cpumask_first(cpu_online_mask))) &&
"""),

    # 6. Batasi loop menunggu cpufreq policy (5 detik), lalu batal dengan aman.
    ("kernel/sched/walt/walt.c",
     """
	while (!walt_update_cluster_topology()) {
		pr_info("WALT: waiting for cpufreq policies...\\n");
		msleep(50);
	}
	walt_remove_cpufreq_efficiencies_available();
""",
     """
	retries = 0;
	while (!walt_update_cluster_topology()) {
		if (++retries >= 100) {
			pr_err("WALT: cpufreq policies not ready, aborting WALT init\\n");
			return;
		}
		pr_info("WALT: waiting for cpufreq policies...\\n");
		msleep(50);
	}
	walt_remove_cpufreq_efficiencies_available();
"""),

    # 7. Selesaikan init yang aman sebelum WALT di-enable di stop_machine().
    ("kernel/sched/walt/walt.c",
     """
	stop_machine(walt_init_stop_handler, NULL, NULL);

	walt_register_sysctl();
	walt_register_debugfs();

	input_boost_init();
	core_ctl_init();
	walt_boost_init();
""",
     """
	walt_register_sysctl();
	walt_register_debugfs();

	input_boost_init();
	core_ctl_init();

	stop_machine(walt_init_stop_handler, NULL, NULL);

	walt_boost_init();
"""),
]


def to_kernel_indent(line):
    body = line.lstrip(" ")
    n = len(line) - len(body)
    return "\t" * (n // 8) + " " * (n % 8) + body


def main():
    apply = "--apply" in sys.argv
    for path, old, new in PATCHES:
        p = ROOT / path
        src = p.read_text().splitlines()
        old_lines = old.strip("\n").splitlines()
        new_lines = [to_kernel_indent(l) for l in new.strip("\n").splitlines()]
        old_norm = [l.strip() for l in old_lines]

        matches = [i for i in range(len(src) - len(old_lines) + 1)
                   if [l.strip() for l in src[i:i + len(old_lines)]] == old_norm]

        if len(matches) != 1:
            print(f"ERROR: {path}: {len(matches)} lokasi cocok untuk blok "
                  f"dengan baris pertama {old_lines[0]!r}; tidak ada yang diubah")
            sys.exit(1)

        i = matches[0]
        patched = src[:i] + new_lines + src[i + len(old_lines):]
        print("\n".join(difflib.unified_diff(
            src, patched, fromfile=f"a/{path}", tofile=f"b/{path}", lineterm="")))
        if apply:
            p.write_text("\n".join(patched) + "\n")

    if apply:
        print("\nSelesai: semua blok diterapkan.")


if __name__ == "__main__":
    main()

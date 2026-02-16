#include <linux/syscalls.h>

#ifdef __ARCH_WANT_SYS_FORK
SYSCALL_DEFINE0(myfork)
{
	#ifdef CONFIG_MMU
	struct kernel_clone_args args = {
		.exit_signal = SIGCHLD,
	};

	int pid = kernel_clone(&args);
	if(pid<0) return pid; // return if kernel_clone failed
	pr_info("Forking using myfork! parent pid = %d, child pid = %d\n",
        task_pid_nr(current), pid);
	return pid;
	#else
	/* can not support in nommu mode */
	return -EINVAL;
	#endif
}
#endif

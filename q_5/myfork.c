#include <linux/syscalls.h>

#ifdef __ARCH_WANT_SYS_FORK
SYSCALL_DEFINE0(myfork)
{
	#ifdef CONFIG_MMU
	struct kernel_clone_args args = {
		.exit_signal = SIGCHLD,
	};

	int pid = kernel_clone(&args);
	pr_info("Forking using myfork! pid = %d\n", pid);
	return pid;
	#else
	/* can not support in nommu mode */
	return -EINVAL;
	#endif
}
#endif

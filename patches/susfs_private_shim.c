/*
 * Shims for SUSFS symbols that SukiSU-Ultra's sepolicy.c expects but the
 * current SUSFS fork does not implement.
 *
 * Background (verified 2026-12-04):
 *   SukiSU-Ultra builtin@1cfa5734 calls two symbols from kernel/selinux/sepolicy.c:
 *     - susfs_add_sus_type(const char *secctx, u32 type_value)
 *     - susfs_add_sus_avd_allowed_by_type(u32, u32, u16, u32)
 *   These were private to the original ShirkNeko SUSFS tree.  The fork used by
 *   this build (daksear/susfs4ksu, branch gki-android12-5.10) does not define
 *   them in fs/susfs.c or include/linux/susfs.h, so the build fails with
 *   "call to undeclared function".
 *
 * Why a shim is safe:
 *   The real SELinux hiding is done by feature/selinux_hide.c, which keeps a
 *   backup_sepolicy copy of the pre-injection policy and serves
 *   /sys/fs/selinux/{access,context,status} plus procattr from it.  These two
 *   symbols were only *notifications* into SUSFS; nothing in the current fork
 *   reads them.  So recording the data and returning success preserves the
 *   exact previous behaviour of policy injection:
 *     - no policy modification
 *     - no cred / SELinux domain change
 *     - never returns failure (add_type() / add_rule() keep working)
 *
 * Concurrency:
 *   Both call sites run under the SELinux policy write lock during
 *   apply_kernelsu_rules(), which is serialised.  No extra locking needed.
 */

#ifdef CONFIG_KSU_SUSFS

#define KSU_SUSFS_SHIM_TYPE_MAX 64
#define KSU_SUSFS_SHIM_NAME_LEN 64

struct ksu_susfs_shim_type_rec {
	char name[KSU_SUSFS_SHIM_NAME_LEN];
	u32 value;
};

static struct ksu_susfs_shim_type_rec
	ksu_susfs_shim_type_tab[KSU_SUSFS_SHIM_TYPE_MAX];
static unsigned int ksu_susfs_shim_type_cnt;

/*
 * Called from add_type() right after a new type is inserted into the policydb.
 * Records (name, value); returns 0 so the caller never treats it as failure.
 */
int susfs_add_sus_type(const char *secctx, u32 type_value)
{
	if (!secctx)
		return 0;

	if (ksu_susfs_shim_type_cnt < KSU_SUSFS_SHIM_TYPE_MAX) {
		struct ksu_susfs_shim_type_rec *rec =
			&ksu_susfs_shim_type_tab[ksu_susfs_shim_type_cnt];

		strscpy(rec->name, secctx, sizeof(rec->name));
		rec->value = type_value;
		ksu_susfs_shim_type_cnt++;
	}

	return 0;
}

/*
 * Called from add_rule() right after an avtab node is written.
 * The original value is consumed only by the private SUSFS access-spoofing
 * path, which the current fork replaced with selinux_hide.c's backup_sepolicy.
 * Accepted and ignored; returns 0 so the caller never treats it as failure.
 */
int susfs_add_sus_avd_allowed_by_type(u32 s_type, u32 t_type, u16 type,
				      u32 orig_avd_allowed)
{
	(void)s_type;
	(void)t_type;
	(void)type;
	(void)orig_avd_allowed;

	return 0;
}

#endif /* CONFIG_KSU_SUSFS */

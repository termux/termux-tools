/*
 * ART refuses to load dex containers which are writable by the caller, and files created in Termux are:
 * https://cs.android.com/android/platform/superproject/+/android-14.0.0_r1:art/runtime/native/dalvik_system_DexFile.cc
 * This library is preloaded into dalvikvm and reports such files under the Termux directory as read-only.
 */
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/syscall.h>
#include <unistd.h>

static int is_dex_container(const char *path) {
	static const char *const extensions[] = { ".apk", ".dex", ".jar", ".zip" };
	const char *extension = strrchr(path, '.');
	for (size_t i = 0; extension && i < sizeof(extensions) / sizeof(extensions[0]); i++)
		if (!strcmp(extension, extensions[i]))
			return 1;
	return 0;
}

static int is_in_termux_dir(const char *path) {
	char file[PATH_MAX], dir[PATH_MAX];
	if (!realpath(path, file) || !realpath(TERMUX_BASE_DIR, dir))
		return 0;
	size_t length = strlen(dir);
	return !strncmp(file, dir, length) && file[length] == '/';
}

__attribute__((visibility("default")))
int access(const char *path, int mode) {
	if (mode == W_OK && path && is_dex_container(path) && is_in_termux_dir(path)) {
		errno = EACCES;
		return -1;
	}
	return syscall(SYS_faccessat, AT_FDCWD, path, mode);
}

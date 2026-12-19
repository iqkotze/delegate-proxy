// Dumps gcov counters before _exit(), which skips the atexit handlers (linked with --wrap=_exit).
extern "C" {
void __gcov_dump(void);
[[noreturn]] void __real__exit(int status);
[[noreturn]] void __wrap__exit(int status) {
	__gcov_dump();
	__real__exit(status);
}
}

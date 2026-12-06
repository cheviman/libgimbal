#include "gimbal_tests.h"

#if defined(__ANDROID__) && TINYCTHREAD_ENABLE_THREADS
int start_logger(const char* app_name);
#endif

int main(int argc, const char* pArgv[]) {
#if defined(__DREAMCAST__) && !defined(NDEBUG)
  //  gdb_init();
#elif defined(__ANDROID__) && TINYCTHREAD_ENABLE_THREADS
    start_logger("");
#endif
#ifdef GBL_SATURN
    // Janus calls main with no arguments (its kernel/sys/init.c declares int main(void)), so argc and
    // pArgv are whatever r4 and r5 held, and the scenario's command line parser read a string at
    // 0xFFFFFFE0 (an address error, 05-12-2026). The empty command line ISO C gives a host without
    // one (C17 5.1.2.2.1: argc 0, argv[0] a null pointer) until Janus passes it itself.
    static const char* pNoArgs[] = { NULL };
    argc  = 0;
    pArgv = pNoArgs;
#endif
    return GblTestScenario_exec(GBL_TEST_SCENARIO(GBL_NEW(GimbalTests)), argc, pArgv);
}
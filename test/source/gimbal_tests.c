#include "algorithms/gimbal_compression_test_suite.h"
#include "algorithms/gimbal_hash_test_suite.h"
#include "algorithms/gimbal_md5_test_suite.h"
#include "algorithms/gimbal_random_test_suite.h"
#include "algorithms/gimbal_sha1_test_suite.h"
#include "algorithms/gimbal_sort_test_suite.h"

#include "allocators/gimbal_arena_allocator_test_suite.h"
#include "allocators/gimbal_pool_allocator_test_suite.h"
#include "allocators/gimbal_scope_allocator_test_suite.h"

#include "containers/gimbal_array_deque_test_suite.h"
#include "containers/gimbal_array_heap_test_suite.h"
#include "containers/gimbal_array_list_test_suite.h"
#include "containers/gimbal_array_map_test_suite.h"
#include "containers/gimbal_doubly_linked_list_test_suite.h"
#include "containers/gimbal_hash_set_test_suite.h"
#include "containers/gimbal_linked_list_test_suite.h"
#include "containers/gimbal_nary_tree_test_suite.h"
#include "containers/gimbal_ring_buffer_test_suite.h"
#include "containers/gimbal_ring_list_test_suite.h"
#include "containers/gimbal_tree_set_test_suite.h"

#include "core/gimbal_error_test_suite.h"
#include "core/gimbal_exception_test_suite.h"
#include "core/gimbal_module_test_suite.h"
#if TINYCTHREAD_ENABLE_THREADS
#   include "core/gimbal_thread_test_suite.h"
#endif

#include "meta/classes/gimbal_class_test_suite.h"
#include "meta/classes/gimbal_enum_test_suite.h"
#include "meta/classes/gimbal_flags_test_suite.h"
#include "meta/classes/gimbal_opaque_test_suite.h"
#include "meta/ifaces/gimbal_interface_test_suite.h"
#include "meta/ifaces/gimbal_itable_variant_test_suite.h"
#include "meta/instances/gimbal_box_test_suite.h"
#include "meta/instances/gimbal_instance_test_suite.h"
#include "meta/instances/gimbal_object_test_suite.h"
#include "meta/signals/gimbal_closure_test_suite.h"
#include "meta/signals/gimbal_signal_test_suite.h"
#include "meta/types/gimbal_pointer_test_suite.h"
#include "meta/types/gimbal_type_test_suite.h"
#include "meta/types/gimbal_variant_test_suite.h"

#include "strings/gimbal_pattern_test_suite.h"
#include "strings/gimbal_quark_test_suite.h"
#include "strings/gimbal_string_buffer_test_suite.h"
#include "strings/gimbal_string_list_test_suite.h"
#include "strings/gimbal_string_ref_test_suite.h"
#include "strings/gimbal_string_view_test_suite.h"

#include "utils/gimbal_bit_view_test_suite.h"
#include "utils/gimbal_byte_array_test_suite.h"
#include "utils/gimbal_cmd_parser_test_suite.h"
#include "utils/gimbal_date_time_test_suite.h"
#include "utils/gimbal_option_group_test_suite.h"
#include "utils/gimbal_ref_test_suite.h"
#include "utils/gimbal_scanner_test_suite.h"
#include "utils/gimbal_uuid_test_suite.h"
#include "utils/gimbal_version_test_suite.h"

#include "gimbal_tests.h"

#ifdef GBL_ENABLE_CPP
#   include "strings/gimbal_quark_test_suite.hpp"
#   include "strings/gimbal_pattern_test_suite.hpp"
#   include "strings/gimbal_string_view_test_suite.hpp"
#   include "strings/gimbal_string_ref_test_suite.hpp"
#   include "utils/gimbal_version_test_suite.hpp"
#endif

#if defined(__DREAMCAST__) && !defined(NDEBUG)
#   include <arch/gdb.h>
#endif

#ifdef GBL_PSP
#include <pspkernel.h>

PSP_MODULE_INFO("GimbalTests", 0, 1, 0);
PSP_MAIN_THREAD_ATTR( THREAD_ATTR_USER | THREAD_ATTR_VFPU );
#endif

#if defined(__ANDROID__) && TINYCTHREAD_ENABLE_THREADS
#include <android/log.h>
#include <tinycthread.h>
static int pfd[2];
static thrd_t thr;
static const char *tag = "myapp";

static int thread_func(void*)
{
    ssize_t rdsz;
    char buf[128];
    while((rdsz = read(pfd[0], buf, sizeof buf - 1)) > 0) {
        if(buf[rdsz - 1] == '\n') --rdsz;
        buf[rdsz] = 0;  /* add null-terminator */
        __android_log_write(ANDROID_LOG_VERBOSE, "", buf);
    }
    return 0;
}

int start_logger(const char *app_name)
{
    tag = app_name;

    /* make stdout line-buffered and stderr unbuffered */
    setvbuf(stdout, 0, _IOLBF, 0);
    setvbuf(stderr, 0, _IONBF, 0);

    /* create the pipe and redirect stdout and stderr */
    pipe(pfd);
    dup2(pfd[1], 1);
    dup2(pfd[1], 2);

    /* spawn the logging thread */
    if(thrd_create(&thr, thread_func, 0) != thrd_success)
        return -1;
    thrd_detach(thr);
    return 0;
}
#endif

#ifdef __DREAMCAST__
#include <arch/arch.h>

//    assert_msg(false, "exec call failed");

    KOS_INIT_FLAGS(INIT_DEFAULT | INIT_MALLOCSTATS | INIT_FS_ROMDISK);

    /* This function will override the default stack protector handler that is
       defined in Newlib. This is not necessary to enable the stack protector,
       but is nice for being able to draw the error message to the screen or
       whatnot (not that we do any of that here). */
    void __stack_chk_fail(void) {
        unsigned int pr = (unsigned int)0xdeadbeef;
        GBL_CTX_ERROR("Stack smashed: [%x], aborting...", pr);
        exit(-1);
    }

#endif

// Each suite with its place in the scenario's order. GBL_TEST_FIRST and GBL_TEST_LAST, when given, run only the
// suites from FIRST to LAST: the Saturn's 1 MB of high work RAM can't hold every suite and libGimbal in one program
// (test/CMakeLists.txt makes a disc per range). The place is a constant, so the compiler drops the suites outside
// the range and the linker the code only they call.
#ifdef GBL_TEST_FIRST
#   define GBL_TESTS_ENQUEUE_(place, type)                                         \
        GBL_STMT_START {                                                          \
            if((place) >= GBL_TEST_FIRST && (place) <= GBL_TEST_LAST)             \
                GblTestScenario_enqueueSuite(pScenario, GblTestSuite_create(type)); \
        } GBL_STMT_END
#else
#   define GBL_TESTS_ENQUEUE_(place, type) \
        GblTestScenario_enqueueSuite(pScenario, GblTestSuite_create(type))
#endif

static GBL_RESULT GimbalTests_constructed_(GblObject* pSelf) {
    GBL_CTX_BEGIN(NULL);

    GBL_VCALL_DEFAULT(GblObject, pFnConstructed, pSelf);

    GblObject_setName(pSelf, "libGimbalTests");

    GblTestScenario* pScenario = GBL_TEST_SCENARIO(pSelf);
    GblContext_setLogFilter(GBL_CONTEXT(pScenario), GBL_LOG_LEVEL_INFO    |
                                                    GBL_LOG_LEVEL_WARNING |
                                                    GBL_LOG_LEVEL_ERROR);

    GBL_TESTS_ENQUEUE_( 0, GBL_SORT_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_( 1, GBL_HASH_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_( 2, GBL_SHA1_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_( 3, GBL_MD5_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_( 4, GBL_LINKED_LIST_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_( 5, GBL_DOUBLY_LINKED_LIST_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_( 6, GBL_NARY_TREE_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_( 7, GBL_ARRAY_LIST_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_( 8, GBL_RING_LIST_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_( 9, GBL_RING_BUFFER_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(10, GBL_ARRAY_MAP_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(11, GBL_TREE_SET_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(12, GBL_HASH_SET_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(13, GBL_ARRAY_DEQUE_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(14, GBL_ARRAY_HEAP_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(15, GBL_ARENA_ALLOCATOR_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(16, GBL_POOL_ALLOCATOR_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(17, GBL_SCOPE_ALLOCATOR_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(18, GBL_REF_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(19, GBL_BYTE_ARRAY_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(20, GBL_UUID_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(21, GBL_QUARK_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(22, GBL_STRING_VIEW_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(23, GBL_STRING_REF_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(24, GBL_STRING_BUFFER_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(25, GBL_PATTERN_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(26, GBL_STRING_LIST_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(27, GBL_TYPE_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(28, GBL_CLASS_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(29, GBL_INTERFACE_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(30, GBL_INSTANCE_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(31, GBL_VARIANT_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(32, GBL_BOX_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(33, GBL_ITABLE_VARIANT_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(34, GBL_CLOSURE_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(35, GBL_SIGNAL_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(36, GBL_ENUM_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(37, GBL_FLAGS_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(38, GBL_POINTER_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(39, GBL_OPAQUE_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(40, GBL_OBJECT_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(41, GBL_VERSION_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(42, GBL_OPTION_GROUP_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(43, GBL_CMD_PARSER_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(44, GBL_DATE_TIME_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(45, GBL_BIT_VIEW_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(46, GBL_SCANNER_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(47, GBL_MODULE_TEST_SUITE_TYPE);
#if TINYCTHREAD_ENABLE_THREADS
    GblTestScenario_enqueueSuite(pScenario,
                                 GblTestSuite_create(GBL_THREAD_TEST_SUITE_TYPE));
#endif
#ifdef GBL_ENABLE_CPP
    GblTestScenario_enqueueSuite(pScenario,
                                 GblTestSuite_create(GBL_QUARK_TEST_SUITE_CPP_TYPE));
    GblTestScenario_enqueueSuite(pScenario,
                                 GblTestSuite_create(GBL_PATTERN_TEST_SUITE_CPP_TYPE));
    GblTestScenario_enqueueSuite(pScenario,
                                 GblTestSuite_create(GBL_STRING_VIEW_TEST_SUITE_CPP_TYPE));
    GblTestScenario_enqueueSuite(pScenario,
                                 GblTestSuite_create(GBL_STRING_REF_TEST_SUITE_CPP_TYPE));
    GblTestScenario_enqueueSuite(pScenario,
                                 GblTestSuite_create(GBL_VERSION_TEST_SUITE_CPP_TYPE));
#endif
    GBL_TESTS_ENQUEUE_(48, GBL_RANDOM_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(49, GBL_COMPRESSION_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(50, GBL_EXCEPTION_TEST_SUITE_TYPE);
    GBL_TESTS_ENQUEUE_(51, GBL_ERROR_TEST_SUITE_TYPE);

    GBL_CTX_END();
}

static GBL_RESULT GimbalTestsClass_init_(GblClass* pClass, const void* pUd) {
    GBL_UNUSED(pUd);
    GBL_CTX_BEGIN(NULL);
    GBL_OBJECT_CLASS(pClass)->pFnConstructed = GimbalTests_constructed_;
    GBL_CTX_END();
}

GBL_EXPORT GblType GimbalTests_type(void) {
    static GblType type = GBL_INVALID_TYPE;
    static GblTypeInfo info = {
        .pFnClassInit = GimbalTestsClass_init_,
        .classSize    = sizeof(GimbalTestsClass),
        .instanceSize = sizeof(GimbalTests),
    };
    if GBL_UNLIKELY(type == GBL_INVALID_TYPE) {
        type = GblType_register(GblQuark_internStatic("GimbalTests"),
                                 GBL_TEST_SCENARIO_TYPE,
                                 &info,
                                 GBL_TYPE_FLAG_TYPEINFO_STATIC);
    }
    return type;
}

#ifndef UNITY_SHIM_H_
#define UNITY_SHIM_H_

#include <stdio.h>

static int _u_tests_run = 0;
static int _u_tests_failed = 0;
static int _u_cur_failed = 0;
static const char* _u_cur_name = "";

void setUp(void);
void tearDown(void);

#define UNITY_BEGIN() do { _u_tests_run = 0; _u_tests_failed = 0; printf("---- Unity BSW Unit Tests ----\n"); } while (0)
#define UNITY_END() (_u_tests_failed > 0 ? \
    (printf("------------------------------\n%d Tests %d Failures [FAIL]\n", _u_tests_run, _u_tests_failed), 1) : \
    (printf("------------------------------\n%d Tests 0 Failures [OK]\n", _u_tests_run), 0))

#define RUN_TEST(fn) do { \
    _u_cur_name = #fn; \
    _u_cur_failed = 0; \
    _u_tests_run++; \
    setUp(); \
    fn(); \
    tearDown(); \
    if (_u_cur_failed) { _u_tests_failed++; printf("FAIL: %s\n", _u_cur_name); } \
    else { printf("PASS: %s\n", _u_cur_name); } \
} while (0)

#define TEST_ASSERT_EQUAL_UINT8(exp, act) do { \
    unsigned char _e = (unsigned char)(exp); \
    unsigned char _a = (unsigned char)(act); \
    if (_e != _a) { \
        printf("  [%s:%d] Expected %u Was %u\n", _u_cur_name, __LINE__, _e, _a); \
        _u_cur_failed = 1; return; \
    } \
} while (0)

#define TEST_ASSERT_EQUAL_INT(exp, act) do { \
    int _e = (int)(exp); \
    int _a = (int)(act); \
    if (_e != _a) { \
        printf("  [%s:%d] Expected %d Was %d\n", _u_cur_name, __LINE__, _e, _a); \
        _u_cur_failed = 1; return; \
    } \
} while (0)

#define TEST_ASSERT_EQUAL_PTR(exp, act) do { \
    const void* _e = (const void*)(exp); \
    const void* _a = (const void*)(act); \
    if (_e != _a) { \
        printf("  [%s:%d] Expected ptr %p Was %p\n", _u_cur_name, __LINE__, _e, _a); \
        _u_cur_failed = 1; return; \
    } \
} while (0)

#endif /* UNITY_SHIM_H_ */

#ifndef PLM02_TEST_ASSERT_H
#define PLM02_TEST_ASSERT_H
void plm_assert_fail(unsigned line) __attribute__((noreturn));
#define assert(x) ((x)?(void)0:plm_assert_fail(__LINE__))
#endif

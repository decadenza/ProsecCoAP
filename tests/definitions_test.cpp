#include "unity/src/unity.h"

#include "../src/Definitions.h"

namespace
{

}

void setUp(void)
{
}

void tearDown(void)
{
}

void testOptionNumbers(void)
{
    using namespace Coap;

    // Test some known option numbers are correctly identified as critical or elective.
    TEST_ASSERT_TRUE(isCritical(OptionNumber::IF_MATCH));
    TEST_ASSERT_TRUE(isCritical(OptionNumber::URI_HOST));
    TEST_ASSERT_TRUE(isCritical(OptionNumber::URI_PATH));
    TEST_ASSERT_FALSE(isElective(OptionNumber::URI_PATH));
    TEST_ASSERT_FALSE(isElective(OptionNumber::IF_MATCH));
    TEST_ASSERT_TRUE(isUnsafe(OptionNumber::PROXY_URI));
    TEST_ASSERT_TRUE(isUnsafe(OptionNumber::URI_PATH));
    // Test that known option numbers are correctly identified as No-Cache-Key options.
    TEST_ASSERT_FALSE(isNoCacheKey(OptionNumber::IF_MATCH));
    TEST_ASSERT_FALSE(isNoCacheKey(OptionNumber::URI_PATH));
    TEST_ASSERT_FALSE(isNoCacheKey(OptionNumber::MAX_AGE));
    TEST_ASSERT_TRUE(isNoCacheKey(OptionNumber::SIZE1));
}

int main()
{
    UNITY_BEGIN();

    RUN_TEST(testOptionNumbers);

    return UNITY_END();
}

#include "unity/src/unity.h"
#include <string.h>

#include "../src/Observers.h"

void setUp(void)
{
}

void tearDown(void)
{
}

void testFindReturnsIndexOfMatchingObserver(void)
{
    Coap::ObserverRegistry<3> registry;
    const uint8_t tokenA[] = {0x01, 0x02};
    const uint8_t tokenB[] = {0x03};
    registry.add(IPAddress(), 5683, tokenA, sizeof(tokenA));
    registry.add(IPAddress(), 5683, tokenB, sizeof(tokenB));

    size_t index = 99;
    TEST_ASSERT_EQUAL(Coap::ErrorCode::OK, registry.find(IPAddress(), 5683, tokenB, sizeof(tokenB), index));
    TEST_ASSERT_EQUAL(1, index);
}

void testFindReturnsNotFoundAndKeepsIndexUntouchedWhenNoMatch(void)
{
    Coap::ObserverRegistry<3> registry;
    const uint8_t token[] = {0x01, 0x02};
    registry.add(IPAddress(), 5683, token, sizeof(token));

    size_t index = 99;
    const uint8_t otherToken[] = {0x09, 0x02};
    TEST_ASSERT_EQUAL(Coap::ErrorCode::NOT_FOUND, registry.find(IPAddress(), 5683, otherToken, sizeof(otherToken), index));
    TEST_ASSERT_EQUAL(Coap::ErrorCode::NOT_FOUND, registry.find(IPAddress(), 7000, token, sizeof(token), index));
    TEST_ASSERT_EQUAL(Coap::ErrorCode::NOT_FOUND, registry.find(IPAddress(), 5683, token, 1, index));
    TEST_ASSERT_EQUAL(99, index);
}

void testFindIgnoresRemovedObservers(void)
{
    Coap::ObserverRegistry<2> registry;
    const uint8_t token[] = {0x01};
    registry.add(IPAddress(), 5683, token, sizeof(token));
    TEST_ASSERT_EQUAL(Coap::ErrorCode::OK, registry.remove(IPAddress(), 5683, token, sizeof(token)));

    size_t index = 99;
    TEST_ASSERT_EQUAL(Coap::ErrorCode::NOT_FOUND, registry.find(IPAddress(), 5683, token, sizeof(token), index));
}

void testFindByObserverReturnsOkOnlyForActiveMatch(void)
{
    Coap::ObserverRegistry<2> registry;
    const uint8_t token[] = {0x01, 0x02};
    Coap::Observer observer(IPAddress(), 5683, token, sizeof(token));
    Coap::Observer other(IPAddress(), 5683, token, 1);

    size_t index;
    TEST_ASSERT_EQUAL(Coap::ErrorCode::NOT_FOUND, registry.find(observer, index));
    registry.add(observer);
    TEST_ASSERT_EQUAL(Coap::ErrorCode::OK, registry.find(observer, index));
    TEST_ASSERT_EQUAL(0, index);
    TEST_ASSERT_EQUAL(Coap::ErrorCode::NOT_FOUND, registry.find(other, index));

    registry.remove(observer);
    TEST_ASSERT_EQUAL(Coap::ErrorCode::NOT_FOUND, registry.find(observer, index));
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(testFindReturnsIndexOfMatchingObserver);
    RUN_TEST(testFindReturnsNotFoundAndKeepsIndexUntouchedWhenNoMatch);
    RUN_TEST(testFindIgnoresRemovedObservers);
    RUN_TEST(testFindByObserverReturnsOkOnlyForActiveMatch);

    return UNITY_END();
}

#include "../src/Observers.cpp"

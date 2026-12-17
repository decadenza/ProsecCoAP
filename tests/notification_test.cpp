#include "unity/src/unity.h"

#include "../src/ProsecCoAP.h"

void setUp(void)
{
}

void tearDown(void)
{
}

void testNotificationUsesObserverTokenAndObserveOption(void)
{
    const uint8_t token[] = {0xDE, 0xAD};
    Coap::Observer observer(IPAddress(), 5683, token, sizeof(token));
    Coap::Message notification(Coap::MessageType::NON, Coap::MessageCode::CONTENT, 0x01);

    TEST_ASSERT_EQUAL(Coap::ErrorCode::OK, notification.intoNotification(observer));
    TEST_ASSERT_TRUE(notification.matchesToken(token, static_cast<uint8_t>(sizeof(token))));

    Coap::Option option;
    TEST_ASSERT_EQUAL(Coap::ErrorCode::OK, notification.getOption(Coap::OptionNumber::OBSERVE, 0, option));
}

void testSecondNotificationHasLargerSequentialNumber(void)
{
    const uint8_t token[] = {0x01};
    Coap::Observer observer(IPAddress(), 5683, token, sizeof(token));
    Coap::Message first(Coap::MessageType::NON, Coap::MessageCode::CONTENT, 0x01);
    Coap::Message second(Coap::MessageType::NON, Coap::MessageCode::CONTENT, 0x02);

    TEST_ASSERT_EQUAL(Coap::ErrorCode::OK, first.intoNotification(observer));
    TEST_ASSERT_EQUAL(Coap::ErrorCode::OK, second.intoNotification(observer));

    Coap::Option firstOption, secondOption;
    TEST_ASSERT_EQUAL(Coap::ErrorCode::OK, first.getOption(Coap::OptionNumber::OBSERVE, 0, firstOption));
    TEST_ASSERT_EQUAL(Coap::ErrorCode::OK, second.getOption(Coap::OptionNumber::OBSERVE, 0, secondOption));

    // Early values fit in a single byte.
    TEST_ASSERT_EQUAL(1, firstOption.length);
    TEST_ASSERT_EQUAL(1, secondOption.length);
    TEST_ASSERT_TRUE(secondOption.value[0] > firstOption.value[0]);
}

void testSequentialNumbersAreIndependentPerObserver(void)
{
    const uint8_t token[] = {0x01};
    Coap::Observer observerA(IPAddress(), 5683, token, sizeof(token));
    Coap::Observer observerB(IPAddress(), 5684, token, sizeof(token));
    Coap::Message a1, a2, b1;

    TEST_ASSERT_EQUAL(Coap::ErrorCode::OK, a1.intoNotification(observerA));
    TEST_ASSERT_EQUAL(Coap::ErrorCode::OK, a2.intoNotification(observerA));
    TEST_ASSERT_EQUAL(Coap::ErrorCode::OK, b1.intoNotification(observerB));

    Coap::Option a1Option, a2Option, b1Option;
    TEST_ASSERT_EQUAL(Coap::ErrorCode::OK, a1.getOption(Coap::OptionNumber::OBSERVE, 0, a1Option));
    TEST_ASSERT_EQUAL(Coap::ErrorCode::OK, a2.getOption(Coap::OptionNumber::OBSERVE, 0, a2Option));
    TEST_ASSERT_EQUAL(Coap::ErrorCode::OK, b1.getOption(Coap::OptionNumber::OBSERVE, 0, b1Option));

    TEST_ASSERT_EQUAL(a1Option.value[0], b1Option.value[0]);
    TEST_ASSERT_TRUE(a2Option.value[0] > b1Option.value[0]);
}

int main(void)
{
    UNITY_BEGIN();

    RUN_TEST(testNotificationUsesObserverTokenAndObserveOption);
    RUN_TEST(testSecondNotificationHasLargerSequentialNumber);
    RUN_TEST(testSequentialNumbersAreIndependentPerObserver);

    return UNITY_END();
}

#include "../src/detail/Detail.cpp"
#include "../src/Observer.cpp"
#include "../src/Message.cpp"

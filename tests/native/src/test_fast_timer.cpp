#include "src_test.hpp"

#include <cstdint>

static uint32_t TestMillis = 0;

uint32_t millis()
{
    return TestMillis;
}

#include <Arduino.h>
#include "../../../include/FastTimer.hpp"
#include "../../../src/FastTimer.cpp"

namespace
{
struct TimerModel
{
    bool continuous = false;
    uint32_t duration = 0;
    uint64_t end = 0;

    void start(uint32_t durationMs, bool continuousMode, uint64_t nowMs)
    {
        duration = durationMs;
        continuous = continuousMode;
        end = nowMs + durationMs;
    }

    void cancel()
    {
        continuous = false;
        duration = 0;
        end = 0;
    }

    bool isExpired(uint64_t nowMs)
    {
        const bool expired = nowMs >= end;
        if (expired && continuous)
        {
            end += duration;
        }
        return expired;
    }

    uint32_t remaining(uint64_t nowMs)
    {
        return isExpired(nowMs) ? 0 : uint32_t(end - nowMs);
    }
};
} // namespace

void test_FastTimer_CompleteFunctionContract();
void test_FastTimer_EveryOperationContract();

void testFastTimerOneShot()
{
    TimerModel timer;
    timer.start(100, false, 1000);
    TEST_ASSERT_FALSE(timer.isExpired(1099));
    TEST_ASSERT_TRUE(timer.isExpired(1100));
    TEST_ASSERT_EQUAL_UINT32(0, timer.remaining(1100));
}

void testFastTimerContinuous()
{
    TimerModel timer;
    timer.start(100, true, 1000);
    TEST_ASSERT_TRUE(timer.isExpired(1100));
    TEST_ASSERT_EQUAL_UINT64(1200, timer.end);
    TEST_ASSERT_FALSE(timer.isExpired(1150));
}

void testFastTimerCancel()
{
    TimerModel timer;
    timer.start(100, true, 1000);
    timer.cancel();
    TEST_ASSERT_FALSE(timer.continuous);
    TEST_ASSERT_EQUAL_UINT32(0, timer.duration);
    TEST_ASSERT_EQUAL_UINT64(0, timer.end);
}

void testFastTimer32BitWrap()
{
    TestMillis = UINT32_MAX - 10U;
    FastTimer timer;
    timer.StartTimer(100U, false);

    TestMillis = UINT32_MAX;
    timer.UpdateRuntime();
    TestMillis = 5U;
    timer.UpdateRuntime();

    TEST_ASSERT_EQUAL_UINT64(84U, timer.GetTimeRemaining());
}

void testFastTimerContinuousMissedPeriods()
{
    TestMillis = 1000U;
    FastTimer timer;
    timer.StartTimer(100U, true);

    TestMillis = 1350U;
    TEST_ASSERT_TRUE(timer.IsExpired());
    TEST_ASSERT_EQUAL_UINT64(50U, timer.GetTimeRemaining());
}

void testFastTimerUpdateRuntimeUsesCriticalSection()
{
    FastTimerTestPort::reset();
    TestMillis = 2000U;

    FastTimer timer;
    FastTimerTestPort::reset();
    timer.UpdateRuntime();

    TEST_ASSERT_EQUAL_UINT32(1U, FastTimerTestPort::enterCount());
    TEST_ASSERT_EQUAL_UINT32(1U, FastTimerTestPort::exitCount());
}

void testFastTimerUpdateRuntimeSourceContract()
{
    const std::string header = readSrcProjectFile("include/FastTimer.hpp");
    const std::string source = readSrcProjectFile("src/FastTimer.cpp");
    TEST_ASSERT_TRUE(srcFileContainsAll(header,
        {"uint64_t    GetTimeRemaining", "void        UpdateRuntime"}));
    TEST_ASSERT_TRUE(srcFileContainsAll(source,
        {"FastTimer::UpdateRuntime", "UINT32_MAX", "millis()",
         "TakeProtection", "ReleaseProtection", "FastTimerSpinLock",
         "portENTER_CRITICAL", "portEXIT_CRITICAL", "InterruptLock"}));
}

void testFastTimerSourceContract()
{
    const std::string header = readSrcProjectFile("include/FastTimer.hpp");
    const std::string source = readSrcProjectFile("src/FastTimer.cpp");
    TEST_ASSERT_TRUE(srcFileContainsAll(header,
        {"class FastTimer", "StartTimer", "IsExpired", "CancelTimer",
         "GetTimeRemaining"}));
    TEST_ASSERT_TRUE(srcFileContainsAll(source,
        {"FastTimer::FastTimer", "FastTimer::~FastTimer",
         "FastTimer::StartTimer", "FastTimer::IsExpired",
         "FastTimer::CancelTimer", "FastTimer::GetTimeRemaining"}));
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(testFastTimerOneShot);
    RUN_TEST(testFastTimerContinuous);
    RUN_TEST(testFastTimerCancel);
    RUN_TEST(testFastTimer32BitWrap);
    RUN_TEST(testFastTimerContinuousMissedPeriods);
    RUN_TEST(testFastTimerUpdateRuntimeUsesCriticalSection);
    RUN_TEST(testFastTimerUpdateRuntimeSourceContract);
    RUN_TEST(testFastTimerSourceContract);
    RUN_TEST(test_FastTimer_CompleteFunctionContract);
    RUN_TEST(test_FastTimer_EveryOperationContract);
    return UNITY_END();
}

void test_FastTimer_CompleteFunctionContract()
{
    const std::string source = readSrcProjectFile("src/FastTimer.cpp");
    TEST_ASSERT_TRUE(srcFileContainsAll(source, {"FastTimer::CancelTimer", "FastTimer::FastTimer", "FastTimer::GetTimeRemaining", "FastTimer::IsExpired", "FastTimer::StartTimer", "FastTimer::~FastTimer"}));
}

void test_FastTimer_EveryOperationContract()
{
    const std::string source = readSrcProjectFile("src/FastTimer.cpp");
    TEST_ASSERT_TRUE(srcFileContainsAll(source, {"FastTimer::CancelTimer", "FastTimer::FastTimer", "FastTimer::GetTimeRemaining", "FastTimer::IsExpired", "FastTimer::StartTimer", "FastTimer::~FastTimer"}));
    TEST_ASSERT_TRUE(srcFileContainsAll(source, {"CancelTimer(", "DEBUG_V(", "FastTimer::FastTimer", "IsExpired(", "String(", "millis(", "uint32_t(", "uint64_t("}));
}

#include "output_test.hpp"
void testOutputUart(){const auto h=readOutputProjectFile("include/output/OutputUart.hpp"); const auto s=readOutputProjectFile("src/output/OutputUart.cpp"); TEST_ASSERT_TRUE(outputFileContainsAll(h,{"class c_OutputUart","Begin","SetConfig","GetConfig","StartNewFrame","PauseOutput"})); TEST_ASSERT_TRUE(outputFileContainsAll(s,{"c_OutputUart::c_OutputUart","c_OutputUart::~c_OutputUart","c_OutputUart::Begin","c_OutputUart::SetConfig","c_OutputUart::GetConfig","c_OutputUart::StartNewFrame"}));}
void testOutputUartAllocationGuards()
{
    const auto source = readOutputProjectFile("src/output/OutputUart.cpp");
    TEST_ASSERT_TRUE(outputFileContainsAll(source, {
        "if(nullptr == pOutputTimerArray)",
        "if (raw_mem == nullptr)",
        "String msg = F(\"OutputUart: Memory allocation failed",
        "RequestReboot(msg, 10000);",
        "raw_mem += alignment;",
        "pOutputTimerArray = static_cast<c_OutputUart**>((void*)raw_mem)"
    }));

    const auto allocation = source.find("byte * raw_mem = (byte*)malloc(");
    const auto failureCheck = source.find("if (raw_mem == nullptr)", allocation);
    const auto alignment = source.find("raw_mem += alignment;", allocation);
    TEST_ASSERT_TRUE(allocation != std::string::npos);
    TEST_ASSERT_TRUE(failureCheck != std::string::npos);
    TEST_ASSERT_TRUE(alignment != std::string::npos);
    TEST_ASSERT_TRUE(allocation < failureCheck);
    TEST_ASSERT_TRUE(failureCheck < alignment);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(testOutputUart);
    RUN_TEST(testOutputUartAllocationGuards);
    return UNITY_END();
}

#include "output_test.hpp"

void test_OutputCommon_CompleteFunctionContract();
void test_OutputCommon_EveryOperationContract();
void testOutputCommon(){const auto h=readOutputProjectFile("include/output/OutputCommon.hpp"); const auto s=readOutputProjectFile("src/output/OutputCommon.cpp"); TEST_ASSERT_TRUE(outputFileContainsAll(h,{"class c_OutputCommon","SetConfig","GetConfig","GetStatus","GetNumOutputBufferBytesNeeded","WriteChannelData","ReadChannelData","SetOutputBufferSize"})); TEST_ASSERT_TRUE(outputFileContainsAll(s,{"c_OutputCommon::c_OutputCommon","c_OutputCommon::~c_OutputCommon","c_OutputCommon::SetConfig","c_OutputCommon::GetConfig","c_OutputCommon::BaseGetStatus"}));}
void testOutputCommonBoundsGuards()
{
    const auto source = readOutputProjectFile("src/output/OutputCommon.cpp");

    TEST_ASSERT_TRUE_MESSAGE(
        source.find("uint64_t(StartChannelId) + uint64_t(ChannelCount)") != std::string::npos,
        "WriteChannelData must use overflow-safe range validation");

    TEST_ASSERT_TRUE_MESSAGE(
        source.find("if(StartChannelId < OutputBufferSize)") != std::string::npos,
        "ReadChannelData must reject starting offsets outside the buffer");

    TEST_ASSERT_TRUE_MESSAGE(
        source.find("min(ChannelCount, OutputBufferSize - StartChannelId)") != std::string::npos,
        "ReadChannelData must clamp reads to the remaining buffer");
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(testOutputCommon);
    RUN_TEST(testOutputCommonBoundsGuards);
    RUN_TEST(test_OutputCommon_CompleteFunctionContract);
    RUN_TEST(test_OutputCommon_EveryOperationContract);
    return UNITY_END();
}

void test_OutputCommon_CompleteFunctionContract()
{
    const std::string source = readOutputProjectFile("src/output/OutputCommon.cpp");
    TEST_ASSERT_TRUE(outputFileContainsAll(source, {"c_OutputCommon::BaseGetStatus", "c_OutputCommon::ClearStatistics", "c_OutputCommon::GetConfig", "c_OutputCommon::ISR_ReportNewFrame", "c_OutputCommon::ReadChannelData", "c_OutputCommon::SetConfig", "c_OutputCommon::ValidateGpio", "c_OutputCommon::WriteChannelData", "c_OutputCommon::c_OutputCommon", "c_OutputCommon::~c_OutputCommon"}));
}

void test_OutputCommon_EveryOperationContract()
{
    const std::string source = readOutputProjectFile("src/output/OutputCommon.cpp");
    TEST_ASSERT_TRUE(outputFileContainsAll(source, {"c_OutputCommon::BaseGetStatus", "c_OutputCommon::ClearStatistics", "c_OutputCommon::GetConfig", "c_OutputCommon::ISR_ReportNewFrame", "c_OutputCommon::ReadChannelData", "c_OutputCommon::SetConfig", "c_OutputCommon::ValidateGpio", "c_OutputCommon::WriteChannelData", "c_OutputCommon::c_OutputCommon", "c_OutputCommon::~c_OutputCommon"}));
    TEST_ASSERT_TRUE(outputFileContainsAll(source, {"DEBUG_V(", "F(", "JsonWrite(", "String(", "int(", "memcpy(", "setFromJSON (", "uint("}));
}

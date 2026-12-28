#include "output_test.hpp"

void testOutputI2S()
{
    const auto h = readOutputProjectFile("include/output/OutputI2S.hpp");
    const auto s = readOutputProjectFile("src/output/OutputI2S.cpp");

    TEST_ASSERT_TRUE(outputFileContainsAll(h, {
        "class c_OutputI2S", "Begin", "Poll", "SetConfig", "GetConfig",
        "WriteData", "struct TransmitBuffer_t",
        "ISR_Handler         (TransmitBuffer_t *"
    }));
    TEST_ASSERT_TRUE(outputFileContainsAll(s, {
        "c_OutputI2S::c_OutputI2S", "c_OutputI2S::~c_OutputI2S",
        "c_OutputI2S::Begin", "c_OutputI2S::Poll",
        "c_OutputI2S::SetConfig", "c_OutputI2S::GetConfig"
    }));
}

void testOutputI2SDmaBufferConfiguration()
{
    const auto s = readOutputProjectFile("src/output/OutputI2S.cpp");

    TEST_ASSERT_TRUE(outputFileContainsAll(s, {
        "TransmitBuffer_t TransmitDmaBuffers[I2S_NumSendBuffers]",
        "memset(TransmitDmaBuffers, 0x00, sizeof(TransmitDmaBuffers))",
        "i2s_config.DataBufferArray = (uint8_t*) &TransmitDmaBuffers[0]",
        "i2s_config.IndividualBufferSize = sizeof(TransmitDmaBuffers[0])",
        "i2sParallel.StartDma ()"
    }));
    TEST_ASSERT_TRUE(s.find("i2sParallel.send_dma") == std::string::npos);
}

void testOutputI2SInterruptBufferHandling()
{
    const auto s = readOutputProjectFile("src/output/OutputI2S.cpp");

    TEST_ASSERT_TRUE(outputFileContainsAll(s, {
        "c_OutputI2S::ISR_Handler (TransmitBuffer_t * TransmitBuffer)",
        "uint32_t numSlices = sizeof(TransmitBuffer_t)",
        "memset(TransmitBuffer, DefaultIntensitySliceData, numSlices)",
        "GetNextIntensityBitSlices (pCurrentPort->arg, TransmitBuffer->data, numSlices, DefaultIntensitySliceData)"
    }));
    TEST_ASSERT_TRUE(s.find("TransmitDmaBuffer->header") == std::string::npos);
}

void testOutputI2SGpioMappingForS3()
{
    const auto s = readOutputProjectFile("src/output/OutputI2S.cpp");

    const auto s3 = s.find("#if CONFIG_IDF_TARGET_ESP32S3");
    const auto lcd = s.find("LCD_DATA_OUT0_IDX + I2SChannelId", s3);
    const auto fallback = s.find("#else", s3);
    const auto legacy = s.find("I2S1O_DATA_OUT0_IDX + I2SChannelId", fallback);
    const auto end = s.find("#endif", fallback);

    TEST_ASSERT_TRUE(s3 != std::string::npos);
    TEST_ASSERT_TRUE(lcd != std::string::npos && lcd < fallback);
    TEST_ASSERT_TRUE(fallback != std::string::npos && fallback < legacy);
    TEST_ASSERT_TRUE(legacy != std::string::npos && legacy < end);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(testOutputI2S);
    RUN_TEST(testOutputI2SDmaBufferConfiguration);
    RUN_TEST(testOutputI2SInterruptBufferHandling);
    RUN_TEST(testOutputI2SGpioMappingForS3);
    return UNITY_END();
}

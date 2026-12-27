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

int main()
{
    UNITY_BEGIN();
    RUN_TEST(testOutputI2S);
    RUN_TEST(testOutputI2SDmaBufferConfiguration);
    RUN_TEST(testOutputI2SInterruptBufferHandling);
    return UNITY_END();
}

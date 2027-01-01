#include "output_test.hpp"

void testOutputI2S()
{
    const auto h = readOutputProjectFile("include/output/OutputI2S.hpp");
    const auto s = readOutputProjectFile("src/output/OutputI2S.cpp");

    TEST_ASSERT_TRUE(outputFileContainsAll(h, {
        "class c_OutputI2S", "Begin", "RegisterSlotDevice", "GetStatus",
        "EnableOutput", "struct TransmitBuffer_t",
        "ISR_Handler         (TransmitBuffer_t *"
    }));
    TEST_ASSERT_TRUE(outputFileContainsAll(s, {
        "c_OutputI2S::c_OutputI2S", "c_OutputI2S::~c_OutputI2S",
        "c_OutputI2S::Begin", "c_OutputI2S::RegisterSlotDevice",
        "c_OutputI2S::EnableOutput", "c_OutputI2S::GetStatus"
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

void testOutputI2SS3DmaStartup()
{
    const auto s = readOutputProjectFile(
        ".pio/libdeps/esp32s3_foo/esp_i2s_parallel/src/i2s_parallel_S3_LCD_GDMA.cpp");

    const auto start = s.find("esp_err_t esp_i2s_parallel::StartDma ()");
    const auto gdma = s.find("Response = gdma_start (", start);
    const auto failure = s.find("if(Response != ESP_OK)", gdma);
    const auto failureExit = s.find("break;", failure);
    const auto lcd = s.find("lcd_ll_start (LCD_LL_GET_HW (0));", failureExit);
    const auto end = s.find("} // StartDma", lcd);

    TEST_ASSERT_TRUE(start != std::string::npos);
    TEST_ASSERT_TRUE(gdma != std::string::npos && gdma > start);
    TEST_ASSERT_TRUE(failure != std::string::npos && failure > gdma);
    TEST_ASSERT_TRUE(failureExit != std::string::npos && failureExit > failure);
    TEST_ASSERT_TRUE(lcd != std::string::npos && lcd > failureExit);
    TEST_ASSERT_TRUE(end != std::string::npos && end > lcd);

    TEST_ASSERT_TRUE(outputFileContainsAll(s, {
        "callbacks.on_trans_eof = OnTransferEof;",
        "gdma_register_tx_event_callbacks (TxChannel, &callbacks, nullptr)"
    }));
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(testOutputI2S);
    RUN_TEST(testOutputI2SDmaBufferConfiguration);
    RUN_TEST(testOutputI2SInterruptBufferHandling);
    RUN_TEST(testOutputI2SGpioMappingForS3);
    RUN_TEST(testOutputI2SS3DmaStartup);
    return UNITY_END();
}

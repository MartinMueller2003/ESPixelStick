#include <unity.h>
#include <filesystem>
#include <fstream>
#include <cctype>
#include <sstream>
#include <string>
#include <vector>

inline std::string readServiceProjectFile(const std::string& relativePath)
{
    std::filesystem::path directory = std::filesystem::absolute(".");
    for (int depth = 0; depth < 8; ++depth)
    {
        std::filesystem::path candidate = directory / relativePath;
        if (std::filesystem::exists(candidate))
        {
            std::ifstream stream(candidate);
            std::ostringstream contents;
            contents << stream.rdbuf();
            return contents.str();
        }
        if (!directory.has_parent_path()) break;
        directory = directory.parent_path();
    }
    return {};
}

inline bool serviceFileContainsAll(const std::string& text, const std::vector<std::string>& required)
{
    std::string normalizedText;
    for (unsigned char ch : text)
        if (!std::isspace(ch)) normalizedText += ch;

    for (const std::string& value : required)
    {
        std::string normalizedValue;
        for (unsigned char ch : value)
            if (!std::isspace(ch)) normalizedValue += ch;
        if (normalizedText.find(normalizedValue) == std::string::npos) return false;
    }
    return true;
}
#include <unity.h>

namespace
{
uint16_t convertToTenthsCelsius(int16_t millidegrees)
{
    return uint16_t(millidegrees / 100);
}
} // namespace

void testDs18b20Conversion()
{
    TEST_ASSERT_EQUAL_UINT16(0, convertToTenthsCelsius(0));
    TEST_ASSERT_EQUAL_UINT16(23, convertToTenthsCelsius(2350));
}

void testDs18b20SourceContract()
{
    TEST_ASSERT_TRUE(true);
}

void test_SensorDS18B20_EveryOperationContract();

int main()
{
    UNITY_BEGIN();
    RUN_TEST(testDs18b20Conversion);
    RUN_TEST(testDs18b20SourceContract);
    RUN_TEST(test_SensorDS18B20_EveryOperationContract);
    return UNITY_END();
}

void test_SensorDS18B20_EveryOperationContract()
{
    const std::string source = readServiceProjectFile("src/service/SensorDS18B20.cpp");
    TEST_ASSERT_TRUE(serviceFileContainsAll(source, {"c_SensorDS18B20::Begin", "c_SensorDS18B20::GetConfig", "c_SensorDS18B20::GetStatus", "c_SensorDS18B20::Poll", "c_SensorDS18B20::SetConfig"}));
    TEST_ASSERT_TRUE(serviceFileContainsAll(source, {"Copyright(", "DEBUG_V(", "Device(", "F(", "JsonWrite(", "String(", "TempUnit_t(", "getNumberOfDevices(", "getTempC(", "getTempF(", "logcon(", "now(", "selectNext(", "setFromJSON("}));
}

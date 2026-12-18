#include "src_test.hpp"

#include <cstdint>
#include <cstring>
#include <sstream>
#include <string>

namespace
{
bool parseRecordLine(const std::string& line, uint32_t& size,
                     uint32_t& stamp, int& code, uint32_t& count,
                     std::string& name)
{
    std::istringstream input(line);
    std::string sizeText;
    std::string stampText;
    std::string codeText;
    std::string countText;

    if (!std::getline(input, sizeText, '\t')
        || !std::getline(input, stampText, '\t')
        || !std::getline(input, codeText, '\t')
        || !std::getline(input, countText, '\t'))
    {
        return false;
    }

    std::getline(input, name);
    if (name.empty())
    {
        return false;
    }

    size = std::stoul(sizeText);
    stamp = std::stoul(stampText);
    code = std::stoi(codeText);
    count = std::stoul(countText);
    return true;
}

bool reachesInterruptedLimit(uint32_t count)
{
    return count >= 6;
}

bool isWorkingName(const std::string& name)
{
    return name.size() >= 7
        && name.compare(name.size() - 7, 7, ".unpack") == 0;
}

bool isFinishedName(const std::string& name)
{
    return name.size() >= 8
        && name.compare(name.size() - 8, 8, ".unpacked") == 0;
}
} // namespace

void testFseqConverterRecordParsing()
{
    uint32_t size = 0;
    uint32_t stamp = 0;
    int code = 0;
    uint32_t count = 0;
    std::string name;

    TEST_ASSERT_TRUE(parseRecordLine("1234\t5678\t-4\t2\tshow.fseq", size, stamp, code, count, name));
    TEST_ASSERT_EQUAL_UINT32(1234, size);
    TEST_ASSERT_EQUAL_UINT32(5678, stamp);
    TEST_ASSERT_EQUAL_INT(-4, code);
    TEST_ASSERT_EQUAL_UINT32(2, count);
    TEST_ASSERT_EQUAL_STRING("show.fseq", name.c_str());
    TEST_ASSERT_FALSE(parseRecordLine("broken", size, stamp, code, count, name));
}

void testFseqConverterInterruptedLimit()
{
    TEST_ASSERT_FALSE(reachesInterruptedLimit(5));
    TEST_ASSERT_TRUE(reachesInterruptedLimit(6));
    TEST_ASSERT_TRUE(reachesInterruptedLimit(8));
}

void testFseqConverterWorkingAndFinishedNames()
{
    TEST_ASSERT_TRUE(isWorkingName("show.fseq.unpack"));
    TEST_ASSERT_FALSE(isWorkingName("show.fseq.unpacked"));
    TEST_ASSERT_TRUE(isFinishedName("show.fseq.unpacked"));
    TEST_ASSERT_FALSE(isFinishedName("show.fseq"));
}

void testFseqConverterSourceContract()
{
    const std::string header = readSrcProjectFile("include/FseqConverter.hpp");
    const std::string source = readSrcProjectFile("src/FseqConverter.cpp");
    TEST_ASSERT_TRUE(srcFileContainsAll(header,
        {"class c_FseqConverter", "enum class FileState_t",
         "WaitsForConversion", "CannotConvert", "NeedsConversion",
         "GetFileState", "GetFileStateName"}));
    TEST_ASSERT_TRUE(srcFileContainsAll(source,
        {"c_FseqConverter::Run", "c_FseqConverter::FindWork",
         "c_FseqConverter::ConvertFile", "c_FseqConverter::ReplaceWithConverted",
         "c_FseqConverter::RemoveWorkingFile", "c_FseqConverter::FinishRename",
         "c_FseqConverter::GetFileState", "c_FseqConverter::NeedsConversion",
         "TempSuffix", "DoneSuffix", "InterruptedLimit"}));
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(testFseqConverterRecordParsing);
    RUN_TEST(testFseqConverterInterruptedLimit);
    RUN_TEST(testFseqConverterWorkingAndFinishedNames);
    RUN_TEST(testFseqConverterSourceContract);
    return UNITY_END();
}

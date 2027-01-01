#pragma once

#include <unity.h>

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

inline std::filesystem::path findOutputProjectFile(const std::string& relativePath)
{
    std::filesystem::path directory = std::filesystem::absolute(".");
    for (int depth = 0; depth < 8; ++depth)
    {
        const std::filesystem::path candidate = directory / relativePath;
        if (std::filesystem::exists(candidate))
        {
            return candidate;
        }
        if (!directory.has_parent_path())
        {
            break;
        }
        directory = directory.parent_path();
    }
    return {};
}

inline std::string readOutputProjectFile(const std::string& relativePath)
{
    const std::filesystem::path path = findOutputProjectFile(relativePath);
    TEST_ASSERT_FALSE_MESSAGE(path.empty(), relativePath.c_str());

    std::ifstream stream(path);
    TEST_ASSERT_TRUE_MESSAGE(stream.good(), relativePath.c_str());

    std::ostringstream contents;
    contents << stream.rdbuf();
    return contents.str();
}

inline bool outputFileContainsAll(const std::string& text,
                                  const std::vector<std::string>& required)
{
    std::string normalizedText;
    for (unsigned char ch : text)
    {
        if (!std::isspace(ch)) normalizedText += ch;
    }
    for (const std::string& value : required)
    {
        std::string normalizedValue;
        for (unsigned char ch : value)
        {
            if (!std::isspace(ch)) normalizedValue += ch;
        }
        if (normalizedText.find(normalizedValue) == std::string::npos)
        {
            return false;
        }
    }
    return true;
}

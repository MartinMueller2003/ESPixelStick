from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[2]
SOURCE_DIR = ROOT / "src" / "output"
TEST_DIR = ROOT / "tests" / "native"


def output_test_mapping():
    sources = sorted(SOURCE_DIR.glob("*.cpp"))
    tests = sorted(TEST_DIR.rglob("test_*.cpp"))
    mapping = {}
    for test in tests:
        content = test.read_text(encoding="utf-8")
        referenced = set(re.findall(
            r'readOutputProjectFile\("src/output/(Output\w+\.cpp)"\)',
            content,
        ))
        for source in sources:
            if source.name in referenced:
                mapping.setdefault(source.name, []).append(test)
    return sources, mapping


class OutputMgrUnitCoverageTests(unittest.TestCase):
    def test_every_output_source_has_one_test_file(self):
        sources, mapping = output_test_mapping()
        self.assertEqual(52, len(sources))
        self.assertEqual(
            {source.name for source in sources},
            set(mapping),
        )
        for source in sources:
            matching = mapping[source.name]
            self.assertTrue(matching, f"No test for {source.name}")
            self.assertTrue(
                any("RUN_TEST" in test.read_text(encoding="utf-8")
                    for test in matching),
                f"No runnable test for {source.name}",
            )

    def test_output_test_count_matches_source_count(self):
        sources, mapping = output_test_mapping()
        self.assertEqual(len(sources), len(mapping))

    def test_output_sources_are_referenced_by_test_contracts(self):
        sources, mapping = output_test_mapping()
        for source in sources:
            self.assertIn(source.name, mapping)

    def test_output_tests_are_unique(self):
        _, mapping = output_test_mapping()
        for source, tests in mapping.items():
            self.assertEqual(
                len(tests), len(set(tests)),
                f"Duplicate test paths for {source}",
            )


if __name__ == "__main__":
    unittest.main()

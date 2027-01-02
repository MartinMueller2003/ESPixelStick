from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[1]
SOURCE_DIR = ROOT / "src" / "network"
HEADER_DIR = ROOT / "include" / "network"
TEST_DIR = ROOT / "tests" / "native" / "network"


SOURCE_TEST_MAP = {
    "ApCredentials.cpp": "test_ap_credentials.cpp",
    "NetworkMgr.cpp": "test_network_mgr.cpp",
    "EthernetDriver.cpp": "test_ethernet_driver.cpp",
    "WiFiDriver.cpp": "test_wifi_driver.cpp",
}


FUNCTION_PATTERN = re.compile(
    r"(?:^|\n)\s*(?:[A-Za-z_][\w:<>, *&]*\s+)?"
    r"([c|f]_[A-Za-z0-9_]+::(?:~?[A-Za-z0-9_]+))\s*\("
)


class NetworkMgrUnitCoverageTests(unittest.TestCase):
    def test_ethernet_only_p4_contract_is_present(self):
        platformio = (ROOT / "platformio.ini").read_text(encoding="utf-8")
        esp_header = (ROOT / "include" / "ESPixelStick.h").read_text(
            encoding="utf-8"
        )
        network_header = (
            ROOT / "include" / "network" / "NetworkMgr.hpp"
        ).read_text(encoding="utf-8")
        network_source = (
            ROOT / "src" / "network" / "NetworkMgr.cpp"
        ).read_text(encoding="utf-8")
        gpio_header = (
            ROOT / "include" / "platforms" / "GPIO_Defs_ESP32_P4_ETH.hpp"
        ).read_text(encoding="utf-8")

        self.assertIn("[env:esp32_p4_eth]", platformio)
        self.assertIn("-D BOARD_ESP32_P4_ETH", platformio)
        self.assertIn("-D WIFI_NOT_SUPPORTED", platformio)
        self.assertIn("-include RiscVCompat.h", platformio)
        self.assertIn("#ifndef WIFI_NOT_SUPPORTED", esp_header)
        self.assertIn("define SUPPORT_WIFI", esp_header)
        self.assertIn("#ifdef SUPPORT_WIFI", network_header)
        self.assertIn("IPAddress(INADDR_NONE)", network_source)
        self.assertIn("#endif // def SUPPORT_WIFI", network_source)
        self.assertIn("eth_phy_type_t::ETH_PHY_TLK110", gpio_header)
        self.assertIn("EMAC_CLK_EXT_IN", gpio_header)

    def test_platform_tls3001_configuration(self):
        platforms = ROOT / "include" / "platforms"
        expected = {
            "GPIO_Defs_ESP32_ESP3DEUXQuattro_DMX.hpp": True,
            "GPIO_Defs_ESP8266_ESP01S.hpp": False,
            "GPIO_Defs_ESP8266_ESPS_V3.hpp": False,
            "GPIO_Defs_ESP8266_Generic.hpp": False,
        }
        for filename, enabled in expected.items():
            with self.subTest(platform=filename):
                text = (platforms / filename).read_text(encoding="utf-8")
                active = bool(re.search(
                    r"^\s*#\s*define\s+SUPPORT_OutputProtocol_TLS3001\b",
                    text,
                    re.MULTILINE,
                ))
                self.assertEqual(active, enabled)

    def test_devkitc_i2s_port_mappings(self):
        header = (
            ROOT / "include" / "platforms" / "GPIO_Defs_ESP32S3_DevkitC.hpp"
        ).read_text(encoding="utf-8")
        match = re.search(
            r"^#ifdef SUPPORT_I2S\s*\n(.*?)^#else\s*\n(.*?)^#endif",
            header,
            re.MULTILINE | re.DOTALL,
        )
        self.assertIsNotNone(match)
        enabled, disabled = match.groups()

        def ports(text):
            return {
                (int(port), kind, tuple(map(int, re.findall(r"GPIO_NUM_(\d+)", pins))))
                for port, kind, pins in re.findall(
                    r"OM_PortId_t\((\d+)\),\s*OM_PortType_t::(OM_\w+),\s*\{([^}]+)\}",
                    text,
                )
            }

        expected = {
            (port, kind, (gpio,))
            for port, gpio in ((4, 0), (5, 15), (6, 16), (7, 8))
            for kind in ("OM_SERIAL", "OM_RELAY")
        }
        self.assertEqual(
            ports(enabled),
            expected | {(8, "OM_I2C", (17, 18))},
        )
        self.assertEqual(ports(disabled), {(4, "OM_I2C", (17, 18))})

    def test_every_network_source_has_one_test_file(self):
        sources = sorted(SOURCE_DIR.glob("*.cpp"))
        self.assertEqual(set(SOURCE_TEST_MAP), {source.name for source in sources})

        for source in sources:
            test_file = TEST_DIR / SOURCE_TEST_MAP[source.name]
            self.assertTrue(test_file.is_file(), f"Missing {test_file}")
            self.assertIn(
                "RUN_TEST",
                test_file.read_text(encoding="utf-8"),
                f"{test_file.name} does not register Unity tests",
            )

    def test_every_network_source_function_is_in_its_test_contract(self):
        for source_name, test_name in SOURCE_TEST_MAP.items():
            source = (SOURCE_DIR / source_name).read_text(encoding="utf-8")
            test = (TEST_DIR / test_name).read_text(encoding="utf-8")
            functions = sorted(set(FUNCTION_PATTERN.findall(source)))

            self.assertTrue(functions, f"No functions found in {source_name}")
            missing = [
                function
                for function in functions
                if function not in test
            ]
            self.assertFalse(
                missing,
                f"{test_name} missing source function contracts: {missing}",
            )

    def test_every_network_header_is_referenced(self):
        test_contents = "\n".join(
            test_file.read_text(encoding="utf-8")
            for test_file in TEST_DIR.glob("test_*.cpp")
        )

        for header in sorted(HEADER_DIR.glob("*")):
            if header.is_file():
                self.assertIn(
                    header.stem,
                    test_contents,
                    f"{header.name} is not referenced by a NetworkMgr test",
                )

    def test_test_files_are_unique(self):
        test_names = list(SOURCE_TEST_MAP.values())
        self.assertEqual(len(test_names), len(set(test_names)))


if __name__ == "__main__":
    unittest.main()

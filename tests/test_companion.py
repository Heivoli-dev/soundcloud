import json
import os
from pathlib import Path
import shutil
import socket
import subprocess
import sys
import tempfile
import unittest
import urllib.error

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "companion"))
from core import CompanionError, SoundCloudSearch, WiiClient, bounded_text, lan_address

class ValidationTests(unittest.TestCase):
    def test_only_local_ipv4_addresses_and_valid_ports(self):
        self.assertEqual(lan_address("192.168.1.20", "3211"), "http://192.168.1.20:3211")
        for ip, port in [("8.8.8.8", 3211), ("evil.example", 3211), ("127.0.0.1", 0), ("127.0.0.1", 65536), ("192.168.1.1/path", 3211)]:
            with self.assertRaises(CompanionError):
                lan_address(ip, port)

    def test_text_limits_preserve_utf8_and_reject_controls(self):
        result = bounded_text("é" * 100 + "\x00\n", 95)
        self.assertLessEqual(len(result.encode("utf8")), 95)
        self.assertNotIn("\x00", result)
        self.assertNotIn("\n", result)

    def test_remote_config_cannot_choose_arbitrary_api_origin(self):
        class Response:
            def __enter__(self): return self
            def __exit__(self, *args): pass
            def read(self, size): return json.dumps({"schema": 1, "upstream": "PeppiDev/sound3ds", "apiBase": "https://evil.example", "searchPath": "/search/tracks", "clientId": "a" * 32}).encode()
        class Opener:
            def open(self, request, timeout): return Response()
        with self.assertRaises(CompanionError):
            SoundCloudSearch(Opener()).search("ambient")

@unittest.skipUnless(os.name != "nt" and shutil.which("cc"), "Native C integration needs a POSIX C compiler")
class WiiIntegrationTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.directory = tempfile.TemporaryDirectory(prefix="soundcloud-link-")
        cls.binary = str(Path(cls.directory.name) / "wii-link")
        subprocess.run(["cc", "-std=c11", "-Wall", "-Wextra", "-Werror", "-DHN_HOST", "-pthread", str(ROOT / "wii/source/link.c"), str(ROOT / "wii/source/link_protocol.c"), "-o", cls.binary], check=True)

    @classmethod
    def tearDownClass(cls):
        cls.directory.cleanup()

    def setUp(self):
        self.server = subprocess.Popen([self.binary], env={**os.environ, "HN_BIND_IP": "127.0.0.1", "HN_PORT": "0", "HN_PAIR_CODE": "123456"}, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        self.connection = json.loads(self.server.stdout.readline())
        self.client = WiiClient()

    def tearDown(self):
        self.server.terminate()
        self.server.communicate(timeout=5)

    def test_pairing_search_metadata_selection_and_disconnect(self):
        status = self.client.connect("127.0.0.1", self.connection["port"], "123456")
        self.assertTrue(status["simulated"])
        result = self.client.send_tracks([{"title": "Océan bleu", "artist": "HN", "id": "1"}, {"title": "Wii", "artist": "HN", "id": "2"}])
        self.assertEqual(result["received"], 2)
        self.assertFalse(result["audio"])
        self.client.select(1)
        self.assertEqual(self.client.heartbeat()["selected"], 1)
        self.client.disconnect()
        with self.assertRaises(CompanionError):
            self.client.heartbeat()

    def test_wrong_code_and_second_client_are_rejected(self):
        with self.assertRaisesRegex(CompanionError, "incorrect"):
            self.client.connect("127.0.0.1", self.connection["port"], "000000")
        self.client.connect("127.0.0.1", self.connection["port"], "123456")
        other = WiiClient()
        with self.assertRaisesRegex(CompanionError, "déjà connectée"):
            other.connect("127.0.0.1", self.connection["port"], "123456")

    def test_fragmented_http_and_early_disconnect_do_not_break_server(self):
        address = ("127.0.0.1", self.connection["port"])
        with socket.create_connection(address, timeout=3) as connection:
            connection.sendall(b"GET /v1/stat")
            connection.sendall(b"us HTTP/1.1\r\nHost: localhost\r\n\r\n")
            response = b""
            while True:
                chunk = connection.recv(4096)
                if not chunk: break
                response += chunk
        self.assertTrue(response.startswith(b"HTTP/1.1 200"))
        with socket.create_connection(address, timeout=3) as connection:
            connection.sendall(b"GET /v1/status HTTP/1.1\r\nHost: localhost\r\n\r\n")
        self.client.connect("127.0.0.1", self.connection["port"], "123456")
        self.assertTrue(self.client.heartbeat()["connected"])

if __name__ == "__main__":
    unittest.main()

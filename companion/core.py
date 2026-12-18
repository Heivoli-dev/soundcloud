"""SoundCloud companion: public search and direct LAN pairing. No account tokens."""
from __future__ import annotations
import ipaddress
import json
import re
import ssl
import threading
import time
import urllib.error
import urllib.parse
import urllib.request

VERSION = "0.3.0"
CONFIG_URL = "https://raw.githubusercontent.com/Heivoli-dev/soundcloud/main/config/sound3ds.json"

class CompanionError(Exception):
    pass

class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None

def lan_address(ip: str, port: str | int) -> str:
    try:
        address = ipaddress.IPv4Address(ip.strip())
        number = int(port)
    except (ValueError, TypeError) as error:
        raise CompanionError("Saisis une adresse IPv4 et un port valides.") from error
    ranges = ("10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16", "169.254.0.0/16", "127.0.0.0/8")
    if not any(address in ipaddress.IPv4Network(item) for item in ranges) or not 1 <= number <= 65535:
        raise CompanionError("Utilise l’IP locale de la Wii et un port entre 1 et 65535.")
    return f"http://{address}:{number}"

def json_request(opener, request, timeout=4, max_bytes=1024 * 1024):
    try:
        with opener.open(request, timeout=timeout) as response:
            data = response.read(max_bytes + 1)
        if len(data) > max_bytes:
            raise CompanionError("La réponse reçue est trop grande.")
        return json.loads(data.decode("utf-8"))
    except urllib.error.HTTPError as error:
        messages = {401: "Connexion expirée : reconnecte l’application à la Wii.",
                    403: "Le code de connexion est incorrect.",
                    409: "Une application est déjà connectée. Appuie sur − sur la Wii pour recommencer.",
                    429: "Trop de tentatives. Patiente une minute."}
        raise CompanionError(messages.get(error.code, f"Le service répond HTTP {error.code}.")) from error
    except (urllib.error.URLError, TimeoutError, OSError) as error:
        raise CompanionError("Connexion impossible. Vérifie l’IP, le port et le réseau local.") from error
    except (UnicodeError, ValueError) as error:
        raise CompanionError("Le service a renvoyé une réponse inconnue.") from error

def bounded_text(value, size):
    value = str(value or "").replace("\n", " ").replace("\r", " ").replace("\t", " ")
    value = "".join(c for c in value if ord(c) >= 32 and ord(c) != 127)
    return value.encode("utf-8")[:size].decode("utf-8", errors="ignore")

class WiiClient:
    def __init__(self):
        # Pairing codes must never be sent to a configured HTTP proxy or redirected host.
        self.opener = urllib.request.build_opener(urllib.request.ProxyHandler({}), NoRedirect())
        self.base = ""
        self.session = ""
        self.simulated = False
        self._lock = threading.Lock()

    def _request(self, method, path, values=None, authenticated=True):
        with self._lock:
            base, session = self.base, self.session
        if not base or (authenticated and not session):
            raise CompanionError("Connecte d’abord la Wii.")
        headers = {"User-Agent": "SoundCloud-Companion/" + VERSION}
        if authenticated:
            headers["Authorization"] = "Bearer " + session
        data = urllib.parse.urlencode(values or {}).encode("ascii") if method == "POST" else None
        if data is not None:
            headers["Content-Type"] = "application/x-www-form-urlencoded"
        return json_request(self.opener, urllib.request.Request(base + path, data=data, headers=headers, method=method), max_bytes=8192)

    def connect(self, ip, port, code):
        if not re.fullmatch(r"\d{6}", str(code).strip()):
            raise CompanionError("Saisis les six chiffres affichés sur la Wii.")
        base = lan_address(ip, port)
        with self._lock:
            self.base, self.session = base, ""
        status = self._request("GET", "/v1/status", authenticated=False)
        if status.get("app") != "SoundCloud" or status.get("protocol") != 1:
            raise CompanionError("Cette adresse ne correspond pas à une Wii SoundCloud compatible.")
        result = self._request("POST", "/v1/pair", {"code": str(code).strip(), "name": "SoundCloud Companion"}, authenticated=False)
        if not result.get("connected") or not re.fullmatch(r"[a-f0-9]{32}", result.get("session", "")):
            raise CompanionError("La Wii n’a pas confirmé la connexion.")
        with self._lock:
            self.session = result["session"]
            self.simulated = bool(status.get("simulated"))
        return status

    def heartbeat(self):
        return self._request("GET", "/v1/session")

    def send_tracks(self, tracks):
        if len(tracks) > 3:
            raise CompanionError("Choisis au maximum trois titres pour cette version.")
        payload = {"count": str(len(tracks))}
        for index, track in enumerate(tracks):
            payload[f"title{index}"] = bounded_text(track.get("title"), 95) or "Sans titre"
            payload[f"artist{index}"] = bounded_text(track.get("artist"), 63)
            payload[f"id{index}"] = bounded_text(track.get("id"), 63)
        return self._request("POST", "/v1/library", payload)

    def select(self, index):
        return self._request("POST", "/v1/select", {"index": str(index)})

    def disconnect(self):
        try:
            if self.session:
                self._request("POST", "/v1/disconnect")
        finally:
            with self._lock:
                self.session = ""

class SoundCloudSearch:
    def __init__(self, opener=None):
        if opener is None:
            try:
                import certifi
                context = ssl.create_default_context(cafile=certifi.where())
            except ImportError:
                context = ssl.create_default_context()
            opener = urllib.request.build_opener(urllib.request.HTTPSHandler(context=context))
        self.opener = opener
        self._config = None
        self._expires = 0

    def search(self, query):
        query = query.strip()
        if not query or len(query) > 100:
            raise CompanionError("Saisis une recherche de 1 à 100 caractères.")
        if self._config is None or time.monotonic() > self._expires:
            config = json_request(self.opener, urllib.request.Request(CONFIG_URL), timeout=12, max_bytes=8192)
            if (config.get("schema") != 1 or config.get("upstream") != "PeppiDev/sound3ds" or
                config.get("apiBase") != "https://api-v2.soundcloud.com" or
                config.get("searchPath") != "/search/tracks" or
                not re.fullmatch(r"[A-Za-z0-9]{32}", config.get("clientId", ""))):
                raise CompanionError("La configuration SoundCloud n’est pas compatible.")
            self._config, self._expires = config, time.monotonic() + 3600
        url = "https://api-v2.soundcloud.com/search/tracks?" + urllib.parse.urlencode({"q": query, "limit": 20, "client_id": self._config["clientId"]})
        try:
            data = json_request(self.opener, urllib.request.Request(url), timeout=15)
        except CompanionError:
            self._expires = 0
            raise
        collection = data.get("collection")
        if not isinstance(collection, list):
            raise CompanionError("La réponse SoundCloud a changé de format.")
        return [{"id": str(track.get("urn") or track.get("id", "")),
                 "title": str(track.get("title") or "Sans titre"),
                 "artist": str((track.get("user") or {}).get("username") or "Artiste inconnu"),
                 "access": str(track.get("policy") or "UNKNOWN")} for track in collection[:20] if isinstance(track, dict)]

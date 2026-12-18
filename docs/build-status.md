# Compilation v0.3.0 — 18 décembre 2026

Exécutable Wii compilé avec devkitPPC r51 / GCC 16.2.0, libogc 3.2.1 et GRRLIB a426e6170cbd9a4a69851a705637d753a09f8294.

DOL : 1847168 octets. SHA-256 : `258be184f1e4e60ee6fabb69c325b954caf6a4208cab844b5a33abc3a6200691`. Point d’entrée : `0x80003f00`. Format et sections contrôlés par l’outil de préparation des versions.

Connexion par IP, port et code effectivement testée avec le binaire Wii dans Dolphin 2609b ; trois titres et artistes réels reçus et affichés après une recherche SoundCloud côté PC. Pas d’essai sur Wii réelle. Pas encore d’audio.

11 tests Node réussis, 6 tests Python réussis, assertions C du modèle et du protocole réussies. Les tests Python compilent et lancent le même serveur C en mode hôte, puis vérifient l’appairage, les erreurs, le transfert et la déconnexion.

Compagnon macOS Apple Silicon empaqueté avec Python 3.13, Tk 8.6 et PyInstaller 6.22.3. Configuration TLS certifi embarquée. Signature locale de développement vérifiée ; aucune notarisation payante.

# Compilation v0.2.0

18 décembre 2026. Compilation devkitPPC r51 / GCC 16.2.0, libogc 3.2.1, GRRLIB a426e6170cbd9a4a69851a705637d753a09f8294. Police Nunito embarquée.

DOL : 1790912 octets. SHA-256 : `f1d892186706fd95989abb217702c144abf3c8220bc3aa36cd1fe0d18e065175`. Point d’entrée : `0x80003f00`. Format et sections contrôlés par scripts/update-sd.mjs.

Nouvelle interface affichée dans Dolphin 2609b (Metal / macOS). Recherche distante vérifiée côté relais : 20 résultats pour ambient. Aucune lecture audio ni connexion réseau de la Wii. Pas de test sur Wii réelle.

11 tests Node réussis ; tests C du modèle réussis. Workflows GitHub et installateur SD PC préparés.

Chaîne installée localement dans work/wii-toolchain, sans modification de /opt/devkitpro. Paquets vérifiés avec les SHA-256 du catalogue devkitPro signé, récupérés dans l’archive publique de secours car le serveur officiel répondait 403.

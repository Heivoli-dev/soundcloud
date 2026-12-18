# Vérifications v0.3.0

- Application Wii : écran IP/port/code observé dans Dolphin 2609b.
- Moteur Python du compagnon : recherche réelle renvoyant vingt résultats SoundCloud.
- Connexion effective depuis le PC au serveur Wii dans Dolphin ; trois résultats reçus, visibles dans l’interface et état de session confirmé.
- Interface du compagnon macOS ouverte et inspectée ; paquet autonome construit localement.
- Six tests Python (dont serveur C réel), onze tests Node et assertions C du protocole et du modèle réussis.
- Les paquets Windows/macOS sont construits dans GitHub Actions lors de la publication d’un tag. La compilation Windows ne vaut pas essai manuel sur Windows.

Pas de test sur Wii réelle ni de lecture audio. Les anciennes preuves de compilation et de mise à jour v0.2 restent accessibles dans l’historique GitHub.

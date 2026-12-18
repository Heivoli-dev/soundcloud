# SoundCloud — Compagnon Wii

Application de bureau gratuite, powered by Heivoli Network. Aucun compte SoundCloud ni QR code demandé pour cette première version.

## Connexion

1. Lance SoundCloud v0.3 sur la Wii depuis le Homebrew Channel.
2. L’écran « Connecter votre ordinateur » affiche l’IP locale de la Wii, le port et un code à six chiffres. Il se rouvre avec le bouton **1** de la Wiimote.
3. Ouvre SoundCloud Companion sur le PC ou le Mac. Saisis ces trois valeurs et clique sur **Connecter**.
4. Recherche un titre sur le PC. Sélectionne jusqu’à trois résultats puis **Envoyer à la Wii**.
5. Les titres et artistes apparaissent dans le lecteur Wii.

La Wii et le PC doivent être sur le même réseau local. Le port Wii par défaut est **3211**. Pas de redirection de port sur le routeur. Le code est temporaire ; **−** sur l’écran de connexion Wii coupe l’appairage et génère un nouveau code. Le compagnon entretient la connexion ; elle expire après environ trente secondes sans nouvelles.

Cette version transfère les métadonnées et la sélection. **Elle ne lit ni ne transfère encore de musique.** La recherche depuis la Wiimote filtre les titres déjà reçus ; la recherche Internet se fait dans le compagnon.

## Installation

Les Releases GitHub proposent les paquets macOS et Windows lorsque leur compilation a réussi. Le paquet macOS produit localement est destiné à Apple Silicon. Le paquet Windows est construit sur GitHub ; sa compilation ne remplace pas un essai sur un vrai PC Windows.

Pour lancer depuis les sources, avec Python 3.11 ou plus et Tkinter :

```sh
python -m pip install -r companion/requirements.txt
python companion/app.py
```

Depuis le dossier companion sous Windows, le lanceur `Lancer SoundCloud.bat` ouvre aussi l’interface avec Python installé.

## Développement

```sh
python -m pip install -r companion/requirements-build.txt
python -m PyInstaller --windowed --name "SoundCloud Companion" companion/app.py
```

Le programme n’a pas besoin de Node.js. Il récupère la configuration publique vérifiée sur GitHub et interroge le service web SoundCloud expérimental. Les paramètres privés d’un compte et les sessions ne sont pas sauvegardés sur disque.

Le protocole local utilise HTTP, un code court, un jeton de session temporaire et un refus des connexions supplémentaires. Il sert à éviter les connexions accidentelles sur un réseau de confiance ; ce n’est pas un transport chiffré ni une protection contre quelqu’un qui observe le réseau. La session ne donne accès qu’à l’application, pas aux fichiers de la Wii.

Les délais, les tailles des requêtes, les champs et le nombre de titres sont bornés. Les requêtes incomplètes, les mauvais codes, les appels sans session et les doubles Content-Length sont rejetés. Aucun code téléchargé de Sound3DS n’est exécuté.

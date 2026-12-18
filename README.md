# SoundCloud powered by Heivoli Network

Prototype homebrew natif Wii, gratuit et expérimental. Projet indépendant, sans affiliation à SoundCloud ou Nintendo.

## v0.3 — compagnon PC par IP

- La Wii affiche son IP, le port **3211** et un code de connexion à six chiffres.
- Application compagnon native macOS/Windows : saisie IP + port + code, recherche SoundCloud publique puis envoi de trois titres maximum.
- Les titres et artistes reçus remplacent les démos dans le lecteur Wii. La sélection depuis le PC est disponible au niveau du protocole.
- Connexion réelle du moteur compagnon à l’application Wii dans Dolphin vérifiée ; trois vrais résultats SoundCloud reçus et affichés.
- Connexion au réseau dans un thread séparé ; l’interface reste active. Appairage, session temporaire, reconnexion et expiration.
- **Aucune lecture audio pour le moment.** Les pochettes sont encore des illustrations et le bouton lecture une simulation.

Voir [le guide du compagnon](companion/README.md). La connexion ne nécessite aucun QR code ni abonnement. Pas encore d’essai sur Wii réelle.

## Lancer le prototype

Télécharger `soundcloud-wii.zip` depuis les GitHub Releases quand une version est disponible. Extraire à la racine de la carte SD, puis lancer `apps/hn-sound/boot.dol` depuis le Homebrew Channel. Dolphin peut ouvrir directement `boot.dol`.

A : choisir ; + : filtrer les titres affichés ; **1 : connexion PC** ; **− : nouveau code** sur l’écran de connexion ; B : retour ; HOME : quitter. `<` efface un caractère. Aucun WAD ou installateur de chaîne n’est fourni.

## Relais gratuit sur son PC

Node.js 22 ou plus ; aucune dépendance npm.

```sh
cd relay
npm test
npm start
```

Par défaut : mode démo sur `http://127.0.0.1:3210`. Routes :

- `/v1/health` : état et mode actif ;
- `/v1/search?q=ambient` : recherche ;
- `/v1/updates?current=0.3.0` : dernière version stable publiée sur GitHub ;
- `/v1/playback/:id` : 501, lecture non implémentée.

Pour le connecteur expérimental gratuit :

```sh
HN_MODE=sound3ds node server.mjs
```

Le connecteur lit `config/sound3ds.json`, vérifié par le script de synchronisation. Pour récupérer automatiquement la configuration publiée sur GitHub sans redémarrer le relais :

```sh
HN_MODE=sound3ds HN_SOUND3DS_CONFIG_URL=https://raw.githubusercontent.com/Heivoli-dev/soundcloud/main/config/sound3ds.json node server.mjs
```

Cette configuration est mise en cache une heure. Aucun identifiant de compte, mot de passe ou jeton personnel n’est utilisé. La recherche dépend de l’API du site web, non officielle et sans garantie de disponibilité. Les restrictions d’accès des titres restent applicables. Aucun accès aux contenus privés, contournement Go+, récupération de compte ou téléchargement de musique.

Le mode `official` reste optionnel et demande ses propres variables `SC_CLIENT_ID` / `SC_CLIENT_SECRET`. Ne jamais les publier. Aucune souscription nécessaire pour développer le prototype et tester le mode expérimental.

Le relais Node reste un outil de développement local optionnel. Le compagnon PC réalise maintenant directement la recherche et se connecte au serveur local de la Wii. GitHub héberge le code, la configuration et les versions ; il n’héberge pas un serveur audio permanent. Le streaming reste à développer.

## Synchronisation Sound3DS sur GitHub

Le workflow `sound3ds-sync.yml` est prévu toutes les six heures et peut être lancé manuellement depuis Actions. Il inspecte une révision précise de `PeppiDev/sound3ds/source/network.c`, récupère l’identifiant public de départ, puis utilise au besoin la méthode de lecture des scripts publics du site décrite par Sound3DS. Aucun code JavaScript distant n’est exécuté.

Avant d’enregistrer la configuration, le script exige une recherche JSON réussie. En cas d’erreur ou de nouveau format inconnu, il échoue et conserve la dernière configuration. Il ne garantit pas de réparer automatiquement un changement d’API. Les erreurs sont visibles dans GitHub Actions.

```sh
node scripts/sync-sound3ds.mjs
```

## Mises à jour de l’application

Le workflow de compilation teste le code et génère un exécutable Wii. Un tag `vX.Y.Z` correspondant à `VERSION` dans `relay/updates.mjs` publie `boot.dol`, `update.json` et l’archive Homebrew Channel dans une Release. Le manifeste contient la version, la taille et SHA-256 du binaire.

Un premier installateur PC permet de mettre à jour une carte SD :

```sh
node scripts/update-sd.mjs /chemin/vers/la-carte-SD
```

Il vérifie la provenance HTTPS GitHub, la version, la taille, l’empreinte et la structure DOL avant remplacement ; il conserve `boot.dol.previous`. Ce script doit être lancé par l’utilisateur. La vérification et l’installation automatiques directement depuis l’interface Wii ne sont pas encore implémentées.

## Compiler

Installer devkitPro Wii et GRRLIB. Sur le poste de développement actuel, la chaîne est isolée dans le dossier `work/wii-toolchain` parent du projet :

```sh
sh build-wii.sh
```

Sur un autre poste, définir `DEVKITPRO` et `DEVKITPPC`, puis `make -C wii`. GitHub Actions utilise l’image officielle `devkitpro/devkitppc` et une révision fixée de GRRLIB. Les bibliothèques nécessaires sont déjà présentes dans cette image ; aucun téléchargement complet via pacman à chaque compilation.

Les tests :

```sh
node --test tests/*.test.mjs
python -m unittest discover -s tests -p 'test_companion.py' -v
cc -std=c11 -Wall -Wextra -Werror tests/model.c wii/source/model.c -o /tmp/model-test
/tmp/model-test
```

## Références et licences

Sound3DS : https://github.com/PeppiDev/sound3ds (MIT, PeppiDev). La couche réseau a servi de référence ; aucun composant 3DS n’est lié au binaire Wii. GRRLIB : https://github.com/GRRLIB/GRRLIB (MIT). Nunito : Google Fonts, SIL OFL. Notices et licences dans `docs/licenses/`.

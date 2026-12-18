# État de faisabilité — 18 décembre 2026

La v0.2 compile pour la Wii et s’affiche dans Dolphin. UI native GRRLIB, police Nunito, saisie locale par Wiimote. La console n’est pas encore reliée au réseau.

La recherche réelle via le relais expérimental a renvoyé 20 résultats pour « ambient ». Le client_id de départ dans Sound3DS répondait 401. Le script a récupéré un identifiant public à partir des ressources du site, puis vérifié une recherche avant d’enregistrer `config/sound3ds.json`.

La source Sound3DS inspectée est fixée dans la configuration par son SHA de commit et son empreinte de fichier. Il s’agit d’une API web non officielle, distincte de l’API publique documentée. La synchronisation automatique n’est pas une garantie de fonctionnement ou une autorisation du service. Le renouvellement des identifiants de compte, les titres privés, les restrictions Go+ et le téléchargement de musique sont hors du périmètre implémenté.

## Ce qui est encore à faire

- Client réseau Wii asynchrone, configuration du relais et appairage.
- Recherche distante dans l’interface et affichage des pochettes.
- Vérification des formats audio disponibles et de leurs restrictions, décodeur Wii et tampon borné.
- Contrôle mémoire et cadence sur Wii réelle.
- Mise à jour directement depuis la console : téléchargement vérifié, sauvegarde et reprise après coupure.
- Bannière native de chaîne Wii et son ; aucun WAD prêt à installer.

## Sources

https://github.com/PeppiDev/sound3ds
https://github.com/GRRLIB/GRRLIB
https://github.com/devkitPro/devkitppc-rules
https://developers.soundcloud.com/docs/api/register-app.html
https://docs.github.com/en/actions/writing-workflows/workflow-syntax-for-github-actions
https://docs.github.com/en/rest/releases/releases

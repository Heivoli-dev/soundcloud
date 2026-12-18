# Liaison locale Wii — PC, protocole 1

Wii : serveur HTTP IPv4 sur le port 3211. Adresse et code affichés dans l’interface. Le PC ouvre toutes les connexions ; aucune adresse du PC à saisir sur la Wii.

- GET /v1/status : identification de l’application, version, protocole, état, audio=false. Le code et le jeton ne sont jamais exposés ici.
- POST /v1/pair : formulaire URL-encodé code et name. Réponse JSON avec session temporaire. Cinq mauvais codes entraînent une pause d’une minute. Refus 409 si déjà appairé.
- GET /v1/session : maintien de connexion et état de sélection.
- POST /v1/library : count 0..3 puis title0/artist0/id0, etc. Les métadonnées sont validées avant de remplacer la bibliothèque.
- POST /v1/select : index dans la liste reçue.
- POST /v1/disconnect : fin de session et rotation du code.

Les quatre dernières routes exigent Authorization: Bearer SESSION. Heartbeat PC toutes les cinq secondes ; expiration après trente secondes. Session et code restent uniquement en mémoire. Le code court et le jeton ne prétendent pas apporter une confidentialité cryptographique : transport HTTP réservé à un réseau local de confiance. Pas de compte ou jeton SoundCloud personnel transmis, pas d’accès aux fichiers ni d’écriture de code sur la Wii.

Corps URL-encodés, Content-Length unique, 2 Kio d’en-têtes maximum, 8 Kio de corps maximum, aucune requête chunked. Requêtes incomplètes et champs de contrôle rejetés. Un thread réseau et une copie de l’état protégée par mutex isolent les entrées/sorties de la boucle graphique.

Le serveur C peut se compiler sur POSIX avec HN_HOST pour les tests. Ce mode est explicitement identifié par simulated=true ; il n’est pas inclus dans le binaire Wii.

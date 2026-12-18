# Faisabilité v0.3 — 18 décembre 2026

Le compagnon desktop effectue la recherche SoundCloud via la configuration publique synchronisée depuis les informations utilisées par Sound3DS. La recherche retourne vingt résultats. Il envoie jusqu’à trois métadonnées de titres au serveur local ouvert par l’application Wii.

Le flux a été vérifié avec l’exécutable Wii dans Dolphin 2609b : adresse IPv4 et code affichés, appairage par IP/port/code, puis réception et affichage de trois vrais résultats SoundCloud. Le serveur C a aussi été testé en compilation hôte POSIX avec le même protocole.

Un détail de compatibilité IOS/Dolphin a été corrigé : la création du socket utilise IPPROTO_IP (protocole par défaut) comme l’exemple officiel libogc, plutôt qu’un protocole TCP explicite.

Le compagnon est une application Python/Tk autonome une fois empaquetée avec PyInstaller ; aucun Node.js requis. Le paquet local macOS Apple Silicon a été ouvert et inspecté. Les paquets macOS et Windows sont également prévus dans GitHub Actions. Pas encore d’essai sur Wii réelle ou de contrôle manuel d’un paquet Windows.

La lecture audio, les pochettes réelles, la recherche Internet déclenchée depuis la Wiimote et la mise à jour directement depuis la console restent à développer. Les métadonnées reçues ne prouvent pas qu’un flux est disponible ou autorisé pour chaque piste. Aucune souscription nécessaire pour ce prototype expérimental ; la disponibilité dépend du service web non officiel.

Sources : https://github.com/devkitPro/libogc ; https://github.com/devkitPro/wii-examples ; https://github.com/PeppiDev/sound3ds ; https://docs.python.org/3/library/tkinter.html ; https://pyinstaller.org/en/stable/usage.html

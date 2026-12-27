<p align="center"><img src="docs/images/banner.svg" alt="Veilgram" width="100%"></p>

[English](README.md) · [Русский](README.ru.md) · [Українська](README.uk.md) · [Беларуская](README.be.md) · [Deutsch](README.de.md) · [Español](README.es.md) · **Français**

Veilgram est un client Telegram non officiel pour Windows : privé, rapide et à code ouvert. Il existe aussi une [version pour Android](https://github.com/Vladislav290/veilgram-android).

| Style Windows 11 | Style macOS, sombre |
| --- | --- |
| ![Style Windows 11](docs/images/screen-windows.png) | ![Style macOS, sombre](docs/images/screen-mac-dark.png) |
| **Style et thème** | **Style macOS, réglages** |
| ![Style et thème](docs/images/screen-material-settings.png) | ![Style macOS, réglages](docs/images/screen-mac-settings-dark.png) |

## Ce qu'il fait

**Confidentialité**
- Mode fantôme : pas de confirmation de lecture, pas d'« en ligne », pas d'« écrit », pas de vues de stories. Chaque point séparément
- Texte chiffré dans les discussions ordinaires : vous convenez d'une phrase et personne d'autre ne peut lire, [comment ça marche](docs/ENCRYPTION.md) (en anglais)
- Tor est intégré, avec obfs4, Snowflake et tes propres ponts. Tant qu'il est activé, l'application n'a pas d'autre sortie
- Un appareil inventé dans la liste des sessions : nom, système, langue, fuseau horaire
- Protection contre les bots de recherche : montre ce que voient les inconnus et le ferme en un clic
- Les données Exif et les coordonnées sont retirées des images avant l'envoi
- Les serveurs tiers (lecteurs, cartes, mini-applications, traducteurs) se désactivent un par un, avec une liste de sites autorisés
- Les fenêtres peuvent être masquées des captures, des enregistrements et du partage d'écran
- Pas de télémétrie

**Discussions**
- Les messages supprimés par les autres restent jusqu'à la fermeture de l'application
- Mots masqués : les messages qui les contiennent sont couverts, les expressions régulières marchent aussi
- Jusqu'à 10000 messages sélectionnés, transférés ou supprimés d'un coup
- Le superflu est masqué : cadeaux, badges Premium, stories, éléments de menu

**Assistant**
- Connecte Gemini, OpenAI, Claude, OpenRouter, un Ollama local ou n'importe quel serveur avec la même API
- Il cherche, lit, écrit, modifie et supprime des messages à ta demande, et demande avant chaque changement

**Extensions**
- Lance les fichiers `.plugin` d'exteraGram, sauf ceux qui modifient les écrans d'Android
- Fournies : réponse automatique, typographie, modèles de texte, rappels, liens propres

**Apparence**
- Trois styles : Windows 11, macOS et Material 3, chacun avec sa police, ses coins, ses interrupteurs et sa barre de titre
- Thèmes Lavande, Violette, AMOLED, Minuit et Coucher de soleil pour tous les styles
- Taille du texte, des coins des messages et de la liste des discussions

**Vitesse et batterie**
- Les fichiers commencent avec une, quatre ou huit connexions, les messages n'attendent pas les animations
- Économie d'énergie partielle et complète, en arrière-plan l'application cède le processeur

Tout est en haut des Paramètres, en sept langues, selon la langue de Telegram.

## Installation

Télécharge le zip depuis les [Releases](https://github.com/Vladislav290/veilgram-desktop/releases), décompresse-le où tu veux et lance `Veilgram.exe`. Les données restent à côté du programme, Telegram Desktop n'est pas touché. Windows 10 ou 11, x64. Les versions ne sont pas signées, SmartScreen demandera donc la première fois.

La compilation et la structure sont décrites dans la [version anglaise](README.md#build).

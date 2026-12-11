# Cahier des charges

## Application de pilotage domotique

**Projet :** Logiciel Domotique  
**Version :** 1.0  
**Auteurs :** GARNAUD Ewan et CASTEL--GICQUEL Lenny  
**Plateforme :** Windows  
**Date :** 11 décembre 2026

---

## 1. Présentation du projet

Le projet consiste à réaliser une application desktop permettant de superviser et piloter les équipements domotiques d’une maison simulée. L’application communique avec le simulateur **SimDom** par des échanges TCP et utilise une base de données **SQLite** pour conserver les équipements, les utilisateurs, les rôles, les états locaux et les paramètres de connexion.

L’application propose une interface graphique construite en HTML/CSS et intégrée à une application C avec WebView2.

## 2. Objectifs

Les objectifs du projet sont les suivants :

1. Fournir une interface unique pour piloter les équipements de la maison.
2. Permettre la connexion à un serveur SimDom via une adresse IPv4 et un port TCP.
3. Centraliser les informations des équipements dans une base locale SQLite.
4. Sécuriser l’accès à l’application grâce à des comptes utilisateurs et des rôles.
5. Envoyer les commandes réelles aux automatismes du simulateur.
6. Permettre le lancement de scénarios simulant la présence humaine.
7. Empêcher l’accès aux fonctions non autorisées selon le rôle de l’utilisateur.

## 3. Périmètre fonctionnel

### 3.1 Authentification

L’application doit :

- afficher un écran de connexion avec identifiant et mot de passe ;
- créer automatiquement le premier compte administrateur lorsqu’aucun utilisateur n’existe ;
- vérifier les identifiants dans la base SQLite ;
- conserver le mot de passe sous forme protégée par un sel aléatoire et un hash ;
- déconnecter l’utilisateur courant ;
- masquer les fonctionnalités non autorisées selon le rôle connecté.

### 3.2 Gestion des utilisateurs

Un administrateur doit pouvoir :

- consulter la liste des comptes ;
- ajouter un utilisateur ;
- modifier un identifiant, un mot de passe ou un rôle ;
- supprimer un utilisateur ;
- choisir entre les quatre rôles suivants : administrateur, utilisateur, utilisateur restreint et surveillance.

Les identifiants doivent être uniques, sans distinction entre majuscules et minuscules.

### 3.3 Rôles et droits d’accès

| Rôle | Serveur | Équipements | Scénarios | Caméras / mosaïque | Administration | Statistiques / manuel / à propos |
|---|---|---|---|---|---|---|
| Administrateur | Autorisé | Autorisé | Autorisé | Autorisé | Autorisé | Autorisé |
| Utilisateur | Autorisé | Autorisé | Interdit | Autorisé | Interdit | Autorisé |
| Utilisateur restreint | Autorisé | Autorisé | Interdit | Mosaïque uniquement | Interdit | Autorisé |
| Surveillance | Autorisé | Interdit | Interdit | Mosaïque uniquement | Interdit | Autorisé |

### 3.4 Connexion au serveur SimDom

L’application doit permettre :

- la saisie d’une adresse IPv4 ;
- la saisie d’un port TCP compris entre 1 et 65535 ;
- la vérification de la connexion avec un délai d’attente maximal ;
- l’enregistrement de l’adresse et du port dans la base locale ;
- l’affichage de l’état connecté ou non connecté ;
- l’utilisation des paramètres enregistrés lors des prochaines ouvertures.

### 3.5 Pilotage du bâtiment

L’application doit afficher les équipements présents dans la base locale :

- climatisations ;
- luminaires ;
- prises ;
- volets roulants.

Chaque équipement doit être identifiable par :

- sa description ;
- son emplacement ;
- son type ;
- son adresse IP d’automate ;
- son entrée automate ;
- son état ;
- son mode éventuel.

Les emplacements sont organisés autour de trois zones principales :

- extérieur ;
- rez-de-chaussée ;
- premier étage.

L’utilisateur autorisé doit pouvoir :

- filtrer les équipements par emplacement ;
- actualiser la liste depuis SQLite ;
- allumer ou éteindre les luminaires et les prises ;
- ouvrir ou fermer les volets roulants ;
- activer la climatisation ou le chauffage des climatiseurs ;
- éteindre un climatiseur ;
- recevoir une indication lorsque l’équipement est en panne ;
- empêcher une commande sur un équipement déclaré en panne ;
- mettre à jour l’état enregistré dans SQLite après l’envoi réussi de la commande.

### 3.6 Communication avec SimDom

Pour chaque commande, l’application doit :

1. vérifier les paramètres de l’action demandée ;
2. retrouver l’adresse IP et l’entrée automate associées à l’équipement ;
3. construire une trame compatible avec le protocole SimDom ;
4. ouvrir une nouvelle connexion TCP vers le serveur configuré ;
5. envoyer intégralement la trame au serveur ;
6. mettre à jour l’état local si l’envoi est réussi.

Le format de la trame contient :

- les quatre octets de l’adresse IPv4 de l’automate ;
- huit octets représentant l’entrée automate en valeurs binaires ;
- l’état marche ou arrêt ;
- pour une climatisation, le mode climatisation ou chauffage.

### 3.7 Gestion des scénarios

L’application doit proposer trois scénarios programmés :

1. **1 personne — Réveil et petit-déjeuner**
2. **2 personnes — Réveil décalé**
3. **3 personnes — Matin familial**

Un scénario doit :

- s’exécuter sur une durée de simulation d’une heure ;
- activer les luminaires aux heures indiquées ;
- éteindre les luminaires aux heures indiquées ;
- vérifier que les équipements nécessaires existent ;
- refuser l’exécution si un équipement est en panne ;
- permettre l’arrêt du scénario en cours ;
- afficher la progression, l’étape courante et la fin du scénario.

### 3.8 Fonctionnalités secondaires

L’application doit également fournir :

- un écran de configuration affichant l’état du serveur et ses paramètres ;
- un bouton permettant d’ouvrir le manuel utilisateur ;
- une page « À propos » indiquant la version et les auteurs ;
- une gestion graphique des fonctionnalités indisponibles ou non autorisées.

### 3.9 Limites du périmètre

Le simulateur SimDom ne fournit pas de caméras. Les fonctions suivantes sont donc déclarées indisponibles dans la version 1.0 :

- pilotage individuel des caméras ;
- affichage d’une mosaïque réelle de caméras.

Les cartes correspondantes restent présentes dans l’interface afin de respecter la navigation prévue, mais aucune diffusion vidéo ni télécommande de caméra n’est implémentée.

## 4. Contraintes techniques

- **Langage principal :** C.
- **Interface :** HTML5 et CSS3 intégrée via WebView2.
- **Base de données :** SQLite.
- **Communication :** sockets TCP Winsock.
- **Plateforme :** Windows.
- **Compilation :** CMake avec Visual Studio/MSYS2 selon l’environnement.
- **État de l’application :** application desktop autonome pour Windows.
- **Dépendance externe :** serveur SimDom démarré et joignable.
- **Sécurité des mots de passe :** sel de 16 octets et hash SHA-256 sur 32 octets.

## 5. Architecture générale

```text
Interface WebView
  HTML / CSS / JavaScript
          |
          | liaisons webview_bind
          v
Logique applicative C
  Authentification et rôles
  Pilotage des équipements
  Scénarios
  Connexion TCP
          |
          +-------------------------+
          |                         |
          v                         v
Base SQLite                    Serveur SimDom
Equipements, utilisateurs       Automatismes,
configuration locale           commandes TCP
```

## 6. Modèle de données

### 6.1 Localisations

Stocke les descriptions des pièces et emplacements avec une clé numérique unique.

### 6.2 Équipements

Quatre tables représentent les équipements :

- climatisations ;
- luminaires ;
- prises ;
- volets.

Chaque équipement comporte notamment :

- un identifiant ;
- une adresse IP d’automate ;
- une entrée automate sur huit bits ;
- un état parmi allumé, éteint ou en panne ;
- une description ;
- une localisation.

### 6.3 Utilisateurs

La table utilisateurs contient :

- l’identifiant ;
- le sel du mot de passe ;
- le hash du mot de passe ;
- le rôle autorisé.

### 6.4 Configuration serveur

La base conserve l’adresse IPv4 et le port TCP configurés pour SimDom.

## 7. Exigences ergonomiques

- L’interface doit être lisible sur un écran desktop standard.
- Les actions doivent être affichées sous forme de boutons explicites.
- L’état des équipements doit être visible directement sur chaque carte.
- Un équipement en panne doit être clairement signalé.
- Les erreurs de connexion, d’identification et d’envoi doivent être affichées à l’utilisateur.
- La déconnexion doit ramener l’utilisateur à l’écran d’identification.
- Les fonctions interdites doivent être désactivées et non utilisables.

## 8. Exigences de fiabilité

- Une adresse serveur invalide doit être rejetée avant la connexion.
- Un port hors plage doit être rejeté.
- Une commande ne doit pas être envoyée si aucun serveur n’est connecté.
- Une commande ne doit pas être envoyée à un équipement en panne.
- Une trame invalide ne doit pas être envoyée.
- Une perte de connexion doit remettre l’application dans l’état non connecté.
- Une mise à jour de la base locale ne doit pas avoir lieu après un échec d’envoi réseau.

## 9. Critères d’acceptation

Le projet est considéré comme fonctionnel lorsque les situations suivantes sont validées :

1. Au premier démarrage, l’application permet la création d’un compte administrateur.
2. Une connexion valide ouvre l’écran principal et applique les droits du rôle.
3. Une combinaison identifiant/mot de passe incorrecte est refusée.
4. Un administrateur peut ajouter, modifier et supprimer un compte.
5. Une adresse IPv4 et un port TCP valides permettent la connexion à SimDom.
6. Une adresse ou un port invalide produit un message d’erreur compréhensible.
7. Les équipements sont chargés depuis SQLite et peuvent être filtrés par emplacement.
8. Une commande d’allumage ou d’extinction peut être envoyée à un luminaire disponible.
9. Une climatisation peut passer en climatisation, chauffage ou arrêt.
10. Un volet peut être ouvert ou fermé.
11. Un équipement en panne ne peut pas recevoir de commande.
12. Chaque changement réussi met à jour l’état local de l’équipement.
13. Un utilisateur restreint ne peut pas accéder aux fonctions réservées à l’administrateur.
14. Le compte surveillance ne peut pas piloter les équipements.
15. Les trois scénarios peuvent démarrer, progresser et s’arrêter correctement.
16. L’application indique clairement que les caméras ne sont pas disponibles.
17. Le manuel utilisateur et la page À propos sont accessibles selon les droits.

## 10. Procédure de lancement

1. Démarrer SimDom.
2. Démarrer le serveur du simulateur.
3. Compiler le projet avec CMake :

```powershell
cmake --build build --target domotique
```

4. Exécuter :

```powershell
.\build\bin\domotique.exe
```

5. Créer le premier administrateur ou se connecter avec un compte existant.
6. Se connecter au serveur SimDom depuis le menu **Connexion au serveur**.
7. Accéder aux fonctions autorisées pour piloter les équipements ou lancer un scénario.

## 11. Livrables attendus

- Exécutable Windows `domotique.exe` ;
- code source C ;
- interface HTML/CSS/JavaScript ;
- script de création de la base SQLite ;
- protocole de communication avec SimDom ;
- manuel utilisateur ;
- cahier des charges ;
- documentation technique et procédure d’installation.

## 12. Évolutions possibles

Les évolutions suivantes ne faisaient pas partie du périmètre initial de la version 1.0 :

- ajout réel de caméras et de leur flux vidéo ;
- programmation horaire persistante des scénarios ;
- création et modification graphique de nouveaux scénarios ;
- tableaux de bord statistiques avancés ;
- historique détaillé des commandes ;
- notifications d’événements ou d’alarmes ;
- chiffrement renforcé des communications réseau ;
- authentification multi-utilisateur avec sessions persistantes ;
- version multi-platforme.

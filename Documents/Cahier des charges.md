# Cahier des charges

## 1. Objectifs

Les objectifs du projet sont les suivants :

1. Avoir une interface pour piloter les équipements de la maison.
2. Permettre la connexion à un serveur SimDom via une adresse ip et un port TCP.
3. Stocker les informations des équipements dans une base locale SQLite.
4. Sécuriser l’accès à l’application grâce à des comptes utilisateurs et des rôles.
5. Envoyer les commandes au simulateur.
6. Permettre le lancement de scénarios simulant la présence humaine.

## 2. Périmètre fonctionnel

### 2.1 Authentification

L’application doit :

- afficher un écran de connexion avec identifiant et mot de passe ;
- créer automatiquement le premier compte administrateur lorsqu’aucun utilisateur n’existe ;
- vérifier les identifiants dans la base SQLite ;
- conserver le mot de passe sous forme protégée par un sel aléatoire et un hash ;
- déconnecter l’utilisateur courant ;
- masquer les fonctionnalités non autorisées selon le rôle connecté.

### 2.2 Gestion des utilisateurs

Un administrateur doit pouvoir :

- consulter la liste des comptes ;
- ajouter un utilisateur ;
- modifier un identifiant, un mot de passe ou un rôle ;
- supprimer un utilisateur ;
- choisir entre les quatre rôles suivants : administrateur, utilisateur, utilisateur restreint et surveillance.

Les identifiants doivent être uniques, sans distinction entre majuscules et minuscules.

### 2.3 Rôles et droits d’accès

| Rôle | Serveur | Équipements | Scénarios | Caméras / mosaïque | Administration | Statistiques / manuel / à propos |
| --- | --- | --- | --- | --- | --- | --- |
| Administrateur | Autorisé | Autorisé | Autorisé | Autorisé | Autorisé | Autorisé |
| Utilisateur | Autorisé | Autorisé | Interdit | Autorisé | Interdit | Autorisé |
| Utilisateur restreint | Autorisé | Autorisé | Interdit | Mosaïque uniquement | Interdit | Autorisé |
| Surveillance | Autorisé | Interdit | Interdit | Mosaïque uniquement | Interdit | Autorisé |

### 2.4 Connexion au serveur SimDom

L’application doit permettre :

- la saisie d’une adresse IPv4 ;
- la saisie d’un port TCP compris entre 1 et 65535 ;
- la vérification de la connexion avec un délai d’attente maximal ;
- l’enregistrement de l’adresse et du port dans la base locale ;
- l’affichage de l’état connecté ou non connecté ;

### 2.5 Pilotage du bâtiment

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
- allumer ou éteindre les luminaires et les prises ;
- ouvrir ou fermer les volets roulants ;
- activer la climatisation ou le chauffage des climatiseurs ;
- éteindre un climatiseur ;
- recevoir une indication lorsque l’équipement est en panne ;
- empêcher une commande sur un équipement déclaré en panne ;

### 3.6 Communication avec SimDom

Pour chaque commande, l’application doit :

1. vérifier les paramètres de l’action demandée ;
2. retrouver l’adresse IP et l’entrée automate associées à l’équipement ;
3. construire une trame compatible avec le protocole SimDom ;
4. ouvrir une nouvelle connexion TCP vers le serveur configuré ;
5. envoyer intégralement la trame au serveur ;
6. mettre à jour l’état de l’app si l’envoi est réussi.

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

### 3.8 Fonctionnalités secondaires

L’application doit également fournir :

- un écran de configuration affichant l’état du serveur et ses paramètres ;
- un bouton permettant d’ouvrir le manuel utilisateur ;
- une page « À propos » indiquant la version et les auteurs ;

### 3.9 Limites du périmètre

Le simulateur SimDom ne fournit pas de caméras. Les fonctions suivantes sont donc déclarées indisponibles :

- pilotage individuel des caméras ;
- affichage d’une mosaïque réelle de caméras.

Les cartes correspondantes restent présentes dans l’interface afin de respecter la navigation prévue, mais aucune diffusion vidéo ni télécommande de caméra n’est implémentée.

## 4. Contraintes techniques

- **Langage principal :** C.
- **Interface :** HTML et CSS intégrée via WebView2.
- **Base de données :** SQLite.
- **Communication :** TCP Winsock.
- **Plateforme :** Windows.
- **Compilation :** CMake avec Visual Studio/MSYS2 selon l’environnement.
- **État de l’application :** application desktop autonome pour Windows.
- **Dépendance externe :** serveur SimDom démarré et joignable.
- **Sécurité des mots de passe :** sel de 16 octets et hash SHA-256 sur 32 octets.

## 7. Exigences ergonomiques

- Les actions doivent être affichées sous forme de boutons .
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

## 9. Critères de test (cahier des recettes)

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

## 12. Évolutions possibles

Les évolutions suivantes ne faisaient pas partie du périmètre initial de la version 1.0 :

- ajout réel de caméras et de leur flux vidéo ;
- création et modification graphique de nouveaux scénarios ;
- tableaux de bord statistiques avancés ;
- version multi-platforme. (actuellement compliqué sur mac)
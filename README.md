# Projet Domotique

Bonjour, voici notre projet d'application Domotique, réalisé par :
* **GARNAUD Ewan**
* **CASTEL--GICQUEL Lenny**

---

## Lancer l'application

Pour lancer notre application afin de gérer la domotique d'une maison, il faut d'abord lancer le simulateur SimDom, puis **lancer le serveur du simulateur**.

Ensuite pour lancer notre application, placez-vous dans le dossier contenant tout notre projet, puis tapez dans le terminal les commandes suivantes :

* `cmake --build build --target domotique` , pour **compiler** le programme, et générer un exécutable.
* `.\build\bin\domotique.exe` , pour **lancer** l'exécutable généré par CMake.

Une fois l'application lancée, il faudra choisir un **nom d'utilisateur** et un **mot de passe**.

(**Veillez à avoir CMake installé sur votre poste, sinon vous ne pourrez pas exécuter la première commande**)

---

## Se connecter au serveur

Lorsque vous êtes connecté à l'application, vous pouvez maintenant vous connecter au serveur pour communiquer avec lui.

En cliquant sur : **`Connexion au serveur`**, vous devez rentrer l'**IP** et le **port** du serveur.

> Vous pouvez retrouver ces informations sur le simulateur SimDom, une fois le serveur lancé, dans le **ruban du bas**.


---

### Pilotage du bâtiment

En vous rendant dans la page de pilotage du bâtiment, dans le menu déroulant vous trouverez les pièces de la maison suivantes :
* **Extérieur**
* **Premier étage**
* **Rez-de-chaussée**

Vous pouvez donc choisir les options suivantes selon les équipements :
* Eteindre / Allumer pour les **luminaires**.
* Ouvrir / Fermer les **volets**.
* Climatisation / Chauffage / Eteindre pour la **climatisation**.

Avec ces options, vous serez capables de modifier comme vous souhaitez chaque équipement de la maison.

---

### Gestion des scénarios

Dans cette page vous pouvez retrouver les scénarios qui sont déjà crée. Un scénario est tout simplement un programme que vous lancez, qui va simuler la présence humaine dans la maison.

---

### Pilotage des caméras / Mosaïque de caméras

Le simulateur SimDom ne possède pas de caméras, les options de pilotage des caméras et de la mosaïque des caméras sont donc indisponibles.

---

### Statistiques

Fonctionnalité à venir, vous pourrez suivre votre consommation d'électricité, les temps d'allumage des appareils, etc.

---

### Configuration de l'application

Sur cette page, vous pouvez retrouver les informations du serveur auquel vous êtes connecté (si vous êtes connecté),
Puis juste en dessous la gestion des utilisateurs. Vous pouvez donc :
* **Ajouter** un nouvel utilisateur. Pour cela rentrez un identifiant, un mot de passe, et **le rôle qui lui sera attribué**.
* **Modifier** un utilisateur déjà existant. Vous pouvez modifier son mot de passe, et son rôle.
* **Supprimer** un utilisateur qui existe déjà.

Dans le cadre du projet, voici le mot de passe des utilisateurs déjà existants :
* admin : admin
* user : user
* user_restreint : restreint
* surveillance : surveillance

---

### Manuel utilisateur

Lorsque que vous cliquez sur cette partie de notre application, cela vous ouvrira un fichier PDF du guide d'utilisateur, pour bien prendre en main notre logiciel.

---

### À propos

Dans cette page vous retrouverez la version actuelle de votre logicielle, puis une information sur les développeurs de cette application.

# Projet Domotique

Bonjour, voici notre projet d'application Domotique, réalisé par :
* **GARNAUD Ewan**
* **CASTEL--GICQUEL Lenny**

---

## Lancer l'application

Pour pouvoir lancer notre application pour gérer la domotique d'une maison, il faut d'abord lancer le simulateur SimDom, puis **lancer le serveur du simulateur**.

Ensuite vous pouvez lancer notre application en vous mettant dans le dossier contenant tout notre projet, puis tapez dans le terminal les commande suivantes :

* `cmake --build build --target domotique` , pour **compiler** le programme, et générer un exécutable.
* `.\build\bin\domotique.exe` , pour **lancer** l'exécutable généré par CMake.

Une fois l'application lancée, il faudra choisir un **nom d'utilisateur** et un **mot de passe**.

---

## Se connecter au serveur

Lorsque vous êtes connecté, vous pouvez maintenant vous connecter au serveur pour communiquer avec lui.

En cliquant sur : **`Connexion au serveur`**, vous devez rentrer l'**IP** et le **port** du serveur.

> Vous pouvez retrouver ces informations sur le simulateur SimDom, une fois le serveur lancé, dans le **ruban du bas**.

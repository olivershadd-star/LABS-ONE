@echo off
title LABS ONE pour Maschine+
set HOTE=maschine-plus.local
if not "%~1"=="" set HOTE=%~1
echo.
echo  LABS ONE pour Maschine+
echo.
where ssh >nul 2>nul
if errorlevel 1 (
    echo  Il manque le "Client OpenSSH" de Windows. Dis-le-moi avec une photo de cette fenetre.
    pause
    exit /b 1
)
if not exist "%~dp0labs-one\LabsOne" (
    echo  Decompresse d'abord le ZIP : clic droit, "Extraire tout", puis relance
    echo  INSTALLER.bat depuis le dossier obtenu.
    pause
    exit /b 1
)
echo  Baisse le volume de la Maschine+ et enregistre ton projet Maschine :
echo  LABS ONE va prendre sa place.
echo.
echo  Je cherche la Maschine+ sur le reseau...
ping -n 2 %HOTE% >nul 2>nul
if errorlevel 1 (
    echo.
    echo  Je ne la trouve pas au nom %HOTE%.
    echo  Regarde son adresse dans SETTINGS, page du reseau, par exemple 192.168.1.42
    set /p HOTE=" Adresse de la machine : "
)
echo.
echo  Mot de passe : celui que la machine a affiche en mettant SSH sur ON.
echo  Rien ne s'affiche pendant que tu le tapes, c'est normal. Puis Entree.
echo.
tar -cf - -C "%~dp0." labs-one | ssh -o StrictHostKeyChecking=accept-new root@%HOTE% "d=/ni; grep -q developer /etc/os-release && d=/data; rm -rf $d/labs-one-installation; mkdir -p $d/labs-one-installation && tar -xf - -C $d/labs-one-installation && sh $d/labs-one-installation/labs-one/labs-one.sh installer && rm -rf $d/labs-one-installation"
if errorlevel 1 goto erreur
echo.
echo  C'est fait. Pour revenir a Maschine : bouton FILE, "Revenir a Maschine",
echo  ou eteins et rallume la machine.
echo.
pause
exit /b 0
:erreur
echo.
echo  Ca n'a pas abouti. Fais une photo de cette fenetre.
echo  "Permission denied" veut dire que le mot de passe n'est pas le bon.
echo.
pause
exit /b 1

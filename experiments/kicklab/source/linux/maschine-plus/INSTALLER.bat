@echo off
title LABS ONE pour Maschine+
set HOTE=maschine-plus.local
if not "%~1"=="" set HOTE=%~1
echo.
echo  LABS ONE pour Maschine+
echo.
echo  La Maschine+ est allumee sur la cle USB de l'image developpeur,
echo  et branchee sur le meme reseau que ce PC.
echo.
ping -n 1 %HOTE% >nul 2>nul
if errorlevel 1 (
    echo  La machine ne repond pas au nom %HOTE%.
    echo  Son adresse est ecrite sur la page System de la demo NI, par exemple 192.168.1.42
    set /p HOTE=" Adresse de la machine : "
)
echo  Copie en cours...
ssh -o StrictHostKeyChecking=accept-new root@%HOTE% "rm -rf /data/labs-one-installation"
if errorlevel 1 goto erreur
scp -r "%~dp0labs-one" root@%HOTE%:/data/labs-one-installation
if errorlevel 1 goto erreur
ssh root@%HOTE% "sh /data/labs-one-installation/labs-one.sh installer"
if errorlevel 1 goto erreur
echo.
choice /c ON /m " Lancer LABS ONE a chaque allumage (O = oui, N = non)"
if errorlevel 2 goto fin
ssh root@%HOTE% "sh /data/labs-one-installation/labs-one.sh demarrage"
:fin
echo.
echo  C'est fini. Commence avec le volume bas.
pause
exit /b 0
:erreur
echo.
echo  L'installation n'a pas abouti. Fais une photo de cette fenetre.
pause
exit /b 1

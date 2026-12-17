@echo off
cd /d "%~dp0"
echo Commiteando y subiendo coro-robots...
if exist .git\index.lock del .git\index.lock
findstr /c:"firmware/Coro_plantasia_*/" .gitignore >nul || echo firmware/Coro_plantasia_*/>>.gitignore
git lfs install
git add -A
git status --short
git commit -m "Espresso: base con modulo de salidas enganchado a la bandeja, ranura en U, botonera y SEGUIMIENTO.md"
git push origin main
echo.
echo Si arriba no hay errores, ya esta en https://github.com/LeonardoDBarbaro/coro-robots
pause

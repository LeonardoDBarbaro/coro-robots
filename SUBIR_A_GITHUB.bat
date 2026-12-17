@echo off
cd /d "%~dp0"
echo Subiendo coro-robots a GitHub...
git lfs update --force
git remote remove origin 2>nul
git remote add origin https://github.com/LeonardoDBarbaro/coro-robots.git
git push -u origin main
echo.
echo Si arriba no hay errores, ya esta en https://github.com/LeonardoDBarbaro/coro-robots
pause

# Deepwild

Pikselowa gra survivalowa na Windows: crafting, jaskinie i lochy, bossowie, wioski, hodowla zwierząt, statki, pogoda i multiplayer (TCP, Steam i własny serwer 24/7).

![Deepwild](docs/deepwild_miniaturka_1920x1080.png)

## Pobierz
**[Deepwild.zip](Deepwild.zip)** – wypakuj i uruchom `Deepwild.exe`.

Gra sama sprawdza aktualizacje. Gdy wyjdzie nowa wersja, w menu głównym pojawi się przycisk **„Aktualizuj teraz”**.
Zapisy są w `%APPDATA%\Deepwild`, więc aktualizacja ich nie usuwa.

## Foldery
- `src/` – kod gry (C, rysowanie programowe, bez silnika)
- `update/` – pliki, z których gra pobiera aktualizacje (`version.txt`, `Deepwild.exe`, `DeepwildServer.exe`)
- `docs/` – instrukcje (multiplayer, serwer, Discord, nowości)

## Budowanie
```
python3 -m ziglang cc -target x86_64-windows-gnu -O2 -s win_main.c res.rc -o Deepwild.exe -lgdi32 -luser32 -lwinmm -lws2_32 -lwininet -lshell32 -lole32 -Wl,--subsystem,windows
python3 -m ziglang cc -target x86_64-windows-gnu -O2 -s -D_WIN32_WINNT=0x0601 server_main.c res.rc -o DeepwildServer.exe -lws2_32 -luser32 -Wl,--subsystem,console
```

# vision-observer

Read-only наблюдатель каналов `Local\VisionFrame`, `Local\VisionPoints` и сигнала полёта `Local\FlightSignal.v1`. Читает shared memory через N-API addon и отдаёт snapshots по WebSocket для [web-viewer](web-viewer/).

## Сборка native

Нужны Node.js, MSVC Build Tools и папка [vision](https://github.com/Defense-Tech-X/vision) рядом с этой: из неё берутся описания разделяемой памяти.

```powershell
.\scripts\build.ps1
```

## Запуск API

```powershell
npm start
```

По умолчанию слушает `0.0.0.0:8787`:

- `ws://<host>:8787/ws/frame`
- `ws://<host>:8787/ws/points`

Переменные окружения: `OBSERVER_WS_HOST`, `OBSERVER_WS_PORT`.

Без подключённого viewer крутит idle-heartbeat (poll раз в 100 ms, лог раз в секунду). С клиентом темп задаёт сообщение `ready` после рендера.

## Viewer

Отдельное приложение: [web-viewer/](web-viewer/) (nginx, порт `8788`).

Порядок стенда: host → client → observer → web-viewer.

## Запись видео полёта

```powershell
npm run record
```

Рекордер держит headless Chrome со страницей viewer (`http://127.0.0.1:8788/`) и пишет её в `media/<flightId>.mp4` (1920x1080, 25 fps) на каждый полёт calibrate: от сигнала старта в `Local\FlightSignal.v1` до сигнала конца плюс 2 с. Без сигнала конца запись останавливается через 180 с. Нужны Chrome и ffmpeg в PATH.

Пока рекордер работает, он и есть viewer: observer обслуживает одного клиента на канал, вкладка viewer в другом браузере выбивала бы его каждую секунду. Её нужно закрыть.

Переменные окружения: `OBSERVER_VIEWER_URL`, `OBSERVER_RECORD_DIR`, `OBSERVER_RECORD_FPS`, `OBSERVER_CHROME`.

## Структура

```
native/                     addon на C++: снимки разделяемой памяти только для чтения
  FrameSnapshotReader.*       последний кадр
  PointsSnapshotReader.*      последний массив точек
  FlightSignalReader.*        начало и конец полёта
  SnapshotStatus.hpp          исход чтения: ok, unchanged, busy, unavailable
  addon.cpp                   функции для Node.js
src/                        API
  main.js                     сборка: addon, две сессии, сервер
  ws-server.js                адреса /ws/frame и /ws/points
  frame-session.js            один клиент кадра: по `ready` отдаёт последний снимок
  points-session.js           то же для точек
  protocol/                   упаковка кадра и точек в двоичные сообщения
  config.js                   адрес, порт, частота опроса без клиента
recorder/                   запись видео: ждёт сигнала полёта, снимает страницу viewer через Chrome и ffmpeg
web-viewer/                 страница в браузере, свой README
scripts/build.ps1           сборка addon
```

Если кадр изменился, пока его копировали, копия отбрасывается и чтение повторяется, до 8 раз: искажённая картинка на экране хуже пропущенной.

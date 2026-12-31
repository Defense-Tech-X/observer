# observer web-viewer

Браузерная визуализация каналов `VisionFrame` и `VisionPoints`. Два независимых WebSocket-цикла: после рендера клиент шлёт `ready`, observer отвечает latest-snapshot или JSON-статусом.

## Запуск

Порядок на стенде:

1. `vision-host`
2. `vision-client`
3. observer (`npm start` в `observer/`, WS на `8787`)
4. web-viewer

```powershell
docker compose up -d --build
```

UI: http://127.0.0.1:8788

Адрес observer задаётся в [public/js/config.js](public/js/config.js):

```js
export const FRAME_WS_URL = 'ws://127.0.0.1:8787/ws/frame';
export const POINTS_WS_URL = 'ws://127.0.0.1:8787/ws/points';
```

Без Docker можно открыть `public/index.html` через любой static-сервер из каталога `public/` (нужен HTTP, не `file://`, из-за ES modules).

## Протокол

| Endpoint | Клиент → сервер | Сервер → клиент |
|----------|-----------------|-----------------|
| `/ws/frame` | text `ready` | binary `FRM1` или `{"status":"..."}` |
| `/ws/points` | text `ready` | binary `PTS1` или `{"status":"..."}` |

Циклы Frame и Points не синхронизируются между собой. На каждый `ready` observer читает один latest snapshot из shared memory.

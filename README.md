# Scene Narrator

A small Qt desktop screenplay editor with AI help: pick a scene, get a streamed summary from any
OpenAI-compatible LLM endpoint, and have it read aloud through a text-to-speech endpoint.
Built as practice for contributing GenAI features to a C++/Qt screenwriting app.

![Scene Narrator](docs/screenshot.png)

## Features
- **Scene navigator**: parses Fountain-style headings (`INT.`, `EXT.`, `INT./EXT.`, `I/E.`, forced
  `.HEADING`) into a live `QAbstractListModel` that updates as you type.
- **Streaming summaries**: `AiClient` posts to `/chat/completions` with `stream: true` and parses
  Server-Sent Events incrementally (`SseParser`), so text appears token by token. It retries
  429/5xx and network errors with exponential backoff and `Retry-After`, but never after tokens
  have arrived, and can be cancelled mid-stream.
- **Narration**: `TtsClient` calls `/audio/speech` and plays the MP3 with Qt Multimedia
  (`QMediaPlayer` + `QAudioOutput`), created lazily so the editor runs without an audio backend.
- **Any provider**: base URL, key and models are set in the app and saved with `QSettings`:
  OpenAI, OpenRouter, Gemini's OpenAI-compatible endpoint, or a local Ollama (default).

## Structure

| Path | Owner | What |
| --- | --- | --- |
| `src/sceneparser.*`, `src/scenemodel.*` | shared | Scene parsing and the QML list model |
| `src/sseparser.*`, `src/aiclient.*` | Harshul | Streaming LLM client, retries, cancellation |
| `src/ttsclient.*`, `qml/Main.qml` | Anmol | Text-to-speech playback and the QML interface |
| `tests/` | both | Qt Test suites, including a mock HTTP server for streaming and retries |

## Build

Requires Qt 6.4+ (Core, Network, Quick, QuickControls2, Multimedia, Test), CMake 3.21+, a C++17 compiler.

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/scene-narrator
```

On Windows or macOS, open `CMakeLists.txt` in Qt Creator, or install Qt with the online installer
and pass `-DCMAKE_PREFIX_PATH=<Qt>/6.x/<compiler>`.

Free local setup: install [Ollama](https://ollama.com), run `ollama pull llama3.2`, and keep the
default base URL `http://localhost:11434/v1`. For narration, point the base URL at a provider
with an OpenAI-compatible `/audio/speech` endpoint.

## Tests

```bash
cd build && QT_QPA_PLATFORM=offscreen ctest --output-on-failure
```

- `tst_sceneparser`: heading forms, scene bodies, model updates.
- `tst_sseparser`: events split across reads, CRLF, multi-line data, comments.
- `tst_aiclient`: against a local mock server: streamed deltas in order, retry on 503/429 then
  success, no retry on 401, giving up after the retry limit, and clean cancellation.

CI builds and tests on Ubuntu and Windows, and runs a headless smoke test that renders the window.

## Working agreement
Changes go through reviewed pull requests with green CI. AI coding tools (Claude Code, Cursor)
are welcome; the author must understand and test every line, especially memory and object
ownership in C++.

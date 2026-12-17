# Freefall on Omarchy

This Qt Quick client previews desktop commands. It follows the Omarchy theme,
window rounding and language, with English and French catalogs. It makes no
changes to Hyprland, model settings or global shortcuts.

## Run from the repository root

On Arch Linux or Omarchy install the build dependencies if missing.

```sh
omarchy pkg add base-devel cmake python qt6-base qt6-declarative qt6-svg
make omarchy-test
clients/omarchy/build/freefall-omarchy
```

Enter **next tab** and press Enter. The preview should show `press control+tab`.
Ctrl+Enter also previews. Escape stops the client or closes an idle window.
Install the launcher for the current user with
`cmake --install clients/omarchy/build --prefix "$HOME/.local"`.

- **Offline** runs upstream's English instant-command grammar with a simulated
  1280×720 display and centered pointer. It cannot inspect the desktop, send
  network requests or dispatch actions during preview. Voice input has its own
  provider selection. Python 3.11+ is required.
- **Sample screen** runs the Rust client with fake backends and a real local
  Freefall server. The configured provider may receive your text and sample data.
- **One window** requires a target name or `pid:1234`. On Wayland select the
  same window in the portal. The portal cannot verify which process you selected.
  Screen and accessibility data may reach the configured provider. The client
  never falls back to full-screen mode when a target is missing.

Both server modes enforce dry-run. Stopping the client disconnects it but
cannot retract any data already shared. Never put credentials into the request
field. The upstream Linux client takes task text on its command line.

## Test voice and launch an app

For the installed launcher, set up the optional speech runtime from the
repository root. On Omarchy, `libpulse` provides `parec` for microphone input.

```sh
omarchy pkg add libpulse uv
runtime="$HOME/.local/lib/freefall-omarchy/venv"
uv venv --python 3.12 "$runtime"
uv pip install --python "$runtime/bin/python" '.[local-stt]'
"$runtime/bin/freefall" speech-model install parakeet:v3
freefall-omarchy
```

1. Select **Offline** and **Parakeet v3 · On device** to use local speech
   recognition without an API key. Freefall detects the language automatically.
2. Press Ctrl+Space in the window, say “Open the terminal” and press
   Ctrl+Space again. Escape discards an active recording. Recordings that
   reach 30 seconds are discarded automatically.
3. Review or edit the transcript, then press Enter to preview the command.
4. Choose **Launch terminal** to open a terminal. Only terminal, browser,
   editor and files have launch buttons. Each uses the corresponding
   Omarchy launcher without arguments. Editing the request clears approval
   for the previous preview.

Freefall defaults to OpenAI gpt-4o-mini-transcribe. This requires
`OPENAI_API_KEY` in the app environment. **Send to OpenAI** or the second
Ctrl+Space sends the audio to OpenAI, even in **Offline** preview mode.
There is no automatic switch between providers. Canceling after submission
cannot recall audio already sent.

For a development build, set `FREEFALL_PYTHON` to the absolute path of the
speech runtime's Python interpreter. With `espeak-ng` and `ffmpeg` installed,
run `FREEFALL_PYTHON="$runtime/bin/python" clients/omarchy/bin/test-voice`
to exercise local transcription and a simulated launcher using synthetic speech.

## Build with the Linux client

Use the native Rust toolchain, clang, pkgconf and PipeWire development files.
For a project-scoped Rust build with mise, run `mise install rust@1.98.1`
and prefix the Rust make targets with `mise exec rust@1.98.1 --`.
The upstream macOS installer and x86-only AppImage are unnecessary.
Use two terminals at the repository root.

```sh
make omarchy-linux
uv venv --python 3.12
uv pip install .
.venv/bin/python -m freefall.cli serve --host 127.0.0.1 --provider fake:demo --decider local
```

```sh
PATH="$PWD/clients/target/release:$PATH" clients/omarchy/build/freefall-omarchy
```

After installing the Python dependencies, run `make omarchy-test-demo`
to test the Qt window through the native client and Python server. It uses
a private loopback port, simulated display and scripted model. No API key,
screen sharing or microphone is needed. For the launcher to find the Rust
client outside a development shell, install it with
`install -Dm755 clients/target/release/freefall-linux ~/.local/bin/freefall-linux`.
The server runs separately.

The scripted provider is for testing. The speech selector does not change the server's reasoning model.
For a real window, Wayland needs the ScreenCast portal and PipeWire. The
headless Linux client refuses Drive mode. The Omarchy preview does not enable
background input or global shortcuts. See [Linux client details](../README.md).

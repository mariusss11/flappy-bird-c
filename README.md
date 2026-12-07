# Piper

A desktop obstacle game written in C11 with raylib. Tap Space to guide a bird through moving pipe gaps. Each pair earns one point when the entire bird clears it. Collect gold coins inside the gaps. A shield absorbs one collision. An unprotected hit opens Flight Over.

[How to run Piper](RUN.md)

## Build and play

Supported desktop target: x86-64 Linux with X11 or XWayland and an OpenGL-capable graphics driver. On Ubuntu or Debian, install the build tools and desktop libraries:

```sh
sudo apt-get update
sudo apt-get install build-essential curl ca-certificates libx11-dev libgl1 libxrandr2 libxinerama1 libxcursor1 libxi6
```

From the repository root, run:

```sh
make
./build/piper
```

The first build downloads the official raylib 5.5 Linux archive, checks its SHA-256 digest and links its static library. Later builds work offline with the extracted dependency. All scenery, pipes, text and the bird are drawn with raylib primitives and its built-in font.

| Control | Effect |
|---|---|
| Space on the ready screen | Start with a flap |
| Space during flight | Flap once per press |
| P | Pause or resume |
| M on Ready | Switch between Classic and Expert |
| D on Ready | Select the UTC Daily challenge, then press Space to start |
| B in flight | Buy one shield for two coins |
| S while paused | Save the current flight and quit |
| L on Ready | Open the saved flight paused, then press P to fly |
| C on Flight Over | Continue with the same score, level and coin balance on a fresh stretch of pipes. The first continue is free and later continues cost three coins each. |
| R on Flight Over | Start a new run with zero points, zero coins and one free continue |
| Esc or window close | Save a new record and quit |

The program keeps the record in `best-score.txt` in the working directory. Missing, negative, overflowing or malformed scores load as zero. A successful save replaces the old file by renaming a completed temporary file. If writing fails, the game retains the record in memory and retries on restart or exit.

## Play with Docker

On this Linux machine, the native engine is available as the `default` Docker context. From the repository root, run:

```sh
docker --context default compose up --build
```

Open [Piper in your browser](http://127.0.0.1:6080/vnc.html?autoconnect=true&resize=scale), click inside the game to focus it, and press Space. The container runs the C/raylib executable on a virtual display. The browser forwards your key presses and displays the game. The first build downloads Debian packages and the checksum-verified x86-64 raylib library.

Press Esc inside the game to quit and save your score. The Compose volume `scores` keeps `/data/best-score.txt` between container runs. To play again, run `docker --context default compose up`. To remove the stopped container and retain the score, run `docker --context default compose down`.

For a headless check after building the image, run:

```sh
docker --context default compose run --rm --no-deps piper check
```

### Use the published image

Once v1.2.0 is published, with read access to the [GitHub package](https://github.com/mariusss11/flappy-bird-c/pkgs/container/flappy-bird-c), you can download the Linux amd64 image and play without building the source. For a private package, sign in to `ghcr.io` with your GitHub username and a classic personal access token with `read:packages` as the password.

```sh
docker --context default pull ghcr.io/mariusss11/flappy-bird-c:v1.2.0
docker --context default run --rm --init -p 127.0.0.1:6080:6080 \
  -v flappy-bird_scores:/data ghcr.io/mariusss11/flappy-bird-c:v1.2.0
```

Open the same browser link above. If the Compose version is running, quit it first to free port 6080.

### Build a release

Set `VERSION` to the release tag and update the versioned image references in this guide and RUN.md. Run `make release` to test the game and package the Linux binary, both guides, the raylib license and a SHA-256 checksum under `build/release-<version>/`. Run `make release-image` to build and test the local Docker image with the same version tag. Use `make release-image-archive` to also export a loadable Docker tar with that tag and its checksum.

Pushing the matching Git tag triggers **Publish game image**. You can also run the workflow manually on that tag. It publishes the version and full commit SHA to GHCR. Release archives must reference the exact version or an immutable digest. For the original v1.0.0 image, use `ghcr.io/mariusss11/flappy-bird-c@sha256:f78541f92a9560a39f8b6b85d1c664486dd41ff75f4e9cb8a78af5cbeeee825c`.

## Rules and implementation

Each cleared pipe earns one point. Collect coins from three consecutive gates to earn an extra coin. Clearing an uncollected coin or continuing after a crash breaks the streak. Spend two coins on a shield during flight, or keep three for a paid continue. A shield moves the bird to safety on contact and gives half a second of recovery.

Classic and Expert share the regular high score. Daily uses Expert rules, with one course per UTC date and a separate local record in `daily-YYYYMMDD.txt`. A continue generates a fresh section determined by the date and current score. Resuming a saved Daily run keeps its original date.

Pausing and pressing S writes the bird, pipes, moving-gate timing, random generator, wallet, streak and shield state to `saved-flight.bin`. Loading consumes the slot and opens the flight paused. Save again to stop for another day. Docker's score volume holds all three types of save data.

Every five points through score 20, pipes speed up and newly generated gaps narrow. A gap already on screen keeps its size.

| Mode | Speed, level 1 to 5 (pixels/second) | Gap, level 1 to 5 (pixels) |
|---|---:|---:|
| Classic | 195 to 255 | 144 to 120 |
| Expert | 225 to 285 | 120 to 96 |

Successive base gap centers differ by at most 104 pixels. From level 3, every fourth newly generated Expert or Daily gate oscillates 16 pixels above and below its base over three seconds. A gold marker on the cap identifies it. A flap sets upward velocity to 315 pixels/second. Gravity adds 1,000 pixels/second² downwards and falling speed caps at 430 pixels/second.

- **Game** owns the bird, pipe pool, phase, scores, time accumulator and pending actions. Functions receive a pointer to this heap-allocated state. Restart constructs the replacement before releasing the old state so an allocation failure leaves a usable retry screen.
- **Bird** contains a nested `Position` and vertical velocity. The simulation uses a 13-pixel-radius circular hitbox. Each step resolves contact before scoring, including contact at the corners of the pipes.
- **PipePool** owns a checked allocation of four `PipePair` structs and tracks capacity, count and random-generator state. Each pair holds an x coordinate, gap dimensions, coin position and collection and scoring flags. An off-screen pair moves four spacings forward, receives a new gap and resets both flags. The pool stays the same size throughout a flight.
- **Phase** selects Ready, Playing, Paused or Game Over. The input layer samples new key presses once per rendered frame. The simulation buffers a flap until the next 1/120-second update and consumes it once. Pause preserves the fractional time left until the next step. The renderer only reads the model.

## Solo contribution

| Member (Git name) | Module ownership | Verification performed on the project |
|---|---|---|
| mariusss11 | Flight and state transitions in game.c, pool and hitboxes in pipes.c, input and lifecycle in main.c, screens in view.c, records in record.c, build and tests | Desktop window checks, scripted flight through all levels, collision fixtures, restart stress test and sanitizer run |

This is a solo submission developed with Codex assistance. The test program runs against the same model used by the desktop game. The local issue tracker is in [docs/issues.md](docs/issues.md). View the branch merges and issue references with `git log --graph --oneline --all`.

## Test checklist and observed results

Run from the repository root. The test executable operates on temporary score files and leaves the player's record alone.

```sh
make test
make sanitize
```

| Case | Observed result |
|---|---|
| Start, flap, hold and fall | Ready stood still. A single press buffered across two half-steps generated one impulse. With no further press edges, gravity reversed the climb and terminal speed capped at 430. The window accepted Space to launch. |
| Four collision types | Separate upper pipe, lower pipe, floor and ceiling fixtures all entered Game Over once. Subsequent ticks left the bird frozen. The desktop game displayed Flight Over. |
| Clearance and scoring | With the back edge of a pipe exactly touching the bird's left edge, the score stayed zero. The next step awarded one point. Later steps awarded no extra point, and the collision fixtures awarded none. |
| Pool and recycling | 20,000 movement steps preserved four active pairs, 300-pixel spacing and the documented gap bounds. Recycled pairs cleared their scoring flags. |
| Difficulty and playability | A seeded flight reached 60 points in each mode using flap input alone. Every step checked the speed for its score, including all four transitions and 40 points beyond the cap. |
| Pause, resume and restart | Two paused desktop captures were pixel-identical. Model checks preserved position, velocity, pipes and the fractional timer across pause/resume. 400 restarts returned to Ready with fresh pipes and zeroed flight state. A restart after the 60-point flight restored level 1 and retained the record. |
| Coins and continues | Pickup awards one coin once. Game Over ignores flap input. The free continue preserves the wallet, paid continues deduct three coins, and a new flight resets the wallet. |
| Persistent record | Missing, empty, negative, overflowing and trailing-garbage files loaded as zero. A newly created game loaded the saved 60. A failing replacement cleaned up its temporary file and preserved the previous record. |
| Memory report | Linux x86-64, AddressSanitizer + UndefinedBehaviorSanitizer, leak detection enabled. All check groups completed with exit code 0. No leaks, invalid accesses or undefined behavior were reported for the tested model and persistence paths. |

Known limitations: the supported build targets Linux x86-64. Each launch reads the working directory's record, so launch from the same directory to keep it. Simultaneous game instances do not coordinate high-score writes. The sanitizer run covers project-owned simulation and persistence allocations. The desktop window was exercised separately.

## Six-minute solo demonstration

| Time | What to show |
|---|---|
| 0:00–1:00 | Launch the game, identify the score and best, press Space once and show the rise and fall. |
| 1:00–2:00 | Fly through a gap. Pause mid-flight, wait, then resume and show that the pipes continue from the same positions. |
| 2:00–3:00 | Hit a boundary or pipe. Read the final score, restart to Ready and take off again. Relaunch from the same directory to show the saved record. |
| 3:00–4:15 | Open game.c and explain why input is sampled once per frame and consumed on a fixed simulation step. Show the collision check before scoring. |
| 4:15–5:15 | Run the labelled automated checks with `make test`. Explain how the 60-point test flies through normal generated pipes and how the four pool entries recycle. |
| 5:15–6:00 | Run `make sanitize`, show the restart result, and display the issue tracker and Git branch history. |

# How to run Piper

## Play the v1.2.0 desktop archive

Extract the archive on an x86-64 Linux desktop with X11 or XWayland and OpenGL, then start Piper.

```sh
tar -xzf piper-v1.2.0-linux-amd64.tar.gz
cd piper-v1.2.0-linux-amd64
./piper
```

## Play the v1.2.0 Docker image

On an x86-64 Linux machine with Docker Engine running, open a terminal and run these commands from any directory. Once v1.2.0 is published, the first command downloads that release from GitHub Packages. If you have the Docker archive, use `docker --context default load -i piper-v1.2.0-docker.tar` in place of the pull command. For a locally built image, skip the pull.

```sh
docker --context default pull ghcr.io/mariusss11/flappy-bird-c:v1.2.0
docker --context default run --rm --init \
  -p 127.0.0.1:6080:6080 \
  -v flappy-bird_scores:/data \
  ghcr.io/mariusss11/flappy-bird-c:v1.2.0
```

Leave the terminal open, open the game link on the same computer, and click inside the game to give it keyboard focus. If Piper is already running on port 6080, you can go straight to the link. [Open Piper in your browser](http://127.0.0.1:6080/vnc.html?autoconnect=true&resize=scale)

| Key | What it does |
|---|---|
| **Space** | Start the flight. Tap again for each flap. |
| **P** | Pause or resume. |
| **M** on Ready | Switch between Classic and Expert. |
| **D** on Ready | Select today's UTC Daily challenge, then press Space to start. |
| **B** during flight | Spend two coins to arm a shield. It absorbs one hit. |
| **S** while paused | Save this flight and quit. There is one save slot. |
| **L** on Ready | Load the saved flight into Pause. Press P when ready to fly. |
| **C** on Flight Over | Keep the score and level and take off through fresh pipes. The first continue is free. Each later continue costs three coins. |
| **R** on Flight Over | Start a fresh run at zero. Press Space to take off. |
| **Esc** | Save a new high score and quit. |

To play again, repeat the `docker run` command above. The `flappy-bird_scores` volume keeps your high score, dated daily records and saved flight between runs.

Collect coins from three consecutive gates for a bonus coin. Clearing a gate with its coin still inside breaks the streak. In Expert and Daily, watch for the gold marks on moving gates starting with newly generated gates at level 3. The opening and its coin rise and fall together.

## Build and run your local changes with Docker Compose

Open a terminal in the project folder containing `compose.yaml`. With Docker Compose installed, run:

```sh
docker --context default compose up --build
```

Open the same browser link and use the controls above. Both Docker commands use port 6080, so quit an existing session before starting another. After playing, run `docker --context default compose down` from the project folder to remove the container and keep the score volume.

## Run directly on a Linux desktop

On x86-64 Ubuntu or Debian with X11 or XWayland, install the dependencies once:

```sh
sudo apt-get update
sudo apt-get install build-essential curl ca-certificates libx11-dev libgl1 libxrandr2 libxinerama1 libxcursor1 libxi6
```

From the project folder containing the `Makefile`, run:

```sh
make run
```

The first build downloads raylib. Piper opens in its own window. Press **Space** to start. Launch from the same working directory to keep `best-score.txt`, `daily-YYYYMMDD.txt` and `saved-flight.bin`. Loading consumes the save slot. To stop again, press S while paused.

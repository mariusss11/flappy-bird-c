# How to run Piper

## Play the published Docker image

On an x86-64 Linux machine with Docker Engine running, open a terminal and run these commands from any directory. The first command downloads the game from GitHub Packages.

```sh
docker --context default pull ghcr.io/mariusss11/flappy-bird-c:latest
docker --context default run --rm --init \
  -p 127.0.0.1:6080:6080 \
  -v flappy-bird_scores:/data \
  ghcr.io/mariusss11/flappy-bird-c:latest
```

Leave the terminal open, open the game link on the same computer, and click inside the game to give it keyboard focus. If Piper is already running on port 6080, you can go straight to the link. [Open Piper in your browser](http://127.0.0.1:6080/vnc.html?autoconnect=true&resize=scale)

| Key | What it does |
|---|---|
| **Space** | Start the flight. Tap again for each flap. |
| **P** | Pause or resume. |
| **Space** after game over | Return to Ready. Press Space again to take off. |
| **Esc** | Save a new high score and quit. |

To play again, repeat the `docker run` command above. The `flappy-bird_scores` volume keeps your record between runs.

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

The first build downloads raylib. Piper opens in its own window. Press **Space** to start. The native game saves its record to `best-score.txt` in the directory where you launched it.

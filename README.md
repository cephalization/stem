# stem

A multiplayer DAW for making music with friends, built for ideas and fun first.
Written in [Blood](https://blood-lang.org). macOS for now; early and experimental.

```sh
scripts/setup              # once: installs the pinned Blood toolchain
blood run                  # the app, alone with a starter loop
scripts/build              # every binary into build/
scripts/serve              # share a project on your Tailscale address
build/stem-app 100.x.y.z   # join it
```

Access is whoever can reach the server on your tailnet; there are no accounts.

More: [AGENTS.md](AGENTS.md) (how to work here), [architecture](docs/ARCHITECTURE.md),
[roadmap](docs/ROADMAP.md), [decisions](docs/DECISIONS.md), [Blood for pnpm users](docs/BLOOD.md).

# Blood for people who know pnpm

A short map from pnpm workspaces to the Blood toolchain as stem uses it. For the language
itself use `blood guide list`; for traps that have cost time here, see `AGENTS.md`.

## Layout

| pnpm / npm | Blood | In stem |
|---|---|---|
| `pnpm-workspace.yaml` | `workspace.blood` with a `members` list | root, lists every package |
| `package.json` | `package.blood` (`name`, `entry`, `src`, `deps`) | one per folder (`model/`, `engine/`, ...) |
| `pnpm-lock.yaml` | `package.lock` | root, committed |
| `node_modules/` | `.blood/pkgs/` (fetched sources, by hash) | git-ignored |
| `.nvmrc` | `.blood-version` (stem's own convention, read by `scripts/setup`) | the pinned toolchain |
| `workspace:*` dependency | `Dep { name: "stem.model" }` | resolved by name within the workspace |

A dependency from another Git repository is `Dep { name, source: .Git { url, rev, path } }`
(`blood pkg add github:owner/repo@SHA --path dir`). It did not work for PsychoScript, whose
manifest leans on its own workspace, so that one is copied into `third_party/psychoscript/`
and listed as a workspace member, like a vendored package in pnpm.

What has no pnpm equivalent:

- **Capabilities.** A dependency that touches the network, files or C code must be granted
  that on its `Dep` line (`caps: [.Net]`, `allow_ffi: true`), or the build refuses it.
- **Namespaces instead of imports.** Each file starts with `namespace stem.engine`, and every
  file in a package shares it. Other packages are called by full name (`stem.model.Project`).
- **The root is a package too.** The root `package.blood` is the desktop app, with sources in
  `app/`. That is why a bare `blood build` works at the root.

## Commands

| You would type | Blood |
|---|---|
| `pnpm install` | `blood pkg lock` (after any manifest change) |
| `tsc --noEmit` | `blood check` |
| `pnpm test` | `blood test` |
| `pnpm build` | `blood build` (the package's `entry`), or `blood build stem.server.main -o build/stem-server` for a named one |
| `pnpm start` | `blood run` |
| reading the docs | `blood guide list`, then `blood guide <topic>` |

At the workspace root, `check` and `test` cover every member, like `pnpm -r`. A manifest has
no `scripts`; stem keeps its equivalents in `scripts/` (`setup`, `check`, `build`, `serve`,
`preview`, `ios`), and those are what agents and people should run.

Do not pipe `blood` output (`blood test | tail` has hung shells here). The scripts log to
`build/logs/` for that reason.

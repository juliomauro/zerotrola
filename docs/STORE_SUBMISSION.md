# Publishing Zerotrola to the Cardputer Zero store

This is the checklist for submitting Zerotrola to the official store
(https://dev.cardputer.cc). The listing metadata lives in
[`app-builder.json`](../app-builder.json) (`store` section); the installable
package is the `.deb` built by CPack or by CI.

## What is already prepared

- **Store metadata** in `app-builder.json`:
  - `app_name` **Zerotrola**, `package_name`/`bin_name` **zerotrola**
  - `summary` (76 chars, under the 80 limit), long `description`
  - `categories` **["Media"]** (valid store enum)
  - `license` **MIT**, `source_repo`, `author` (display name **Julio Mauro**)
  - `share_code` **ZTRL** — 4 alphanumeric. Unique per store; if it is taken,
    pick another on the form.
  - `permissions` — all seven booleans `false` (no camera/mic/imu/network/etc.)
- **Icon**: `assets/images/zerotrola_store_256.png` — square 256×256 PNG.
- **Screenshots**: six 320×170 PNGs under `screenshot/` (home, now playing,
  playlists, library, settings, help).
- **CI**: `.github/workflows/build-deb.yml` cross-compiles the `.deb` on every
  push/PR (artifact) and attaches it to a GitHub Release when you push a `v*`
  tag.

## Build the package

Locally (macOS cross toolchain):

```bash
cmake --workflow --preset cp0-cross-package
# -> dist/Zerotrola_<version>_rev1_arm64.deb
```

Or let CI build it: push a tag and download the release asset.

```bash
git tag v0.3.2 && git push origin v0.3.2
```

## Submission channels

1. **Web portal** — https://dev.cardputer.cc. Sign in with GitHub, upload the
   `.deb`. The page parses it and runs a preliminary security report, so it will
   tell you about any package issue before you submit. There is also an edit form
   to update listing text / screenshots / icon later without a new version.
2. **CLI `czdev`** (from the CardputerZero/AppBuilder repo):
   ```bash
   ./czdev login                 # GitHub device-flow login
   ./czdev publish --deb dist/Zerotrola_0.3.2_rev1_arm64.deb
   ./czdev publish --meta-only   # update only the store listing
   ```

Either channel opens/merges a PR against the `CardputerZero/packages` repo.
Package names are first-come, first-served by GitHub login.

> **First release is not auto-merged.** For a brand-new app you must post a short
> video of Zerotrola running on a real device in the PR, and a maintainer merges
> it after watching. Later version updates merge automatically once validation
> passes.

## Package conformance

Checked against the store's actual validator
(`CardputerZero/packages` → `.github/scripts/validate-package-pr.sh`,
`install_path_policy.py`). The package now satisfies it:

| Item | Validator rule | Our package |
| --- | --- | --- |
| systemd service user | a bundled `*.service` under `*/systemd/system/` must not run as root (needs `User=<non-root>` or `DynamicUser=yes`) | **`DynamicUser=yes`** + `SupplementaryGroups=video input render audio` — passes |
| `.desktop` | **required** at `usr/share/APPLaunch/applications/*.desktop` | present |
| maintainer scripts | `postinst`/`prerm` are only scanned for dangerous patterns **if present**; not required | none shipped |
| executable path | `usr/bin/` is an allowed install root | `usr/bin/zerotrola` |
| architecture | `arm64` or `all` | `arm64` |
| Maintainer | must not be the template/M5Stack default | `Julio Mauro <…@users.noreply.github.com>` |
| shared-dir names | files under shared dirs must start with the package name | `APPLaunch/share/images/zerotrola*.png` |
| file size | no numeric limit in the validator | — |

The service is **optional autostart** and is disabled by default; the app is
normally launched by the APPLaunch launcher, which runs `/usr/bin/zerotrola` as
the logged-in user. The service user is configurable with
`-DAPP_SERVICE_USER=<login-user>` (empty = `DynamicUser=yes`).

## What only you can do

- The GitHub OAuth login (portal or `czdev`).
- Choosing/confirming the unique `share_code`.
- Recording the on-device demo video for the first-release PR.

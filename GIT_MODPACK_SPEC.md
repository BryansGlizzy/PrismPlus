# PrismPlus Standard Git Modpack Format (`prismpack.json`)

PrismPlus supports importing Minecraft modpacks directly from any Git repository (GitHub, GitLab, Codeberg, Gitea, self-hosted Git, or local Git repo) via **Add Instance → Git Repository**.

## Standard Manifest (`prismpack.json`)

Place a `prismpack.json` file at the root of your repository (or inside a subdirectory):

```json
{
  "formatVersion": 1,
  "name": "My Awesome Modpack",
  "version": "1.0.0",
  "summary": "A lightweight Fabric pack hosted on Git",
  "icon": "icon.png",
  "minecraft": "1.21.1",
  "loader": {
    "type": "fabric",
    "version": "0.16.9"
  },
  "overrides": "overrides",
  "mods": [
    {
      "path": "mods/sodium-fabric-0.6.0.jar",
      "url": "https://cdn.modrinth.com/data/AANobbMI/versions/.../sodium.jar",
      "sha256": "optional-hex-checksum"
    }
  ]
}
```

### Fields

| Field | Required | Description |
|---|---|---|
| `formatVersion` | No | Schema version (`1`). |
| `minecraft` | Yes (unless `archive` is set) | Minecraft version (e.g. `"1.21.1"`). |
| `loader` | No | Object with `type` (`fabric`, `neoforge`, `forge`, `quilt`, `liteloader`) and `version`. |
| `icon` | No | Relative path to an icon image (defaults to `icon.png` if present). |
| `overrides` | No | Relative folder copied into `.minecraft/` (defaults to `overrides`). |
| `mods` / `files` | No | Array of `{ path, url, sha256?, sha512?, sha1? }` downloaded into `.minecraft/`. |
| `archive` | No | Optional relative path to a `.mrpack` or `.zip` archive in the repo. |

## Zero-Config Auto-Detection

Even without `prismpack.json`, PrismPlus automatically detects:
1. Unpacked Modrinth repositories (`modrinth.index.json` + `overrides/`)
2. Unpacked CurseForge repositories (`manifest.json` + `overrides/`)
3. Exported Prism / MultiMC repositories (`instance.cfg` + `mmc-pack.json`)
4. A single `.mrpack` file at the repository root
5. Raw `mods/` and `config/` folders (with optional `mmc-pack.json`)

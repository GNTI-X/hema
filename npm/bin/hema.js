#!/usr/bin/env node
"use strict";

const { spawnSync } = require("child_process");
const fs = require("fs");
const path = require("path");

const args = process.argv.slice(2);

// Built-in helper: `hema init-skills [target_dir]` copies all 5 bundled SKILL.md guides
if (args[0] === "init-skills") {
  const destRoot = path.resolve(args[1] || "./skills");
  const srcCandidates = [
    path.resolve(__dirname, "..", "skills"),
    path.resolve(__dirname, "..", "..", "skill")
  ];
  const srcRoot = srcCandidates.find((p) => fs.existsSync(p));
  if (!srcRoot) {
    console.error("Could not locate bundled Hema skills directory.");
    process.exit(1);
  }
  fs.mkdirSync(destRoot, { recursive: true });
  for (const entry of fs.readdirSync(srcRoot, { withFileTypes: true })) {
    if (!entry.isDirectory()) continue;
    const sFile = path.join(srcRoot, entry.name, "SKILL.md");
    if (!fs.existsSync(sFile)) continue;
    const dDir = path.join(destRoot, entry.name);
    fs.mkdirSync(dDir, { recursive: true });
    fs.copyFileSync(sFile, path.join(dDir, "SKILL.md"));
    console.log(`Installed skill: ${path.join(dDir, "SKILL.md")}`);
  }
  process.exit(0);
}

// Built-in fallback helper: `hema setup` builds Hema natively for the current host
if (args[0] === "setup") {
  const installScript = path.resolve(__dirname, "..", "..", "scripts", "install.sh");
  if (fs.existsSync(installScript)) {
    const res = spawnSync("bash", [installScript], { stdio: "inherit" });
    process.exit(res.status === null ? 1 : res.status);
  }
  console.log(
    "To build Hema natively for your OS/glibc/architecture:\n\n" +
    "  git clone https://github.com/GNTI-X/hema.git\n" +
    "  cd hema\n" +
    "  ./scripts/install.sh\n\n" +
    "This compiles dist/hema against your system's exact glibc and libraries.\n" +
    "Docs: https://github.com/GNTI-X/hema#quickstart"
  );
  process.exit(0);
}

// Resolve native Hema binary:
// 1. Local source checkout (dist/hema)
// 2. Prebuilt platform optionalDependency (@gnti-x/hema-<platform>-<arch>)
// 3. Bundled native/hema inside this package
// 4. `hema` on PATH
let binPath = null;
let assetsDir = null;
let usedPrebuilt = false;

const binName = process.platform === "win32" ? "hema.exe" : "hema";
const localDist = path.resolve(__dirname, "..", "..", "dist", binName);
if (fs.existsSync(localDist)) {
  binPath = localDist;
  const localAssets = path.resolve(__dirname, "..", "..", "assets");
  if (fs.existsSync(localAssets)) assetsDir = localAssets;
}

if (!binPath) {
  const platPkg = `@gnti-x/hema-${process.platform}-${process.arch}`;
  try {
    const pkgJsonPath = require.resolve(`${platPkg}/package.json`);
    const pkgDir = path.dirname(pkgJsonPath);
    const platBin = path.join(pkgDir, "bin", binName);
    if (fs.existsSync(platBin)) {
      binPath = platBin;
      usedPrebuilt = true;
      const platAssets = path.join(pkgDir, "assets");
      if (fs.existsSync(platAssets)) assetsDir = platAssets;
    }
  } catch (_) {
    // Platform optionalDependency not installed; fall back below.
  }
}

if (!binPath) {
  const bundledBin = path.resolve(__dirname, "..", "native", binName);
  if (fs.existsSync(bundledBin)) {
    binPath = bundledBin;
    usedPrebuilt = true;
  } else {
    binPath = "hema";
  }
}

const env = { ...process.env };
if (assetsDir && !env.HEMA_ASSETS_DIR) {
  env.HEMA_ASSETS_DIR = assetsDir;
}

const res = spawnSync(binPath, args, { stdio: "inherit", env });
if (res.error) {
  console.error(
    `[hema] Could not execute native binary (${res.error.code}) for ${process.platform}-${process.arch}.\n` +
    "  - On Linux x64 (glibc 2.36+), reinstall with: npm install -g @gnti-x/hema\n" +
    "  - Or build natively from source: hema setup"
  );
  process.exit(1);
}
if (res.status === 127 && usedPrebuilt) {
  console.error(
    "\n[hema] The prebuilt binary failed to load on this environment (missing system library or incompatible glibc).\n" +
    "  - Debian/Ubuntu runtime libs: sudo apt-get install -y libcairo2 libpango-1.0-0 libpangocairo-1.0-0 libfontconfig1 librsvg2-2 libgdk-pixbuf-2.0-0\n" +
    "  - Or build natively for your exact OS/glibc: hema setup"
  );
}
process.exit(res.status === null ? 1 : res.status);

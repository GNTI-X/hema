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

// Resolve native Hema binary:
// 1. Local source checkout (dist/hema)
// 2. Prebuilt platform optionalDependency (@gnti-x/hema-<platform>-<arch>)
// 3. Bundled native/hema inside this package
// 4. `hema` on PATH
let binPath = null;
let assetsDir = null;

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
  } else {
    binPath = "hema";
  }
}

const env = { ...process.env };
if (assetsDir && !env.HEMA_ASSETS_DIR) {
  env.HEMA_ASSETS_DIR = assetsDir;
}

const res = spawnSync(binPath, args, { stdio: "inherit", env });
if (res.error && res.error.code === "ENOENT") {
  console.error(
    `Hema native binary not found for ${process.platform}-${process.arch}.\n` +
    "On Linux x64, reinstall with: npm install -g @gnti-x/hema\n" +
    "Or build from source: https://github.com/GNTI-X/hema#quickstart"
  );
  process.exit(1);
}
process.exit(res.status === null ? 1 : res.status);

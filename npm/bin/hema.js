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

// Resolve native Hema binary from platform package, local dist/hema, or PATH
const candidates = [
  path.resolve(__dirname, "..", "..", "dist", "hema"),
  path.resolve(__dirname, "..", "native", process.platform === "win32" ? "hema.exe" : "hema"),
  "hema"
];

let binPath = null;
for (const c of candidates) {
  if (c === "hema" || fs.existsSync(c)) {
    binPath = c;
    break;
  }
}

if (!binPath) {
  console.error("Hema native binary not found. Run scripts/install.sh or build with Blood: blood build app.main --release -o dist/hema");
  process.exit(1);
}

const res = spawnSync(binPath, args, { stdio: "inherit" });
process.exit(res.status === null ? 1 : res.status);

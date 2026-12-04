#!/usr/bin/env node
/** Fast offline dependency-graph admission checks. Runs before npm ci. */
import { readFileSync, existsSync } from "node:fs";

const pkg = JSON.parse(readFileSync("package.json", "utf8"));
const lock = JSON.parse(readFileSync("package-lock.json", "utf8"));
const packages = lock.packages || {};
const root = packages[""];
const errors = [];
const check = (condition, message) => { if (!condition) errors.push(message); };
const version = (name) => packages[`node_modules/${name}`]?.version ?? null;
const major = (name) => Number.parseInt(version(name)?.split(".")[0] ?? "", 10);

check(lock.lockfileVersion === 3, "Expected npm lockfile v3");
check(Boolean(root), "Missing lockfile root package");
if (root) {
  for (const group of ["dependencies", "devDependencies"]) {
    const declared = pkg[group] || {};
    const locked = root[group] || {};
    for (const [name, spec] of Object.entries(declared)) {
      check(locked[name] === spec, `${group} ${name}: manifest=${spec}, lock=${locked[name] ?? "MISSING"}`);
      check(Boolean(version(name)), `Missing lockfile package node_modules/${name}`);
    }
    for (const name of Object.keys(locked)) {
      check(Object.hasOwn(declared, name), `Unexpected ${group} lock root entry: ${name}`);
    }
  }
}
const solc = pkg.devDependencies?.solc;
if (solc) {
  check(version("solc") === solc, `Solidity compiler is not locked to ${solc}`);
  const config = readFileSync("hardhat.config.cjs", "utf8");
  const configured = /version:\s*['"]([0-9]+\.[0-9]+\.[0-9]+)['"]/.exec(config)?.[1];
  check(configured === solc, `Hardhat compiler ${configured ?? "MISSING"} != solc ${solc}`);
  check(config.includes(`if (solcVersion === '${solc}')`), "Offline solc override is stale");
}
const cap = major("@capacitor/core");
if (Number.isInteger(cap)) {
  for (const name of ["@capacitor/android", "@capacitor/cli", "@capacitor/app",
    "@capacitor/haptics", "@capacitor/keyboard", "@capacitor/splash-screen", "@capacitor/status-bar"]) {
    check(major(name) === cap, `Capacitor major mismatch: ${name}@${version(name)} != core@${cap}`);
  }
  if (cap >= 8) {
    for (const f of ["android/variables.gradle", "android/app/build.gradle",
      "android/gradle/wrapper/gradle-wrapper.properties", "android/gradlew"]) {
      check(existsSync(f), `Capacitor ${cap} native project file absent: ${f}`);
    }
  }
}
if (major("@vitejs/plugin-react") >= 6) {
  check(major("vite") >= 8, "React Vite plugin v6 requires Vite 8+");
}
if (major("motion") >= 14) {
  check(version("framer-motion") === version("motion"), "Motion and framer-motion differ");
}
if (errors.length) {
  for (const error of errors) console.error("[dependency-integrity] FAIL", error);
  process.exitCode = 1;
} else {
  console.log("[dependency-integrity] PASS", JSON.stringify({
    packageCount: Object.keys(packages).length,
    vite: version("vite"), reactPlugin: version("@vitejs/plugin-react"),
    motion: version("motion"), capacitor: version("@capacitor/core"),
    nodeTypes: version("@types/node"), solc: version("solc")
  }));
}

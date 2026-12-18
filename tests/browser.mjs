import assert from "node:assert/strict";
import { execFileSync } from "node:child_process";
import {
  readFileSync,
  openSync,
  closeSync,
  mkdtempSync,
  mkdirSync,
  writeFileSync,
  rmSync,
} from "node:fs";
import { tmpdir } from "node:os";
import { join, resolve } from "node:path";
import { defaults, encode, alphabet } from "../web/machine.mjs";

const dir = mkdtempSync(join(tmpdir(), "m3-"));
try {
  mkdirSync(join(dir, "presets"));
  for (const settings of [
    defaults(),
    {
      order: ["V", "IV", "II"],
      rings: [2, 11, 26],
      start: [0, 3, 4],
      pairs: ["AV", "BC", "ZM"],
    },
  ]) {
    const input = alphabet.repeat(40);
    const machine = { ...settings, pos: [...settings.start] };
    const run = (text) => [...text].map((c) => encode(machine, c)).join("");
    const output = run(input);
    const preset = {
      rotors: settings.order,
      ring_settings: settings.rings,
      start_positions: settings.start,
      plugboard: settings.pairs.map((p) => [...p]),
      reflector: "UKW-B",
    };
    writeFileSync(join(dir, "presets/test.enigma"), JSON.stringify(preset));
    const out = openSync(join(dir, "output"), "w");
    writeFileSync(join(dir, "input"), input);
    const source = openSync(join(dir, "input"), "r");
    execFileSync(resolve("enigma"), ["-p", "test"], {
      cwd: dir,
      stdio: [source, out, "inherit"],
      encoding: "utf8",
    });
    closeSync(source);
    closeSync(out);
    const native = readFileSync(join(dir, "output"), "utf8");
    assert.equal(native, output + "\n");
    machine.pos = [...settings.start];
    assert.equal(run(output), input);
  }
  console.log("Browser and native cipher tests passed.");
  for (const bad of [
    { rotors: ["I"] },
    { ring_settings: [1, 0, 1] },
    { plugboard: [[null, "A"]] },
  ]) {
    writeFileSync(join(dir, "presets/test.enigma"), JSON.stringify(bad));
    assert.throws(
      () =>
        execFileSync(resolve("enigma"), ["-p", "test", "-e", "AAAAA"], {
          cwd: dir,
          stdio: "ignore",
        }),
      { status: 1 },
    );
  }
} finally {
  rmSync(dir, { recursive: true });
}

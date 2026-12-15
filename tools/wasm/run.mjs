// run.mjs -- run a test built for wasm32-wasi under Node.js's WASI,
// preview1, the directory it is run in its root, "/" (tools/wasm/wasm.py,
// VERIFY-266). CMake runs each test as "node --no-warnings run.mjs TEST",
// the emulator toolchain.cmake names. wasi-libc resolves a relative path
// against "/", so a test's files land in the directory CTest runs it in,
// its build directory, and nowhere else. The program's exit status is the
// process's; a trap (abort(), unreachable code) is an exception, and Node
// stops with status 1.
import { readFile } from 'node:fs/promises';
import { WASI } from 'node:wasi';
import { argv, cwd, exit } from 'node:process';

const [, , program, ...args] = argv;
const wasi = new WASI({
  version: 'preview1',
  args: [program, ...args],
  env: {},
  preopens: { '/': cwd() },
  returnOnExit: true,
});
const module = await WebAssembly.compile(await readFile(program));
// Node 18's WASI has no getImportObject(): its imports given by hand.
const instance = await WebAssembly.instantiate(module, { wasi_snapshot_preview1: wasi.wasiImport });
exit(wasi.start(instance));

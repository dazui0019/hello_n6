const { spawnSync } = require('node:child_process')
const { createHash } = require('node:crypto')
const { existsSync, globSync, readFileSync, statSync, writeFileSync } = require('node:fs')
const { dirname, join } = require('node:path')

process.chdir(__dirname)
delete process.env.ELECTRON_RUN_AS_NODE

function run(executable, ...args) {
  const result = spawnSync(executable, args, { stdio: 'inherit' })
  if (result.error) throw result.error
  if (result.status !== 0) process.exit(result.status ?? 1)
}

if (['electron','@xterm/xterm','@xterm/addon-fit'].some(name=>!existsSync('node_modules/'+name+'/package.json'))) {
  const npm = process.env.npm_execpath || join(dirname(process.execPath), 'node_modules/npm/bin/npm-cli.js')
  run(process.execPath, npm, 'ci')
}

// 仅在源码、配置或依赖清单变化时重建。显式 build 始终执行完整检查。
const inputs = globSync(['desktop/**/*.ts', 'shared/**/*.{ts,json}', 'src/**/*', '*.json',
  'index.html', 'vite.config.mts', 'launch.cjs']).filter(path => statSync(path).isFile())
const hash = createHash('sha256')
for (const path of inputs.sort()) hash.update(path).update(readFileSync(path))
const digest = hash.digest('hex')
const stamp = 'dist/.build-hash'
const buildOnly = process.argv.includes('--build')
const outputs = [stamp, 'dist/index.html', 'out/desktop/main.js', 'out/desktop/preload.js']
if (buildOnly || !outputs.every(existsSync) || readFileSync(stamp, 'utf8') !== digest) {
  if (existsSync(stamp)) writeFileSync(stamp, '')
  run(process.execPath, require.resolve('typescript/bin/tsc'), '-p', 'tsconfig.desktop.json')
  run(process.execPath, require.resolve('vue-tsc/bin/vue-tsc.js'), '--noEmit')
  run(process.execPath, join(dirname(require.resolve('vite/package.json')), 'bin/vite.js'), 'build')
  writeFileSync(stamp, digest)
}

if (!buildOnly) run(require('electron'), __dirname)

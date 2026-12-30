import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { existsSync, lstatSync, mkdirSync, readFileSync, readdirSync } from 'node:fs';
import { resolve } from 'node:path';
import { validateSnapshot } from './site/src/snapshot.js';
import assert from 'node:assert/strict';

const git = (...args) => execFileSync('git', args, { encoding: 'utf8' }).trim();
const revision = git('rev-parse', 'HEAD');
const site = resolve('out/pages/site');
  const files = ['.nojekyll', 'api.json', 'bof3-logo.webp', 'calls.json', 'index.html', 'status.json'];
const assets = [];
const sha = data => createHash('sha256').update(data).digest('hex');
const read = name => readFileSync(`${site}/${name}`);
const branch = 'refs/heads/gh-pages';

function build() {
  const sources = ['config', 'include', 'src', 'tools/python/harness', 'tools/rust', 'pyproject.toml', 'uv.lock'];
  const digest = sha(git('ls-tree', revision, '--', ...sources));
  assert(!existsSync(site), `Use a fresh output directory: ${site}`);
  mkdirSync(site, { recursive: true });
  const image = `bof3-pages:${revision}`;
  execFileSync('docker', ['build', '-f', 'web/Dockerfile', '-t', image, '.'], { stdio: 'inherit' });
  const input = JSON.stringify([{ pages: { command: 'build', revision, public_inputs: digest, output: '/site' } }]);
  const stdout = execFileSync('docker', ['run', '--rm', '-i', '--network=none', '--read-only',
    '--user', `${process.getuid()}:${process.getgid()}`, '--cap-drop=ALL', '--security-opt=no-new-privileges',
    '--tmpfs', '/tmp:rw,noexec,nosuid,size=64m', '-v', `${site}:/site`, image], { input, encoding: 'utf8' });
  const results = JSON.parse(stdout);
  assert.equal(results.length, 1);
  assert.equal(results[0].status, 'ok', JSON.stringify(results[0].error ?? null));
  assert.equal(results[0].exit_code, 0);
}

function verify() {
  assert.deepEqual(readdirSync(site).sort(), [...files, 'assets'].sort());
  assert(lstatSync(`${site}/assets`).isDirectory());
  for (const asset of readdirSync(`${site}/assets`).sort()) {
    assert(/^index-[a-zA-Z0-9_-]+\.(css|js)$/.test(asset), asset);
    assets.push(`assets/${asset}`);
  }
  assert.equal(assets.length, 2);
  for (const file of [...files, ...assets]) {
    const stat = lstatSync(`${site}/${file}`);
    assert(stat.isFile() && stat.nlink === 1 && (file === '.nojekyll' ? !stat.size : stat.size > 0), file);
  }
  const status = JSON.parse(read('status.json'));
  assert.equal(status.revision, revision);
  const api = JSON.parse(read('api.json'));
  assert.equal(api.schema, 'bof3.api/v1');
  assert.equal(api.revision, revision);
  assert.equal(api.functions.length, status.counts.total);
  const calls = JSON.parse(read('calls.json'));
  assert.equal(calls.schema, 'bof3.calls/v1');
  assert.equal(calls.revision, revision);
  assert(Array.isArray(calls.edges) && calls.edges.length > 0);
  assert(Array.isArray(calls.unresolved) && calls.unresolved.length > 0);
  const seen = new Set();
  const totals = new Map(status.targets.map(t => [t.id, t.total]));
  for (const fn of api.functions) {
    assert.deepEqual(Object.keys(fn).sort(), ['address', 'instructions', 'name', 'reviewed', 'size', 'status', 'target']);
    assert(totals.get(fn.target) > 0 && Number.isSafeInteger(fn.address) && fn.address >= 0 && fn.address <= 0xffffffff);
    assert(typeof fn.name === 'string' && fn.name && !fn.name.includes('/'));
    const id = `${fn.target}@${fn.address}`;
    assert(!seen.has(id), id);
    seen.add(id);
    totals.set(fn.target, totals.get(fn.target) - 1);
  }
  validateSnapshot(status);
  const functionIds = new Set(api.functions.map(fn => `${fn.target}@${fn.address.toString(16).padStart(8, '0')}`));
  const edgeIds = new Set();
  for (const edge of calls.edges) {
    assert.deepEqual(Object.keys(edge).sort(), ['callee', 'caller', 'callsite']);
    assert(functionIds.has(edge.caller) && functionIds.has(edge.callee), `${edge.caller} -> ${edge.callee}`);
    assert(Number.isSafeInteger(edge.callsite) && edge.callsite > 0);
    assert(!edgeIds.has(`${edge.caller}->${edge.callee}@${edge.callsite}`), 'Duplicate call edge');
    edgeIds.add(`${edge.caller}->${edge.callee}@${edge.callsite}`);
  }
  const targetIds = new Set(status.targets.map(t => t.id));
  const unresolvedIds = new Set();
  for (const row of calls.unresolved) {
    const keys = Object.keys(row).sort();
    assert(keys.length === 2 || (keys.length === 3 && keys[2] === 'external'), `Unexpected unresolved keys: ${keys}`);
    assert(keys[0] === 'address' && keys[1] === 'caller', `Unexpected unresolved keys: ${keys}`);
    assert(functionIds.has(row.caller), row.caller);
    assert(Number.isSafeInteger(row.address) && row.address >= 0 && row.address <= 0xffffffff);
    if ('external' in row) {
      assert(targetIds.has(row.external), `Unknown external target ${row.external}`);
      assert(row.external !== row.caller.slice(0, row.caller.indexOf('@')), 'External target equals caller target');
    }
    assert(!unresolvedIds.has(`${row.caller}@${row.address}`), 'Duplicate unresolved call');
    unresolvedIds.add(`${row.caller}@${row.address}`);
  }
  const manifests = git('ls-tree', '-r', '--name-only', revision, '--', 'config/targets').split('\n')
    .filter(path => path.endsWith('/target.toml')).map(path => path.slice(15, -12));
  assert.deepEqual(status.targets.map(t => t.id).sort(), manifests.sort());
  for (const target of status.targets) {
    for (const span of target.binary.spans) assert(!('preview' in span), 'Private preview in public export');
  }
  const base = new URL('https://loopyd.github.io/bof3-decompilation/');
  const html = read('index.html').toString();
  const linked = new Set();
  for (const [, ref] of html.matchAll(/(?:src|href)="([^"]+)"/g)) {
    const url = new URL(ref, base);
    assert.equal(url.origin, base.origin);
    assert(url.pathname.startsWith(base.pathname), ref);
    const name = url.pathname.slice(base.pathname.length);
    assert(assets.includes(name) || name === 'bof3-logo.webp', ref);
    linked.add(name);
  }
  for (const name of assets) {
    assert(linked.has(name), name);
    assert(!/__TAURI_INTERNALS__|backend:8787|127\.0\.0\.1:5173|\/ipc\b/.test(read(name).toString()), name);
  }
  console.log(`Verified ${status.targets.length} targets for ${revision}`);
}

function publish() {
  const remote = git('ls-remote', 'origin', branch);
  const parent = remote.split('\t')[0];
  if (parent) git('fetch', '--no-tags', 'origin', branch);
  const blob = name => `100644 blob ${git('hash-object', '-w', '--', `${site}/${name}`)}\t${name.split('/').pop()}\n`;
  const makeTree = entries => execFileSync('git', ['mktree'], { input: entries.join(''), encoding: 'utf8' }).trim();
  const assetTree = makeTree(assets.map(blob));
  const tree = makeTree([...files.map(blob), `040000 tree ${assetTree}\tassets\n`]);
  assert.equal(git('ls-remote', 'origin', 'refs/heads/main').split('\t')[0], revision, 'Superseded main revision');
  if (parent && git('rev-parse', `${parent}^{tree}`) === tree) return;
  const commit = git('-c', 'user.name=github-actions[bot]', '-c', 'user.email=41898282+github-actions[bot]@users.noreply.github.com',
    'commit-tree', tree, ...(parent ? ['-p', parent] : []), '-m', `Publish decompilation status for ${revision}`);
  git('push', 'origin', `${commit}:${branch}`);
  assert.equal(git('ls-remote', 'origin', branch).split('\t')[0], commit);
}

const action = process.argv[2];
assert(['build', 'verify', 'publish'].includes(action));
if (process.env.GITHUB_ACTIONS) {
  assert.equal(process.env.GITHUB_REF, 'refs/heads/main');
  assert.equal(process.env.GITHUB_SHA, revision);
}
if (action === 'build') build();
verify();
if (action === 'publish') publish();

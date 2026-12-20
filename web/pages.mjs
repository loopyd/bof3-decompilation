import { execFileSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { existsSync, lstatSync, mkdirSync, readFileSync, readdirSync } from 'node:fs';
import { resolve } from 'node:path';
import { createRequire } from 'node:module';
import assert from 'node:assert/strict';

const git = (...args) => execFileSync('git', args, { encoding: 'utf8' }).trim();
const revision = git('rev-parse', 'HEAD');
const site = resolve('out/pages/site');
const files = ['.nojekyll', 'api.json', 'app.js', 'binary-map.js', 'bof3-logo.webp', 'index.html', 'status.json', 'style.css'];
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
  assert.equal(results[0].status, 'ok', results[0].stderr);
  assert.equal(results[0].exit_code, 0);
}

function verify() {
  assert.deepEqual(readdirSync(site).sort(), files);
  for (const file of files) {
    const stat = lstatSync(`${site}/${file}`);
    assert(stat.isFile() && stat.nlink === 1 && (file === '.nojekyll' ? !stat.size : stat.size > 0), file);
  }
  const status = JSON.parse(read('status.json'));
  assert.equal(status.revision, revision);
  const api = JSON.parse(read('api.json'));
  assert.equal(api.schema, 'bof3.api/v1');
  assert.equal(api.revision, revision);
  assert.equal(api.functions.length, status.counts.total);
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
  createRequire(import.meta.url)('./app.js').validateSnapshot(status);
  const manifests = git('ls-tree', '-r', '--name-only', revision, '--', 'config/targets').split('\n')
    .filter(path => path.endsWith('/target.toml')).map(path => path.slice(15, -12));
  assert.deepEqual(status.targets.map(t => t.id).sort(), manifests.sort());
  for (const target of status.targets) {
    for (const span of target.binary.spans) assert(!('preview' in span), 'Private preview in public export');
  }
  const base = new URL('https://loopyd.github.io/bof3-decompilation/');
  const html = read('index.html').toString();
  for (const [, ref] of html.matchAll(/(?:src|href)="([^"]+)"/g)) {
    const url = new URL(ref, base);
    if (url.origin !== base.origin) continue;
    assert(url.pathname.startsWith(base.pathname), ref);
    const name = url.pathname.slice(base.pathname.length);
    assert(files.includes(name), ref);
    if (name !== 'status.json') assert.equal(url.searchParams.get('v'), sha(read(name)).slice(0, 16));
  }
  console.log(`Verified ${status.targets.length} targets for ${revision}`);
}

function publish() {
  const remote = git('ls-remote', 'origin', branch);
  const parent = remote.split('\t')[0];
  if (parent) git('fetch', '--no-tags', 'origin', branch);
  const entries = files.map(name => `100644 blob ${git('hash-object', '-w', '--', `${site}/${name}`)}\t${name}\n`);
  const tree = execFileSync('git', ['mktree'], { input: entries.join(''), encoding: 'utf8' }).trim();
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

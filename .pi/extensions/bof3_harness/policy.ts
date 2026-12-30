import type { ExtensionAPI, ExtensionContext, ToolCallEvent } from "@earendil-works/pi-coding-agent";
import { createHash } from "node:crypto";
import { lstatSync, readFileSync } from "node:fs";
import { dirname, relative, resolve } from "node:path";

export interface AgentPolicy {
  agents: ReadonlySet<string>;
  check(agent: string, event: ToolCallEvent, ctx: ExtensionContext): string | undefined;
}

const privateInput = /(?:^|[\s'"/])(?:\.pi\/(?:agents|skills|sessions|extensions)|\.agents\/skills|tools\/python\/harness|toolchains|out\/binaries|bin\/harness)(?=\/|[\s'";|&]|$)|\b(?:SKILL|AGENTS)\.md\b|\b(?:from|import)\s+harness\b/;
const discovery = /(?:^|[;&|\n])\s*(?:cd|ls|find|tree|git|rg|grep|which|env)(?:\s|$)/;
const script = /^python3 (?:-B )?\.agents\/skills\/bof3-(?:lift-loop\/scripts\/(?:lift-preflight|lane-brief|psyco)|re\/scripts\/function-brief|naming\/scripts\/naming-lane|macros\/scripts\/macro-(?:coverage|preflight)|combiner\/scripts\/combiner-validate)\.py /;

function deny(reason: string) {
  return `[lift-policy] ${reason}`;
}

function checkShell(command: string, writer: boolean) {
  const [header, ...body] = command.trim().split("\n");
  if (script.test(header)) {
    const delimiter = header.match(/<<\s*'(\w+)'$/)?.[1];
    const args = header.replace(script, "").replace(/<<\s*'\w+'$/, "");
    if (/\s--help\b|[<>|;&`$]/.test(args) || args.startsWith("--help") || privateInput.test(args)) {
      return deny("Run the assigned script directly without help, pipes or redirection.");
    }
    if (delimiter ? body.indexOf(delimiter) !== body.length - 1 || !body.length : body.length) {
      return deny("Use one command and a quoted heredoc ending at its terminator.");
    }
    return;
  }
  if (privateInput.test(command)) return deny("Use bof3_harness and the assigned evidence, not shell inspection.");
  if (writer) {
    if (/\bgit\b[^;|&\n]*\b(?:status|push)\b/.test(command)) return deny("No Git status or push. Use authorized delivery checks.");
  } else if (discovery.test(command)) {
    return deny("No discovery or Git. Use the assigned packet and named source files.");
  }
}

const liftBoundary: AgentPolicy = {
  agents: new Set([
    "bof3-lifter", "bof3-namer", "bof3-macro", "bof3-cleaner", "bof3-reviewer", "bof3-writer",
  ]),
  check(agent, event, ctx) {
    const writer = agent === "bof3-writer";
    const input = event.input as Record<string, unknown>;
    switch (event.toolName) {
      case "bof3_harness": {
        const requests = Array.isArray(input.batch) ? input.batch : [{ [String(input.action)]: input.args }];
        if (requests.some(request => Object.keys(request ?? {}).some(key => key.startsWith('pi ')))) return deny('Session queries require an authorized performance or parent scope.');
        if (agent === "bof3-lifter" && requests.some(request => request?.["lift sweep"])) return deny("Use the packet's lift family action for pinned probes.");
        if (requests.some(request => request?.context?.section)) return deny("Use the supplied role prefill, not instruction refills.");
        return;
      }
      case "bash":
        return checkShell(String(input.command), writer);
      case "ctx_execute":
        return checkShell(String(input.code), writer);
      case "ctx_search":
        if (privateInput.test(JSON.stringify(input))) return deny("Instruction discovery is outside the lane.");
        return;
      case "grep":
      case "read":
      case "edit":
      case "write": {
        const path = relative(ctx.cwd, resolve(ctx.cwd, String(input.path ?? ".")));
        if (!path || path.startsWith("..") || privateInput.test(path)) return deny("Outside lane scope. Use named source files only.");
      }
    }
    return undefined;
  },
};

type Fields = Record<string, unknown>;

function only(args: Fields, ...keys: string[]) {
  return Object.keys(args).every(key => keys.includes(key));
}

function specialistBoundary(pi: ExtensionAPI): AgentPolicy {
  let selector = "";
  let target = "";
  let naming = false;
  const symbols = new Map<string, string>();
  const sectionSources = new Set<string>();
  const sectionSymbols = new Map<string, string>();
  const inventory = new Set<string>();
  let nextOffset: number | undefined;
  let generation: string | undefined;
  let validations = 0;
  let preview = false;
  let requested = false;
  let ready = false;
  let report: string | undefined;
  let freshSource: string | undefined;
  let bindingPin: string | undefined;
  let reviewedRename: {old: string; new: string} | undefined;
  let refreshAfterRename = false;
  const sources = new Set<string>();
  const reads = new Set<string>();
  const receipts = new Set<string>();
  let enabled: string[] = [];

  pi.on("before_agent_start", event => {
    if (selector || event.messageType !== "user") return;
    const agent = /^\s*<active_agent name="bof3-(macro|namer)"\s*\/>/.exec(event.systemPrompt)?.[1];
    if (!agent) return;
    naming = agent === "namer";
    const tag = naming ? /^BOF3_NAMING_(PREVIEW|LIVE) ([\w.-]+(?:\/[\w.-]+)*@[a-f0-9]{8})$/im
                       : /^BOF3_MACRO_(PREVIEW|FRESH) ([\w.-]+(?:\/[\w.-]+)*@[a-f0-9]{8})$/im;
    const match = tag.exec(event.prompt);
    if (!match) return;
    preview = match[1].toUpperCase() === "PREVIEW";
    selector = match[2];
    target = selector.split("@")[0];
    inventory.add(selector);
    report = /Retain report at (out\/lift-batches\/[\w-]+\.md)\./.exec(event.prompt)?.[1];
    enabled = pi.getActiveTools();
    pi.setActiveTools(enabled.filter(name => name === 'bof3_harness' || (!preview && ['read','edit',...(naming ? [] : ['write'])].includes(name))));
  });

  pi.on("tool_result", event => {
    if (!requested || event.toolName !== "bof3_harness" || event.isError) return;
    const result = (event.details as {output?: {result?: Fields}[]})?.output?.[0]?.result;
    const args = (event.input as {args?: Fields} | undefined)?.args;
    if (preview) {
      if (naming && !generation && result?.truncated === false && typeof result.generation === 'string' && /^[a-f0-9]{64}$/.test(result.generation)) generation = result.generation;
      return;
    }
    if (!naming && bindingPin && args?.command === 'bind' && result?.passed === true && result.applied === true && result.selector === selector && result.generation === bindingPin) bindingPin = undefined;
    if (ready && args?.command !== "packet") {
      if (args?.command === "check" && typeof args.output === "string" && result?.passed === true) receipts.add(args.output);
      if (!naming || args?.command !== "rename") return;
      if (args.dry_run !== true) {
        refreshAfterRename = result?.passed === true && result.applied === true;
        return;
      }
      const scope = result?.scope as Fields | undefined;
      if (result?.passed === true && result.applied === false && scope?.target === target &&
          typeof scope.old === "string" && typeof scope.new === "string" && scope.old === args.old && scope.new === args.new &&
          typeof result.address === "string" && result.address.toLowerCase() === symbols.get(scope.old) &&
          Array.isArray(result.shared_with) && Array.isArray(result.edits) && Array.isArray(result.renames)) {
        const section = sectionSymbols.get(scope.old);
        if (section || result.target_section != null) {
          if (section && result.target_section === target && result.local_data_consumer === section &&
              /^D_[0-9A-F]{8}$/.test(scope.old) && !Object.keys(result.foreign ?? {}).length &&
              !Object.keys(result.inserts ?? {}).length && !result.renames.length && result.edits.length === 2 &&
              result.edits.some(edit => edit.file === section) &&
              result.edits.some(edit => edit.file === `config/targets/${target}/symbols.txt`)) {
            reviewedRename = {old: scope.old, new: scope.new};
          }
          return;
        }
        if ((!result.shared_with.length ||
            (typeof result.local_data_consumer === 'string' && sources.has(result.local_data_consumer) &&
             /^D_[0-9A-F]{8}$/.test(scope.old) && !Object.keys(result.foreign ?? {}).length &&
             !Object.keys(result.inserts ?? {}).length && result.edits.length === 2 &&
             result.edits.every(edit => edit.file === result.local_data_consumer || edit.file === `config/targets/${target}/symbols.txt`))) &&
          result.edits.every(edit => sources.has(edit.file) ||
            edit.file === `out/bindings/${target}/symbols.c` ||
            ["symbols.txt", "splat.yaml", "target.toml"].some(name => edit.file === `config/targets/${target}/${name}`)) &&
          result.renames.every(move => sources.has(move.from) && !sectionSources.has(move.to) &&
            typeof move.to === "string" && /^src\/bof3\/[\w/-]+\.c$/.test(move.to) && dirname(move.to) === dirname(move.from))) {
          reviewedRename = {old: scope.old, new: scope.new};
        }
      }
      return;
    }
    if (!result || result.passed === false) return;
    if (naming) {
      const scope = result.scope as Fields | undefined;
      if (scope?.target !== target || !Array.isArray(result.members) || !result.members.length ||
          result.members.some(member => member?.selector !== selector)) return;
      nextOffset = typeof result.next_offset === "number" ? result.next_offset : undefined;
      const hashes = result.sources as Fields | undefined;
      for (const {source, kind, name, template_header, target_section} of result.members) {
        if (typeof source !== "string" || !/^src\/bof3\/(?:[\w-]+\/)+[\w-]+\.c$/.test(source) ||
            typeof hashes?.[source] !== "string" || !/^[0-9a-f]{64}$/i.test(String(hashes[source]))) continue;
        if (target_section != null) {
          sectionSources.add(source);
          sources.delete(source);
          if (target_section !== target) continue;
          reads.add(source);
          sectionSymbols.set(name, source);
        } else if (!sectionSources.has(source)) sources.add(source);
        if (kind === 'function' && typeof template_header === 'string' && /^include\/(?:[\w-]+\/)*[\w-]+\.h$/.test(template_header)) reads.add(template_header);
        if (kind === "function") symbols.set(name, "0x" + selector.split("@")[1].toLowerCase());
        if (kind === "symbol" && /^(?:D|func)_[a-f0-9]{8}$/i.test(name)) {
          const address = name.slice(-8).toLowerCase();
          symbols.set(name, "0x" + address);
          inventory.add(`${target}@${address}`);
        }
      }
      if (!sources.size && !reads.size) return;
    } else {
      if (result.target !== target || result.passed !== true || result.selector !== selector || result.route !== "bof3-macro" ||
          !['reuse', 'parameterized'].includes(String(result.mode)) || typeof result.definition !== 'string') return;
      if (result.binding_request) {
        const pin = (result.binding_request as {args?: Fields}).args?.generation;
        if (typeof pin !== 'string' || !/^[a-f0-9]{64}$/.test(pin)) return;
        bindingPin = pin;
      }
      for (const path of [result.source, result.header]) if (typeof path === "string") reads.add(path);
    }
    ready = true;
    pi.setActiveTools(enabled.filter(name => ["bof3_harness", "read", "edit", ...(naming ? [] : ["write"])].includes(name)));
  });

  function selected(value: unknown) {
    return Array.isArray(value) && value.length === 1 && value[0] === selector;
  }

  function gate(action: string, args: Fields) {
    if (action === "lift gate" && args.target_id === target) {
      if (naming && typeof args.naming_check === "string" && receipts.has(args.naming_check))
        return only(args, "target_id", "naming_check", "generation");
      return selected(args.selectors) && only(args, "target_id", "selectors", "generation");
    }
    if (args.target !== target) return false;
    if (action === "source metadata") {
      return (args.command === "check" && selected(args.selectors) && only(args, "command", "target", "selectors")) ||
        (args.command === "list" && only(args, "command", "target", "limit"));
    }
    if (!naming && bindingPin) return action === 'macros' && args.command === 'bind' && args.selector === selector && args.generation === bindingPin && only(args,'command','target','selector','generation');
    if (!naming) return action === "macros" && args.command === "check" && selected(args.selectors) && only(args, "command", "target", "selectors", "compact");
    if (action !== "naming") return false;
    if (args.command === 'packet' && refreshAfterRename && selected(args.selectors) && only(args,'command','target','selectors')) {
      refreshAfterRename = false;
      reviewedRename = undefined;
      symbols.clear();
      sectionSymbols.clear();
      nextOffset = undefined;
      return true;
    }
    if (args.command === "packet") return Array.isArray(args.selectors) && args.selectors.length === 1 &&
      args.selectors[0] === selector && Number.isInteger(args.offset) && args.offset === nextOffset && only(args, "command", "target", "selectors", "offset");
    if (args.command === "rename" && typeof args.old === "string" && symbols.has(args.old) && typeof args.new === "string" && only(args, "command", "target", "old", "new", "dry_run")) {
      const reviewed = reviewedRename;
      reviewedRename = undefined;
      return args.dry_run === true || (args.dry_run === undefined && !!reviewed && reviewed.old === args.old && reviewed.new === args.new);
    }
    if (args.command === "list") return Array.isArray(args.selectors) && args.selectors.length > 0 &&
      args.selectors.every(id => inventory.has(id)) && only(args, "command", "target", "selectors", "offset", "limit", "kind");
    if (!selected(args.selectors)) return false;
    if (args.command !== "check" || !only(args, "command", "target", "selectors", "output")) return false;
    if (args.output === undefined) return true;
    return typeof args.output === "string" && /^out\/(?:[\w-]+\/)+[\w-]+\.json$/.test(args.output);
  }

  return {
    agents: new Set(["bof3-macro", "bof3-namer"]),
    check(_agent, event, ctx) {
      if (!selector) return;
      if (target.split("/").some(part => part === "." || part === "..")) return deny("Invalid target.");
      const {action, args, batch, path} = event.input as {action?: string; args?: Fields; batch?: unknown; path?: string};
      if (event.toolName === "bof3_harness" && batch === undefined && action && args) {
        if (!requested && args.command === "packet" && args.target === target && (naming
          ? action === "naming" && Array.isArray(args.selectors) && args.selectors.length === 1 && args.selectors[0] === selector && only(args, "command", "target", "selectors")
          : action === "macros" && args.selector === selector && (preview ? args.compare === true : args.compare === undefined) && only(args, "command", "target", "selector", "compare"))) {
          requested = true;
          return;
        }
        if (preview && naming && generation && validations < 2 && action === 'naming' && args.command === 'packet' && args.target === target && selected(args.selectors) && args.generation === generation && args.proposals && only(args,'command','target','selectors','generation','proposals')) {
          validations++;
          return;
        }
        if (ready && gate(action, args)) return;
      }
      if (!ready) return deny(preview ? 'Use the assigned packet and only its pinned proposal check for naming previews.' : 'Call the assigned packet first. It includes role prefill.');
      if (naming && event.toolName === 'bof3_harness') return deny('For locals use the edit tool on the assigned source, not naming rename. Use lift gate with target_id, selectors and generation:true. Do not guess other actions.');
      if (typeof path !== "string" || !["read", "edit", "write"].includes(event.toolName)) return deny("Use assigned files and gates only.");
      const file = relative(ctx.cwd, resolve(ctx.cwd, path));
      if (event.toolName !== "read") {
        if (bindingPin) return deny('Apply the pinned binding_request before editing.');
        for (let part = file; part !== "."; part = dirname(part)) {
          const stat = lstatSync(resolve(ctx.cwd, part), {throwIfNoEntry: false});
          if (stat && (part === file ? !stat.isFile() || stat.nlink !== 1 : !stat.isDirectory())) return deny("Unsafe write path.");
        }
      }
      const config = `config/targets/${target}/`;
      const map = file === config + "symbols.txt";
      const layout = file === config + "target.toml" || file === config + "splat.yaml";
      if (event.toolName === "read" && (reads.has(file) || sources.has(file) || map || layout)) return;
      if (event.toolName === "edit" && (sources.has(file) || (!naming && layout))) {
        reviewedRename = undefined;
        return;
      }
      if (!naming && event.toolName === "write") {
        if (file === report && !lstatSync(resolve(ctx.cwd, file), {throwIfNoEntry: false})) return;
        const family = target.split("/")[1]?.replace(/^world\d+$/, "world");
        if (!freshSource && file.startsWith(`src/bof3/${family}/`) && /^src\/bof3\/[\w-]+\/\w+\.c$/.test(file) &&
            !lstatSync(resolve(ctx.cwd, file), {throwIfNoEntry: false})) {
          freshSource = file;
          sources.add(file);
          return;
        }
      }
      return deny("Outside the packet's source and target scope.");
    },
  };
}

function matchingContext(cwd: string, packet: Fields) {
  const path = '.agents/skills/bof3-re/references/matching-knowledge.md';
  const lines = readFileSync(resolve(cwd,path),'utf8').split('\n');
  const tokens = (value:string) => new Set(value.toLowerCase().match(/[a-z][a-z0-9_]+/g) ?? []);
  const query = tokens(JSON.stringify([packet.first,packet.rows,packet.focus,packet.source_text]));
  const frequencies = new Map<string,number>();
  const parts = lines.map((text,i) => ({text,line:i+1,terms:tokens(text)})).filter(p => p.terms.size > 5);
  for (const part of parts) for (const word of part.terms) frequencies.set(word,(frequencies.get(word) ?? 0)+1);
  const ranked = parts.map(part => ({...part, score:[...part.terms].reduce((sum,w) => sum + (query.has(w) ? 1/Math.sqrt(frequencies.get(w)!) : 0),0)/Math.sqrt(part.terms.size)}));
  const selected = new Set<number>();
  for (const part of ranked.sort((a,b) => b.score-a.score).slice(0,8)) {
    if (!part.score) break;
    for (let i=Math.max(0,part.line-3);i<Math.min(lines.length,part.line+2);i++) selected.add(i);
  }
  return {reference:path, excerpts:[...selected].sort((a,b)=>a-b).map(i=>`${i+1}: ${lines[i]}`).join('\n').slice(0,12000)};
}

function inlineHypotheses(packet: Fields) {
  const trace = Object.entries((packet.trace ?? {}) as Fields);
  if (!trace.length) trace.push(['0', {emitted:'No source-linked trace; use emitted evidence only.'}]);
  const targets = Object.entries((packet.targets ?? {}) as Fields);
  const tried = new Map<string, number>();
  const key = (p: Fields) => `${p.line}:${p.cause}:${p.fix}`;
  const ideas = targets.flatMap(([fix, instruction]) => {
    const checks = [
      ['allocation', 'Shorten one competing value’s live range; test whether the target register is restored.'],
      ['scheduling', 'Stage a pure operand at its first consumer; test whether the instruction moves across the mismatch.'],
      ['lowering', 'Change where a proven width conversion occurs; check for a different shift or extension.'],
      ['aliasing', 'Separate address calculation from the access; preserve every load, store and qualifier.'],
    ];
    return checks.flatMap(([cause, question]) => trace.flatMap(([line, pair]) => {
      const ops = Object.values(pair as Fields).join(' ');
      if (cause === 'aliasing' && !/\b[RW][A-Z]+/.test(ops)) return [];
      if (cause === 'lowering' && !/extend|shift|mult|div|truncate|subreg|minus/.test(ops)) return [];
      return [{line:Number(line), cause, fix:Number(fix), instruction, observed:pair, question}];
    }));
  });
  return (variants: unknown) => {
    for (const variant of Array.isArray(variants) ? variants : []) {
      if (!variant?.probe) continue;
      const id = key(variant.probe);
      tried.set(id, (tried.get(id) ?? 0) + 1);
    }
    const probes = Array.isArray(variants) ? variants.map(v => v?.probe).filter(Boolean) : [];
    const causes = new Set(probes.map(p => p.cause));
    const fixes = new Set(probes.map(p => p.fix));
    const ranked = (idea: Fields) => (tried.get(key(idea)) ?? 0) * 1000 +
      (causes.has(idea.cause) ? 10 : 0) + (fixes.has(idea.fix) ? 1 : 0);
    const idea = ideas.reduce<typeof ideas[number] | undefined>((best, item) => !best || ranked(item) < ranked(best) ? item : best, undefined);
    if (idea) tried.set(key(idea), (tried.get(key(idea)) ?? 0) + 1);
    return `Stay in this attempt. ${idea ? 'Possible lead (not proof): ' + JSON.stringify(idea) : 'Revisit the first mismatch and its producer.'} Verify the dependency against source and trace, or derive a better one. Submit distinct safe variants now using the same sweep.args. Do not repeat closed shapes.`;
  };
}

function packetBoundary(pi: ExtensionAPI): AgentPolicy {
  let selector: string | undefined;
  let packet: string | undefined;
  let deadline: number | undefined;
  let snapshot: string | undefined;
  let lifting = false;
  let preflightPath: string | undefined;
  let submissions = 0;
  let closed = false;
  let finalized = false;
  let terminal: string | undefined;
  let singleSweep = false;
  let planned = false;
  let currentPlan: string | undefined;
  let admissionRun: string | undefined;
  const candidateIds = new Set<string>();
  let sweepLimit = 50;
  let reviewedGain: Fields | undefined;
  let sweepCalls = 0;
  let skippedBatches = 0;
  let renew: ReturnType<typeof inlineHypotheses> | undefined;
  let guidance = '';
  let failed = false;
  const delivered = new Map<string,string>();
  pi.on('context', event => {
    if (!selector || !delivered.size) return;
    return {messages:event.messages.map(message => {
      if (message.role !== 'toolResult' || message.toolName !== 'bof3_harness') return message;
      const text = delivered.get(message.toolCallId);
      return text ? {...message, content:[{type:'text' as const,text}]} : message;
    })};
  });
  let lastLine = 0;
  const pages = new Set<number>();
  let retain: true | undefined;
  let source: string | undefined;
  const exact = new Set<string>();
  const improved = new Set<string>();
  let enabled: string[] = [];

  pi.on("before_agent_start", event => {
    if (!/^\s*<active_agent name="bof3-lifter"\s*\/>/.test(event.systemPrompt)) return;
    if (!selector && event.messageType === "user") {
      const gain = /^BOF3_APPLY_GAIN (\{.*\})$/m.exec(event.prompt);
      if (gain) {
        const args = JSON.parse(gain[1]);
        reviewedGain = args;
        selector = args.selector;
        packet = args.packet;
        snapshot = args.snapshot_dir;
        pi.setActiveTools(['bof3_harness']);
        return;
      }
      const tag = /^BOF3_PACKET_FIRST ([\w/-]+@[a-f0-9]{8}) (\d+) (out\/lift-batches\/[\w-]+)$/im.exec(event.prompt);
      if (tag) {
        selector = tag[1];
        deadline = Number(tag[2]);
        snapshot = tag[3];
        singleSweep = /^BOF3_SINGLE_SWEEP$/m.test(event.prompt);
        planned = /^BOF3_PLANNED$/m.test(event.prompt);
        const resume = /^BOF3_BODY_RESUME (out\/lane-[\w-]+\/packet\.json) ([a-f0-9-]{36})$/m.exec(event.prompt);
        if (planned && resume) {
          packet = resume[1];
          admissionRun = resume[2];
        }
        sweepLimit = singleSweep ? 1 : Number(/^BOF3_SWEEP_LIMIT ([1-9]|[1-4][0-9]|50)$/m.exec(event.prompt)?.[1] ?? 50);
        if (/"retain_improvement"\s*:\s*true\b/.test(event.prompt)) retain = true;
        enabled = pi.getActiveTools();
      }
    }
    if (selector && !finalized) pi.setActiveTools(enabled.filter(name => ['bof3_harness','read','edit'].includes(name)));
  });
  pi.on('message_end', event => {
    const message = event.message;
    if (!terminal || message.role !== 'assistant' || message.stopReason === 'error' || message.stopReason === 'aborted') return;
    const text = terminal;
    terminal = undefined;
    return {message: {...message, content: [{type: 'text' as const, text}], stopReason: 'stop' as const}};
  });
  pi.on("tool_result", (event, ctx) => {
    if (!selector || finalized) return;
    if (lifting && event.isError && submissions >= 2) {
      finalized = true;
      pi.setActiveTools([]);
      return;
    }
    if (event.toolName !== "bof3_harness") return;
    if (event.isError) {
      if (event.input.action === 'lift family') failed = true;
      return;
    }
    const result = (event.details as {output?: {result?: Fields}[]})?.output?.[0]?.result;
    if (result?.exhausted === true || result?.sweeps_remaining === 0 || result?.next_action === 'review_exact' || result?.next_action === 'final_gate') closed = true;
    const input = event.input as {action?:string;args?:Fields};
    if (planned && result && input.action === 'lift packet' && result.selector === selector && typeof result.plan === 'string') {
      if (admissionRun && input.args?.packet === packet) {
        admissionRun = undefined;
        source = String((result.baseline as Fields).source);
        lastLine = Number(result.source_lines);
        sweepCalls = sweepLimit - Number(result.remaining);
      }
      if (currentPlan !== result.plan) candidateIds.clear();
      currentPlan = result.plan;
      if (Array.isArray(result.candidate_ids)) for (const id of result.candidate_ids) candidateIds.add(id);
      if (Array.isArray(result.candidates)) for (const item of result.candidates) candidateIds.add(item.identity);
      if (packet && input.args?.packet === packet) {
        delivered.set(event.toolCallId, JSON.stringify(result));
        return {content:[{type:'text' as const,text:'Plan page loaded. Use only its current candidate IDs.'}]};
      }
    }
    if (input.action === 'lift packet' && input.args?.selector === selector && result && (
        (planned && packet && result.route === 'review-body' && result.selector === selector && result.packet === packet && result.probe_deadline === deadline) ||
        (!packet && result.selector === selector && (result.route === 'bof3-macro' || result.route === 'bof3-namer')) ||
        (packet && input.args.packet === packet && input.args.gate_only === true && input.args.findings &&
          ((result.route === 'review-gain' && result.selector === selector && result.packet === packet && result.snapshot_dir === snapshot) ||
          (Array.isArray(result.results) && result.results.length === 1 && result.results[0]?.selector === selector &&
          result.report_path === `${snapshot?.replace(/-attempt-\d+$/, '')}.md`))))) {
      finalized = true;
      terminal = '```json\n' + JSON.stringify(result) + '\n```';
      pi.setActiveTools([]);
      return {content:[{type:'text' as const,text:'The harness recorded the terminal result. Stop now. No tools. Respond only DONE.'}]};
    }
    if (!packet && result?.selector === selector && result.route === 'lift' && typeof result.packet === 'string') {
      packet = result.packet;
      lifting = true;
      const evidence = result.preflight as Fields | undefined;
      if (evidence?.path === packet.replace(/packet\.json$/, 'preflight.json')) preflightPath = String(evidence.path);
      pi.setActiveTools(enabled.filter(name => name === 'bof3_harness' || (preflightPath && name === 'read')));
      return;
    }
    if (!packet && result?.selector === selector && typeof result.packet === "string" && typeof result.source === "string") {
      packet = result.packet;
      source = result.source;
      if (!singleSweep && result.gate === 'DIFFER') renew = inlineHypotheses(result);
      const knowledge = matchingContext(ctx.cwd, result);
      delivered.set(event.toolCallId, JSON.stringify({...result,matching_knowledge:knowledge}));
      if (Array.isArray(result.source_line_bounds)) lastLine = result.source_line_bounds[1];
      return {content:[{type:'text' as const,text:'Pinned source, compiler evidence and bof3-re matching knowledge loaded. Use sweep or final_gate only.'}]};
    }
    const sweep = result?.sweep_batch as Fields | undefined;
    if (result && packet && input.action === 'lift family' && input.args?.packet === packet) {
      if (!sweep && result.exhausted === false && result.preflight_rejections) {
        sweepCalls--;
        if (++skippedBatches >= (singleSweep ? 3 : Math.max(6, sweepLimit))) closed = true;
      } else if (sweep) skippedBatches = 0;
      failed = false;
      if (sweepCalls >= sweepLimit || Date.now() >= Number(deadline) * 1000) closed = true;
      if (planned) { currentPlan = undefined; candidateIds.clear(); }
      if (planned && !closed) guidance = 'Reinspect the same packet for the next ordered plan. Submit only current IDs.';
      else if (renew && !closed) guidance = renew(input.args?.variants);
      else guidance = '';
      delivered.set(event.toolCallId, JSON.stringify({...result, ...(closed ? {
        ...(result.next_action !== 'review_exact' ? {next_action:'final_gate', guidance:'Probe window or submission budget exhausted.'} : {}),
        closeout:'No further sweeps. Submit final_gate with findings only. Omit fresh and omit variant unless selecting an eligible improved basename.',
        final_gate:{action:'lift packet',args:{selector,packet,snapshot_dir:snapshot,gate_only:true,retain_improvement:retain}},
      } : guidance ? {guidance} : {})}));
    }
    if (singleSweep && sweep && Number(sweep.scored) > 0) closed = true;
    if (packet && retain && Array.isArray(sweep?.improved_candidates)) {
      for (const name of sweep.improved_candidates) improved.add(name);
    }
    const candidates = sweep?.exact_candidates;
    if (!singleSweep && packet && Array.isArray(candidates) && candidates.length) {
      for (const path of candidates) exact.add(path);
      pi.setActiveTools(enabled.filter(name => ["bof3_harness", "read", "edit"].includes(name)));
    }
  });
  return {
    agents: new Set(["bof3-lifter"]),
    check(_agent, event, ctx) {
      if (!selector) return;
      if (finalized) return deny('STOP. The previous tool result is terminal, including a partial score. Return its result verbatim as your final answer. No further tools.');
      if (reviewedGain) {
        const args = event.input.args as Fields | undefined;
        if (event.toolName !== 'bof3_harness' || event.input.action !== 'lift packet' || event.input.batch || !args ||
            Object.keys(args).length !== Object.keys(reviewedGain).length || Object.entries(reviewedGain).some(([k,v]) =>
              k === 'findings' ? JSON.stringify(Object.entries(args.findings as Fields ?? {}).sort()) !== JSON.stringify(Object.entries(v as Fields).sort()) : args[k] !== v))
          return deny('Only the assigned review-pinned final_gate is allowed.');
        return;
      }
      if (admissionRun) {
        const args = event.input.args as Fields | undefined;
        if (event.toolName==='bof3_harness' && !event.input.batch && event.input.action==='lift packet' && args?.packet===packet && args.selector===selector && args.probe_deadline===deadline && only(args,'packet','selector','probe_deadline','experiment') && JSON.stringify(args.experiment)===JSON.stringify({review_run:admissionRun})) return;
        return deny('Use only the assigned independent review run to resume the packet.');
      }
      if (lifting) {
        if (preflightPath && event.toolName === 'read' && event.input.path === preflightPath) return;
        if (++submissions > 2) return deny('Submission limit reached. Return blocked.');
        const fields = event.input.args as Fields | undefined;
        if (event.toolName !== 'bof3_harness' || event.input.batch || event.input.action !== 'lift packet' || !(fields?.findings as Fields)?.fresh)
          return deny('Only final_gate with findings.fresh is allowed. No manual edits or discovery.');
      }
      if (deadline && Date.now() >= deadline * 1000) closed = true;
      if (closed && event.toolName === 'bof3_harness' && event.input.action === 'lift family') return deny('Sweep closed. Use final_gate now. Carry a distinct evidence-backed proposal in next_fix if supported.');
      if (exact.size && (event.toolName === "read" || event.toolName === "edit")) {
        const file = relative(ctx.cwd, resolve(ctx.cwd, String(event.input.path)));
        if (file === source || (event.toolName === "read" && exact.has(file))) return;
      }
      const {action, args, batch} = event.input as {action?: string; args?: Fields; batch?: unknown};
      if (planned && packet && event.toolName === 'bof3_harness' && !batch && args?.packet === packet && args.probe_deadline === deadline && args.experiment && typeof args.experiment === 'object') {
        const exp = args.experiment as Fields;
        if (action === 'lift packet' && args.selector === selector && only(args,'packet','selector','probe_deadline','experiment') && only(exp,'proposals','offset','limit','plan','request_review')) return;
        if (action === 'lift family' && currentPlan && exp.plan === currentPlan && Array.isArray(exp.candidates) && exp.candidates.length && exp.candidates.every(id => candidateIds.has(id)) && only(exp,'plan','candidates') && only(args,'packet','probe_deadline','experiment')) {
          if (++sweepCalls > sweepLimit) return deny('Sweep budget exhausted. Use final_gate.');
          return;
        }
        return deny('Inspect the current plan and submit only measured-scope candidate IDs.');
      }
      if (planned && action === 'lift family') return deny('Use the assigned experiment plan, not raw variants.');
      if (packet && (action === 'catalog'  || action === 'lift family' && (!Array.isArray(args?.variants) || !args.variants.length))) return deny('No discovery. Copy sweep.args and add variants with name, probe:{line,stage,cause,fix,why} from trace and targets, and edits. Otherwise send final_gate with findings.');
      if (event.toolName !== "bof3_harness" || batch !== undefined || !args) return deny("Use pinned harness requests only.");
      if (action === "lift packet" && args.selector === selector) {
        if (!packet && args.snapshot_dir === snapshot && args.scratch === true && args.prefill === true &&
            args.auto_report === true && args.retain_improvement === retain && args.probe_deadline === deadline && args.sweep_limit === sweepLimit &&
            (planned ? JSON.stringify(args.experiment) === '{}' : args.experiment === undefined) &&
            only(args, "selector", "snapshot_dir", "scratch", "prefill", "auto_report", "retain_improvement", "probe_deadline", "sweep_limit", "experiment")) return;
        if (packet && args.packet === packet) {
          if (!closed && typeof args.source_line === 'number' && Number.isInteger(args.source_line) && only(args, "selector", "packet", "source_line")) {
            if (args.source_line < 1 || args.source_line > lastLine || pages.has(args.source_line)) return deny(`Use a missing source range within 1..${lastLine}, not a repeated page.`);
            pages.add(args.source_line);
            return;
          }
          const findings = args.findings as Fields | undefined;
          if (!lifting && findings && 'fresh' in findings) return deny('Existing source: omit findings.fresh. Use the partial final_gate only.');
          if (findings && 'variant' in findings && !improved.has(String(findings.variant))) return deny('Omit variant entirely unless using a measured improved_candidates basename.');
          const unsafe = typeof findings?.blocker === 'string' && /^(?:source drift|unsafe access|missing evidence|tool failure): .{12,300}$/i.test(findings.blocker);
          if (renew && !closed && !failed && sweepCalls < sweepLimit && args.gate_only === true && findings && !findings.variant && !unsafe) {
            const lead = guidance || renew([]);
            guidance = '';
            return deny(lead);
          }
          if (args.snapshot_dir === snapshot && args.gate_only === true && args.retain_improvement === retain &&
              findings && typeof findings === "object" && !Array.isArray(findings) && Object.keys(findings).length &&
              (findings.variant === undefined || (retain && typeof findings.variant === "string" && /^[\w-][\w.-]*$/.test(findings.variant) && improved.has(findings.variant))) &&
              only(args, "selector", "packet", "snapshot_dir", "gate_only", "findings", "retain_improvement")) return;
        }
      }
      if (packet && !closed && action === "lift family" && args.packet === packet && args.probe_deadline === deadline &&
          Array.isArray(args.variants) && args.variants.length &&
          (only(args, "packet", "probe_deadline", "variants") ||
           (!singleSweep && args.compose === true && only(args, "packet", "probe_deadline", "variants", "compose")))) {
        if (++sweepCalls > sweepLimit) return deny('Sweep budget exhausted. Use final_gate now.');
        return;
      }
      return deny("Use the assigned packet, source_page or lift family. Promote partials only through authorized final_gate findings.");
    },
  };
}

function nativeReview(pi: ExtensionAPI): AgentPolicy {
  let active = false;
  let prefilled = false;
  const files = new Map<string, string>();
  pi.on('before_agent_start', event => {
    if (active || event.messageType !== 'user' || !/^\s*<active_agent name="bof3-reviewer"\s*\/>/.test(event.systemPrompt)) return;
    const body = /^BOF3_BODY_REVIEW (.*)$/m.exec(event.prompt);
    const tag = body || /^BOF3_NATIVE_REVIEW\b(.*)$/m.exec(event.prompt);
    if (!tag) return;
    active = true;
    pi.setActiveTools(pi.getActiveTools().filter(name => ['read','bof3_harness'].includes(name)));
    let pins: unknown;
    try { pins = JSON.parse(tag[1]); } catch { return; }
    if (!Array.isArray(pins) || pins.length !== (body ? 3 : 5) || !pins.every(pair => Array.isArray(pair) && pair.length === 2 &&
        typeof pair[0] === 'string' && !pair[0].includes('..') && typeof pair[1] === 'string' && /^[a-f0-9]{64}$/.test(pair[1]))) return;
    if (body) {
      const [[packet],[baseline],[candidate,digest]] = pins;
      if (!/^out\/lane-[\w-]+\/packet\.json$/.test(packet) || baseline !== `${dirname(packet)}/baseline.c` || candidate !== `${dirname(packet)}/proposal-${digest}.c`) return;
      for (const [file,hash] of pins) files.set(file,hash);
      return;
    }
    const [[packet],[measured],[response],[source,sourceHash],[candidate]] = pins;
    const directory = dirname(packet);
    if (!/^out\/lane-[\w-]+\/packet\.json$/.test(packet) || !/^src\/bof3\/[\w/.-]+\.c$/.test(source) ||
        [measured,response,candidate].some(file => dirname(file) !== directory) ||
        measured !== `${directory}/measured-${sourceHash.slice(0,12)}-1.json` || !/\/[a-f0-9]{32}\.response\.json$/.test(response) ||
        !candidate.startsWith(response.slice(0,-'.response.json'.length) + '-') || !/\/[a-f0-9]{32}-[\w.-]+\.c$/.test(candidate)) return;
    for (const [file,hash] of pins) files.set(file,hash);
  });
  return {
    agents: new Set(['bof3-reviewer']),
    check(_agent,event,ctx) {
      if (!active) return;
      const {action,args,batch,path} = event.input as {action?:string;args?:Fields;batch?:unknown;path?:string};
      if (!prefilled && event.toolName === 'bof3_harness' && action === 'context' && batch === undefined &&
          args?.role === 'bof3-reviewer' && only(args,'role')) {
        prefilled = true;
        return;
      }
      if (!prefilled || event.toolName !== 'read' || !path || !files.has(path)) return deny('Use reviewer prefill once, then only the pinned native files.');
      try {
        for (let part = path; part !== '.'; part = dirname(part)) {
          const stat = lstatSync(resolve(ctx.cwd,part));
          if (part === path ? !stat.isFile() || stat.nlink !== 1 || stat.size > (16 << 20) : !stat.isDirectory()) return deny('Unsafe native review path.');
        }
        if (createHash('sha256').update(readFileSync(resolve(ctx.cwd,path))).digest('hex') !== files.get(path)) return deny('Native review pin changed.');
      } catch {
        return deny('Native review file unavailable.');
      }
    },
  };
}

function macroReview(pi: ExtensionAPI): AgentPolicy {
  let selector = '';
  let definition = '';
  let requested = false;
  const paths = new Set<string>();
  pi.on('before_agent_start', event => {
    if (selector || event.messageType !== 'user' || !/^\s*<active_agent name="bof3-reviewer"\s*\/>/.test(event.systemPrompt)) return;
    const tag = /^BOF3_MACRO_REVIEW ([\w./-]+@[a-f0-9]{8}) (\S+)$/im.exec(event.prompt);
    if (!tag) return;
    [,selector,definition] = tag;
    pi.setActiveTools(pi.getActiveTools().filter(name => ['read','bof3_harness'].includes(name)));
  });
  pi.on('tool_result', event => {
    if (!requested || event.toolName !== 'bof3_harness' || event.isError) return;
    const result = (event.details as {output?: {result?: Fields}[]})?.output?.[0]?.result;
    if (result?.passed !== true || result.selector !== selector || result.definition !== definition) return;
    for (const path of [result.source, result.header]) {
      if (typeof path === 'string' && /^(?:src\/bof3|include)\/[\w/.-]+\.[ch]$/.test(path) && !path.includes('..')) paths.add(path);
    }
  });
  return {
    agents: new Set(['bof3-reviewer']),
    check(_agent,event,ctx) {
      if (!selector) return;
      if (event.toolName === 'read' && paths.has(relative(ctx.cwd,resolve(ctx.cwd,String(event.input.path))))) return;
      const {action,args,batch} = event.input as {action?:string;args?:Fields;batch?:unknown};
      if (!requested && event.toolName === 'bof3_harness' && batch === undefined && action === 'macros' && args?.command === 'review' &&
          args.selector === selector && args.definition === definition && args.target === selector.split('@')[0] && only(args,'command','selector','definition','target')) {
        requested = true;
        return;
      }
      return deny('Use one installed macro review packet, then read only its source and header.');
    },
  };
}

function combinerPreview(pi: ExtensionAPI): AgentPolicy {
  let anchor: string | undefined;
  let requested = false;
  pi.on('before_agent_start', event => {
    if (anchor || event.messageType !== 'user' || !/^\s*<active_agent name="bof3-cleaner"\s*\/>/.test(event.systemPrompt)) return;
    anchor = /^BOF3_COMBINER_PREVIEW ([\w./-]+@[a-f0-9]{8})$/im.exec(event.prompt)?.[1];
    if (anchor) pi.setActiveTools(['bof3_harness']);
  });
  return {
    agents: new Set(['bof3-cleaner']),
    check(_agent, event) {
      if (!anchor) return;
      const {action, args, batch} = event.input as {action?:string; args?:Fields; batch?:unknown};
      if (requested || batch !== undefined || event.toolName !== 'bof3_harness' || action !== 'combiner' ||
          args?.command !== 'packet' || args.target !== anchor.split('@')[0] || args.verify !== true ||
          !Array.isArray(args.selectors) || args.selectors.length !== 1 || args.selectors[0] !== anchor ||
          !only(args,'command','target','selectors','definition','verify')) return deny('Use only the assigned verified combiner packet.');
      requested = true;
    },
  };
}

function knowledgeWriter(pi: ExtensionAPI): AgentPolicy {
  let receiptOnly = false;
  pi.on('before_agent_start', event => {
    if (/^BOF3_RECEIPT_ONLY$/m.test(event.prompt)) receiptOnly = true;
  });
  return {agents: new Set(['bof3-knowledge-farmer']), check(_agent, event, ctx) {
    if (receiptOnly && event.toolName !== 'read' && event.toolName !== 'grep') return deny('Receipt correction is read-only.');
    const reference = '.agents/skills/bof3-re/references/matching-knowledge.md';
    const {path} = event.input as {path?: string};
    if (typeof path !== 'string') return deny('Use an explicit knowledge or evidence path.');
    const file = relative(ctx.cwd, resolve(ctx.cwd, path));
    const allowed = file === reference
      ? ['read', 'grep', 'edit'].includes(event.toolName)
      : event.toolName === 'read' && (file === '.agents/skills/bof3-knowledge-farmer/references/protocol.md' ||
          /^out\/(?:lift-batches|lane-[\w-]+)\/[\w./-]+\.(?:md|json|c)$/.test(file));
    if (!allowed) return deny('Only read saved lift evidence and edit the matching knowledge reference.');
    try {
      for (let part = file; part !== '.'; part = dirname(part)) {
        const stat = lstatSync(resolve(ctx.cwd, part));
        if (part === file ? !stat.isFile() || stat.nlink !== 1 : !stat.isDirectory()) return deny('Unsafe knowledge path.');
      }
    } catch {
      return deny('Knowledge or evidence file unavailable.');
    }
  }};
}

export function registerPolicies(pi: ExtensionAPI, ...additional: AgentPolicy[]) {
  const policies = [liftBoundary, packetBoundary(pi), specialistBoundary(pi), nativeReview(pi), macroReview(pi), combinerPreview(pi), knowledgeWriter(pi), ...additional];
  pi.on("tool_call", (event, ctx) => {
    const agent = /^\s*<active_agent name="([\w-]+)"\s*\/>/.exec(ctx.getSystemPrompt())?.[1];
    if (!agent) return;
    if (event.toolName === 'bof3_harness') {
      const {action,batch} = event.input;
      const actions = Array.isArray(batch) ? batch.flatMap(request => Object.keys(request ?? {})) : [action];
      if (actions.some(key => typeof key === 'string' && /^database (?:maintenance$|prune(?:-|$))/.test(key.trim()))) {
        return {block:true, reason:deny('Database pruning and maintenance require parent scope.')};
      }
    }
    for (const policy of policies) {
      if (!policy.agents.has(agent)) continue;
      const reason = policy.check(agent, event, ctx);
      if (reason !== undefined) return { block: true, reason };
    }
  });
}

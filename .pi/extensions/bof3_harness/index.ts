import type { ExtensionAPI } from "@earendil-works/pi-coding-agent";
import { Type } from "typebox";
import { spawn } from "node:child_process";
import { dirname, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { registerPolicies } from "./policy.ts";

const root = resolve(dirname(fileURLToPath(import.meta.url)), "../../..");
const fields = Type.Record(Type.String(), Type.Unknown());
const parameters = Type.Object({
  action: Type.Optional(Type.String({ minLength: 1, description: "Exact registry key, e.g. context, lift gate, naming, pi ledger, pi search, pi aggregate, catalog" })),
  args: Type.Optional(fields),
  batch: Type.Optional(Type.Array(Type.Record(Type.String(), fields), {
    minItems: 1, description: 'Ordered single-key objects, e.g. [{"catalog":{"node":"lift gate"}},{"build prelude":{}}]',
  })),
}, { additionalProperties: false });

function dispatch(input: string, signal?: AbortSignal) {
  return new Promise<{code: number; stdout: string; stderr: string}>((done, fail) => {
    signal?.throwIfAborted();
    const child = spawn(resolve(root, "bin/harness"), ["--json-stdin"], { cwd: root, stdio: "pipe" });
    let stdout = "", stderr = "";
    const cancel = () => child.kill("SIGTERM");
    signal?.addEventListener("abort", cancel, { once: true });
    child.stdout.setEncoding("utf8").on("data", chunk => { stdout += chunk; });
    child.stderr.setEncoding("utf8").on("data", chunk => { stderr += chunk; });
    child.once("error", fail);
    child.once("close", (code, reason) => {
      signal?.removeEventListener("abort", cancel);
      if (signal?.aborted || code === null) fail(new Error(`Harness interrupted (${reason}); verify cleanup before retrying.`));
      else done({ code, stdout, stderr });
    });
    child.stdin.on("error", error => { if (error.code !== "EPIPE") fail(error); });
    child.stdin.end(input);
  });
}

export default function bof3Harness(pi: ExtensionAPI) {
  registerPolicies(pi);
  pi.registerTool({
    name: "bof3_harness",
    label: "BOF3 harness",
    description: 'Execute one BOF3 registry action with {action,args} or an ordered {batch}. Use the assigned prefill once. A lift packet with prefill:true includes it. Discover with {"action":"catalog"}; describe fields with {"action":"catalog","args":{"node":"lift gate"}}. Before partial dispatch the parent uses lift first-pass and supplies firstPass. For assigned partial lanes call lift packet, then use its lift family and final_gate requests with typed args.variants and args.findings. Query authorized sessions using pi ledger (parents, until), pi search (parent, keyword array), or pi aggregate (parents, until, run array, optional group_by). Use only authorized actions. Do not retry a batch blindly.',
    parameters,
    async execute(_id, params, signal) {
      if (params.batch ? params.action !== undefined || params.args !== undefined : !params.action) {
        throw new Error("Supply action and optional args, or batch alone.");
      }
      const requests = params.batch ?? [{ [params.action!]: params.args ?? {} }];
      for (const request of requests) {
        if (Object.keys(request).length !== 1) throw new Error("Each batch item must name one action.");
      }
      const {code, stdout, stderr} = await dispatch(JSON.stringify(requests), signal);
      let output;
      try { output = JSON.parse(stdout); }
      catch { throw new Error(`Invalid harness response (exit ${code}): ${stderr.slice(-1200) || stdout.slice(-1200)}`); }
      const failed = code !== 0 || !Array.isArray(output) || output.length !== requests.length || output.some(row => row.status !== "ok" || row.exit_code !== 0);
      const single = !params.batch && Array.isArray(output) && output.length === 1 ? output[0] : undefined;
      const value = single ?? output;
      const text = JSON.stringify(value);
      return {
        content: [{type: "text", text: text.length > 48000 ? JSON.stringify({exit_code:code, status:failed ? 'error' : 'ok', clipped:true, length:text.length, next:'narrow_selection'}) : text}],
        details: {exit_code: code, output, stderr},
        isError: failed,
      };
    },
  });
}
